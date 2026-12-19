#!/usr/bin/env python3
"""PingBox -> OpenRGB bridge.

Listens to the PingBox ntfy topic and plays a configurable lighting effect on
your OpenRGB devices for each notification type. All effect settings live in
config.toml, so this script never needs to be edited.

Usage:
    python pingbox_rgb.py                  run the bridge
    python pingbox_rgb.py --test urgent    play one effect, then exit
    python pingbox_rgb.py --list-devices   show the OpenRGB devices and modes
"""
import argparse
import colorsys
import json
import math
import sys
import threading
import time
from collections import deque
from pathlib import Path

try:
    import tomllib                      # Python 3.11+
except ModuleNotFoundError:             # older Python: pip install tomli
    import tomli as tomllib

import requests
from openrgb import OpenRGBClient
from openrgb.utils import RGBColor

TAG_PREFIX = "pingbox-"
FRAME_RATE = 30
DIRECT_MODE_NAMES = ("direct", "static", "custom")   # modes that accept per-LED colors
DEFAULT_PERIODS = {"flash": 0.6, "pulse": 2.0, "rainbow": 4.0}


# ------------------------------------------------------------
#  Configuration (hot-reloaded)
# ------------------------------------------------------------

class Config:
    """Loads config.toml and reloads it automatically when the file changes."""

    def __init__(self, path):
        self.path = Path(path)
        self.data = {}
        self._mtime = 0.0
        self._load()

    def _load(self):
        with open(self.path, "rb") as f:
            self.data = tomllib.load(f)
        self._mtime = self.path.stat().st_mtime

    def refresh(self):
        try:
            mtime = self.path.stat().st_mtime
        except OSError:
            return
        if mtime == self._mtime:
            return
        try:
            self._load()
            print("[config] reloaded")
        except Exception as exc:
            self._mtime = mtime          # do not retry until the file changes again
            print(f"[config] invalid file, keeping previous settings: {exc}")


# ------------------------------------------------------------
#  Effects: each one returns frame(t, led_count)
#  -> one (r, g, b) tuple for the whole device, or a list of them (one per LED)
# ------------------------------------------------------------

def parse_color(text):
    text = str(text).strip().lstrip("#")
    if len(text) != 6:
        raise ValueError(f"invalid color '{text}', expected #RRGGBB")
    return (int(text[0:2], 16), int(text[2:4], 16), int(text[4:6], 16))


def scale(rgb, factor):
    factor = max(0.0, min(1.0, factor))
    return tuple(int(round(c * factor)) for c in rgb)


def build_effect(p):
    kind = p.get("effect", "static")
    period = float(p.get("period", DEFAULT_PERIODS.get(kind, 1.0)))
    if period <= 0:
        raise ValueError("period must be greater than 0")

    if kind == "static":
        color = parse_color(p["color"])
        return lambda t, n: color

    if kind == "flash":
        colors = [parse_color(c) for c in p.get("colors", ["#FFFFFF", "#000000"])]
        step = period / len(colors)
        return lambda t, n: colors[int(t / step) % len(colors)]

    if kind == "pulse":
        color = parse_color(p["color"])
        floor = float(p.get("min_brightness", 0.0))

        def pulse(t, n):
            wave = (1 - math.cos(2 * math.pi * t / period)) / 2      # smooth 0..1
            return scale(color, floor + (1 - floor) * wave)
        return pulse

    if kind == "rainbow":
        spread = float(p.get("spread", 1.0))

        def rainbow(t, n):
            colors = []
            for i in range(n):
                hue = (t / period + spread * i / max(n, 1)) % 1.0
                r, g, b = colorsys.hsv_to_rgb(hue, 1.0, 1.0)
                colors.append((int(r * 255), int(g * 255), int(b * 255)))
            return colors
        return rainbow

    raise ValueError(f"unknown effect '{kind}' (use static, flash, pulse or rainbow)")


# ------------------------------------------------------------
#  OpenRGB controller
# ------------------------------------------------------------

class RGBController:
    def __init__(self, cfg):
        self.cfg = cfg
        self.client = None
        self._lock = threading.Lock()
        self._stop = threading.Event()
        self._thread = None
        self._snapshot = None

    def connect(self, retry=True):
        g = self.cfg.data.get("general", {})
        while True:
            try:
                self.client = OpenRGBClient(address=g.get("openrgb_host", "127.0.0.1"),
                                            port=int(g.get("openrgb_port", 6742)),
                                            name="PingBox")
                print(f"[openrgb] connected, {len(self.client.devices)} device(s)")
                return True
            except Exception as exc:
                self.client = None
                if not retry:
                    print(f"[openrgb] cannot connect: {exc}")
                    return False
                print(f"[openrgb] server not reachable ({exc}). "
                      "Is the SDK server started? Retrying in 5 s")
                time.sleep(5)

    def _devices(self):
        wanted = [s.lower() for s in self.cfg.data.get("general", {}).get("devices", [])]
        devices = list(self.client.devices)
        if wanted:
            devices = [d for d in devices if any(w in d.name.lower() for w in wanted)]
        return devices

    @staticmethod
    def _enter_direct(device):
        for wanted in DIRECT_MODE_NAMES:
            for mode in device.modes:
                if mode.name.lower() == wanted:
                    device.set_mode(mode)
                    return True
        return False

    def _take_snapshot(self, devices):
        try:
            self.client.update()         # refresh cached state; not on every library version
        except Exception:
            pass
        return [(d, d.active_mode, [RGBColor(c.red, c.green, c.blue) for c in d.colors])
                for d in devices]

    def _restore(self):
        snapshot, self._snapshot = self._snapshot, None
        g = self.cfg.data.get("general", {})
        how = g.get("restore", "snapshot")
        if how == "profile":
            name = g.get("restore_profile", "")
            print(f"[rgb] restoring profile '{name}'")
            self.client.load_profile(name)
        elif how == "snapshot" and snapshot:
            for device, mode_index, colors in snapshot:
                try:
                    mode = device.modes[mode_index]
                    device.set_mode(mode)
                    if mode.name.lower() == "direct":
                        device.set_colors(colors)
                except Exception as exc:
                    print(f"[rgb] could not restore {device.name}: {exc}")
            print("[rgb] devices restored")

    @staticmethod
    def _apply(devices, frame_fn, t, brightness):
        cache = {}
        for device in devices:
            n = len(device.leds)
            if n not in cache:
                frame = frame_fn(t, n)
                if isinstance(frame, tuple):
                    cache[n] = RGBColor(*scale(frame, brightness))
                else:
                    cache[n] = [RGBColor(*scale(c, brightness)) for c in frame]
            frame = cache[n]
            if isinstance(frame, list):
                device.set_colors(frame, fast=True)
            else:
                device.set_color(frame, fast=True)

    def _run(self, event, params, frame_fn, stop):
        try:
            devices = self._devices()
            if self._snapshot is None:
                self._snapshot = self._take_snapshot(devices)
            usable = [d for d in devices if self._enter_direct(d)]
            g = self.cfg.data.get("general", {})
            brightness = float(params.get("brightness", g.get("brightness", 1.0)))
            duration = float(params.get("duration", 5.0))
            print(f"[rgb] '{event}': {params.get('effect', 'static')} for "
                  f"{duration:g}s on {len(usable)} device(s)")

            start = time.monotonic()
            while not stop.is_set() and time.monotonic() - start < duration:
                self._apply(usable, frame_fn, time.monotonic() - start, brightness)
                stop.wait(1.0 / FRAME_RATE)

            if not stop.is_set():        # a newer event keeps the snapshot and takes over
                self._restore()
        except Exception as exc:
            print(f"[rgb] effect '{event}' failed: {exc}")
            self.client = None           # force a reconnection on the next event
            self._snapshot = None

    def _stop_current(self):
        if self._thread is not None and self._thread.is_alive():
            self._stop.set()
            self._thread.join()

    def trigger(self, event):
        params = self.cfg.data.get("events", {}).get(event)
        if params is None:
            print(f"[rgb] no [events.{event}] section in the config, ignoring")
            return
        try:
            frame_fn = build_effect(params)
        except (ValueError, KeyError) as exc:
            print(f"[config] events.{event} is invalid: {exc}")
            return
        if self.client is None and not self.connect(retry=False):
            return
        with self._lock:
            self._stop_current()
            self._stop = threading.Event()
            self._thread = threading.Thread(
                target=self._run, args=(event, dict(params), frame_fn, self._stop), daemon=True)
            self._thread.start()

    def wait(self):
        if self._thread is not None:
            self._thread.join()

    def shutdown(self):
        with self._lock:
            self._stop_current()
        if self._snapshot is not None and self.client is not None:
            try:
                self._restore()
            except Exception as exc:
                print(f"[rgb] could not restore on exit: {exc}")


# ------------------------------------------------------------
#  ntfy listener
# ------------------------------------------------------------

def handle_message(cfg, ctrl, msg):
    cfg.refresh()
    tags = msg.get("tags") or []
    event = next((t[len(TAG_PREFIX):] for t in tags if t.startswith(TAG_PREFIX)), None)
    print(f"[ntfy] {event or 'untagged'}: {msg.get('message', '')}")
    if event:
        ctrl.trigger(event)


def listen(cfg, ctrl):
    recent = deque(maxlen=50)            # ids already handled (reconnections can replay)
    last_time = int(time.time())
    backoff = 1
    while True:
        cfg.refresh()
        g = cfg.data.get("general", {})
        url = f"{g.get('server', 'https://ntfy.sh').rstrip('/')}/{g['topic']}/json"
        try:
            with requests.get(url, params={"since": last_time}, stream=True,
                              timeout=(10, 90)) as resp:
                resp.raise_for_status()
                print(f"[ntfy] listening on topic '{g['topic']}'")
                backoff = 1
                for line in resp.iter_lines():
                    if not line:
                        continue
                    msg = json.loads(line)
                    if msg.get("event") != "message":
                        continue         # open and keepalive events
                    last_time = max(last_time, int(msg.get("time", last_time)))
                    if msg.get("id") in recent:
                        continue
                    recent.append(msg.get("id"))
                    handle_message(cfg, ctrl, msg)
        except Exception as exc:
            print(f"[ntfy] connection lost ({exc}), retrying in {backoff}s")
            time.sleep(backoff)
            backoff = min(backoff * 2, 30)


# ------------------------------------------------------------
#  Entry point
# ------------------------------------------------------------

def main():
    parser = argparse.ArgumentParser(description="PingBox -> OpenRGB bridge")
    parser.add_argument("--config", default=str(Path(__file__).with_name("config.toml")))
    parser.add_argument("--test", metavar="EVENT", help="play one effect (e.g. call, urgent), then exit")
    parser.add_argument("--list-devices", action="store_true", help="list OpenRGB devices and exit")
    args = parser.parse_args()

    path = Path(args.config)
    if not path.exists():
        sys.exit(f"Config file not found: {path}\nCopy config.example.toml to config.toml and edit it.")
    try:
        cfg = Config(path)
    except Exception as exc:
        sys.exit(f"Cannot read {path}: {exc}")

    if not args.test and not args.list_devices:
        topic = cfg.data.get("general", {}).get("topic", "")
        if not topic or "CHANGE_ME" in topic:
            sys.exit("Set your ntfy topic in config.toml ([general] topic).")

    ctrl = RGBController(cfg)
    ctrl.connect()

    if args.list_devices:
        for d in ctrl.client.devices:
            print(f"- {d.name} ({len(d.leds)} LEDs) modes: {', '.join(m.name for m in d.modes)}")
        return

    if args.test:
        ctrl.trigger(args.test)
        ctrl.wait()
        return

    try:
        listen(cfg, ctrl)
    except KeyboardInterrupt:
        print("\n[main] stopping")
    finally:
        ctrl.shutdown()


if __name__ == "__main__":
    main()
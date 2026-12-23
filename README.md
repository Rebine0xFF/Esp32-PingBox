<div align="right"><a href="README_Fr.md">🇫🇷 Lire en français</a></div>

<div align="center">
  <h1>ESP32 PingBox</h1>
  <p><strong>A physical "dinner's ready" control panel. Turn the knob, press the button, everyone's phone rings.</strong></p>
  <p>
    <img src="https://img.shields.io/badge/Platform-ESP32-red?style=for-the-badge&logo=espressif" alt="Platform">
    <img src="https://img.shields.io/badge/Language-C%2B%2B%20%2F%20Arduino-00979D?style=for-the-badge&logo=arduino" alt="Language">
    <img src="https://img.shields.io/github/license/Rebine0xFF/Esp32-PingBox?style=for-the-badge" alt="GitHub License">
  </p>
  
  <p>
    <img src="https://img.shields.io/badge/Status-In_Progress-orange?style=for-the-badge" alt="Status">
  </p>
  
  <p align="center">
    <img src="https://img.shields.io/github/last-commit/Rebine0xFF/Esp32-PingBox?style=flat-square" alt="GitHub last commit">
    <img src="https://img.shields.io/github/languages/code-size/Rebine0xFF/Esp32-PingBox" alt="GitHub code size in bytes">
    <img src="https://img.shields.io/github/languages/top/Rebine0xFF/Esp32-PingBox?style=flat-square" alt="GitHub top language">
    <img src="https://img.shields.io/github/commit-activity/m/Rebine0xFF/Esp32-PingBox?style=flat-square" alt="GitHub commit activity">
    <img src="https://img.shields.io/badge/Voltage_Regulators_Destroyed-2-orange?style=flat-square&logo=firefoxbrowser" alt="Smoke">
    <img src="https://img.shields.io/badge/Servos_Killed-1-orange?style=flat-square" alt="Servos killed">
  </p>

  <img src="media/hero.jpg" alt="The PingBox front panel" width="700">
</div>

> [!IMPORTANT]
> **The interesting part is what went wrong.** Burnt regulators, a dead servo and a two-month network bug fixed by one line: see [**Engineering Challenges**](#engineering-challenges).

**Contents:** [Why](#why) · [Features](#features) · [Engineering Challenges](#engineering-challenges) · [Hardware](#hardware) · [Panel design](#panel-design) · [Build](#build) · [Software](#software) · [Getting started](#getting-started) · [Limitations](#known-limitations)

---

## Why

A text message would do the job. It would not have a big red button.

PingBox sits in the kitchen. Whoever is cooking sets a delay and presses one button. The family gets a notification, taps **Compris** ("got it"), and a small paper flag pops up on the box.

## Features

| | |
|---|---|
| **Timed call** | 0 to 90 minutes. 0 means "right now". |
| **Meal reminder** | A second notification arrives when the countdown ends. |
| **Pause and update** | Press the knob, adjust, send again. |
| **Acknowledgment** | A reply raises the flag. |
| **Emergency button** | Latching, normally closed. Sends an urgent alert and retries until it gets through. |
| **Two OLED screens** | A timer wheel, plus time, status and last action. |
| **On-device menu** | Settings, statistics, servo test, system, network, reset. |
| **Power saving** | Deep sleep on demand, or after 5 to 45 idle minutes (or never). |
| **PC lighting** | Optional [OpenRGB](https://openrgb.org) bridge: one effect per event. |

The device and its messages are in French.

### Demo

to do

---

## Engineering Challenges

| # | Problem | Cause | Fix |
|---|---|---|---|
| 1 | Smoke | Linear regulator overheating on 12 V | Buck converter |
| 2 | Dead servo | 12 V sent where 5 V was expected | New servo, more care |
| 3 | Two identical screens | Same I²C address | Second bus, in software |
| 4 | Jittery servo | Library and framework mismatch | Raw PWM |
| 5 | Random resets | Servo powered through a weak path | Wire it to the source |
| 6 | **Failed notifications** | **A loop that never slept** | **`delay(1);`** |

### 1. The expansion board that smoked
The listing promised up to 16 V. The board disagreed. Its linear regulator had to burn off the difference between 12 V and 5 V as heat, and gave up. The ESP32 then stopped booting from anything but a PC: a multimeter showed about 4.8 V on its **3.3 V** pin. Its regulator had died too.

**Fix:** an LM2596 buck converter turns 12 V into 5 V before it reaches the board.
**Lesson:** measure before you theorize.

### 2. Five seconds of 12 V
The supply was once connected upstream of the buck converter. The ESP32 survived. The SG90 servo did not, and neither did its gears.

### 3. Two screens, one address
Both SH1106 OLEDs answer to the same I²C address. Instead of reworking tiny resistors, the second one runs on a software I²C bus.

The price: software I²C is slow and hogs the CPU. The fast screen gets the animation; the slow one is redrawn only when its content changes. Its top third also drops every other pixel row, so menus are laid out below it.

### 4. It compiles, therefore it works (no)
The servo moved in jerks and sometimes froze. The servo library targeted a newer ESP32 core than the one used here. No error, no warning.

**Fix:** drop the library and drive the servo with the ESP32's PWM peripheral (LEDC).

### 5. A stable supply is not a stable delivery
Flickering LED, screens going dark, reboot loops. The buck output measured a steady 5 V. The servo, however, drew its current through the expansion board, next to the ESP32.

**Fix:** connect the servo's power wires directly to the buck output.

### 6. The sacred `delay(1)`
For two months, notifications failed at random: TLS handshakes with no answer. Suspects included Discord, ntfy, Cloudflare, the router, the heap and the payload. All innocent, or nearly.

The clue: calls with a countdown succeeded, calls without one failed. During a countdown, the hourglass animation made the main loop pause. The rest of the time it spun flat out.

| Main loop | Iterations per second | Failures |
|---|---|---|
| Without `delay(1)` | ~6000 | Many |
| With `delay(1)` | ~900 | None observed |

The exact mechanism was never proven; contention between the two cores is the best explanation.

**Epilogue:** a later commit removed the line by accident. The failures came back. It now has a large comment asking nobody to touch it.

### Also worth knowing
- **Time sync took 2 to 27 s.** The built-in SNTP client could not be tuned (precompiled), so a small non-blocking NTP client replaced it.
- **Discord became [ntfy](https://ntfy.sh).** Delayed delivery lets the server hold the meal reminder, and polling disappeared. The old version lives in the `legacy-discord-notifier` tag.
- **Wi-Fi power saving is off.** With it on, time-sync packets got lost on this router.

---

## Hardware

About €28 in total, replacements not included. Full list: [parts_list.xlsx](hardware/parts_list.xlsx).

### Power

```
12 V supply ──> LM2596 buck (5 V) ──┬──> ESP32 expansion board (USB-C)
                                    └──> Servo (direct)
```

### Wiring

| Signal | GPIO |
|---|---|
| Main screen SDA / SCL | 21 / 22 |
| Info screen SDA / SCL | 25 / 26 |
| Encoder CLK / DT / SW | 32 / 33 / 14 |
| Servo signal | 18 |
| Send button / its LED | 5 / 4 |
| Toggle: menu / power | 27 / 13 |
| Emergency (normally closed) | 15 |

Inputs connect to ground and use internal pull-ups. Keep the encoder on 3.3 V. Diagram: [Wokwi](https://wokwi.com/projects/460384017138461697).

## Panel design

<div align="center"><img src="design/panel_design_docs.png" alt="Panel artwork" width="600"></div>

Printed artwork under clear binder covers, held in place by the buttons' own collars. Much easier to cut than plexiglass.

Files: [PDF with cut dimensions](design/panel_design.pdf) · [editable source](design/panel_design.pptx) · screen layouts made with [Lopaka](https://lopaka.app/editor/37020/76664).

Flag travel: [Desmos calculation](https://www.desmos.com/calculator/7kduptaq1a).

## Build

| | |
|---|---|
| <img src="media/IMG20260412114036.jpg" alt="All parrts laid out"><br>The parts | <img src="media/IMG20260421155806.jpg" alt="Drilled lid and printed panel"><br>Lid cut, artwork ready |
| <img src="media/IMG20260423122725.jpg" alt="Assembled front panel"><br>Panel assembled | <img src="media/IMG20260509150549.jpg" alt="Inside of the box"><br>Inside, before the wiring got busy |
| <img src="media/abc.jpg" alt="Completed wiring inside the box"><br>Finished wiring | <img src="media/def.jpg" alt="The PingBox powered on"><br>Turned on |

---

## Software

C++ with PlatformIO and FreeRTOS.

```mermaid
flowchart LR
    subgraph C1["Core 1: main loop"]
        UI["Inputs, screens, servo, menu"]
    end
    subgraph C0["Core 0: network task"]
        NET["HTTPS send, reminder, ack stream"]
    end
    UI -- "requests (mutex)" --> NET
    NET -- "ack and status" --> UI
    NET <--> NTFY(("ntfy.sh"))
    NTFY <--> PHONE["Phones and PCs"]
```

```
code/       firmware (include/, src/, test/ bench sketches)
design/     panel artwork
hardware/   parts list
media/      build photos
tools/      OpenRGB bridge
```

## Getting started

### 1. Flash
You need [PlatformIO](https://platformio.org).

```bash
cd code
cp include/secrets.h.example include/secrets.h   # then edit it
pio run -t upload
pio device monitor
```

`secrets.h` holds your Wi-Fi credentials and two ntfy topic names.

> [!WARNING]
> ntfy.sh topics are public: anyone who knows a name can read or publish. Use long random names.

Pins, servo angles and the time zone are in [`config.h`](code/include/config.h).

### 2. Subscribe
In the ntfy app (or web app), subscribe to your **call** topic. The acknowledgment topic is handled by the button in the notification.

### 3. Use

| Action | Control |
|---|---|
| Set the delay | Turn the knob |
| Send | Press the lit button |
| Pause | Press the knob during a countdown |
| Menu | Toggle up. Turn to browse, click to enter, hold to go back |
| Sleep / wake | Toggle down |
| Emergency | Hit the red button. Twist to release |

### 4. PC lighting (optional)
Start the OpenRGB SDK server, then:

```bash
cd tools/openrgb
pip install -r requirements.txt
cp config.example.toml config.toml   # set your call topic
python pingbox_rgb.py
```

Effects are edited in `config.toml`. Try one with `--test urgent`.

## Known limitations

- If the network stays down until the reminder time, a cancelled reminder still rings.
- A retried emergency alert can arrive twice.
- A countdown that crosses midnight does not end on screen.
- The box listens for acknowledgments for 10 minutes at a time.

## License

[MIT](LICENSE)

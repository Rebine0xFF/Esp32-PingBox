#include "menu/menu_content.h"
#include "network/ntfy_notifier.h"
#include "network/time_manager.h"
#include "network/wifi_manager.h"
#include <Arduino.h>
#include <WiFi.h>
#include <stdarg.h>
#include <string.h>

static void _addLine(MenuContent& out, const char* fmt, ...) {
    if (out.lineCount >= MENU_CONTENT_MAX_LINES) return;

    va_list args;
    va_start(args, fmt);
    vsnprintf(out.lines[out.lineCount], MENU_CONTENT_LINE_LEN, fmt, args);
    va_end(args);
    out.lineCount++;
}

static void _buildSystemInfo(MenuContent& out) {
    out.title = "Systeme";

    unsigned long uptimeMin = millis() / 60000UL;

    _addLine(out, "Build: %s", __DATE__);
    _addLine(out, "Uptime: %luh%02lum", uptimeMin / 60UL, uptimeMin % 60UL);
    _addLine(out, "Heap: %lu KB", (unsigned long)(ESP.getFreeHeap() / 1024));
    _addLine(out, "Heap min: %lu KB", (unsigned long)(ESP.getMinFreeHeap() / 1024));
    _addLine(out, "CPU: %lu MHz", (unsigned long)ESP.getCpuFreqMHz());
    _addLine(out, "Flash: %lu MB", (unsigned long)(ESP.getFlashChipSize() / 1048576UL));
}

static void _buildNetworkDiag(MenuContent& out) {
    out.title = "Reseau";

    bool wifiOk = wifiManagerIsConnected();
    _addLine(out, "WiFi: %s", wifiOk ? "connecte" : "deconnecte");

    if (wifiOk) {
        _addLine(out, "SSID: %s", WiFi.SSID().c_str());
        _addLine(out, "RSSI: %d dBm", (int)WiFi.RSSI());
    } else {
        _addLine(out, "SSID: -");
        _addLine(out, "RSSI: -");
    }

    char ip[16];
    wifiManagerGetIPString(ip, sizeof(ip));
    _addLine(out, "IP: %s", ip);

    _addLine(out, "NTP: %s", timeManagerIsSynced() ? "synchro" : "attente");

    const char* ntfyText = "--";
    switch (ntfyGetServerStatus()) {
        case NtfyServerStatus::OK:    ntfyText = "OK";     break;
        case NtfyServerStatus::ERROR: ntfyText = "erreur"; break;
        default:                      ntfyText = "--";     break;
    }
    _addLine(out, "ntfy: %s", ntfyText);
}

bool menuContentIsLive(MenuState state) {
    return state == MenuState::SYSTEM_INFO || state == MenuState::NETWORK_DIAG;
}

bool menuContentBuild(MenuState state, MenuContent& out) {
    memset(&out, 0, sizeof(out));

    switch (state) {
        case MenuState::SYSTEM_INFO:  _buildSystemInfo(out);  return true;
        case MenuState::NETWORK_DIAG: _buildNetworkDiag(out); return true;
        default:                      return false;
    }
}

bool menuContentEquals(const MenuContent& a, const MenuContent& b) {
    if (a.title != b.title) return false;
    if (a.lineCount != b.lineCount) return false;
    for (int i = 0; i < a.lineCount; i++) {
        if (strcmp(a.lines[i], b.lines[i]) != 0) return false;
    }
    return true;
}
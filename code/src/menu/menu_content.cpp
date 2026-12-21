#include "menu/menu_content.h"
#include "config.h"
#include "actuators/servo_control.h"
#include "network/ntfy_notifier.h"
#include "network/time_manager.h"
#include "network/wifi_manager.h"
#include "storage/settings.h"
#include "storage/stats.h"
#include <Arduino.h>
#include <WiFi.h>
#include <stdarg.h>
#include <string.h>

static void _addLineV(MenuContent& out, MenuLineStyle style, uint8_t barLevel, const char* fmt, va_list args) {
    if (out.lineCount >= MENU_CONTENT_MAX_LINES) return;

    vsnprintf(out.lines[out.lineCount], MENU_CONTENT_LINE_LEN, fmt, args);
    out.styles[out.lineCount]    = style;
    out.barLevels[out.lineCount] = barLevel;
    out.lineCount++;
}

static void _addLine(MenuContent& out, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    _addLineV(out, MenuLineStyle::TEXT, 0, fmt, args);
    va_end(args);
}

static void _addStyledLine(MenuContent& out, MenuLineStyle style, uint8_t barLevel, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    _addLineV(out, style, barLevel, fmt, args);
    va_end(args);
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

static void _buildDisplaySettings(MenuContent& out) {
    out.title = "Affichage";
    out.hint  = "Molette: regler  Clic: ligne";

    int row = menuGetDisplayRow();
    _addLine(out, "Contraste:");
    _addStyledLine(out, row == 0 ? MenuLineStyle::BAR_HIGHLIGHT : MenuLineStyle::BAR,
                   (uint8_t)settingsGetContrastLevel(ScreenId::MAIN), "Principal");
    _addStyledLine(out, row == 1 ? MenuLineStyle::BAR_HIGHLIGHT : MenuLineStyle::BAR,
                   (uint8_t)settingsGetContrastLevel(ScreenId::INFO), "Info");
}

static void _buildStatistics(MenuContent& out) {
    out.title = "Statistiques";

    _addLine(out, "Envoyes: %lu",      (unsigned long)statsGet(StatId::MESSAGES_SENT));
    _addLine(out, "Acquittes: %lu",    (unsigned long)statsGet(StatId::ACKS_RECEIVED));
    _addLine(out, "Echecs envoi: %lu", (unsigned long)statsGet(StatId::SEND_FAILURES));
    _addLine(out, "Urgences: %lu",     (unsigned long)statsGet(StatId::EMERGENCIES));
    _addLine(out, "Demarrages: %lu",   (unsigned long)statsGet(StatId::BOOTS));
}

static void _buildServoTest(MenuContent& out) {
    out.title = "Servo (test)";

    if (!ENABLE_SERVO) {
        _addLine(out, "Servo desactive");
        _addLine(out, "(voir config.h)");
        return;
    }

    out.hint = "Clic: lever / baisser";

    bool busy = servoControlIsBusy();
    bool up   = servoFlagIsUp();

    _addLine(out, "Drapeau: %s", busy ? "en mouvement" : (up ? "leve" : "baisse"));
    if (busy) {
        _addLine(out, "Patientez...");
    } else {
        _addStyledLine(out, MenuLineStyle::HIGHLIGHT, 0,
                       up ? "> Baisser le drapeau" : "> Lever le drapeau");
    }
}

static void _buildResetConfirm(MenuContent& out) {
    out.title = "Reset stats";

    if (menuIsResetDone()) {
        _addLine(out, "Statistiques effacees.");
        return;
    }

    out.hint = "Molette: choix  Clic: valider";

    int choice = menuGetResetChoice();
    _addLine(out, "Tout effacer ?");
    _addLine(out, "Compteurs remis a zero.");
    _addStyledLine(out, choice == 0 ? MenuLineStyle::HIGHLIGHT : MenuLineStyle::TEXT, 0, "  Annuler");
    _addStyledLine(out, choice == 1 ? MenuLineStyle::HIGHLIGHT : MenuLineStyle::TEXT, 0, "  Confirmer");
}

bool menuContentIsLive(MenuState state) {
    return state != MenuState::OFF && state != MenuState::LIST;
}

uint32_t menuContentRefreshMs(MenuState state) {
    switch (state) {
        case MenuState::DISPLAY_SETTINGS:
        case MenuState::SERVO_CONTROL:
        case MenuState::RESET_CONFIRM:
            return 100;    // interactive: react to the encoder immediately
        default:
            return 2000;   // informational: slow refresh, the info screen is slow software I2C
    }
}

bool menuContentBuild(MenuState state, MenuContent& out) {
    memset(&out, 0, sizeof(out));

    switch (state) {
        case MenuState::DISPLAY_SETTINGS: _buildDisplaySettings(out); return true;
        case MenuState::STATISTICS:       _buildStatistics(out);      return true;
        case MenuState::SERVO_CONTROL:    _buildServoTest(out);       return true;
        case MenuState::SYSTEM_INFO:      _buildSystemInfo(out);      return true;
        case MenuState::NETWORK_DIAG:     _buildNetworkDiag(out);     return true;
        case MenuState::RESET_CONFIRM:    _buildResetConfirm(out);    return true;
        default:                          return false;
    }
}

bool menuContentEquals(const MenuContent& a, const MenuContent& b) {
    if (a.title != b.title) return false;
    if (a.hint != b.hint) return false;
    if (a.lineCount != b.lineCount) return false;
    for (int i = 0; i < a.lineCount; i++) {
        if (a.styles[i] != b.styles[i]) return false;
        if (a.barLevels[i] != b.barLevels[i]) return false;
        if (strcmp(a.lines[i], b.lines[i]) != 0) return false;
    }
    return true;
}
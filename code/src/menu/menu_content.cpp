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

static void _addValueLine(MenuContent& out, const char* label, const char* fmt, ...) {
    if (out.lineCount >= MENU_CONTENT_MAX_LINES) return;
    int i = out.lineCount;

    snprintf(out.lines[i], MENU_CONTENT_LINE_LEN, "%s", label);
    va_list args;
    va_start(args, fmt);
    vsnprintf(out.values[i], MENU_CONTENT_VALUE_LEN, fmt, args);
    va_end(args);

    out.styles[i] = MenuLineStyle::VALUE;
    out.lineCount++;
}

static void _buildSystemInfo(MenuContent& out) {
    out.title = "Systeme";

    unsigned long uptimeMin = millis() / 60000UL;

    _addLine(out, "Build: %s", __DATE__);
    _addLine(out, "Uptime: %luh%02lum", uptimeMin / 60UL, uptimeMin % 60UL);
    _addLine(out, "Heap: %lu KB", (unsigned long)(ESP.getFreeHeap() / 1024));
    _addLine(out, "Heap min: %lu KB", (unsigned long)(ESP.getMinFreeHeap() / 1024));
    _addLine(out, "CPU %lu MHz, Flash %lu MB",
             (unsigned long)ESP.getCpuFreqMHz(),
             (unsigned long)(ESP.getFlashChipSize() / 1048576UL));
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

    const char* ntfyText = "--";
    switch (ntfyGetServerStatus()) {
        case NtfyServerStatus::OK:    ntfyText = "ok";  break;
        case NtfyServerStatus::ERROR: ntfyText = "err"; break;
        default:                      ntfyText = "--";  break;
    }
    _addLine(out, "NTP: %s  ntfy: %s", timeManagerIsSynced() ? "ok" : "...", ntfyText);
}

static void _buildDisplaySettings(MenuContent& out) {
    out.title = "Reglages";
    out.hint  = "Molette: regler  Clic: ligne";

    int row = menuGetDisplayRow();
    _addLine(out, "Contraste:");
    _addStyledLine(out, row == 0 ? MenuLineStyle::BAR_HIGHLIGHT : MenuLineStyle::BAR,
                   (uint8_t)settingsGetContrastLevel(ScreenId::MAIN), "Principal");
    _addStyledLine(out, row == 1 ? MenuLineStyle::BAR_HIGHLIGHT : MenuLineStyle::BAR,
                   (uint8_t)settingsGetContrastLevel(ScreenId::INFO), "Info");

    char autoOff[8];
    int autoOffMinutes = settingsGetAutoOffMinutes();
    if (autoOffMinutes == 0) {
        snprintf(autoOff, sizeof(autoOff), "jamais");
    } else {
        snprintf(autoOff, sizeof(autoOff), "%d min", autoOffMinutes);
    }
    _addStyledLine(out, row == 2 ? MenuLineStyle::HIGHLIGHT : MenuLineStyle::TEXT, 0,
                   "%-15s%9s", "Extinction auto", autoOff);
}

static void _buildStatistics(MenuContent& out) {
    int page = menuGetStatsPage();
    out.page      = (uint8_t)page;
    out.pageCount = MENU_STATS_PAGE_COUNT;

    switch (page) {
        case 0: {
            out.title = "Totaux";
            _addValueLine(out, "Envoyes",       "%lu", (unsigned long)statsGet(StatId::MESSAGES_SENT));
            _addValueLine(out, "Acquittes",     "%lu", (unsigned long)statsGet(StatId::ACKS_RECEIVED));
            _addValueLine(out, "Echecs envoi",  "%lu", (unsigned long)statsGet(StatId::SEND_FAILURES));
            _addValueLine(out, "Urgences",      "%lu", (unsigned long)statsGet(StatId::EMERGENCIES));
            break;
        }
        case 1: {
            out.title = "7 jours";
            uint16_t daily[STATS_DAYS];
            statsGetDaily(daily);

            unsigned long total = 0;
            for (int i = 0; i < STATS_DAYS; i++) {
                out.chartValues[i] = daily[i];
                total += daily[i];
            }
            out.chart        = MenuChart::DAYS;
            out.chartCount   = STATS_DAYS;
            out.chartWeekday = (int8_t)statsGetTodayWeekday();
            snprintf(out.note, sizeof(out.note), "total %lu", total);
            break;
        }
        case 2: {
            out.title = "Par heure";
            uint16_t hourly[STATS_HOURS];
            statsGetHourly(hourly);

            int peakHour = 0;
            uint16_t peakValue = 0;
            for (int i = 0; i < STATS_HOURS; i++) {
                out.chartValues[i] = hourly[i];
                if (hourly[i] > peakValue) {
                    peakValue = hourly[i];
                    peakHour  = i;
                }
            }
            out.chart      = MenuChart::HOURS;
            out.chartCount = STATS_HOURS;
            if (peakValue > 0) {
                snprintf(out.note, sizeof(out.note), "pic %dh", peakHour);
            } else {
                snprintf(out.note, sizeof(out.note), "--");
            }
            break;
        }
        default: {
            out.title = "Fiabilite";

            unsigned long sent   = (unsigned long)statsGet(StatId::MESSAGES_SENT);
            unsigned long failed = (unsigned long)statsGet(StatId::SEND_FAILURES);
            if (sent + failed == 0) {
                _addValueLine(out, "Succes envoi", "--");
            } else {
                _addValueLine(out, "Succes envoi", "%lu%%", (sent * 100UL) / (sent + failed));
            }

            uint16_t daily[STATS_DAYS];
            statsGetDaily(daily);
            unsigned long total = 0;
            for (int i = 0; i < STATS_DAYS; i++) total += daily[i];
            unsigned long tenths = (total * 10UL + STATS_DAYS / 2) / STATS_DAYS;
            _addValueLine(out, "Moy. 7 jours", "%lu.%lu/j", tenths / 10UL, tenths % 10UL);

            _addValueLine(out, "Demarrages", "%lu", (unsigned long)statsGet(StatId::BOOTS));
            break;
        }
    }
}

static void _buildServoTest(MenuContent& out) {
    out.title = "Servo";

    if (!ENABLE_SERVO) {
        _addLine(out, "Servo desactive");
        _addLine(out, "(voir config.h)");
        return;
    }

    bool unbridled = menuIsServoUnbridled();

    snprintf(out.note, sizeof(out.note), "%s", unbridled ? "DEBRIDE" : "BRIDE");
    out.noteInverted = unbridled;
    out.hint = unbridled ? "Molette:1deg  Clic:brider" : "Molette:5deg  Clic:debrider";

    out.chart         = MenuChart::SERVO_GAUGE;
    out.chartCount    = 3;
    out.chartValues[0] = (uint16_t)servoGetPositionDeg();
    out.chartValues[1] = (uint16_t)SERVO_POS_IN;
    out.chartValues[2] = (uint16_t)SERVO_POS_OUT;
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
        case MenuState::STATISTICS:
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
    // Contents are zero-initialised by menuContentBuild, so a bytewise comparison is reliable.
    return memcmp(&a, &b, sizeof(MenuContent)) == 0;
}
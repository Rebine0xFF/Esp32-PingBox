#include "storage/stats.h"
#include "utils/logger.h"
#include <Preferences.h>
#include <atomic>
#include <string.h>
#include <time.h>

static const char* STATS_NAMESPACE = "stats";
static const char* STAT_KEYS[(int)StatId::COUNT] = { "msg", "ack", "fail", "urg", "boot" };
static const char* KEY_HISTORY = "hist";

// Quiet time after the last change before a write is considered.
static constexpr uint32_t STATS_FLUSH_DELAY_MS        = 5000;
// Flash endurance guard: never write more often than this (forced flushes excepted).
static constexpr uint32_t STATS_MIN_FLUSH_INTERVAL_MS = 600000UL;   // 10 minutes
static constexpr uint8_t  HISTORY_VERSION             = 1;
static constexpr int      MIN_VALID_YEAR              = 2024;       // below this the clock is not synced

struct HistoryBlob {
    int32_t  lastDay;                  // local day number of daily[STATS_DAYS - 1], 0 = unset
    uint16_t daily[STATS_DAYS];
    uint16_t hourly[STATS_HOURS];
    uint8_t  version;
    uint8_t  reserved;
};

static Preferences _prefs;
static bool        _prefsReady = false;

static std::atomic<uint32_t> _values[(int)StatId::COUNT];
static std::atomic<bool>     _dirty{false};
static std::atomic<uint32_t> _lastChangeMs{0};
static uint32_t              _lastFlushMs = 0;   // main loop only

static HistoryBlob _hist;                         // guarded by _histMux
static portMUX_TYPE _histMux = portMUX_INITIALIZER_UNLOCKED;

// ------------------------------------------------------------
//  Calendar helpers
// ------------------------------------------------------------

static void _markDirty() {
    _lastChangeMs.store(millis());
    _dirty.store(true);
}

// Days since 1970-01-01 for a civil date (proleptic Gregorian).
static int32_t _daysFromCivil(int y, int m, int d) {
    y -= (m <= 2) ? 1 : 0;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned mp  = (unsigned)(m > 2 ? m - 3 : m + 9);
    const unsigned doy = (153 * mp + 2) / 5 + (unsigned)d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (int32_t)(era * 146097 + (int)doe - 719468);
}

// Fills 't' with the local time. Returns false while the clock is not synced yet.
static bool _getLocalNow(struct tm& t) {
    time_t now;
    time(&now);
    localtime_r(&now, &t);
    return (t.tm_year + 1900) >= MIN_VALID_YEAR;
}

static int32_t _localDayNumber(const struct tm& t) {
    return _daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
}

// Shifts the daily ring so that its last slot is 'today'. Caller holds _histMux.
static void _rollDaily(int32_t today) {
    if (_hist.lastDay == 0) {
        _hist.lastDay = today;
        return;
    }
    int32_t gap = today - _hist.lastDay;
    if (gap <= 0) return;   // same day, or the clock went backwards: keep as is

    if (gap >= STATS_DAYS) {
        memset(_hist.daily, 0, sizeof(_hist.daily));
    } else {
        memmove(_hist.daily, _hist.daily + gap, (STATS_DAYS - gap) * sizeof(uint16_t));
        memset(_hist.daily + (STATS_DAYS - gap), 0, gap * sizeof(uint16_t));
    }
    _hist.lastDay = today;
}

static void _recordHistory() {
    struct tm t;
    if (!_getLocalNow(t)) return;
    int32_t today = _localDayNumber(t);

    portENTER_CRITICAL(&_histMux);
    _rollDaily(today);
    if (_hist.daily[STATS_DAYS - 1] < UINT16_MAX) _hist.daily[STATS_DAYS - 1]++;
    if (_hist.hourly[t.tm_hour] < UINT16_MAX)     _hist.hourly[t.tm_hour]++;
    portEXIT_CRITICAL(&_histMux);
}

// ------------------------------------------------------------
//  Public API
// ------------------------------------------------------------

void statsInit() {
    memset(&_hist, 0, sizeof(_hist));
    _hist.version = HISTORY_VERSION;

    _prefsReady = _prefs.begin(STATS_NAMESPACE, false);
    if (!_prefsReady) {
        LOG_ERROR("STATS", "NVS open failed, statistics will not persist");
    }

    for (int i = 0; i < (int)StatId::COUNT; i++) {
        _values[i].store(_prefsReady ? _prefs.getUInt(STAT_KEYS[i], 0) : 0);
    }

    if (_prefsReady && _prefs.getBytesLength(KEY_HISTORY) == sizeof(HistoryBlob)) {
        HistoryBlob loaded;
        if (_prefs.getBytes(KEY_HISTORY, &loaded, sizeof(loaded)) == sizeof(loaded)
            && loaded.version == HISTORY_VERSION) {
            _hist = loaded;
        }
    }

    // Allow the very first flush (boot counter) without waiting 10 minutes.
    _lastFlushMs = millis() - STATS_MIN_FLUSH_INTERVAL_MS;

    statsIncrement(StatId::BOOTS);
    LOG_OK("STATS", "Loaded, boot #%lu", (unsigned long)statsGet(StatId::BOOTS));
}

void statsIncrement(StatId id) {
    if ((int)id >= (int)StatId::COUNT) return;
    _values[(int)id].fetch_add(1);
    if (id == StatId::MESSAGES_SENT) {
        _recordHistory();
    }
    _markDirty();
}

uint32_t statsGet(StatId id) {
    if ((int)id >= (int)StatId::COUNT) return 0;
    return _values[(int)id].load();
}

void statsGetDaily(uint16_t out[STATS_DAYS]) {
    struct tm t;
    bool valid = _getLocalNow(t);
    int32_t today = valid ? _localDayNumber(t) : 0;

    portENTER_CRITICAL(&_histMux);
    if (valid) _rollDaily(today);
    memcpy(out, _hist.daily, sizeof(_hist.daily));
    portEXIT_CRITICAL(&_histMux);
}

void statsGetHourly(uint16_t out[STATS_HOURS]) {
    portENTER_CRITICAL(&_histMux);
    memcpy(out, _hist.hourly, sizeof(_hist.hourly));
    portEXIT_CRITICAL(&_histMux);
}

int statsGetTodayWeekday() {
    struct tm t;
    return _getLocalNow(t) ? t.tm_wday : -1;
}

void statsFlush() {
    if (!_prefsReady || !_dirty.load()) return;

    // Clear the flag first: a change arriving during the write marks it dirty again.
    _dirty.store(false);

    HistoryBlob snapshot;
    portENTER_CRITICAL(&_histMux);
    memcpy(&snapshot, &_hist, sizeof(snapshot));
    portEXIT_CRITICAL(&_histMux);

    for (int i = 0; i < (int)StatId::COUNT; i++) {
        _prefs.putUInt(STAT_KEYS[i], _values[i].load());
    }
    _prefs.putBytes(KEY_HISTORY, &snapshot, sizeof(snapshot));

    _lastFlushMs = millis();
    LOG_INFO("STATS", "Written to NVS");
}

void statsFlushIfDue(bool networkBusy) {
    if (!_dirty.load() || networkBusy) return;

    uint32_t now = millis();
    if (now - _lastChangeMs.load() < STATS_FLUSH_DELAY_MS) return;
    if (now - _lastFlushMs < STATS_MIN_FLUSH_INTERVAL_MS) return;
    statsFlush();
}

void statsReset() {
    for (int i = 0; i < (int)StatId::COUNT; i++) {
        _values[i].store(0);
    }
    portENTER_CRITICAL(&_histMux);
    memset(&_hist, 0, sizeof(_hist));
    _hist.version = HISTORY_VERSION;
    portEXIT_CRITICAL(&_histMux);

    _markDirty();
    statsFlush();
    LOG_WARN("STATS", "All statistics reset");
}

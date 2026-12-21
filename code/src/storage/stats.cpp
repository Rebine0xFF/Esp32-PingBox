#include "storage/stats.h"
#include "utils/logger.h"
#include <Preferences.h>
#include <atomic>

static const char* STATS_NAMESPACE = "stats";
static const char* STAT_KEYS[(int)StatId::COUNT] = { "msg", "ack", "fail", "urg", "boot" };

// Wait this long after the last change before writing, so bursts of events
// end up in a single flash write.
static constexpr uint32_t STATS_FLUSH_DELAY_MS = 5000;

static Preferences _prefs;
static bool        _prefsReady = false;

static std::atomic<uint32_t> _values[(int)StatId::COUNT];
static std::atomic<bool>     _dirty{false};
static std::atomic<uint32_t> _lastChangeMs{0};

static void _markDirty() {
    _lastChangeMs.store(millis());
    _dirty.store(true);
}

void statsInit() {
    _prefsReady = _prefs.begin(STATS_NAMESPACE, false);
    if (!_prefsReady) {
        LOG_ERROR("STATS", "NVS open failed, statistics will not persist");
    }

    for (int i = 0; i < (int)StatId::COUNT; i++) {
        _values[i].store(_prefsReady ? _prefs.getUInt(STAT_KEYS[i], 0) : 0);
    }

    statsIncrement(StatId::BOOTS);
    LOG_OK("STATS", "Loaded, boot #%lu", (unsigned long)statsGet(StatId::BOOTS));
}

void statsIncrement(StatId id) {
    if ((int)id >= (int)StatId::COUNT) return;
    _values[(int)id].fetch_add(1);
    _markDirty();
}

uint32_t statsGet(StatId id) {
    if ((int)id >= (int)StatId::COUNT) return 0;
    return _values[(int)id].load();
}

void statsFlush() {
    if (!_prefsReady) return;

    // Clear the flag first: an increment arriving during the write marks it dirty again.
    _dirty.store(false);
    for (int i = 0; i < (int)StatId::COUNT; i++) {
        _prefs.putUInt(STAT_KEYS[i], _values[i].load());
    }
    LOG_INFO("STATS", "Written to NVS");
}

void statsFlushIfDue(bool networkBusy) {
    if (!_dirty.load() || networkBusy) return;
    if (millis() - _lastChangeMs.load() < STATS_FLUSH_DELAY_MS) return;
    statsFlush();
}

void statsReset() {
    for (int i = 0; i < (int)StatId::COUNT; i++) {
        _values[i].store(0);
    }
    _markDirty();
    statsFlush();
    LOG_WARN("STATS", "All statistics reset");
}

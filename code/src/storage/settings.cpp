#include "storage/settings.h"
#include "utils/logger.h"
#include <Preferences.h>

static const char* SETTINGS_NAMESPACE = "settings";
static const char* KEY_CONTRAST_MAIN  = "ctr_main";
static const char* KEY_CONTRAST_INFO  = "ctr_info";
static const char* KEY_AUTO_OFF       = "off_min";

static constexpr int DEFAULT_CONTRAST_LEVEL = 8;

static Preferences _prefs;
static bool        _prefsReady = false;
static int         _contrast[2] = { DEFAULT_CONTRAST_LEVEL, DEFAULT_CONTRAST_LEVEL };
static int         _autoOffMinutes = SETTINGS_AUTO_OFF_DEFAULT_MIN;   // 0 = never
static bool        _dirty   = false;
static uint32_t    _version = 0;

static int _clampLevel(int level) {
    if (level < SETTINGS_CONTRAST_LEVEL_MIN) return SETTINGS_CONTRAST_LEVEL_MIN;
    if (level > SETTINGS_CONTRAST_LEVEL_MAX) return SETTINGS_CONTRAST_LEVEL_MAX;
    return level;
}

void settingsInit() {
    _prefsReady = _prefs.begin(SETTINGS_NAMESPACE, false);
    if (!_prefsReady) {
        LOG_ERROR("SETTINGS", "NVS open failed, settings will not persist");
        return;
    }

    _contrast[(int)ScreenId::MAIN] = _clampLevel(_prefs.getUChar(KEY_CONTRAST_MAIN, DEFAULT_CONTRAST_LEVEL));
    _contrast[(int)ScreenId::INFO] = _clampLevel(_prefs.getUChar(KEY_CONTRAST_INFO, DEFAULT_CONTRAST_LEVEL));
    int storedAutoOff = _prefs.getUChar(KEY_AUTO_OFF, SETTINGS_AUTO_OFF_DEFAULT_MIN);
    if (storedAutoOff <= SETTINGS_AUTO_OFF_MAX_MIN && storedAutoOff % SETTINGS_AUTO_OFF_STEP_MIN == 0) {
        _autoOffMinutes = storedAutoOff;
    }
    _version++;
    LOG_OK("SETTINGS", "Loaded, contrast main=%d info=%d",
           _contrast[(int)ScreenId::MAIN], _contrast[(int)ScreenId::INFO]);
}

int settingsGetContrastLevel(ScreenId id) {
    return _contrast[(int)id];
}

void settingsSetContrastLevel(ScreenId id, int level) {
    level = _clampLevel(level);
    if (level == _contrast[(int)id]) return;

    _contrast[(int)id] = level;
    _dirty = true;
    _version++;
}

int settingsGetAutoOffMinutes() {
    return _autoOffMinutes;
}

void settingsStepAutoOff(int steps) {
    // Positions 1..9 are 5..45 minutes, the position above them means "never".
    const int neverIndex = SETTINGS_AUTO_OFF_MAX_MIN / SETTINGS_AUTO_OFF_STEP_MIN + 1;

    int index = (_autoOffMinutes == 0) ? neverIndex : _autoOffMinutes / SETTINGS_AUTO_OFF_STEP_MIN;
    index += steps;
    if (index < 1)          index = 1;
    if (index > neverIndex) index = neverIndex;

    int minutes = (index == neverIndex) ? 0 : index * SETTINGS_AUTO_OFF_STEP_MIN;
    if (minutes == _autoOffMinutes) return;

    _autoOffMinutes = minutes;
    _dirty = true;
    _version++;
}

void settingsSave() {
    if (!_dirty || !_prefsReady) return;

    _prefs.putUChar(KEY_CONTRAST_MAIN, (uint8_t)_contrast[(int)ScreenId::MAIN]);
    _prefs.putUChar(KEY_CONTRAST_INFO, (uint8_t)_contrast[(int)ScreenId::INFO]);
    _prefs.putUChar(KEY_AUTO_OFF, (uint8_t)_autoOffMinutes);
    _dirty = false;
    LOG_INFO("SETTINGS", "Written to NVS");
}

uint32_t settingsGetVersion() {
    return _version;
}

uint8_t settingsContrastValue(int level) {
    level = _clampLevel(level);
    return (uint8_t)((level * 255) / SETTINGS_CONTRAST_LEVEL_MAX);
}

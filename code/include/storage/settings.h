#pragma once
#include <Arduino.h>

// ============================================================
//  Persistent user settings (NVS). Values live in RAM; they are
//  written to flash only by settingsSave().
// ============================================================

enum class ScreenId : uint8_t { MAIN = 0, INFO = 1 };

constexpr int SETTINGS_CONTRAST_LEVEL_MIN = 1;
constexpr int SETTINGS_CONTRAST_LEVEL_MAX = 10;

void     settingsInit();
int      settingsGetContrastLevel(ScreenId id);
void     settingsSetContrastLevel(ScreenId id, int level);   // clamped, RAM only
void     settingsSave();                                     // writes only if something changed
uint32_t settingsGetVersion();                               // bumped on every change, lets main apply them
uint8_t  settingsContrastValue(int level);                   // level -> 0..255 hardware contrast

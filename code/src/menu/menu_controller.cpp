#include "menu/menu_controller.h"
#include "config.h"
#include "input/encoder.h"
#include "input/buttons.h"
#include "actuators/servo_control.h"
#include "storage/settings.h"
#include "storage/stats.h"
#include "utils/logger.h"
#include <Arduino.h>

static MenuState _state = MenuState::OFF;
static int _selectedIndex = 0;

static const char* _categoryNames[(int)MenuCategory::COUNT] = {
    "Reglages",
    "Statistiques",
    "Servo (test)",
    "Systeme",
    "Reseau",
    "Reset stats"
};

static const uint32_t LONG_PRESS_MS = 600;
static bool     _encSwWasDown      = false;
static uint32_t _encSwDownSinceMs  = 0;
static bool     _longPressConsumed = false;

// Category-specific state
static int  _displayRow  = 0;       // 0 = main contrast, 1 = info contrast, 2 = auto power-off
static constexpr int DISPLAY_ROW_AUTO_OFF = 2;
static constexpr int DISPLAY_ROW_COUNT    = 3;
static int  _resetChoice = 0;       // 0 = cancel, 1 = confirm
static bool _resetDone   = false;
static int  _statsPage      = 0;        // statistics page, 0-based
static bool _servoUnbridled = false;    // servo calibration: false = coarse steps + IN/OUT limits

// Servo calibration tuning (module-local on purpose)
static constexpr int SERVO_CAL_STEP_COARSE_DEG    = 5;   // bridled mode
static constexpr int SERVO_CAL_STEP_FINE_DEG      = 1;   // unbridled mode: smallest unit of the config
static constexpr int SERVO_CAL_MAX_STEPS_PER_TICK = 2;   // never jump more than this per loop

enum class EncClickEvent { NONE, SHORT_CLICK, LONG_PRESS };

static EncClickEvent _pollEncoderClick() {
    bool down = encoderSwitchIsDown();
    uint32_t now = millis();
    EncClickEvent event = EncClickEvent::NONE;

    if (down && !_encSwWasDown) {
        // Press started.
        _encSwDownSinceMs = now;
        _longPressConsumed = false;
    } else if (down && _encSwWasDown && !_longPressConsumed) {
        if (now - _encSwDownSinceMs >= LONG_PRESS_MS) {
            _longPressConsumed = true;
            event = EncClickEvent::LONG_PRESS;
        }
    } else if (!down && _encSwWasDown) {
        // Released: only counts as a short click if the long-press
        // threshold was never reached during this press.
        if (!_longPressConsumed && (now - _encSwDownSinceMs < LONG_PRESS_MS)) {
            event = EncClickEvent::SHORT_CLICK;
        }
    }

    _encSwWasDown = down;
    return event;
}

static MenuState _stateForCategory(int index) {
    switch ((MenuCategory)index) {
        case MenuCategory::DISPLAY_SETTINGS: return MenuState::DISPLAY_SETTINGS;
        case MenuCategory::STATISTICS:       return MenuState::STATISTICS;
        case MenuCategory::SERVO_CONTROL:    return MenuState::SERVO_CONTROL;
        case MenuCategory::SYSTEM_INFO:      return MenuState::SYSTEM_INFO;
        case MenuCategory::NETWORK_DIAG:     return MenuState::NETWORK_DIAG;
        case MenuCategory::RESET_STATS:      return MenuState::RESET_CONFIRM;
        default:                             return MenuState::LIST;
    }
}

// Single place where the menu state changes, so entry/exit actions can never be skipped.
static int _clampInt(int value, int low, int high) {
    if (value < low)  return low;
    if (value > high) return high;
    return value;
}

// Single place where the menu state changes, so entry/exit actions can never be skipped.
static void _setState(MenuState next) {
    if (next == _state) return;
    MenuState previous = _state;

    // Exit actions
    if (previous == MenuState::DISPLAY_SETTINGS) {
        settingsSave();
    }
    if (previous == MenuState::SERVO_CONTROL) {
        servoCalibrationEnd();   // flag goes back to its logical position
    }

    _state = next;

    // Entry actions
    if (next == MenuState::DISPLAY_SETTINGS) {
        _displayRow = 0;
    }
    if (next == MenuState::STATISTICS) {
        _statsPage = 0;
    }
    if (next == MenuState::SERVO_CONTROL) {
        _servoUnbridled = false;   // always start in the safe, limited mode
        servoCalibrationBegin();
    }
    if (next == MenuState::RESET_CONFIRM) {
        _resetChoice = 0;          // safe default: cancel
        _resetDone   = false;
    }
}

// Servo calibration input. 'steps' is positive when the encoder is turned right.
static void _handleServoInput(int steps, EncClickEvent click) {
    if (!ENABLE_SERVO) return;

    // One click toggles between the limited and the unlimited mode.
    if (click == EncClickEvent::SHORT_CLICK) {
        _servoUnbridled = !_servoUnbridled;
        if (!_servoUnbridled) {
            // Back to the limited mode: pull the horn back inside [IN, OUT].
            int pos = servoGetPositionDeg();
            int clamped = _clampInt(pos, SERVO_POS_IN, SERVO_POS_OUT);
            if (clamped != pos) servoCalibrationSetPosition(clamped);
        }
        LOG_INFO("MENU", "Servo calibration: %s mode", _servoUnbridled ? "unbridled" : "bridled");
    }

    if (steps != 0) {
        steps = _clampInt(steps, -SERVO_CAL_MAX_STEPS_PER_TICK, SERVO_CAL_MAX_STEPS_PER_TICK);
        int stepDeg = _servoUnbridled ? SERVO_CAL_STEP_FINE_DEG : SERVO_CAL_STEP_COARSE_DEG;
        int low     = _servoUnbridled ? 0   : SERVO_POS_IN;
        int high    = _servoUnbridled ? 180 : SERVO_POS_OUT;

        int current = servoGetPositionDeg();
        int target  = _clampInt(current + steps * stepDeg, low, high);
        if (target != current) {
            servoCalibrationSetPosition(target);
        }
    }
}

// Input handling inside a category. The encoder delta is consumed on every call,
// whatever the category, so rotation never leaks into the list cursor later.
static void _handleCategoryInput(EncClickEvent click) {
    int delta = encoderConsumeDelta();
    // The raw encoder count goes down when turned right: flip the sign so that
    // 'steps' is positive for a turn to the right in every category.
    int steps = -delta;

    switch (_state) {
        case MenuState::DISPLAY_SETTINGS: {
            if (steps != 0) {
                if (_displayRow == DISPLAY_ROW_AUTO_OFF) {
                    settingsStepAutoOff(steps);
                } else {
                    ScreenId id = (_displayRow == 0) ? ScreenId::MAIN : ScreenId::INFO;
                    settingsSetContrastLevel(id, settingsGetContrastLevel(id) + steps);
                }
            }
            if (click == EncClickEvent::SHORT_CLICK) {
                _displayRow = (_displayRow + 1) % DISPLAY_ROW_COUNT;
            }
            break;
        }
        case MenuState::STATISTICS: {
            // One page per call at most; no wrap-around (the arrows show the edges).
            if (steps > 0 && _statsPage < MENU_STATS_PAGE_COUNT - 1) {
                _statsPage++;
            } else if (steps < 0 && _statsPage > 0) {
                _statsPage--;
            }
            break;
        }
        case MenuState::SERVO_CONTROL: {
            _handleServoInput(steps, click);
            break;
        }
        case MenuState::RESET_CONFIRM: {
            if (_resetDone) break;
            if (steps > 0) _resetChoice = 1;
            else if (steps < 0) _resetChoice = 0;

            if (click == EncClickEvent::SHORT_CLICK) {
                if (_resetChoice == 1) {
                    statsReset();
                    _resetDone = true;
                } else {
                    _setState(MenuState::LIST);
                }
            }
            break;
        }
        default:
            break;   // read-only categories
    }
}

// ------------------------------------------------------------

void menuControllerInit() {
    _state = MenuState::OFF;
    _selectedIndex = 0;
}

void menuControllerUpdate(bool entryBlocked, bool emergencyActive) {
    // Emergency force-close the menu from any state.
    if (_state != MenuState::OFF && emergencyActive) {
        LOG_WARN("MENU", "Emergency triggered, force-closing menu");
        _setState(MenuState::OFF);
        return;
    }

    bool menuSwitchPressed = buttonMenuPressed();

    if (_state == MenuState::OFF) {
        if (menuSwitchPressed && !entryBlocked) {
            // Resync so unrelated rotation that happened while the menu was
            // closed doesn't produce a spurious cursor jump on entry.
            encoderResyncMenuDelta();
            _setState(MenuState::LIST);
            LOG_INFO("MENU", "Menu opened, cursor at index %d", _selectedIndex);
        }
        return;
    }

    // Menu is open (any state other than OFF) from here on.
    if (menuSwitchPressed) {
        LOG_INFO("MENU", "Menu closed via switch");
        _setState(MenuState::OFF);
        return;
    }

    EncClickEvent click = _pollEncoderClick();

    if (_state == MenuState::LIST) {
        int delta = encoderConsumeDelta();
        if (delta != 0) {
            int count = (int)MenuCategory::COUNT;
            _selectedIndex = (_selectedIndex + (delta > 0 ? 1 : -1) + count) % count;
        }
        if (click == EncClickEvent::SHORT_CLICK) {
            _setState(_stateForCategory(_selectedIndex));
            LOG_INFO("MENU", "Entered category %d", _selectedIndex);
        }
        // A long press on the list itself has no effect
    } else {
        _handleCategoryInput(click);

        // Shared "return to list" gesture (the handler may already have left the category).
        if (click == EncClickEvent::LONG_PRESS && _state != MenuState::LIST) {
            _setState(MenuState::LIST);
            LOG_INFO("MENU", "Returned to menu list at index %d", _selectedIndex);
        }
    }
}

bool menuIsActive()        { return _state != MenuState::OFF; }
bool menuIsListFocused()   { return _state == MenuState::LIST; }
MenuState menuGetState()   { return _state; }
int menuGetSelectedIndex() { return _selectedIndex; }

const char* menuGetCategoryName(int index) {
    if (index < 0 || index >= (int)MenuCategory::COUNT) return "";
    return _categoryNames[index];
}

int  menuGetDisplayRow()  { return _displayRow; }
int  menuGetResetChoice() { return _resetChoice; }
bool menuIsResetDone()    { return _resetDone; }
int  menuGetStatsPage()     { return _statsPage; }
bool menuIsServoUnbridled() { return _servoUnbridled; }
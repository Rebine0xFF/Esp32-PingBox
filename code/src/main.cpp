#include <Arduino.h>
#include <string.h>
#include <esp_sleep.h>

#include "display/screen_main.h"
#include "display/screen_info.h"
#include "display/screen_info_data.h"
#include "input/encoder.h"
#include "input/buttons.h"
#include "actuators/servo_control.h"
#include "network/wifi_manager.h"
#include "network/time_manager.h"
#include "network/ntfy_notifier.h"
#include "menu/menu_controller.h"
#include "menu/servo_calibration.h"
#include "config.h"
#include "utils/logger.h"

// ============================================================
//  SETUP
// ============================================================

void setup() {
    LOG_BEGIN();
    LOG_LINE();
    LOG_INFO("MAIN", "PingBox booting up...");
    wifiManagerInit();

    screenMainInit();
    screenInfoInit();
    encoderInit();
    buttonsInit();
    servoControlInit();
    LOG_OK("MAIN", "Displays, inputs and actuators initialized");

    timeManagerInit();
    ntfyNotifierInit();
    LOG_OK("MAIN", "Network stack initialized (WiFi/NTP/Ntfy)");

    menuControllerInit();
    LOG_OK("MAIN", "Menu system initialized");

    buttonsSetLedReady();
    LOG_LINE();
    LOG_INFO("MAIN", "Setup complete, entering main loop");
}

// ============================================================
//  LOOP
// ============================================================

void loop() {

    static bool _menuWasActiveLastLoop = false;

    int current_hour    = timeManagerGetHour();
    int current_minute  = timeManagerGetMinute();

    int encoderDuration = _menuWasActiveLastLoop ? 0 : encoderGetMinutes();
    bool encPressed      = _menuWasActiveLastLoop ? false : encoderSwitchPressed();

    // ------------------------------------------------------------
    //  Power Management (Deep Sleep)
    // ------------------------------------------------------------
    if (buttonPowerPressed()) {
        LOG_INFO("MAIN", "Power button pressed, initiating shutdown sequence...");

        // 0. Bring the flag back down and let the move finish before cutting power.
        // If the calibration menu is open, hand the servo back first.
        servoControlCalibrationEnd();
        servoFlagLower();
        uint32_t servoWaitStartMs = millis();
        while (servoControlIsBusy() && (millis() - servoWaitStartMs) < 3000) {
            servoControlUpdate();
            delay(1);
        }
        servoControlDetach();
        
        // 1. Turn off displays to prevent burn-in and save power
        screenMainSleep();
        screenInfoSleep();
        
        // 2. Turn off LED
        digitalWrite(PIN_LED_BTN, LOW);

        // 3. Configure wakeup source on GPIO 13 (LOW level)
        esp_sleep_enable_ext0_wakeup(GPIO_NUM_13, 0);
        
        LOG_INFO("MAIN", "Entering deep sleep now. Good night!");
        Serial.flush();
        
        // 4. Halt CPU
        esp_deep_sleep_start();
    }

    // ------------------------------------------------------------
    //  Call countdown: driven by the real clock and independent of Discord acks.
    //  Discord acknowledgments update the "last action" display only.
    // ------------------------------------------------------------
    enum class LoopCallState { IDLE, RUNNING, PAUSED };
    static LoopCallState _callState = LoopCallState::IDLE;
    static int  _callTargetTotalMinutes = 0;
    static uint32_t _callStartMs = 0;   // guards against near-instant completion at a minute boundary

    // Set when the send button is pressed while WiFi/NTP aren't ready yet.
    // The actual Discord call is retried every loop() until both are ready.
    static bool _discordSendPending  = false;
    static int  _pendingSendDuration = 0;
    static bool _pendingIsUpdate     = false;

    // Set when a timed call was queued before NTP sync. Flush will recompute
    // the call target using the synced clock instead of the stale pre-sync time.
    static bool _pendingNeedsResync = false;

    // ------------------------------------------------------------
    //  Emergency switch (latching, Normally Closed, PIN_BTN_EMERGENCY).
    //  Rest position = contact closed = pin LOW. Tripped = contact open
    //  = pin HIGH (via internal pull-up). While tripped, the encoder and
    //  the send button are completely inert and any countdown is dropped.
    // ------------------------------------------------------------
    static bool _emergencyActive = false;
    static bool _forceMainRedraw = false;
    static bool _forceInfoRedraw = false;
    bool emergencyRaw = buttonEmergencyActive();

    if (emergencyRaw && !_emergencyActive) {
        // Rising edge: switch just tripped -> enter emergency mode
        _emergencyActive = true;
        LOG_WARN("MAIN", "EMERGENCY switch triggered!");

        _callState = LoopCallState::IDLE;   // drop any countdown, it is not resumed
        _discordSendPending = false;

        digitalWrite(PIN_LED_BTN, LOW);
        screenInfoUpdateEmergency();
        ntfySendEmergencyMessage(current_hour, current_minute);
        ntfyCancelReadyMessage();

    } else if (!emergencyRaw && _emergencyActive) {
        // Falling edge: switch was reset back to its rest position
        _emergencyActive = false;
        _forceMainRedraw = true;
        LOG_OK("MAIN", "Emergency switch reset, resuming normal operation");

        char timeStr[6];
        snprintf(timeStr, sizeof(timeStr), "%02d:%02d", current_hour, current_minute);
        setLastAction(LastAction::URGENT, timeStr);
    }

    int wheelDuration = encoderDuration;
    CallState renderState = CallState::NONE;

    if (_emergencyActive) {
        wheelDuration = 0;
        renderState = CallState::EMERGENCY;
    } else {
        // Global action: if encoder is pressed while NOT running, reset time to 0
        if (encPressed && _callState != LoopCallState::RUNNING) {
            encoderSetMinutes(0);
            encoderDuration = 0;
            wheelDuration = 0;
        }

        if (_callState == LoopCallState::RUNNING) {
            int currentTotalMinutes = current_hour * 60 + current_minute;
            int remaining = _callTargetTotalMinutes - currentTotalMinutes;
            if (remaining < 0) remaining = 0;

            // See MIN_CALL_DURATION_GUARD_MS: without this, a short duration
            // set right at a minute boundary could reach zero within
            // seconds, queuing a second send right behind the first one.
            bool minDurationElapsed = (millis() - _callStartMs) >= MIN_CALL_DURATION_GUARD_MS;

            if (encPressed) {
                // Pause: freeze remaining time and seed encoder for adjustments.
                _callState = LoopCallState::PAUSED;
                encoderSetMinutes(remaining);
                wheelDuration = remaining;
                renderState = CallState::PAUSED;
                // A pause means the announced time is no longer valid.
                // Drop a send that has not left yet; cancel one ntfy already accepted.
                _discordSendPending = false;
                ntfyCancelReadyMessage();
                LOG_INFO("MAIN", "Countdown paused at %d min remaining", remaining);
            } else if (remaining <= 0 && minDurationElapsed) {
                wheelDuration = 0;
                renderState = CallState::NONE;

                // The "meal is now" notification was published with a Delay
                // header when the countdown started. Sending again here, on
                // the minute tick, is the call that kept failing: both OLEDs
                // redraw at that instant (software I2C included) while the
                // ack stream is torn down for a new handshake. Local UI only.
                LOG_INFO("MAIN", "Countdown reached zero (ready reminder already on ntfy)");

                char timeStr[6];
                snprintf(timeStr, sizeof(timeStr), "%02d:%02d", current_hour, current_minute);
                setLastAction(LastAction::CALLED, timeStr);

                if (_discordSendPending) {
                    // The original announcement never left. The meal time has
                    // already arrived, so flush it later as an immediate ping
                    // instead of arming a reminder in the past.
                    LOG_WARN("MAIN", "Original send never left; will announce immediately once network is up");
                    _pendingSendDuration = 0;
                    _pendingIsUpdate = false;
                    _pendingNeedsResync = false;
                }

                ntfyListenForReadyAck();
                _callState = LoopCallState::IDLE;
            } else {
                wheelDuration = remaining;
                renderState = CallState::RUNNING;
            }
        } else if (_callState == LoopCallState::PAUSED) {
            // Frozen: the encoder freely adjusts the paused duration.
            wheelDuration = encoderDuration;
            renderState = CallState::PAUSED;
        }
        // LoopCallState::IDLE: wheelDuration/renderState already default to the
        // encoder value / CallState::NONE set above.
    }


    // ------------------------------------------------------------
    //  Menu system: opens/closes on PIN_SW_MENU, blocked from opening
    //  while a call is running/paused or the emergency latch is tripped.
    // ------------------------------------------------------------
    bool menuEntryBlocked = (_callState != LoopCallState::IDLE) || _emergencyActive;
    static int _durationBeforeMenu = 0;
    bool menuActiveBeforeUpdate = menuIsActive();
    menuControllerUpdate(menuEntryBlocked, _emergencyActive);
    if (!menuActiveBeforeUpdate && menuIsActive()) {
        // The menu is about to use the encoder: remember the wheel value.
        _durationBeforeMenu = encoderDuration;
    }
    if (menuActiveBeforeUpdate && !menuIsActive()) {
        // Rotating in the menu changed the raw encoder count: restore the
        // duration that was selected before opening the menu.
        encoderSetMinutes(_durationBeforeMenu);
        encoderDuration = _durationBeforeMenu;
        wheelDuration   = _durationBeforeMenu;
        _forceMainRedraw = true;
        _forceInfoRedraw = true;
    }
    _menuWasActiveLastLoop = menuIsActive();


    // --- Main screen rendering optimization ---
    static int lastWheelDuration = -1;
    static int lastHour = -1;
    static int lastMinute = -1;
    static CallState lastRenderState = CallState::NONE;
    static uint32_t lastAnimFrameMs = 0;

    bool mainScreenChanged = (wheelDuration != lastWheelDuration) ||
                             (current_hour != lastHour) ||
                             (current_minute != lastMinute) ||
                             (renderState != lastRenderState) ||
                             _forceMainRedraw;

    // Force redraw every 400ms for the hourglass animation when running
    if (renderState == CallState::RUNNING) {
        uint32_t now = millis();
        if (now - lastAnimFrameMs >= 400) {
            mainScreenChanged = true;
            lastAnimFrameMs = now;
        }
    } else if (renderState == CallState::EMERGENCY) {
        // Faster refresh for a smooth blink + rotating-arrow animation
        uint32_t now = millis();
        if (now - lastAnimFrameMs >= 200) {
            mainScreenChanged = true;
            lastAnimFrameMs = now;
        }
    }

    if (mainScreenChanged && !menuIsActive()) {
        screenMainUpdate(wheelDuration, current_hour, current_minute, renderState);
        lastWheelDuration = wheelDuration;
        lastHour = current_hour;
        lastMinute = current_minute;
        lastRenderState = renderState;
        _forceMainRedraw = false;
    }

    static bool menuWasActiveForInfo = false;
    if (menuIsActive()) {
        static int  lastMenuSelected    = -1;
        static bool lastMenuListFocused = true;

        // screen_info refreshes on state transitions only, never while
        // merely browsing the list with the encoder.
        static MenuState lastMenuStateForInfo = MenuState::OFF;
        static uint32_t lastCalibVersion = 0;

        bool listFocused = menuIsListFocused();
        int  selected    = menuGetSelectedIndex();
        MenuState state  = menuGetState();

        if (state == MenuState::SERVO_CONTROL) {
            // The calibration view replaces the category list on the fast screen.
            uint32_t calibVersion = servoCalibrationGetVersion();
            if (state != lastMenuStateForInfo || calibVersion != lastCalibVersion) {
                screenMainUpdateServoCalibration(servoCalibrationGetPulseUs(),
                                                 servoCalibrationGetStoredInUs(),
                                                 servoCalibrationGetStoredOutUs(),
                                                 servoCalibrationNextIsOut());
                lastCalibVersion = calibVersion;
            }
            // Force the list to be redrawn when we return to it.
            lastMenuSelected = -1;
        } else if (selected != lastMenuSelected || listFocused != lastMenuListFocused
                   || !menuWasActiveForInfo) {
            static const char* categoryNames[(int)MenuCategory::COUNT];
            for (int i = 0; i < (int)MenuCategory::COUNT; i++) {
                categoryNames[i] = menuGetCategoryName(i);
            }
            screenMainUpdateMenu(categoryNames, (int)MenuCategory::COUNT, selected, listFocused);
            lastMenuSelected    = selected;
            lastMenuListFocused = listFocused;
        }

        if (state != lastMenuStateForInfo || !menuWasActiveForInfo) {
            if (state == MenuState::SERVO_CONTROL) {
                screenInfoUpdateServoHelp();
            } else {
                screenInfoUpdateMenu(menuGetCategoryName(selected), listFocused);
            }
            lastMenuStateForInfo = state;
        }
        menuWasActiveForInfo = true;
    } else {
        // Reopening the menu is a fresh transition even if its state is LIST.
        menuWasActiveForInfo = false;
    }

    // ------------------------------------------

    if (_emergencyActive || menuIsActive()) {
        digitalWrite(PIN_LED_BTN, LOW);
    } else {
        buttonsLedUpdate(_callState == LoopCallState::RUNNING);
    }
    wifiManagerUpdate();
    timeManagerUpdate();
    servoControlUpdate();
    // Flush a send that was queued while WiFi/NTP weren't ready yet.
    // Uses the current (now synced) time
    if (!_emergencyActive && _discordSendPending && wifiManagerIsConnected() && timeManagerIsSynced()) {
        _discordSendPending = false;
        LOG_INFO("MAIN", "Flushing queued Discord send (network/time now ready)");

        int syncedHour   = timeManagerGetHour();
        int syncedMinute = timeManagerGetMinute();

        if (_pendingNeedsResync) {
            // Correct the countdown target now that real time is known,
            // instead of leaving it computed from the pre-sync (00:00-ish) clock
            _callTargetTotalMinutes = syncedHour * 60 + syncedMinute + _pendingSendDuration;
            _pendingNeedsResync = false;
        }

        ntfySendCallMessage(_pendingSendDuration, syncedHour, syncedMinute, _pendingIsUpdate);
    }

    // Poll for Discord ACK at 500ms intervals to avoid mutex contention with the background task.
    static uint32_t lastAckCheck = 0;
    if (!_emergencyActive && millis() - lastAckCheck > 500) {
        lastAckCheck = millis();
        if (ntfyCheckAndClearAck()) {
            LOG_OK("MAIN", "Discord acknowledgment received");
            char timeStr[6];
            timeManagerGetTimeString(timeStr, sizeof(timeStr));
            setLastAction(LastAction::APPROVED, timeStr);
            servoFlagAcknowledged();
        }
    }

    if (!_emergencyActive && !menuIsActive() && buttonSendPressed()) {
        // A new send (or an update after a pause) invalidates the previous
        // acknowledgment: lower the flag and wait for a new one.
        servoFlagLower();
        // Resending while paused is an update to the already-sent message,
        // rather than a brand new call.
        bool isUpdate = (_callState == LoopCallState::PAUSED);

        // Wheel at 0, and we are not already counting down: immediate call.
        // This is the manual worker path (the one that succeeds), not the
        // old expiry POST. Staying IDLE is required: RUNNING with a target
        // of +0 min would trip the expiry branch after the 10s guard and
        // start a second ack listen for a countdown that never existed.
        bool immediate = (encoderDuration < 1) && (_callState != LoopCallState::RUNNING);

        if (immediate) {
            LOG_INFO("MAIN", "Send button pressed (immediate, update=%d)", isUpdate);

            _callState = LoopCallState::IDLE;
            _callTargetTotalMinutes = 0;
            _forceMainRedraw = true;
            screenMainUpdate(0, current_hour, current_minute, CallState::NONE);

            char timeStr[6];
            snprintf(timeStr, sizeof(timeStr), "%02d:%02d", current_hour, current_minute);
            setLastAction(LastAction::CALLED, timeStr);

            if (wifiManagerIsConnected() && timeManagerIsSynced()) {
                ntfySendCallMessage(0, current_hour, current_minute, isUpdate);
            } else {
                _discordSendPending  = true;
                _pendingSendDuration = 0;
                _pendingNeedsResync  = false;
                _pendingIsUpdate     = isUpdate;
            }
        } else {
            if (encoderDuration < 1) encoderDuration = 1;

            LOG_INFO("MAIN", "Send button pressed (duration=%d min, update=%d)", encoderDuration, isUpdate);

            _callTargetTotalMinutes = current_hour * 60 + current_minute + encoderDuration;
            _callState   = LoopCallState::RUNNING;
            _callStartMs = millis();

            screenMainUpdate(encoderDuration, current_hour, current_minute, CallState::RUNNING);

            char timeStr[6];
            snprintf(timeStr, sizeof(timeStr), "%02d:%02d", current_hour, current_minute);
            setLastAction(LastAction::CALLED, timeStr);

            if (wifiManagerIsConnected() && timeManagerIsSynced()) {
                ntfySendCallMessage(encoderDuration, current_hour, current_minute, isUpdate);
            } else {
                _discordSendPending  = true;
                _pendingSendDuration = encoderDuration;
                _pendingNeedsResync  = true;
                _pendingIsUpdate     = isUpdate;
            }
        }
    }

    // ------------------------------------------------------------
    //  Info screen (software I2C - slow): update only on change and
    //  deferred until encoder idle to avoid stuttering the main animation.
    // ------------------------------------------------------------
    if (!_emergencyActive && !menuIsActive()) {
        static char lastTime[6]   = "";
        static char lastDay[4]    = "";
        static char lastDayNum[3] = "";
        static char lastIP[16]    = "";
        static bool lastWifiOk    = false;
        static uint32_t lastActionVersionSeen = 0;
        static NtfyServerStatus lastServerStatus = NtfyServerStatus::PAUSED;
        static bool infoUpdatePending = false;

        char newTime[6], newDay[4], newDayNum[3], newIP[16];
        timeManagerGetTimeString(newTime, sizeof(newTime));
        timeManagerGetDayName(newDay, sizeof(newDay));
        timeManagerGetDayNumber(newDayNum, sizeof(newDayNum));
        wifiManagerGetIPString(newIP, sizeof(newIP));
        bool wifiOk = wifiManagerIsConnected();
        uint32_t currentActionVersion = getLastActionVersion();
        NtfyServerStatus ntfyStatus = ntfyGetServerStatus();

        bool changed = strcmp(newTime, lastTime) != 0
                    || strcmp(newDay, lastDay) != 0
                    || strcmp(newDayNum, lastDayNum) != 0
                    || strcmp(newIP, lastIP) != 0
                    || wifiOk != lastWifiOk
                    || currentActionVersion != lastActionVersionSeen
                    || ntfyStatus != lastServerStatus
                    || _forceInfoRedraw;

        if (changed) {
            snprintf(TIME_text, sizeof(TIME_text), "%s", newTime);
            snprintf(DAY_text, sizeof(DAY_text), "%s", newDay);
            snprintf(DAY_NUMBER_text, sizeof(DAY_NUMBER_text), "%s", newDayNum);
            snprintf(IP_ADRESS_text, sizeof(IP_ADRESS_text), "%s", newIP);

            strcpy(lastTime, newTime);
            strcpy(lastDay, newDay);
            strcpy(lastDayNum, newDayNum);
            strcpy(lastIP, newIP);
            lastWifiOk = wifiOk;
            lastActionVersionSeen = currentActionVersion;
            lastServerStatus = ntfyStatus;

            // WiFi icon + small status glyph
            setWifiIcon(wifiOk);
            setWifiStatus(wifiOk ? Status::OK : Status::ERROR);

            // Discord server status glyph (PAUSED = no interaction yet, not an error)
            Status serverStatus = Status::PAUSED;
            switch (ntfyStatus) {
                case NtfyServerStatus::OK:    serverStatus = Status::OK;    break;
                case NtfyServerStatus::ERROR: serverStatus = Status::ERROR; break;
                default:                      serverStatus = Status::PAUSED; break;
            }
            setServerStatus(serverStatus);

            // Global face: happy unless WiFi is down or the last Ntfy call failed
            setStatusFace(wifiOk && ntfyStatus != NtfyServerStatus::ERROR);

            infoUpdatePending = true;
            _forceInfoRedraw = false;
        }

        if (infoUpdatePending) {
            uint32_t idleFor = millis() - encoderGetLastChangeMs();
            if (idleFor >= ENCODER_IDLE_MS) {
                screenInfoUpdate();
                infoUpdatePending = false;
            }
        }
    }





    // ============================================================
    //                            +
    //                           +++
    //                          +++++
    //                            |
    //            +---------------+---------------+
    //            |    THE ONE SACRED LINE        |
    //            +---------------+---------------+
    //
    //  Behold, traveler: the line below is HOLY.
    //  For two months the PingBox suffered in darkness, its TLS
    //  handshakes cast into the void, its packets lost in the
    //  wilderness. Then came delay(1), and the network was healed.
    //
    //  loop() must never run without yielding the CPU. Core 1 shall
    //  sleep, that the network stack on core 0 may live in peace.
    //
    //  THOU SHALT NOT REMOVE THIS LINE.
    //  THOU SHALT NOT "OPTIMIZE" THIS LINE.
    //  THOU SHALT NOT MOVE IT BEFORE THE END OF loop().
    //
    //  Whoever deletes it shall face the wrath of the intermittent
    //  TLS failures, unto the seventh handshake. Amen.
    //
    //                ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~
    // ============================================================
    delay(1);
    // ============================================================
    //   Blessed be the delay(1), and all who yield the CPU. Amen.
    // ============================================================
}
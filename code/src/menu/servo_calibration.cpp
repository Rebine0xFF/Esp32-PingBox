#include "menu/servo_calibration.h"
#include "actuators/servo_control.h"
#include "config.h"
#include "utils/logger.h"

static constexpr int PULSE_STEP_US = 10;   // one encoder notch (roughly 1 degree on an SG90)

static int      _pulseUs     = SERVO_PULSE_IN_US;
static int      _storedInUs  = SERVO_PULSE_IN_US;
static int      _storedOutUs = SERVO_PULSE_OUT_US;
static bool     _nextIsOut   = false;
static uint32_t _version     = 0;

void servoCalibrationEnter() {
    _storedInUs  = SERVO_PULSE_IN_US;
    _storedOutUs = SERVO_PULSE_OUT_US;
    // Start from where the flag currently is. Nothing is sent to the servo
    // until the first notch, so entering the menu never makes it move.
    _pulseUs     = servoFlagIsUp() ? SERVO_PULSE_OUT_US : SERVO_PULSE_IN_US;
    _nextIsOut   = false;
    servoControlCalibrationBegin();
    _version++;
    LOG_INFO("CALIB", "Servo calibration started at %d us", _pulseUs);
}

void servoCalibrationExit() {
    LOG_INFO("CALIB", "Servo calibration ended: IN=%d us, OUT=%d us", _storedInUs, _storedOutUs);
    servoControlCalibrationEnd();
}

void servoCalibrationUpdate(int encoderDelta, bool shortClick) {
    if (encoderDelta != 0) {
        _pulseUs = servoControlSetPulseUs(_pulseUs + encoderDelta * PULSE_STEP_US);
        _version++;
    }

    if (shortClick) {
        if (_nextIsOut) {
            _storedOutUs = _pulseUs;
            LOG_INFO("CALIB", "OUT stored: %d us", _storedOutUs);
        } else {
            _storedInUs = _pulseUs;
            LOG_INFO("CALIB", "IN stored: %d us", _storedInUs);
        }
        _nextIsOut = !_nextIsOut;
        _version++;
    }
}

int      servoCalibrationGetPulseUs()     { return _pulseUs; }
int      servoCalibrationGetStoredInUs()  { return _storedInUs; }
int      servoCalibrationGetStoredOutUs() { return _storedOutUs; }
bool     servoCalibrationNextIsOut()      { return _nextIsOut; }
uint32_t servoCalibrationGetVersion()     { return _version; }

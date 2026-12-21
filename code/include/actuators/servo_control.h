#pragma once

void servoControlInit();
void servoControlSetPosition(int degrees);
void servoControlDetach();

// Call every loop(): advances the non-blocking flag motion.
void servoControlUpdate();
// True while a move or its settle hold is in progress.
bool servoControlIsBusy();
// An acknowledgment arrived: raise the flag.
void servoFlagAcknowledged();
void servoFlagLower();

// True once a raise was requested (logical state, not a measured position).
bool servoFlagIsUp();

// --- Calibration support (menu tool) ---
// While a calibration is active, flag requests (ack / lower) only update the
// logical flag state; the servo is moved back to the right rest position when
// the calibration ends.
void servoCalibrationBegin();
void servoCalibrationEnd();
// Drives the servo to an absolute angle, clamped to 0..180 only (the IN/OUT
// limits are NOT applied). The signal is cut shortly after, like any other move.
void servoCalibrationSetPosition(int degrees);
// Estimated position (open loop, the servo gives no feedback), in degrees.
int  servoGetPositionDeg();
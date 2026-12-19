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

// Raw pulse width in microseconds, used by the calibration menu only.
// Clamped to an absolute safe range; returns the value actually applied.
int servoControlSetPulseUs(int pulseUs);

// Calibration mode: freezes the flag motion while the menu drives the servo.
void servoControlCalibrationBegin();

// Leaves calibration mode and moves the flag to the position matching its
// logical state (up or down). Safe to call when not calibrating.
void servoControlCalibrationEnd();

// True when the flag is up (or on its way up).
bool servoFlagIsUp();
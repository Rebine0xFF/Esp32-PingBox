#pragma once
#include <stdint.h>

// ============================================================
//  On-device servo calibration (menu > Servo (test)).
//  Encoder rotation moves the pulse width one notch at a time; a short
//  click stores the current pulse alternately as IN, then OUT. The stored
//  values are shown on screen and logged: copy them into config.h.
// ============================================================

void servoCalibrationEnter();    // the menu entered the servo category
void servoCalibrationExit();     // the menu left it (by any means)
void servoCalibrationUpdate(int encoderDelta, bool shortClick);

int      servoCalibrationGetPulseUs();
int      servoCalibrationGetStoredInUs();
int      servoCalibrationGetStoredOutUs();
bool     servoCalibrationNextIsOut();       // slot the next click will store
uint32_t servoCalibrationGetVersion();      // bumped on every visible change

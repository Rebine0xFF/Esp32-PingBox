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
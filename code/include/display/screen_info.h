#pragma once

// ============================================================
//  Screen Info — Software I²C (slow)
//  Static content: IP, date, last action — redraws on change only
// ============================================================

void screenInfoInit();
void screenInfoUpdate();
void screenInfoUpdateEmergency();
void screenInfoUpdateMenu(const char* categoryName, bool waitingForSelection);
void screenInfoUpdateServoHelp();
void screenInfoSleep();
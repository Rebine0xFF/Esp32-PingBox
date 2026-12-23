#pragma once
#include "menu/menu_content.h"

// ============================================================
//  Screen Info — Software I²C (slow)
//  Static content: IP, date, last action — redraws on change only
// ============================================================

void screenInfoInit();
void screenInfoUpdate();
void screenInfoUpdateEmergency(const char* status);
void screenInfoUpdateMenu(const char* categoryName, bool waitingForSelection);
void screenInfoUpdateMenuContent(const MenuContent& content);
void screenInfoSleep();
void screenInfoSetContrast(uint8_t value);   // 0..255
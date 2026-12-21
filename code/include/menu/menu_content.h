#pragma once
#include "menu/menu_controller.h"

// ============================================================
//  Menu content: builds the text shown on the info screen for
//  categories that display live data (system info, network).
//  Pure data: no drawing and no hardware access here.
// ============================================================

constexpr int MENU_CONTENT_MAX_LINES = 6;
constexpr int MENU_CONTENT_LINE_LEN  = 26;   // 25 chars + terminator

struct MenuContent {
    const char* title;
    char lines[MENU_CONTENT_MAX_LINES][MENU_CONTENT_LINE_LEN];
    int  lineCount;
};

// True for menu states whose content changes over time and must be refreshed.
bool menuContentIsLive(MenuState state);

// Fills 'out' for the given state. Returns false if the state has no live content.
bool menuContentBuild(MenuState state, MenuContent& out);

// True if both contents have the same title and the same text lines.
bool menuContentEquals(const MenuContent& a, const MenuContent& b);
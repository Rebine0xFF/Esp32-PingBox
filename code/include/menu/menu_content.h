#pragma once
#include <stdint.h>
#include "menu/menu_controller.h"

// ============================================================
//  Menu content: builds the text shown on the info screen for
//  categories that display live data (system info, network).
//  Pure data: no drawing and no hardware access here.
// ============================================================

constexpr int MENU_CONTENT_MAX_LINES = 6;
constexpr int MENU_CONTENT_LINE_LEN  = 26;   // 25 chars + terminator
constexpr int MENU_BAR_MAX           = 10;   // full-scale value of a bar row

// Row rendering style. HIGHLIGHT rows are drawn inverted (selection).
// BAR rows show "label + value bar + number" (value in barLevels).
enum class MenuLineStyle : uint8_t { TEXT, HIGHLIGHT, BAR, BAR_HIGHLIGHT };

// Layout rule: up to 6 rows without a hint, up to 5 rows when a hint is set.
struct MenuContent {
    const char*   title;
    const char*   hint;                                   // footer hint, nullptr if none
    char          lines[MENU_CONTENT_MAX_LINES][MENU_CONTENT_LINE_LEN];
    MenuLineStyle styles[MENU_CONTENT_MAX_LINES];
    uint8_t       barLevels[MENU_CONTENT_MAX_LINES];      // 0..MENU_BAR_MAX, BAR styles only
    int           lineCount;
};

// True for every state that shows category content (everything except OFF and LIST).
bool menuContentIsLive(MenuState state);

// How often the content of this state must be rebuilt (ms). Interactive
// states are rebuilt fast; the screen is only redrawn if the text changed.
uint32_t menuContentRefreshMs(MenuState state);

// Fills 'out' for the given state. Returns false if the state has no live content.
bool menuContentBuild(MenuState state, MenuContent& out);

// True if both contents have the same title and the same text lines.
bool menuContentEquals(const MenuContent& a, const MenuContent& b);
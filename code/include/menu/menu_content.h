#pragma once
#include <stdint.h>
#include "menu/menu_controller.h"

// ============================================================
//  Menu content: builds the text shown on the info screen for
//  categories that display live data (system info, network).
//  Pure data: no drawing and no hardware access here.
// ============================================================

// The top third of the info panel loses every other pixel row, so content rows
// start at y = 30. This leaves room for 5 rows, or 4 rows plus a footer hint.
constexpr int MENU_CONTENT_MAX_LINES = 5;
constexpr int MENU_CONTENT_LINE_LEN  = 26;   // 25 chars + terminator
constexpr int MENU_CONTENT_VALUE_LEN = 10;
constexpr int MENU_CONTENT_NOTE_LEN  = 12;
constexpr int MENU_CHART_MAX_VALUES  = 24;
constexpr int MENU_BAR_MAX           = 10;   // full-scale value of a bar row

// Row rendering style. HIGHLIGHT rows are drawn inverted (selection).
// BAR rows show "label + value bar + number" (value in barLevels).
// VALUE rows show "label" on the left and values[] right-aligned.
enum class MenuLineStyle : uint8_t { TEXT, HIGHLIGHT, BAR, BAR_HIGHLIGHT, VALUE };

// Optional graphic drawn below the title.
//   DAYS        - chartValues[0..chartCount-1] as vertical bars, last = today
//   HOURS       - 24 thin bars, one per hour of day
//   SERVO_GAUGE - chartValues[0] = position, [1] = IN limit, [2] = OUT limit (degrees)
enum class MenuChart : uint8_t { NONE, DAYS, HOURS, SERVO_GAUGE };

struct MenuContent {
    const char*   title;
    const char*   hint;                                    // footer hint, nullptr if none
    char          note[MENU_CONTENT_NOTE_LEN];             // small text right-aligned on the title row
    bool          noteInverted;
    char          lines[MENU_CONTENT_MAX_LINES][MENU_CONTENT_LINE_LEN];
    char          values[MENU_CONTENT_MAX_LINES][MENU_CONTENT_VALUE_LEN];
    MenuLineStyle styles[MENU_CONTENT_MAX_LINES];
    uint8_t       barLevels[MENU_CONTENT_MAX_LINES];       // 0..MENU_BAR_MAX, BAR styles only
    MenuChart     chart;
    uint8_t       chartCount;
    int8_t        chartWeekday;                            // DAYS: weekday of the last bar (0 = Sunday), -1 unknown
    uint16_t      chartValues[MENU_CHART_MAX_VALUES];
    uint8_t       page;                                    // page indicator, drawn when pageCount > 1
    uint8_t       pageCount;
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
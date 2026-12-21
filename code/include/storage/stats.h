#pragma once
#include <Arduino.h>

// ============================================================
//  Persistent statistics (NVS). Counters and history live in RAM and
//  can be updated from any core. They are written to flash only from
//  the main loop, when the network worker is idle, and at most once
//  every 10 minutes (flash endurance + a flash write briefly stalls
//  instruction fetch on both cores).
// ============================================================

enum class StatId : uint8_t {
    MESSAGES_SENT = 0,
    ACKS_RECEIVED,
    SEND_FAILURES,
    EMERGENCIES,
    BOOTS,
    COUNT
};

constexpr int STATS_DAYS  = 7;     // days of per-day history
constexpr int STATS_HOURS = 24;    // hour-of-day histogram

void     statsInit();                      // loads from NVS and counts this boot
void     statsIncrement(StatId id);        // RAM only, safe from any task
uint32_t statsGet(StatId id);

// History. Needs a synced clock: events without a valid clock only reach the totals.
void statsGetDaily(uint16_t out[STATS_DAYS]);     // oldest -> newest, last slot = today
void statsGetHourly(uint16_t out[STATS_HOURS]);   // messages sent per hour of day (lifetime)
int  statsGetTodayWeekday();                      // 0 = Sunday .. 6, or -1 if the clock is not synced

// Main loop only.
void statsFlushIfDue(bool networkBusy);
void statsFlush();                                // writes only if something changed
void statsReset();                                // zero everything and write immediately

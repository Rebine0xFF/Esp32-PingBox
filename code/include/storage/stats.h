#pragma once
#include <Arduino.h>

// ============================================================
//  Persistent statistics (NVS). Counters live in RAM and can be
//  incremented from any core; they are written to flash only from
//  the main loop, when no network operation is running, because a
//  flash write briefly stalls instruction fetch on both cores.
// ============================================================

enum class StatId : uint8_t {
    MESSAGES_SENT = 0,
    ACKS_RECEIVED,
    SEND_FAILURES,
    EMERGENCIES,
    BOOTS,
    COUNT
};

void     statsInit();                      // loads from NVS and counts this boot
void     statsIncrement(StatId id);        // RAM only, safe from any task
uint32_t statsGet(StatId id);

// Main loop only. Writes to NVS when counters changed at least a few
// seconds ago and the network worker is idle.
void     statsFlushIfDue(bool networkBusy);
void     statsFlush();                     // force a write now (main loop only)
void     statsReset();                     // zero every counter and write immediately

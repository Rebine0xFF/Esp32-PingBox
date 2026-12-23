#pragma once
#include <Arduino.h>
#include "secrets.h"

// ------------------------------------------------------------
//  LOGGING
//  Set to 0 to fully disable Serial output: no LOG_* macro
//  produces any code, and Serial.begin() is never called.
// ------------------------------------------------------------

#define ENABLE_LOGS 1

// ------------------------------------------------------------
//  GPIO MAP
// ------------------------------------------------------------

// Displays - I²C
#define PIN_SCREEN_MAIN_SDA 21      // Screen 1 - Hardware I²C
#define PIN_SCREEN_MAIN_SCL 22
#define PIN_SCREEN_INFO_SDA 25      // Screen 2 - Software I²C
#define PIN_SCREEN_INFO_SCL 26

// Rotary encoder
#define PIN_ENC_CLK         32
#define PIN_ENC_DT          33
#define PIN_ENC_SW          14

// Servo
#define PIN_SERVO           18

// Buttons (input)
#define PIN_BTN_SEND        5
#define PIN_BTN_EMERGENCY   15

// Switches (input)
#define PIN_SW_MENU         27
#define PIN_SW_POWER        13

// LEDs (output) - illuminated button
#define PIN_LED_BTN         4

// ------------------------------------------------------------
//  SERVO POSITIONS (degrees, 0–180)
// ------------------------------------------------------------

#define ENABLE_SERVO 1

constexpr int SERVO_POS_IN    = 20;
constexpr int SERVO_POS_OUT   = 160;

// True when the servo is mounted mirrored. Applied to the output signal only,
// so IN/OUT stay logical positions and IN must remain lower than OUT.
constexpr bool SERVO_REVERSED = true;

// Pulse widths mapped to 0 and 180 "virtual" degrees. Kept narrower than
// the SG90 datasheet range on purpose, to stay clear of the mechanical stops.
constexpr int SERVO_PULSE_MIN_US = 800;
constexpr int SERVO_PULSE_MAX_US = 2100;

//////////////////////////////////////////////////////////////////////////////////////////////////////////

// ------------------------------------------------------------
//  NTP / TIME - France (CET/CEST automatique)
//  Custom raw-UDP NTP client (bypasses the precompiled lwIP SNTP
//  client, whose startup-delay/backoff behavior can't be tuned
//  through build flags with the Arduino framework on PlatformIO)
// ------------------------------------------------------------

constexpr char NTP_SERVER_1[] = "pool.ntp.org";
constexpr char TZ_FRANCE[]    = "CET-1CEST,M3.5.0,M10.5.0/3";

constexpr uint16_t NTP_LOCAL_PORT           = 2390;
constexpr uint32_t NTP_REQUEST_TIMEOUT_MS   = 1500;      // max wait for a response
constexpr uint32_t NTP_RETRY_INTERVAL_MS    = 2000;      // delay between retries until synced
constexpr uint32_t NTP_RESYNC_INTERVAL_MS   = 3600000UL; // re-sync once an hour once synced

constexpr uint32_t TIME_UPDATE_INTERVAL_MS  = 1000;      // throttle for re-formatting the cache

// ------------------------------------------------------------
//  NTFY (notifications)
// ------------------------------------------------------------

constexpr char NTFY_BASE_URL[] = "https://ntfy.sh";
constexpr char NTFY_HOST[]     = "ntfy.sh";   // bare hostname, used for the raw ack subscribe connection

// How often to retry (re)opening the ack subscribe connection if it's
// down. Once open, it stays open for the whole wait - this is no longer
// a "poll every N ms" interval like before.
constexpr uint32_t NTFY_ACK_RECONNECT_INTERVAL_MS = 8000;
constexpr uint32_t NTFY_ACK_TIMEOUT_MS            = 600000;

// Stable sequence id for the server-side "meal is now" reminder.
// Republishing this URL replaces the pending reminder; deleting it cancels it.
// Not a secret: the topic name already is.
constexpr char NTFY_READY_SEQUENCE_ID[] = "pingbox-meal-ready";

// ntfy rejects a delayed publish shorter than 10 seconds.
constexpr int NTFY_MIN_DELAY_SEC = 10;

// Countdown expiry redraws both OLEDs. Opening the ack stream in that
// same instant is the handshake that used to fail, so wait it out.
constexpr uint32_t NTFY_READY_ACK_SETTLE_MS = 1500;

// A reminder cancellation that failed is retried at this interval, and an
// emergency alert that failed is sent again after this delay.
constexpr uint32_t NTFY_CANCEL_RETRY_MS    = 10000;
constexpr uint32_t NTFY_EMERGENCY_RETRY_MS = 5000;

// ------------------------------------------------------------
//  Miscellaneous
// ------------------------------------------------------------

constexpr uint32_t WIFI_RECONNECT_INTERVAL_MS = 10000;
constexpr uint32_t WIFI_DHCP_TIMEOUT_MS = 30000;
constexpr uint32_t MIN_CALL_DURATION_GUARD_MS = 10000;

// Info screen updates are deferred while the encoder is actively
// rotating, and fire once it has been idle for this long (ms).
constexpr uint32_t ENCODER_IDLE_MS = 500;


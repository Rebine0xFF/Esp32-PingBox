#include <U8g2lib.h>
#include <Wire.h>
#include <math.h>
#include "display/screen_main.h"
#include "display/hourglass_anim.h"
#include "config.h"


static U8G2_SH1106_128X64_NONAME_F_HW_I2C display(
    U8G2_R0,
    /* reset= */ U8X8_PIN_NONE
);



// ─── Wheel geometry ──────────────────────────────────────
static const int CENTER_X       = 64;   // horizontal center (screen middle)
static const int CENTER_Y       = 120;  // vertical center (off-screen) -> arc effect
static const int RADIUS_PIXEL   = 92;   // radius for small ticks (pixels)
static const int RADIUS_LINE    = 87;   // inner radius for major tick lines
static const int RADIUS_TEXT    = 75;   // radius for numeric labels

// ─── Precomputed sin/cos lookup tables ──────────────────────────────
//  Avoid sin/cos calls in the loop -> significant performance gain
static uint8_t lut_x[180];
static uint8_t lut_y[180];

// ─── Rendering buffers ─────────────────────────────────────────
//  Store drawing primitives before rendering
//  (required by u8g1; kept for clarity and performance)
static int pixel_buf[50][2];
static int line_buf[10][4];
static int text_buf[10][3];
static int pixel_count, line_count, text_count;

static char str_buf[16];   // generic buffer for itoa / sprintf



static void _drawPauseIcon(U8G2& display) {
    display.drawBox(5, 3, 5, 18);
    display.drawBox(14, 3, 5, 18);
}

static void _drawEmergencyScreen(U8G2& display) {
    static const unsigned char image_Restoring_icon_bits[] PROGMEM = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0x3f,0x00,0x00,0x00,0x60,0xc0,0x01,0x00,0x00,0x10,0x00,0x06,0x00,0x00,0x90,0x1f,0x08,0x00,0x00,0xf0,0xff,0x10,0x00,0x00,0x60,0xe0,0x21,0x00,0x80,0x00,0x00,0x23,0x00,0x40,0x01,0x00,0x44,0x00,0x20,0x02,0x00,0x44,0x00,0x10,0x04,0x00,0x88,0x00,0x08,0x08,0x00,0x88,0x00,0x04,0x10,0x00,0x10,0x01,0x02,0x20,0x00,0x10,0x01,0x3e,0x3e,0x00,0x10,0x01,0x3e,0x3e,0x00,0x1f,0x1f,0x20,0x02,0x00,0x01,0x10,0x20,0x02,0x00,0x03,0x18,0x40,0x04,0x00,0x07,0x1c,0x40,0x04,0x00,0x0e,0x0e,0x80,0x08,0x00,0x1c,0x07,0x80,0x08,0x00,0xb8,0x03,0x00,0x31,0x00,0xf0,0x01,0x00,0x21,0x00,0xe0,0x00,0x00,0xc2,0x81,0x01,0x00,0x00,0x04,0x7e,0x02,0x00,0x00,0x1c,0x00,0x02,0x00,0x00,0xf8,0x80,0x03,0x00,0x00,0xe0,0xff,0x01,0x00,0x00,0x00,0x7f,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
    static const uint32_t BLINK_INTERVAL_MS = 400;

    display.clearBuffer();
    display.setFontMode(1);
    display.setBitmapMode(1);

    // Static frame
    display.drawFrame(0, 0, 128, 2);
    display.drawFrame(0, 62, 128, 2);
    display.drawFrame(0, 2, 128, 60);

    // Static text
    display.setFont(u8g2_font_profont22_tr);
    display.drawStr(8, 39, "S.V.P");
    display.setFont(u8g2_font_profont17_tr);
    display.drawStr(8, 55, "Reset bouton");

    // Icon blinks
    bool blinkOn = ((millis() / BLINK_INTERVAL_MS) % 2) == 0;
    if (blinkOn) {
        display.drawXBMP(84, 6, 38, 32, image_Restoring_icon_bits);
    }

    display.sendBuffer();
}

void screenMainUpdateMenu(const char* const* categoryNames, int categoryCount, int selectedIndex, bool listFocused) {
    display.clearBuffer();
    display.setFont(u8g2_font_6x10_tr);

    const int rowHeight = 9;

    for (int i = 0; i < categoryCount; i++) {
        int y = 9 + i * rowHeight;
        bool isSelected = (i == selectedIndex);

        if (isSelected && listFocused) {
            display.setDrawColor(1);
            display.drawBox(0, y - rowHeight + 2, 128, rowHeight);
            display.setDrawColor(0);
            display.drawStr(4, y, categoryNames[i]);
            display.setDrawColor(1);
        } else if (isSelected) {
            display.drawFrame(0, y - rowHeight + 2, 128, rowHeight);
            display.drawStr(4, y, categoryNames[i]);
        } else {
            display.drawStr(4, y, categoryNames[i]);
        }
    }

    if (!listFocused) {
        display.setDrawColor(1);
        display.drawBox(0, 54, 128, 10);
        display.setDrawColor(0);
        display.setFont(u8g2_font_4x6_tr);
        display.drawStr(8, 61, "Attente de selection");
        display.setDrawColor(1);
    }

    display.sendBuffer();
}

void screenMainUpdateServoCalibration(int pulseUs, int storedInUs, int storedOutUs, bool nextIsOut) {
    char line[24];

    display.clearBuffer();
    display.setFontMode(1);

    // Title
    display.setFont(u8g2_font_6x10_tr);
    display.drawStr(0, 9, "Calibration servo");
    display.drawLine(0, 12, 127, 12);

    // Current pulse width, large and centered
    snprintf(line, sizeof(line), "%d us", pulseUs);
    display.setFont(u8g2_font_profont22_tr);
    display.drawStr((128 - display.getStrWidth(line)) / 2, 36, line);

    // Stored values; ">" marks the slot the next click will overwrite
    display.setFont(u8g2_font_6x10_tr);
    snprintf(line, sizeof(line), "%cIN  %d", nextIsOut ? ' ' : '>', storedInUs);
    display.drawStr(0, 52, line);
    snprintf(line, sizeof(line), "%cOUT %d", nextIsOut ? '>' : ' ', storedOutUs);
    display.drawStr(0, 63, line);

    // Hints, right-aligned
    const char* hintClick = "clic: noter";
    const char* hintHold  = "long: quitter";
    display.drawStr(128 - display.getStrWidth(hintClick), 52, hintClick);
    display.drawStr(128 - display.getStrWidth(hintHold), 63, hintHold);

    display.sendBuffer();
}



// ------------------------------------------------------------



void screenMainInit() {
    Wire.begin(PIN_SCREEN_MAIN_SDA, PIN_SCREEN_MAIN_SCL);
    display.begin();
    display.clearDisplay();
    display.clearBuffer();
    display.sendBuffer();

    // Precompute angular positions (done once at startup)
    for (int i = 0; i < 180; i++) {
        lut_x[i] = (uint8_t)(sin(radians(i - 90)) * RADIUS_PIXEL + CENTER_X);
        lut_y[i] = (uint8_t)(-cos(radians(i - 90)) * RADIUS_PIXEL + CENTER_Y);
    }
}

void screenMainSleep() {
    display.clearDisplay();
    display.setPowerSave(1);
}



// ------------------------------------------------------------


void screenMainUpdate(int duration_minutes, int current_hour, int current_minute, CallState callState) {
    
    if (callState == CallState::EMERGENCY) {
        _drawEmergencyScreen(display);
        return;
    }

    // ── Internal scaling ──────────────────────────────
    //  Work in "tenths of a minute" (×10) to preserve the same integer math as the original
    //  (original used ×10 for percentages)
    //  Range: 0–90 min -> 0–900 internally
    int internal = duration_minutes * 10;

    // ── End time calculation ──────────────────────────────
    int total_end_minutes = current_hour * 60 + current_minute + duration_minutes;
    int end_hour   = (total_end_minutes / 60) % 24;
    int end_minute =  total_end_minutes % 60;

    // ── Tick calculations ────────────────────────────────
    pixel_count = line_count = text_count = 0;

    for (int i = -48; i <= 48; i += 3) {

        // Actual angle of this tick on the wheel
        int angle = i + (internal * 3 / 10) % 3;

        // Numeric value (minutes)
        int tick_val = (int)round(internal / 10.0 + angle / 3.0);

        // Position on the arc (read from LUT)
        int px = lut_x[angle + 90];
        int py = lut_y[angle + 90];

        // Off-screen -> ignore
        if (px < 0 || px >= 128 || py < 0 || py >= 64) continue;
        // Out of range 0–90 min -> ignore
        if (tick_val < 0 || tick_val > 90) continue;

        if (tick_val % 5 == 0) {
            // ── Major tick: line + label ──────────────
            float angle_rad = radians(angle);
            int lx = (int)(sin(angle_rad) * RADIUS_LINE + CENTER_X);
            int ly = (int)(-cos(angle_rad) * RADIUS_LINE + CENTER_Y);

            line_buf[line_count][0] = lx;
            line_buf[line_count][1] = ly;
            line_buf[line_count][2] = px;
            line_buf[line_count][3] = py;
            line_count++;

            float tx = sin(angle_rad) * RADIUS_TEXT + CENTER_X;
            float ty = -cos(angle_rad) * RADIUS_TEXT + CENTER_Y;
            text_buf[text_count][0] = (int)tx;
            text_buf[text_count][1] = (int)ty;
            text_buf[text_count][2] = tick_val;
            text_count++;

        } else {
            // ── Minor tick: pixel ──────────────────────
            pixel_buf[pixel_count][0] = px;
            pixel_buf[pixel_count][1] = py;
            pixel_count++;
        }
    }

    // ── Rendering ─────────────────────────────────────────────────
    display.clearBuffer();

    // --- Minor ticks (pixels) ---
    for (int i = 0; i < pixel_count; i++) {
        display.drawPixel(pixel_buf[i][0], pixel_buf[i][1]);
    }

    // --- Major ticks (lines) ---
    for (int i = 0; i < line_count; i++) {
        display.drawLine(line_buf[i][0], line_buf[i][1],
                         line_buf[i][2], line_buf[i][3]);
    }

    // --- Numeric labels ---
    display.setFont(u8g2_font_6x10_tr);
    for (int i = 0; i < text_count; i++) {
        itoa(text_buf[i][2], str_buf, 10);
        int sw = display.getStrWidth(str_buf);
        display.drawStr(text_buf[i][0] - sw / 2,
                        text_buf[i][1],
                        str_buf);
    }

    // --- Center value: selected duration ---
    display.setFont(u8g2_font_profont17_tr);
    snprintf(str_buf, sizeof(str_buf), "%d min", duration_minutes);
    int sw = display.getStrWidth(str_buf);

    display.setDrawColor(1);
    display.drawRBox(CENTER_X - (sw + 6) / 2, 0, sw + 6, 13, 2);   // rounded background
    display.drawTriangle(CENTER_X - 4, 13,
                         CENTER_X + 4, 13,
                         CENTER_X,     17);                          // small arrow pointing to the wheel

    display.setDrawColor(0);   // text black on white background
    display.drawStr(CENTER_X - sw / 2, 12, str_buf);
    display.setDrawColor(1);

    // --- End time ---
    display.setFont(u8g2_font_profont12_tr);
    snprintf(str_buf, sizeof(str_buf), "-> %dh%02d", end_hour, end_minute);
    sw = display.getStrWidth(str_buf);
    display.drawStr(78, 23, str_buf);

    
    if (callState == CallState::PAUSED) {
        hourglassAnimDraw(display, false); // stop/reset the hourglass anim
        _drawPauseIcon(display);
    } else {
        hourglassAnimDraw(display, callState == CallState::RUNNING);
    }

    display.sendBuffer();
}
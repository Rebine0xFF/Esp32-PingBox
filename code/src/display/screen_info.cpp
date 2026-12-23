#include "display/screen_info.h"
#include "display/screen_info_data.h"
#include "config.h"
#include <Arduino.h>
#include <U8g2lib.h>


static U8G2_SH1106_128X64_NONAME_F_SW_I2C display(
    U8G2_R0,
    /* clock= */ PIN_SCREEN_INFO_SCL,
    /* data=  */ PIN_SCREEN_INFO_SDA,
    /* reset= */ U8X8_PIN_NONE
);

// ------------------------------------------------------------

void screenInfoInit() {
    display.begin();
    display.clearDisplay();
    display.clearBuffer();
    display.sendBuffer();
}

void screenInfoSleep() {
    display.clearDisplay();
    display.setPowerSave(1); // Turn off the OLED panel to save power
}

void screenInfoSetContrast(uint8_t value) {
    display.setContrast(value);
}

void screenInfoUpdateEmergency(const char* status) {
    display.clearBuffer();

    // [BEGIN lopaka generated]
    static const unsigned char image_Warning_1_bits[] PROGMEM = {0x00,0xc0,0x00,0x00,0x00,0xe0,0x01,0x00,0x00,0xf0,0x03,0x00,0x00,0xf0,0x03,0x00,0x00,0xf8,0x07,0x00,0x00,0x3c,0x0f,0x00,0x00,0x3c,0x0f,0x00,0x00,0x3e,0x1f,0x00,0x00,0x3f,0x3f,0x00,0x00,0x3f,0x3f,0x00,0x80,0x3f,0x7f,0x00,0xc0,0x3f,0xff,0x00,0xc0,0x3f,0xff,0x00,0xe0,0x3f,0xff,0x01,0xf0,0x3f,0xff,0x03,0xf0,0x3f,0xff,0x03,0xf8,0x3f,0xff,0x07,0xfc,0xff,0xff,0x0f,0xfc,0xff,0xff,0x0f,0xfe,0x3f,0xff,0x1f,0xff,0x3f,0xff,0x3f,0xff,0xff,0xff,0x3f,0xfe,0xff,0xff,0x1f};
    static const unsigned char image_WarningDolphinFlip_bits[] PROGMEM = {0x08,0x02,0x00,0x00,0x00,0x00,0x08,0x02,0x00,0x00,0x00,0x00,0x08,0x01,0xfc,0x1f,0x00,0x00,0x08,0x01,0x03,0x60,0x00,0x00,0x88,0xc0,0x00,0x80,0x01,0x00,0x88,0x20,0x00,0x00,0x02,0x00,0x00,0x10,0x00,0x00,0x04,0x00,0x48,0x08,0x00,0x00,0x08,0x00,0x00,0x08,0x00,0x00,0x10,0x00,0x00,0x04,0x00,0x00,0x10,0x00,0x3c,0x04,0x00,0x1e,0x20,0x00,0xc2,0x02,0x00,0x21,0x20,0x00,0x01,0x03,0x80,0x5e,0x40,0x00,0x01,0x0c,0x40,0xbb,0x40,0x00,0x0f,0x30,0x40,0xb9,0x40,0x00,0x3e,0xc0,0x40,0xbf,0x40,0x00,0x7c,0x00,0x40,0xbf,0x80,0x00,0xf8,0x01,0x80,0x5e,0x80,0x00,0xf0,0x03,0x80,0x2f,0x80,0x00,0xe0,0x07,0x40,0x10,0x80,0x00,0xc0,0x0f,0x00,0x20,0x80,0x00,0x80,0x1f,0x00,0x00,0x80,0x00,0xfe,0x61,0x00,0x00,0x80,0x00,0x79,0x80,0x01,0x60,0x80,0x00,0x81,0xff,0x1f,0x90,0x80,0x00,0x01,0x00,0x00,0x90,0x80,0x01,0x02,0x00,0x00,0x90,0x80,0x01,0x0c,0x00,0x00,0x90,0x80,0x03,0x70,0x00,0x00,0x10,0x0f,0x03,0x80,0xff,0x00,0x90,0x10,0x07,0x00,0x3f,0x00,0x70,0x20,0x07,0x00,0x01,0x00,0x48,0x20,0x0e,0x00,0x01,0x00,0x48,0x28,0x0e,0x00,0x01,0x00,0x48,0x28,0x1e,0x00,0x01,0x00,0x88,0x27,0x1c,0x00,0x01,0x00,0x10,0x47,0x1c,0x00,0x01,0x00,0x20,0x40,0x1c,0x80,0x00,0x00,0x40,0x80,0x18,0x80,0x00,0x00,0x40,0x80,0x18,0x80,0x00,0x00,0x40,0x00,0x19,0x80,0x00,0x00,0x40,0x00,0x11,0x80,0x00,0x00,0x40,0x00,0x12};
    display.setFontMode(1);
    display.setBitmapMode(1);
    // string 1
    display.setFont(u8g2_font_profont22_tf);
    display.drawUTF8(5, 58, status);
    // WarningDolphinFlip
    display.drawXBMP(83, 22, 45, 42, image_WarningDolphinFlip_bits);
    // Warning
    display.drawXBMP(5, 3, 30, 23, image_Warning_1_bits);
    // [END lopaka generated]

    display.sendBuffer();
}

// ------------------------------------------------------------

static void _drawContent() {

    // [BEGIN lopaka generated]
    static const unsigned char image_action_rect_deco_bits[] = {0x07,0x00,0x00,0x00,0x00,0x00,0x80,0x03,0x03,0x00,0x00,0x00,0x00,0x00,0x00,0x03,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x02,0x03,0x00,0x00,0x00,0x00,0x00,0x00,0x03,0x07,0x00,0x00,0x00,0x00,0x00,0x80,0x03};
    static const unsigned char image_calendar_lower_deco_bits[] = {0x01,0x00,0x04,0x03,0x00,0x06};
    static const unsigned char image_calendar_upper_deco_bits[] = {0x03,0x00,0x06,0x01,0x00,0x04};

    display.setFontMode(1);
    display.setBitmapMode(1);
    // action rect
    display.drawFrame(68, 39, 60, 25);

    // action rect deco
    display.drawXBMP(69, 40, 58, 23, image_action_rect_deco_bits);

    // last text
    display.setFont(u8g2_font_haxrcorp4089_tr);
    display.drawStr(68, 29, "Derniere");

    // action text
    display.drawStr(68, 37, "action :");

    // calendar top line
    display.drawLine(105, 0, 123, 0);

    // calendar bottom line
    display.drawLine(123, 16, 105, 16);

    // calendar right line
    display.drawLine(124, 1, 124, 15);

    // calendar left line
    display.drawLine(104, 1, 104, 15);

    // calendar lower deco
    display.drawXBMP(105, 14, 19, 2, image_calendar_lower_deco_bits);

    // calendar upper deco
    display.drawXBMP(105, 1, 19, 2, image_calendar_upper_deco_bits);

    // separation line
    display.drawLine(63, 63, 63, 0);

    // server text
    display.setFont(u8g2_font_profont10_tr);
    display.drawStr(0, 47, "Serveur:");

    // wifi text
    display.drawStr(0, 56, "Wifi:");

    // arrow vert line
    display.drawLine(0, 57, 0, 61);

    // arrow lower line
    display.drawLine(4, 62, 3, 63);

    // arrow hori line
    display.drawLine(1, 61, 5, 61);

    // arrow upper line
    display.drawLine(4, 60, 3, 59);

    // time underline
    display.drawFrame(1, 16, 60, 2);

    // IP ADRESS
    display.setFont(u8g2_font_4x6_tr);
    display.drawStr(9, 64, IP_ADRESS_text);

    // TIME
    display.setFont(u8g2_font_profont22_tr);
    display.drawStr(2, 14, TIME_text);

    // DAY
    display.setFont(u8g2_font_timR14_tr);
    display.drawStr(66, 14, DAY_text);

    // DAY NUMBER
    display.setFont(u8g2_font_t0_17b_tr);
    display.drawStr(105, 14, DAY_NUMBER_text);

    // LAST ACTION
    display.setFont(u8g2_font_profont10_tr);
    display.drawStr(93, 54, LAST_ACTION_text);

    // LAST ACTION ICON
    display.drawXBMP(72, 44, 15, 16, image_LAST_ACTION_ICON_bits);

    // WIFI STATUS
    display.drawXBMP(27, 50, image_WIFI_STATUS_bits->w, image_WIFI_STATUS_bits->h, image_WIFI_STATUS_bits->data);

    // SERVER STATUS
    display.drawXBMP(42, 41, image_SERVER_STATUS_bits->w, image_SERVER_STATUS_bits->h, image_SERVER_STATUS_bits->data);

    // WIFI ICON
    display.drawXBMP(2, 22, 19, 16, image_WIFI_ICON_bits);

    // STATUS FACE
    display.drawXBMP(33, 22, 29, 14, image_STATUS_FACE_bits);
    // [END lopaka generated]

}

// ------------------------------------------------------------

void screenInfoUpdateMenu(const char* categoryName, bool waitingForSelection) {
    display.clearBuffer();

    if (waitingForSelection) {
        display.setFont(u8g2_font_profont10_tr);
        display.drawStr(10, 34, "En attente de");
        display.drawStr(10, 44, "selection...");
        display.sendBuffer();
        return;
    }

    display.setFont(u8g2_font_profont17_tr);
    display.drawStr(4, 24, categoryName);

    display.drawLine(0, 30, 127, 30);

    display.setFont(u8g2_font_profont10_tr);
    display.drawStr(4, 48, "Contenu a venir");

    display.sendBuffer();
}

// Draws "label + value bar + number" on one row. Uses the current draw color so
// it also works on a highlighted (inverted) row.
static void _drawBarRow(int baselineY, const char* label, int level) {
    const int barX = 66;
    const int barW = 46;
    const int barH = 5;
    const int barY = baselineY - 6;
    int fill = (level * (barW - 2)) / MENU_BAR_MAX;

    display.drawStr(2, baselineY, label);
    display.drawFrame(barX, barY, barW, barH);
    if (fill > 0) {
        display.drawBox(barX + 1, barY + 1, fill, barH - 2);
    }

    char number[4];
    snprintf(number, sizeof(number), "%d", level);
    display.drawStr(126 - display.getStrWidth(number), baselineY, number);
}



// The top third of this panel loses every other pixel row: content starts below it.
static const int MENU_FIRST_ROW_Y = 30;
static const int MENU_ROW_STEP    = 8;

// "< 2/4 >" page indicator at the bottom. An arrow is drawn only on the side
// where more pages exist.
static void _drawPageIndicator(int page, int pageCount) {
    char text[8];
    snprintf(text, sizeof(text), "%d/%d", page + 1, pageCount);
    display.setFont(u8g2_font_4x6_tr);
    display.drawStr(64 - display.getStrWidth(text) / 2, 63, text);

    if (page > 0) {
        display.drawTriangle(50, 60, 54, 58, 54, 63);   // points left
    }
    if (page < pageCount - 1) {
        display.drawTriangle(78, 60, 74, 58, 74, 63);   // points right
    }
}

// 7 vertical bars, last one = today. Value above each bar, weekday initial below.
static void _drawDayChart(const MenuContent& c) {
    static const char WEEKDAY_INITIALS[] = "DLMMJVS";   // 0 = Sunday (Dimanche)
    const int axisY = 50, maxH = 20, barW = 12, gap = 6, x0 = 3;

    uint16_t maxValue = 1;
    for (int i = 0; i < c.chartCount; i++) {
        if (c.chartValues[i] > maxValue) maxValue = c.chartValues[i];
    }

    display.setFont(u8g2_font_4x6_tr);
    for (int i = 0; i < c.chartCount; i++) {
        int x = x0 + i * (barW + gap);
        int v = c.chartValues[i];
        int h = (v * maxH) / maxValue;
        if (v > 0 && h < 1) h = 1;

        if (h > 0) {
            display.drawBox(x, axisY - h, barW, h);
            char num[6];
            snprintf(num, sizeof(num), "%d", v);
            display.drawStr(x + (barW - display.getStrWidth(num)) / 2, axisY - h - 2, num);
        }

        if (c.chartWeekday >= 0) {
            int wd = ((c.chartWeekday - (c.chartCount - 1 - i)) % 7 + 7) % 7;
            char label[2] = { WEEKDAY_INITIALS[wd], '\0' };
            display.drawStr(x + (barW - display.getStrWidth(label)) / 2, 56, label);
        }
        if (i == c.chartCount - 1) {
            display.drawHLine(x, 57, barW);   // underline today
        }
    }
    display.drawHLine(0, axisY, 128);
}

// 24 thin bars, one per hour of day, with ticks at 0h, 6h, 12h and 18h.
static void _drawHourChart(const MenuContent& c) {
    const int axisY = 50, maxH = 24, barW = 3, gap = 2, x0 = 4;

    uint16_t maxValue = 1;
    for (int i = 0; i < c.chartCount; i++) {
        if (c.chartValues[i] > maxValue) maxValue = c.chartValues[i];
    }

    for (int i = 0; i < c.chartCount; i++) {
        int x = x0 + i * (barW + gap);
        int v = c.chartValues[i];
        int h = (v * maxH) / maxValue;
        if (v > 0 && h < 1) h = 1;
        if (h > 0) display.drawBox(x, axisY - h, barW, h);
    }
    display.drawHLine(0, axisY, 128);

    display.setFont(u8g2_font_4x6_tr);
    static const int TICK_HOURS[] = { 0, 6, 12, 18 };
    for (int k = 0; k < 4; k++) {
        int centerX = x0 + TICK_HOURS[k] * (barW + gap) + barW / 2;
        char label[4];
        snprintf(label, sizeof(label), "%d", TICK_HOURS[k]);
        display.drawVLine(centerX, axisY + 1, 2);
        display.drawStr(centerX - display.getStrWidth(label) / 2, 56, label);
    }
}

// Big position value, rotation arrows, and a 0..180 degree gauge showing the IN/OUT limits.
static void _drawServoGauge(const MenuContent& c) {
    int pos    = c.chartValues[0];
    int limIn  = c.chartValues[1];
    int limOut = c.chartValues[2];

    // Position value, centered, with a small unit
    char value[8];
    snprintf(value, sizeof(value), "%d", pos);
    display.setFont(u8g2_font_profont22_tr);
    int valueW = display.getStrWidth(value);
    display.setFont(u8g2_font_4x6_tr);
    int unitW = display.getStrWidth("deg");

    int totalW = valueW + 3 + unitW;
    int x = 64 - totalW / 2;

    display.setFont(u8g2_font_profont22_tr);
    display.drawStr(x, 38, value);
    display.setFont(u8g2_font_4x6_tr);
    display.drawStr(x + valueW + 3, 38, "deg");

    // Arrows: the encoder turns the servo in both directions
    display.drawTriangle(x - 8, 31, x - 4, 27, x - 4, 35);
    display.drawTriangle(x + totalW + 8, 31, x + totalW + 4, 27, x + totalW + 4, 35);

    // Gauge 0..180 degrees
    const int gaugeX = 4, gaugeW = 119, axisY = 46;
    int inX  = gaugeX + (limIn  * gaugeW) / 180;
    int outX = gaugeX + (limOut * gaugeW) / 180;
    int posX = gaugeX + (pos    * gaugeW) / 180;

    display.drawHLine(gaugeX, axisY, gaugeW + 1);
    display.drawVLine(inX,  axisY - 3, 7);
    display.drawVLine(outX, axisY - 3, 7);
    display.drawBox(posX - 1, axisY - 5, 3, 9);   // current position cursor

    // Limit labels, kept inside the screen
    char label[12];
    int labelW;

    snprintf(label, sizeof(label), "IN %d", limIn);
    labelW = display.getStrWidth(label);
    int labelX = inX - labelW / 2;
    if (labelX < 0) labelX = 0;
    display.drawStr(labelX, 56, label);

    snprintf(label, sizeof(label), "OUT %d", limOut);
    labelW = display.getStrWidth(label);
    labelX = outX - labelW / 2;
    if (labelX > 128 - labelW) labelX = 128 - labelW;
    display.drawStr(labelX, 56, label);
}

void screenInfoUpdateMenuContent(const MenuContent& content) {
    display.clearBuffer();
    display.setFontMode(1);
    display.setDrawColor(1);

    // Title, optional note on the right, and a 2 px separator
    // (a 1 px line could fall exactly on a missing pixel row)
    display.setFont(u8g2_font_6x10_tr);
    display.drawStr(2, 9, content.title);

    if (content.note[0] != '\0') {
        display.setFont(u8g2_font_4x6_tr);
        int noteW = display.getStrWidth(content.note);
        int noteX = 126 - noteW;
        if (content.noteInverted) {
            display.drawBox(noteX - 2, 3, noteW + 4, 8);
            display.setDrawColor(0);
            display.drawStr(noteX, 9, content.note);
            display.setDrawColor(1);
        } else {
            display.drawStr(noteX, 9, content.note);
        }
    }
    display.drawBox(0, 12, 128, 2);

    // Text rows
    display.setFont(u8g2_font_5x7_tr);
    for (int i = 0; i < content.lineCount; i++) {
        int y = MENU_FIRST_ROW_Y + i * MENU_ROW_STEP;
        MenuLineStyle style = content.styles[i];
        bool highlighted = (style == MenuLineStyle::HIGHLIGHT || style == MenuLineStyle::BAR_HIGHLIGHT);
        bool isBar       = (style == MenuLineStyle::BAR       || style == MenuLineStyle::BAR_HIGHLIGHT);

        if (highlighted) {
            display.setDrawColor(1);
            display.drawBox(0, y - 7, 128, 9);
        }
        display.setDrawColor(highlighted ? 0 : 1);

        if (isBar) {
            _drawBarRow(y, content.lines[i], content.barLevels[i]);
        } else if (style == MenuLineStyle::VALUE) {
            display.drawStr(2, y, content.lines[i]);
            display.drawStr(126 - display.getStrWidth(content.values[i]), y, content.values[i]);
        } else {
            display.drawStr(2, y, content.lines[i]);
        }
    }
    display.setDrawColor(1);

    // Optional graphic
    switch (content.chart) {
        case MenuChart::DAYS:        _drawDayChart(content);   break;
        case MenuChart::HOURS:       _drawHourChart(content);  break;
        case MenuChart::SERVO_GAUGE: _drawServoGauge(content); break;
        default: break;
    }

    // Footer: page indicator or hint
    if (content.pageCount > 1) {
        _drawPageIndicator(content.page, content.pageCount);
    } else if (content.hint != nullptr) {
        display.setFont(u8g2_font_4x6_tr);
        display.drawStr(2, 63, content.hint);
    }

    display.sendBuffer();
}


void screenInfoUpdate() {
    display.clearBuffer();
    _drawContent();
    display.sendBuffer();
}

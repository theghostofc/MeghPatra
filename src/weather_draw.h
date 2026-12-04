#pragma once
// ─── Weather screen, 800x600 landscape, pure black on white ──────────────────
//
//   y   0.. 49  header bar: date (left), IP address (right), white on black
//   y  55..290  left: current conditions | right: next 8 hours
//   y 295..599  next 7 days
//
// Fonts are the display's built-in ones: SIZE32 glyphs are 16x32, SIZE48 24x48.

#include <math.h>
#include "wepdl/wepdl.h"
#include "config.h"
#include "weather_data.h"
#include "icons.h"

extern wepdl* EPD;

static const int SCR_W       = 800;

static const int HDR_H       = 50;

static const int MID_Y0      = 55;
static const int MID_Y1      = 290;
static const int CUR_X1      = 299;   // divider between current and hourly

static const int HR_X0       = 300;
static const int HR_COL_W    = 62;    // 8 x 62 = 496
static const int HR_Y_HOUR   = 58;    // "17h"
static const int HR_Y_ICON   = 108;   // icon centre
static const int HR_ICON_R   = 22;
static const int HR_Y_TEMP   = 140;
static const int HR_Y_RAIN   = 180;   // "45%"
static const int HR_Y_WIND_A = 230;   // arrow centre
static const int HR_Y_WIND_T = 250;   // wind speed

static const int DAY_Y0      = 295;
static const int DAY_COL_W   = 114;   // 7 x 114 = 798
static const int DAY_Y_NAME  = 300;
static const int DAY_Y_ICON  = 364;   // icon centre
static const int DAY_ICON_R  = 26;
static const int DAY_Y_MAX   = 398;
static const int DAY_Y_MIN   = 436;
static const int DAY_Y_RAIN  = 484;
static const int DAY_Y_WIND  = 532;

static const int CUR_ICON_X  = 250;
static const int CUR_ICON_Y  = 100;
static const int CUR_ICON_R  = 44;

// ─── Text helpers ────────────────────────────────────────────────────────────

static const int BOLD_PX = MEGHPATRA_BOLD_TEXT ? 1 : 0;

static void text(int x, int y, const char* s) {
    EPD->displayText(x, y, s);
#if MEGHPATRA_BOLD_TEXT
    EPD->displayText(x + 1, y, s);
#endif
}

static int textW(const char* s, int fontW) { return (int)strlen(s) * fontW + BOLD_PX; }

static void textCentered(int cx, int y, const char* s, int fontW) {
    text(cx - textW(s, fontW) / 2, y, s);
}

// Temperature as text: whole degrees, or one decimal. Never prints "-0".
static void fmtTemp(char* buf, size_t n, float t, bool oneDecimal) {
    if (oneDecimal) {
        float v = roundf(t * 10.0f) / 10.0f;
        if (v == 0.0f) v = 0.0f;
        snprintf(buf, n, "%.1f", v);
    } else {
        long v = lroundf(t);
        snprintf(buf, n, "%ld", v);
    }
}

// Degree sign drawn as a ring (the built-in font has none)
static int degR(int fontW) { return fontW / 4; }

static int tempW(const char* num, int fontW, bool unit) {
    int R = degR(fontW);
    return textW(num, fontW) + 2 + 2 * R + 2 + (unit ? fontW : 0);
}

// Draw "21.5°C" with its left edge at x; returns the x just after it.
static int drawTemp(int x, int y, float t, int fontW, bool oneDecimal = false, bool unit = true) {
    char num[12];
    fmtTemp(num, sizeof(num), t, oneDecimal);
    text(x, y, num);
    int R  = degR(fontW);
    int cx = x + textW(num, fontW) + 2 + R;
    ring(cx, y + R + 4, R, max(2, R / 2));
    int end = cx + R + 2;
    if (unit) {
        char u[2] = { cfg.tempUnit, 0 };
        text(end, y, u);
        end += fontW;
    }
    return end;
}

static void drawTempCentered(int cx, int y, float t, int fontW, bool unit) {
    char num[12];
    fmtTemp(num, sizeof(num), t, false);
    drawTemp(cx - tempW(num, fontW, unit) / 2, y, t, fontW, false, unit);
}

// Small solid raindrop (circle + point), about 12x16 px, top-left at (x, y)
static void dropGlyph(int x, int y) {
    ink();
    EPD->drawTriangle(x + 6, y, x + 1, y + 10, x + 11, y + 10, true);
    disc(x + 6, y + 11, 5);
}

// ─── Sections ────────────────────────────────────────────────────────────────

static void drawHeader(const char* ipText) {
    ink();
    EPD->drawRectangle(0, 0, SCR_W - 1, HDR_H - 1, true);
    EPD->setColor(WHITE, BLACK);
    EPD->setFont(SIZE32);
    text(10, 9, W.curDate);
    if (ipText) text(SCR_W - 10 - textW(ipText, 16), 9, ipText);
    ink();
}

static void drawCurrent() {
    ink();
    char buf[32];

    drawWeatherIcon(CUR_ICON_X, CUR_ICON_Y, CUR_ICON_R, W.curCode, isNightHour(W.curHour));

    EPD->setFont(SIZE48);
    drawTemp(10, 60, W.curTemp, 24, true);

    EPD->setFont(SIZE32);
    text(10, 150, "Feels");
    drawTemp(10 + 6 * 16, 150, W.curFeels, 16);

    snprintf(buf, sizeof(buf), "Humid %d%%", W.curHum);
    text(10, 185, buf);

    snprintf(buf, sizeof(buf), "UV    %.0f", W.curUV);
    text(10, 220, buf);

    // Wind: arrow + speed, right of the UV line
    drawWindArrow(160, 236, 13, W.curWindDir);
    snprintf(buf, sizeof(buf), "%ldkm/h", lroundf(W.curWindSpd));   // fits up to 999
    text(182, 220, buf);

    // Sunrise - sunset, with a small sun
    sunShape(22, 271, 12);
    snprintf(buf, sizeof(buf), "%s-%s", W.curSunrise, W.curSunset);
    text(42, 255, buf);

    EPD->drawLine(CUR_X1, MID_Y0, CUR_X1, MID_Y1, 2);
}

static void drawHourly() {
    ink();
    EPD->setFont(SIZE32);
    char buf[16];
    for (int i = 0; i < HOUR_COLS; i++) {
        int lx = HR_X0 + i * HR_COL_W;
        int cx = lx + HR_COL_W / 2;
        int hr = W.hHour[i];

        snprintf(buf, sizeof(buf), "%02dh", hr);
        textCentered(cx, HR_Y_HOUR, buf, 16);

        drawWeatherIcon(cx, HR_Y_ICON, HR_ICON_R, W.hCode[i], isNightHour(hr));

        drawTempCentered(cx, HR_Y_TEMP, W.hTemp[i], 16, false);   // no unit: columns are narrow

        // "100%" is wider than a column, so 100 is shown without the % sign
        if (W.hPrecip[i] >= 100) snprintf(buf, sizeof(buf), "100");
        else                     snprintf(buf, sizeof(buf), "%d%%", W.hPrecip[i]);
        textCentered(cx, HR_Y_RAIN, buf, 16);

        drawWindArrow(cx, HR_Y_WIND_A, 10, W.hWindDir[i]);
        snprintf(buf, sizeof(buf), "%ld", lroundf(W.hWindSpd[i]));
        textCentered(cx, HR_Y_WIND_T, buf, 16);

        if (i < HOUR_COLS - 1)
            EPD->drawLine(lx + HR_COL_W, MID_Y0, lx + HR_COL_W, MID_Y1, 2);
    }
}

static void drawDaily() {
    ink();
    EPD->drawLine(0, DAY_Y0 - 2, SCR_W - 1, DAY_Y0 - 2, 3);
    EPD->setFont(SIZE32);
    char buf[16];

    for (int i = 0; i < DAY_COLS; i++) {
        int cx = i * DAY_COL_W + DAY_COL_W / 2;
        ink();

        textCentered(cx, DAY_Y_NAME, W.dName[i], 16);

        drawWeatherIcon(cx, DAY_Y_ICON, DAY_ICON_R, W.dCode[i], false);   // daily = day icons

        drawTempCentered(cx, DAY_Y_MAX, W.dMax[i], 16, true);
        drawTempCentered(cx, DAY_Y_MIN, W.dMin[i], 16, true);

        // Rain chance: drop glyph + "45%"
        snprintf(buf, sizeof(buf), "%d%%", W.dPrecip[i]);
        int w = 12 + 4 + textW(buf, 16);
        int x = cx - w / 2;
        dropGlyph(x, DAY_Y_RAIN + 8);
        text(x + 16, DAY_Y_RAIN, buf);

        snprintf(buf, sizeof(buf), "%ldkm/h", lroundf(W.dWindMax[i]));
        textCentered(cx, DAY_Y_WIND, buf, 16);

        if (i < DAY_COLS - 1)
            EPD->drawLine((i + 1) * DAY_COL_W, DAY_Y0, (i + 1) * DAY_COL_W, 595, 2);
    }
}

static void weatherDraw(const char* ipText = nullptr) {
    EPD->wakeUp();
    EPD->setColor(BLACK, WHITE);
    EPD->clearScreen();
    drawHeader(ipText);
    ESP.wdtFeed();
    drawCurrent();
    ESP.wdtFeed();
    drawHourly();
    ESP.wdtFeed();
    drawDaily();
    ESP.wdtFeed();
    EPD->updateScreen();
    EPD->goSleep();
}

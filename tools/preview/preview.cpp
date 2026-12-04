// Desktop preview: runs MeghPatra's real drawing code against sample weather and
// writes the display's UART command stream to stdout.
//
//   ./preview screen > screen.bin     full weather screen
//   ./preview icons  > icons.bin      sheet with every weather icon
//
// See build.sh, which also renders the PNGs.
#include "Arduino.h"
#include "../../src/config.h"
#include "../../src/weather_draw.h"

MockSerial Serial;
MockESP    ESP;
wepdl*     EPD = nullptr;

static void sampleWeather() {
    cfg.tempUnit = 'C';
    strcpy(W.curDate, "Thursday  3 Dec 2026");
    strcpy(W.curSunrise, "07:58");
    strcpy(W.curSunset,  "15:54");
    W.curHour = 15;  W.curTemp = 6.3f;  W.curFeels = 2.8f;  W.curHum = 87;
    W.curWindSpd = 14; W.curWindDir = 225; W.curCode = 2; W.curUV = 1;

    const int   hCode[] = { 3, 51, 61, 80, 71, 45, 0, 2 };
    const float hTemp[] = { 6.3f, 5.9f, 5.2f, 4.1f, 0.4f, -0.4f, -2.6f, -3.2f };
    const int   hRain[] = { 10, 35, 70, 55, 40, 5, 0, 0 };
    const int   hWind[] = { 14, 12, 18, 22, 9, 4, 3, 6 };
    const int   hDir[]  = { 225, 240, 270, 300, 320, 0, 45, 90 };
    for (int i = 0; i < HOUR_COLS; i++) {
        W.hHour[i] = 16 + i;  W.hCode[i] = hCode[i];  W.hTemp[i] = hTemp[i];
        W.hPrecip[i] = hRain[i];  W.hWindSpd[i] = hWind[i];  W.hWindDir[i] = hDir[i];
    }

    const char* dName[] = { "Thu", "Fri", "Sat", "Sun", "Mon", "Tue", "Wed" };
    const int   dCode[] = { 3, 63, 73, 95, 45, 1, 85 };
    const float dMax[]  = { 7, 9, 2, 11, 5, 8, 1 };
    const float dMin[]  = { 2, 4, -3, 6, -1, -2, -6 };
    const int   dRain[] = { 40, 90, 75, 80, 10, 0, 65 };
    const int   dWind[] = { 18, 32, 25, 45, 8, 12, 20 };
    for (int i = 0; i < DAY_COLS; i++) {
        strcpy(W.dName[i], dName[i]);  W.dCode[i] = dCode[i];  W.dMax[i] = dMax[i];
        W.dMin[i] = dMin[i];  W.dPrecip[i] = dRain[i];  W.dWindMax[i] = dWind[i];
    }
}

struct IconRow { int code; bool night; const char* label; };

static void iconSheet() {
    static const IconRow rows[] = {
        { 0, false, "0 clear"     }, { 0, true,  "0 night"    }, { 1, false, "1 mostly"   },
        { 2, false, "2 partly"    }, { 2, true,  "2 night"    }, { 3, false, "3 overcst" },
        { 45, false, "45 fog"     }, { 51, false, "51 drizl"}, { 56, false, "56 frz dz"},
        { 61, false, "61 rain"    }, { 65, false, "65 heavy"  }, { 66, false, "66 frz rn"},
        { 71, false, "71 snow"    }, { 80, false, "80 shower" }, { 80, true,  "80 night"  },
        { 82, false, "82 heavy" }, { 85, false, "85 snow"}, { 95, false, "95 storm"  },
        { 96, false, "96 hail"    }, { -1, false, "other"  },
    };
    EPD->wakeUp();
    EPD->setColor(BLACK, WHITE);
    EPD->clearScreen();
    EPD->setFont(SIZE32);
    const int n = sizeof(rows) / sizeof(rows[0]);
    const int cols = 5, cellW = 160, cellH = 150;
    for (int i = 0; i < n; i++) {
        int x = (i % cols) * cellW, y = (i / cols) * cellH;
        drawWeatherIcon(x + 40,  y + 50, 30, rows[i].code, rows[i].night);   // daily-ish size
        drawWeatherIcon(x + 114, y + 56, 22, rows[i].code, rows[i].night);   // hourly size
        ink();
        text(x + 6, y + 104, rows[i].label);
    }
    EPD->updateScreen();
}

int main(int argc, char** argv) {
    const char* mode = argc > 1 ? argv[1] : "screen";
    EPD = new wepdl(0, 0, 0, 0);
    EPD->initialize();
    if (!strcmp(mode, "icons")) iconSheet();
    else { sampleWeather(); weatherDraw("192.168.1.42"); }
    return 0;
}

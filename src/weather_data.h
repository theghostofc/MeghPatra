#pragma once
// Weather values shared by the fetcher (weather_fetch.h) and the renderer (weather_draw.h).

static const int HOUR_COLS = 8;
static const int DAY_COLS  = 7;

struct WeatherData {
    // Now
    int   curHour;
    float curTemp, curFeels;
    int   curHum;
    float curWindSpd;
    int   curWindDir;
    int   curCode;            // WMO weather code
    float curUV;
    char  curTime[17];        // "YYYY-MM-DDTHH:MM" (local time of the location)
    char  curDate[28];        // "Thursday  3 Dec 2026"
    char  curSunrise[6];      // "HH:MM"
    char  curSunset[6];

    // Next HOUR_COLS hours
    int   hHour[HOUR_COLS];
    float hTemp[HOUR_COLS], hFeel[HOUR_COLS], hWindSpd[HOUR_COLS];
    int   hPrecip[HOUR_COLS], hHum[HOUR_COLS], hWindDir[HOUR_COLS], hCode[HOUR_COLS];

    // Next DAY_COLS days (today first)
    char  dName[DAY_COLS][4];
    int   dCode[DAY_COLS], dPrecip[DAY_COLS];
    float dMax[DAY_COLS], dMin[DAY_COLS], dWindMax[DAY_COLS];
};

static WeatherData W;

// ─── Date helpers ────────────────────────────────────────────────────────────
static int zellerH(int y, int m, int D) {
    if (m < 3) { m += 12; y--; }
    int k = y % 100, j = y / 100;
    return (D + (13*(m+1))/5 + k + k/4 + j/4 + 5*j) % 7;
}
static const char* DOW3[]     = {"Sat","Sun","Mon","Tue","Wed","Thu","Fri"};
static const char* DOW_FULL[] = {"Saturday","Sunday","Monday","Tuesday","Wednesday","Thursday","Friday"};
static const char* MON3[]     = {"","Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};

// "YYYY-MM-DD..." → "Mon"
static const char* dayName3(const char* d) {
    int y = (int)strtol(d, nullptr, 10);
    int m = (int)strtol(d + 5, nullptr, 10);
    int D = (int)strtol(d + 8, nullptr, 10);
    return DOW3[zellerH(y, m, D) % 7];
}
static const char* dayNameFull(int y, int m, int D) {
    return DOW_FULL[zellerH(y, m, D) % 7];
}

// "HH:MM" → minutes after midnight, or -1
static int hhmmToMinutes(const char* s) {
    if (!s || strlen(s) < 5) return -1;
    return ((s[0]-'0')*10 + (s[1]-'0')) * 60 + ((s[3]-'0')*10 + (s[4]-'0'));
}

// Night = before today's sunrise or after today's sunset
static bool isNightHour(int hour) {
    int h  = hour * 60;
    int sr = hhmmToMinutes(W.curSunrise);
    int ss = hhmmToMinutes(W.curSunset);
    if (sr < 0 || ss < 0) return (hour < 6 || hour >= 20);
    return h < sr || h >= ss;
}

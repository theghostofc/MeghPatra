#pragma once
// ─── Weather data from Open-Meteo (https://open-meteo.com, free, no API key) ──
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "config.h"
#include "weather_data.h"

// ─── HTTP helpers (shared across fetches) ────────────────────────────────────
static WiFiClientSecure* g_wifiClient = nullptr;
static HTTPClient*       g_http       = nullptr;

static int beginGet(const String& url) {
    if (g_wifiClient) { delete g_wifiClient; g_wifiClient = nullptr; }
    if (g_http)       { delete g_http;       g_http       = nullptr; }
    g_wifiClient = new WiFiClientSecure();
    g_wifiClient->setInsecure();
    g_wifiClient->setBufferSizes(4096, 512);
    g_http = new HTTPClient();
    g_http->begin(*g_wifiClient, url);
    g_http->setTimeout(20000);
    g_http->addHeader("Accept-Encoding", "identity");
    return g_http->GET();
}

static void endGet() {
    if (g_http)       { g_http->end();       delete g_http;       g_http       = nullptr; }
    if (g_wifiClient) {                       delete g_wifiClient; g_wifiClient = nullptr; }
}

// Read HTTP response into caller-supplied buffer, handling chunked encoding.
static int readResponse(char* buf, int bufSize) {
    WiFiClient* stream = g_http->getStreamPtr();
    int contentLen = g_http->getSize();
    int total = 0;
    unsigned long deadline = millis() + 20000UL;
    while (millis() < deadline && total < bufSize - 1) {
        if (!stream->available()) {
            if (!stream->connected()) break;
            delay(50);
            continue;
        }
        int chunk = stream->available();
        if (chunk > bufSize - 1 - total) chunk = bufSize - 1 - total;
        int got = stream->readBytes(buf + total, chunk);
        total += got;
        if (contentLen > 0 && total >= contentLen) break;
    }
    buf[total] = '\0';

    // Strip HTTP chunked-encoding framing in place
    if (contentLen < 0 && total > 0) {
        char* src = buf;
        char* dst = buf;
        while (*src) {
            char* crlf = strstr(src, "\r\n");
            if (!crlf) break;
            long chunkSz = strtol(src, nullptr, 16);
            if (chunkSz == 0) break;
            src = crlf + 2;
            memmove(dst, src, chunkSz);
            dst += chunkSz;
            src += chunkSz + 2;
        }
        *dst = '\0';
        total = dst - buf;
    }
    return total > 0 ? total : -1;
}

// ─── Fetch: current conditions, the next hours, today's sunrise/sunset ──────
static bool fetchCurrentAndHourly() {
    const char* unit = (cfg.tempUnit == 'F') ? "fahrenheit" : "celsius";
    // forecast_hours makes the hourly series start at the current hour, so the
    // next HOUR_COLS hours are always available, even late in the evening.
    String url =
        "https://api.open-meteo.com/v1/forecast"
        "?latitude="  + String(cfg.latitude,  4) +
        "&longitude=" + String(cfg.longitude, 4) +
        "&current=temperature_2m,apparent_temperature,relative_humidity_2m"
            ",wind_speed_10m,wind_direction_10m,weathercode,uv_index"
        "&hourly=temperature_2m,apparent_temperature,precipitation_probability"
            ",relative_humidity_2m,wind_speed_10m,wind_direction_10m,weathercode"
        "&forecast_hours=" + String(HOUR_COLS + 2) +
        "&daily=sunrise,sunset"
        "&forecast_days=1"
        "&temperature_unit=" + unit +
        "&timezone=auto";

    if (beginGet(url) != 200) { endGet(); return false; }
    static char buf[5120];
    int len = readResponse(buf, sizeof(buf));
    endGet();
    if (len < 0) return false;

    JsonDocument filter;
    filter["current"]["time"] = true;
    filter["current"]["temperature_2m"] = true;
    filter["current"]["apparent_temperature"] = true;
    filter["current"]["relative_humidity_2m"] = true;
    filter["current"]["wind_speed_10m"] = true;
    filter["current"]["wind_direction_10m"] = true;
    filter["current"]["weathercode"] = true;
    filter["current"]["uv_index"] = true;
    filter["hourly"]["time"] = true;
    filter["hourly"]["temperature_2m"] = true;
    filter["hourly"]["apparent_temperature"] = true;
    filter["hourly"]["precipitation_probability"] = true;
    filter["hourly"]["relative_humidity_2m"] = true;
    filter["hourly"]["wind_speed_10m"] = true;
    filter["hourly"]["wind_direction_10m"] = true;
    filter["hourly"]["weathercode"] = true;
    filter["daily"]["sunrise"] = true;
    filter["daily"]["sunset"] = true;

    JsonDocument doc;
    if (deserializeJson(doc, buf, DeserializationOption::Filter(filter))) return false;

    JsonObject cur = doc["current"];
    W.curTemp    = cur["temperature_2m"].as<float>();
    W.curFeels   = cur["apparent_temperature"].as<float>();
    W.curHum     = cur["relative_humidity_2m"].as<int>();
    W.curWindSpd = cur["wind_speed_10m"].as<float>();
    W.curWindDir = cur["wind_direction_10m"].as<int>();
    W.curCode    = cur["weathercode"].as<int>();
    W.curUV      = cur["uv_index"].as<float>();

    const char* ct = cur["time"].as<const char*>();
    W.curHour = 0;
    W.curTime[0] = '\0';
    if (ct && strlen(ct) >= 13) {
        strncpy(W.curTime, ct, sizeof(W.curTime) - 1);
        W.curTime[sizeof(W.curTime) - 1] = '\0';
        int yr = (int)strtol(ct, nullptr, 10);
        int mo = (int)strtol(ct + 5, nullptr, 10);
        int dy = (int)strtol(ct + 8, nullptr, 10);
        W.curHour = (int)strtol(ct + 11, nullptr, 10);
        if (mo < 1 || mo > 12) mo = 1;
        snprintf(W.curDate, sizeof(W.curDate), "%s  %d %s %d",
                 dayNameFull(yr, mo, dy), dy, MON3[mo], yr);
    }

    JsonArray hTm  = doc["hourly"]["time"];
    JsonArray hTmp = doc["hourly"]["temperature_2m"];
    JsonArray hFl  = doc["hourly"]["apparent_temperature"];
    JsonArray hPrc = doc["hourly"]["precipitation_probability"];
    JsonArray hHm  = doc["hourly"]["relative_humidity_2m"];
    JsonArray hWsp = doc["hourly"]["wind_speed_10m"];
    JsonArray hWdr = doc["hourly"]["wind_direction_10m"];
    JsonArray hCd  = doc["hourly"]["weathercode"];

    // First hour strictly after "now" (ISO timestamps compare as strings)
    int n = (int)hTm.size();
    int start = -1;
    for (int i = 0; i < n; i++) {
        const char* t = hTm[i].as<const char*>();
        if (t && strcmp(t, W.curTime) > 0) { start = i; break; }
    }
    if (start < 0 || start + HOUR_COLS > n) start = (n > HOUR_COLS) ? 1 : 0;

    for (int i = 0; i < HOUR_COLS; i++) {
        int idx = start + i;
        const char* t = hTm[idx].as<const char*>();
        W.hHour[i]    = (t && strlen(t) >= 13) ? (int)strtol(t + 11, nullptr, 10)
                                               : (W.curHour + 1 + i) % 24;
        W.hTemp[i]    = hTmp[idx].as<float>();
        W.hFeel[i]    = hFl[idx].as<float>();
        W.hPrecip[i]  = hPrc[idx].as<int>();
        W.hHum[i]     = hHm[idx].as<int>();
        W.hWindSpd[i] = hWsp[idx].as<float>();
        W.hWindDir[i] = hWdr[idx].as<int>();
        W.hCode[i]    = hCd[idx].as<int>();
    }

    const char* sr = doc["daily"]["sunrise"][0].as<const char*>();
    const char* ss = doc["daily"]["sunset"][0].as<const char*>();
    if (sr && strlen(sr) >= 16) { memcpy(W.curSunrise, sr + 11, 5); W.curSunrise[5] = '\0'; }
    if (ss && strlen(ss) >= 16) { memcpy(W.curSunset,  ss + 11, 5); W.curSunset[5]  = '\0'; }
    return true;
}

// ─── Fetch: 7-day daily forecast ─────────────────────────────────────────────
static bool fetchDailyForecast() {
    const char* unit = (cfg.tempUnit == 'F') ? "fahrenheit" : "celsius";
    String url =
        "https://api.open-meteo.com/v1/forecast"
        "?latitude="  + String(cfg.latitude,  4) +
        "&longitude=" + String(cfg.longitude, 4) +
        "&daily=weathercode,temperature_2m_max,temperature_2m_min"
            ",precipitation_probability_max,wind_speed_10m_max"
        "&forecast_days=" + String(DAY_COLS) +
        "&temperature_unit=" + unit +
        "&timezone=auto";

    if (beginGet(url) != 200) { endGet(); return false; }
    static char buf[2048];
    int len = readResponse(buf, sizeof(buf));
    endGet();
    if (len < 0) return false;

    JsonDocument filter;
    filter["daily"]["time"] = true;
    filter["daily"]["weathercode"] = true;
    filter["daily"]["temperature_2m_max"] = true;
    filter["daily"]["temperature_2m_min"] = true;
    filter["daily"]["precipitation_probability_max"] = true;
    filter["daily"]["wind_speed_10m_max"] = true;

    JsonDocument doc;
    if (deserializeJson(doc, buf, DeserializationOption::Filter(filter))) return false;

    JsonArray dTm = doc["daily"]["time"];
    JsonArray dCd = doc["daily"]["weathercode"];
    JsonArray dMx = doc["daily"]["temperature_2m_max"];
    JsonArray dMn = doc["daily"]["temperature_2m_min"];
    JsonArray dPr = doc["daily"]["precipitation_probability_max"];
    JsonArray dWd = doc["daily"]["wind_speed_10m_max"];

    for (int i = 0; i < DAY_COLS; i++) {
        const char* dt = dTm[i].as<const char*>();
        strncpy(W.dName[i], dt ? dayName3(dt) : "?", 3);
        W.dName[i][3] = '\0';
        W.dCode[i]    = dCd[i].as<int>();
        W.dMax[i]     = dMx[i].as<float>();
        W.dMin[i]     = dMn[i].as<float>();
        W.dPrecip[i]  = dPr[i].as<int>();
        W.dWindMax[i] = dWd[i].as<float>();
    }
    return true;
}

static bool weatherFetch() {
    bool ok1 = fetchCurrentAndHourly();
    delay(1000);
    ESP.wdtFeed();
    bool ok2 = fetchDailyForecast();
    return ok1 && ok2;
}

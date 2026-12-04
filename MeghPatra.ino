// =====================================================================================================================
//    MeghPatra — e-paper weather station
//    NodeMCU v3 (ESP8266) + Waveshare 4.3" UART e-paper (800x600)
//
//    Wiring:
//      NodeMCU TX (GPIO1)  → display DIN
//      NodeMCU D6 (GPIO12) → display WAKE_UP
//      NodeMCU D5 (GPIO14) → display RST
//      GND → GND, 3.3V → VCC
//
//    Notes:
//      - The display is driven over Serial (UART0), so the Serial Monitor is NOT available.
//      - Disconnect display DIN from TX before every firmware upload, then reconnect.
//      - Weather data: Open-Meteo (https://open-meteo.com), no API key needed.
//
//    License: MIT, except src/wepdl/ (GPL-3.0). See README.md.
// =====================================================================================================================

#include "src/wepdl/wepdl.h"
#include "src/config.h"
#include "src/weather_fetch.h"
#include "src/weather_draw.h"
#include "src/portal.h"
#include "src/portal_ap.h"
#include <ESP8266WiFi.h>

#define WAKEUP_PIN D6
#define RESET_PIN  D5

const unsigned long UPDATE_INTERVAL     = 30UL * 60UL * 1000UL;   // 30 min on success
const unsigned long RETRY_START         = 30UL * 1000UL;          // 30 s first retry
const unsigned long RETRY_MAX           = UPDATE_INTERVAL;        // cap at normal interval
static unsigned long g_lastUpdate       = 0;
static unsigned long g_nextInterval     = UPDATE_INTERVAL;        // time until next attempt

wepdl* EPD = new wepdl(0, 0, WAKEUP_PIN, RESET_PIN);

// ─── WiFi ────────────────────────────────────────────────────────────────────
static bool connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(cfg.ssid, cfg.password);
    for (int i = 0; i < 60 && WiFi.status() != WL_CONNECTED; i++) delay(500);
    return WiFi.status() == WL_CONNECTED;
}

// ─── Display: init sequence run once per boot ────────────────────────────────
static void displayInit() {
    EPD->initialize();
    EPD->wakeUp();
    EPD->reset();
    EPD->setMemory(MICROSD);
    EPD->rotateScreen(HORIZONTAL);
}

// ─── Status screen (boot / errors) ───────────────────────────────────────────
static void showStatus(const char* line1, const char* line2 = nullptr) {
    EPD->wakeUp();
    EPD->setColor(BLACK, WHITE);
    EPD->clearScreen();
    EPD->setFont(SIZE48);
    text(20, 40, line1);
    if (line2) {
        EPD->setFont(SIZE32);
        text(20, 120, line2);
    }
    EPD->updateScreen();
    EPD->goSleep();
}

// ─── Setup ───────────────────────────────────────────────────────────────────
void setup() {
    cfgLoad();
    displayInit();

    // No WiFi configured → AP config portal
    if (!cfgHasWiFi()) {
        apPortalStart(0);
        return;
    }

    showStatus("Connecting WiFi...", cfg.ssid);

    // Try WiFi up to 3 times; fall back to the AP config portal on failure
    bool connected = false;
    for (int attempt = 1; attempt <= 3; attempt++) {
        if (connectWiFi()) { connected = true; break; }
        delay(2000);
    }
    if (!connected) {
        showStatus("WiFi failed", "Config portal starting...");
        delay(2000);
        apPortalStart(0);
        return;
    }

    showStatus("Fetching weather...", WiFi.localIP().toString().c_str());

    if (weatherFetch()) {
        weatherDraw(WiFi.localIP().toString().c_str());
        g_nextInterval = UPDATE_INTERVAL;
    } else {
        showStatus("Fetch failed", "Retrying in 30 s");
        g_nextInterval = RETRY_START;
    }

    portalLanStart();
    g_lastUpdate = millis();
}

// ─── Loop ────────────────────────────────────────────────────────────────────
void loop() {
    portalTick();

    // Reconnect WiFi if dropped
    if (WiFi.status() != WL_CONNECTED) {
        WiFi.reconnect();
        delay(1000);
    }

    // Scheduled refresh — g_nextInterval backs off on failures
    if (millis() - g_lastUpdate >= g_nextInterval) {
        g_lastUpdate = millis();
        portalLanStop();            // free heap for TLS
        if (weatherFetch()) {
            weatherDraw(WiFi.localIP().toString().c_str());
            g_nextInterval = UPDATE_INTERVAL;
        } else {
            // Exponential backoff: double each failure, cap at UPDATE_INTERVAL
            g_nextInterval = min(g_nextInterval * 2, RETRY_MAX);
        }
        portalLanStart();
    }

    delay(10);
}

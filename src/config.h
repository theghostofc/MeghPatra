#pragma once
#include <EEPROM.h>

// ─── Build options ────────────────────────────────────────────────────────────
// Draw every string twice, 1 px apart, for heavier strokes. The panel's built-in
// font is thin; set to 0 if your module renders text with an opaque background
// and you see no difference.
#ifndef MEGHPATRA_BOLD_TEXT
#define MEGHPATRA_BOLD_TEXT 1
#endif

// ─── Stored settings (EEPROM) ─────────────────────────────────────────────────
// Bump CFG_MAGIC whenever the struct layout changes so old EEPROM is ignored.
#define CFG_MAGIC  0xA8
#define CFG_ADDR   0

struct WeatherConfig {
    uint8_t magic;
    char    ssid[33];
    char    password[65];
    char    adminUser[17];
    char    adminPassword[33];
    float   latitude;
    float   longitude;
    char    tempUnit;          // 'C' or 'F'
};

static WeatherConfig cfg;

static void cfgLoad() {
    EEPROM.begin(sizeof(WeatherConfig) + 8);
    EEPROM.get(CFG_ADDR, cfg);
    if (cfg.magic != CFG_MAGIC) {
        memset(&cfg, 0, sizeof(cfg));
        cfg.magic = CFG_MAGIC;
        strncpy(cfg.adminUser,     "admin", sizeof(cfg.adminUser) - 1);
        strncpy(cfg.adminPassword, "admin", sizeof(cfg.adminPassword) - 1);
        cfg.latitude  = 52.5200f;      // Berlin; change in the web portal
        cfg.longitude = 13.4050f;
        cfg.tempUnit  = 'C';
        EEPROM.put(CFG_ADDR, cfg);
        EEPROM.commit();
    }
    // Older EEPROM images may hold a random byte here
    if (cfg.tempUnit != 'C' && cfg.tempUnit != 'F') cfg.tempUnit = 'C';
    // Make sure every string is terminated, whatever was stored
    cfg.ssid[sizeof(cfg.ssid) - 1]                   = '\0';
    cfg.password[sizeof(cfg.password) - 1]           = '\0';
    cfg.adminUser[sizeof(cfg.adminUser) - 1]         = '\0';
    cfg.adminPassword[sizeof(cfg.adminPassword) - 1] = '\0';
}

static void cfgSave() {
    cfg.magic = CFG_MAGIC;
    EEPROM.put(CFG_ADDR, cfg);
    EEPROM.commit();
}

static bool cfgHasWiFi() {
    return cfg.ssid[0] != '\0';
}

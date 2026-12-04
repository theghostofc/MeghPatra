#pragma once
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>
#include "config.h"
#include "portal.h"
#include "qr_render.h"
#include "weather_draw.h"   // text() helper

// ─── Generate random 8-char alphanumeric AP password ─────────────────────────
static void apRandomPassword(char* out) {
    static const char charset[] = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";
    randomSeed(ESP.getCycleCount() ^ micros());
    for (int i = 0; i < 8; i++) out[i] = charset[random(0, sizeof(charset) - 1)];
    out[8] = '\0';
}

// ─── Build AP SSID from last 4 hex of MAC ────────────────────────────────────
static void apBuildSsid(char* out) {
    uint8_t mac[6];
    WiFi.macAddress(mac);
    snprintf(out, 32, "MeghPatra-%02X%02X", mac[4], mac[5]);
}

// ─── Draw the config screen on e-paper ───────────────────────────────────────
// Layout (800x600 landscape):
//   Header:     "MeghPatra setup"
//   Left side:  instructions + credentials
//   Right side: two QR codes stacked — WiFi join (top) + Admin URL (bottom)
static void apDrawConfigScreen(const char* ssid, const char* apPass, const char* apUrl) {
    // Header
    EPD->wakeUp();
    EPD->setColor(BLACK, WHITE);
    EPD->clearScreen();
    EPD->drawRectangle(0, 0, 799, 60, true);
    EPD->setColor(WHITE, BLACK);
    EPD->setFont(SIZE48);
    text(20, 8, "MeghPatra setup");

    // Left column: text instructions
    EPD->setColor(BLACK, WHITE);
    EPD->setFont(SIZE32);
    text(20, 90,  "1. Scan the QR codes");
    text(20, 130, "   or connect manually:");

    text(20, 190, "WiFi:");
    char line[80];
    snprintf(line, sizeof(line), "  SSID: %s", ssid);
    text(20, 230, line);
    snprintf(line, sizeof(line), "  Pass: %s", apPass);
    text(20, 270, line);

    text(20, 340, "Then open in browser:");
    text(20, 380, apUrl);

    text(20, 450, "Admin login:");
    snprintf(line, sizeof(line), "  User: %s", cfg.adminUser);
    text(20, 490, line);
    snprintf(line, sizeof(line), "  Pass: %s", cfg.adminPassword);
    text(20, 530, line);

    // Right column: two QR codes stacked vertically
    EPD->setFont(SIZE32);
    EPD->setColor(BLACK, WHITE);

    // QR 1 — WiFi join (top)
    char wifiPayload[120];
    snprintf(wifiPayload, sizeof(wifiPayload), "WIFI:T:WPA;S:%s;P:%s;;", ssid, apPass);
    text(520, 80, "Join WiFi");
    qrRender(520, 120, 5, wifiPayload, 4, ECC_MEDIUM);

    // QR 2 — Admin URL (bottom)
    text(520, 340, "Open Portal");
    qrRender(520, 380, 5, apUrl, 3, ECC_MEDIUM);

    EPD->updateScreen();
    EPD->goSleep();
}

// ─── Start AP + captive portal ───────────────────────────────────────────────
// Blocks until user saves (triggers restart) or `timeoutMs` elapses (0 = forever).
static void apPortalStart(unsigned long timeoutMs = 0) {
    char ssid[32];
    char apPass[16];
    apBuildSsid(ssid);
    apRandomPassword(apPass);

    WiFi.disconnect();
    WiFi.mode(WIFI_AP);
    WiFi.softAP(ssid, apPass);
    IPAddress ip = WiFi.softAPIP();

    char apUrl[32];
    snprintf(apUrl, sizeof(apUrl), "http://%s/", ip.toString().c_str());

    // Captive portal DNS — redirect all lookups to our IP
    dns = new DNSServer();
    dns->setErrorReplyCode(DNSReplyCode::NoError);
    dns->start(53, "*", ip);

    // Webserver with AP-mode routes (no auth needed — auth only matters on LAN)
    server = new ESP8266WebServer(80);
    server->on("/",     HTTP_GET,  portalHandleRoot);
    server->on("/save", HTTP_POST, portalHandleSave);
    // iOS/Android captive-portal detection endpoints — return the form
    server->on("/generate_204",     HTTP_GET, portalHandleRoot);
    server->on("/hotspot-detect.html", HTTP_GET, portalHandleRoot);
    server->onNotFound([]{ server->sendHeader("Location", "/"); server->send(302); });
    server->begin();

    // Display the config screen with QR codes
    apDrawConfigScreen(ssid, apPass, apUrl);

    // Service requests until save (which reboots) or timeout
    unsigned long start = millis();
    while (true) {
        server->handleClient();
        dns->processNextRequest();
        ESP.wdtFeed();
        if (timeoutMs > 0 && millis() - start > timeoutMs) break;
        delay(5);
    }

    // Cleanup — caller will typically reboot anyway
    server->stop();
    delete server; server = nullptr;
    dns->stop();
    delete dns; dns = nullptr;
}

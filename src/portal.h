#pragma once
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>
#include "config.h"
#include "wepdl/wepdl.h"

extern wepdl* EPD;
static ESP8266WebServer* server = nullptr;
static DNSServer*        dns    = nullptr;

// ─── Web settings page ───────────────────────────────────────────────────────
// Served in two modes:
//   AP mode  (portal_ap.h): first setup, no password, captive portal
//   LAN mode (this file):   while running normally, behind HTTP basic auth

// ─── HTML form (single page, shared by AP and LAN modes) ──────────────────────
static const char FORM_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html><head><meta charset='utf-8'>
<meta name='viewport' content='width=device-width,initial-scale=1'>
<title>MeghPatra</title>
<style>
  body{font-family:-apple-system,sans-serif;max-width:440px;margin:24px auto;padding:0 16px;background:#f4f4f6;color:#222}
  h2{margin-top:0}
  .card{background:#fff;padding:20px;border-radius:10px;box-shadow:0 2px 8px rgba(0,0,0,.06)}
  label{display:block;margin-top:14px;font-size:.85em;color:#555}
  input{width:100%;padding:10px;box-sizing:border-box;border:1px solid #d0d0d0;border-radius:6px;margin-top:4px;font-size:15px}
  button{margin-top:22px;width:100%;padding:12px;background:#0078d4;color:#fff;border:none;border-radius:6px;font-size:16px;cursor:pointer}
  .hint{font-size:.75em;color:#888;margin-top:4px}
  .units{display:flex;gap:24px;margin-top:8px}
  .units label{display:flex;align-items:center;gap:8px;margin:0;font-size:15px;color:#222}
  .units input{width:auto;margin:0}
</style></head><body>
<div class='card'>
<h2>MeghPatra</h2>
<form method='POST' action='/save'>
  <label>WiFi SSID</label>
  <input name='ssid' value='__SSID__' maxlength='32' required>

  <label>WiFi Password <span class='hint'>blank = keep current</span></label>
  <input name='password' type='password' maxlength='64' autocomplete='new-password'>

  <label>Admin Username</label>
  <input name='adminUser' value='__ADMIN_USER__' maxlength='16' required>

  <label>Admin Password <span class='hint'>blank = keep current</span></label>
  <input name='adminPassword' type='password' maxlength='32' autocomplete='new-password'>

  <label>Latitude</label>
  <input name='lat' value='__LAT__' step='0.0001' required>

  <label>Longitude</label>
  <input name='lon' value='__LON__' step='0.0001' required>

  <label>Temperature Unit</label>
  <div class='units'>
    <label><input type='radio' name='unit' value='C' __SEL_C__> Celsius (°C)</label>
    <label><input type='radio' name='unit' value='F' __SEL_F__> Fahrenheit (°F)</label>
  </div>

  <button type='submit'>Save &amp; Reboot</button>
</form>
</div></body></html>)HTML";

static const char SAVED_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html><head><meta charset='utf-8'>
<meta name='viewport' content='width=device-width,initial-scale=1'>
<title>MeghPatra</title></head>
<body style='font-family:-apple-system,sans-serif;text-align:center;margin-top:60px;background:#f4f4f6;color:#222'>
<h2>Saved</h2><p>MeghPatra is restarting with the new settings.</p>
</body></html>)HTML";

// Escape text for use inside an HTML attribute (an SSID may contain ' or <)
static String portalEscape(const char* s) {
    String out;
    for (; *s; s++) {
        switch (*s) {
            case '&':  out += F("&amp;");  break;
            case '<':  out += F("&lt;");   break;
            case '>':  out += F("&gt;");   break;
            case '\'': out += F("&#39;");  break;
            case '"':  out += F("&quot;"); break;
            default:   out += *s;
        }
    }
    return out;
}

static String portalBuildPage() {
    String html = FPSTR(FORM_HTML);
    html.replace("__SSID__",        portalEscape(cfg.ssid));
    html.replace("__ADMIN_USER__",  portalEscape(cfg.adminUser));
    html.replace("__LAT__",         String(cfg.latitude,  4));
    html.replace("__LON__",         String(cfg.longitude, 4));
    html.replace("__SEL_C__",       cfg.tempUnit == 'F' ? "" : "checked");
    html.replace("__SEL_F__",       cfg.tempUnit == 'F' ? "checked" : "");
    return html;
}

static void portalHandleRoot() {
    server->send(200, "text/html", portalBuildPage());
}

// Copy a form field into a fixed-size buffer, always NUL-terminated
static void portalCopyArg(const char* name, char* dst, size_t size) {
    strncpy(dst, server->arg(name).c_str(), size - 1);
    dst[size - 1] = '\0';
}

static void portalHandleSave() {
    if (server->hasArg("ssid"))                    portalCopyArg("ssid",          cfg.ssid,          sizeof(cfg.ssid));
    if (server->arg("password").length() > 0)      portalCopyArg("password",      cfg.password,      sizeof(cfg.password));
    if (server->hasArg("adminUser"))               portalCopyArg("adminUser",     cfg.adminUser,     sizeof(cfg.adminUser));
    if (server->arg("adminPassword").length() > 0) portalCopyArg("adminPassword", cfg.adminPassword, sizeof(cfg.adminPassword));
    cfg.latitude  = server->arg("lat").toFloat();
    cfg.longitude = server->arg("lon").toFloat();
    if (server->hasArg("unit")) {
        char u = server->arg("unit").c_str()[0];
        cfg.tempUnit = (u == 'F') ? 'F' : 'C';
    }
    cfgSave();
    server->send_P(200, "text/html", SAVED_HTML);
    delay(1500);
    ESP.restart();
}

// ─── LAN admin server (STA mode, runs alongside normal operation) ─────────────
static bool portalLanCheckAuth() {
    if (!server->authenticate(cfg.adminUser, cfg.adminPassword)) {
        server->requestAuthentication();
        return false;
    }
    return true;
}

static void portalLanRoot() {
    if (!portalLanCheckAuth()) return;
    portalHandleRoot();
}

static void portalLanSave() {
    if (!portalLanCheckAuth()) return;
    portalHandleSave();
}

// Start admin webserver on an existing STA connection.
// Call portalTick() regularly from loop().
static void portalLanStart() {
    if (server) return;
    server = new ESP8266WebServer(80);
    if (!server) return;   // allocation failed
    server->on("/",     HTTP_GET,  portalLanRoot);
    server->on("/save", HTTP_POST, portalLanSave);
    server->onNotFound([]{ server->sendHeader("Location","/"); server->send(302); });
    server->begin();
}

static void portalTick() {
    if (server) server->handleClient();
    if (dns)    dns->processNextRequest();
}

static void portalLanStop() {
    if (server) { server->stop(); delete server; server = nullptr; }
}

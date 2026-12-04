#pragma once
// ─── Weather icons, pure black on white ──────────────────────────────────────
// Every icon fits a square of ±r around (cx, cy). Shapes are described in units
// of r (so one design works at every size) and drawn with the display's
// primitives: filled circles, rectangles, triangles and thick lines.
//
// Overlaps (a cloud in front of the sun) are separated with a white "halo":
// the front shape is first drawn slightly larger in white, then in black.

#include <math.h>
#include "wepdl/wepdl.h"

extern wepdl* EPD;

static inline void ink()   { EPD->setColor(BLACK, WHITE); }
static inline void paper() { EPD->setColor(WHITE, WHITE); }

// r * f, rounded
static inline int U(int r, float f) { float v = r * f; return (int)(v >= 0 ? v + 0.5f : v - 0.5f); }

// Stroke width for an icon of half-size r
static inline int strokeW(int r) { return r >= 32 ? 4 : (r >= 22 ? 3 : 2); }

// Filled disc in the current colour, never with a radius below 1
static void disc(int x, int y, int rad) { EPD->drawCircle(x, y, rad < 1 ? 1 : rad, true); }

// Thick ring: black disc with a white centre
static void ring(int x, int y, int rad, int t) {
    ink();   disc(x, y, rad);
    paper(); disc(x, y, rad - t);
    ink();
}

// ─── Building blocks ─────────────────────────────────────────────────────────

// Cloud silhouette: three bumps and a flat base. s = scale, g = grow (px; may be
// negative). In unit space it spans x -0.82..0.86, y -0.60..0.47. The base
// rectangle reaches up to the centre line so that the shrunk (g < 0) shape still
// fills the whole inside, with no gaps between the bumps.
static void cloudShape(int cx, int cy, int s, int g) {
    disc(cx,             cy - U(s, 0.15f), U(s, 0.45f) + g);
    disc(cx - U(s, .5f), cy + U(s, 0.15f), U(s, 0.32f) + g);
    disc(cx + U(s, .5f), cy + U(s, 0.12f), U(s, 0.35f) + g);
    int gx = g > 0 ? g : 0;
    EPD->drawRectangle(cx - U(s, 0.5f) - gx, cy - (g > 0 ? g : 0),
                       cx + U(s, 0.5f) + gx, cy + U(s, 0.47f) + g, true);
}

// Outlined cloud (black outline, white inside). halo > 0 clears a white margin
// around it first, so it reads cleanly in front of a sun, moon or other cloud.
static void cloudOutline(int cx, int cy, int s, int t, int halo) {
    if (halo > 0) { paper(); cloudShape(cx, cy, s, halo); }
    ink();   cloudShape(cx, cy, s, 0);
    paper(); cloudShape(cx, cy, s, -t);
    ink();
}

// Solid black cloud (storms, the back cloud of "overcast")
static void cloudSolid(int cx, int cy, int s, int halo) {
    if (halo > 0) { paper(); cloudShape(cx, cy, s, halo); }
    ink(); cloudShape(cx, cy, s, 0);
}

// Sun: solid disc and 8 rays, fits ±r
static void sunShape(int cx, int cy, int r) {
    int t = strokeW(r);
    ink();
    disc(cx, cy, U(r, 0.48f));
    int ri = U(r, 0.66f), ro = U(r, 0.98f);
    for (int i = 0; i < 8; i++) {
        float a = i * (float)M_PI / 4.0f;
        float c = cosf(a), sn = sinf(a);
        EPD->drawLine(cx + (int)lroundf(ri * c), cy + (int)lroundf(ri * sn),
                      cx + (int)lroundf(ro * c), cy + (int)lroundf(ro * sn), t);
    }
}

// Crescent moon, fits ±r
static void moonShape(int cx, int cy, int r) {
    ink();   disc(cx, cy, U(r, 0.80f));
    paper(); disc(cx + U(r, 0.42f), cy - U(r, 0.30f), U(r, 0.66f));
    ink();
}

static void sunOrMoon(int cx, int cy, int r, bool night) {
    if (night) moonShape(cx, cy, r); else sunShape(cx, cy, r);
}

// ─── Precipitation (drawn below a cloud, in the band y = +0.25r .. +1.0r) ────

static void rainDrop(int x, int y, int r) {
    EPD->drawLine(x, y, x - U(r, 0.14f), y + U(r, 0.36f), strokeW(r));
}

static void snowFlake(int x, int y, int r) {
    int a = max(4, U(r, 0.18f));                  // arm length
    int t = r >= 26 ? 2 : 1;
    if (r >= 18 && r < 26) t = 2;
    int dx = U(a, 0.5f), dy = U(a, 0.866f);
    EPD->drawLine(x, y - a, x, y + a, t);
    EPD->drawLine(x - dy, y - dx, x + dy, y + dx, t);
    EPD->drawLine(x - dy, y + dx, x + dy, y - dx, t);
}

static void dropRow(int cx, int cy, int r, int n) {
    static const float X3[] = {-0.36f, 0.04f, 0.44f}, Y3[] = {0.28f, 0.46f, 0.28f};
    static const float X4[] = {-0.48f, -0.14f, 0.20f, 0.54f}, Y4[] = {0.28f, 0.48f, 0.28f, 0.48f};
    ink();
    for (int i = 0; i < n; i++) {
        float x = (n == 4 ? X4[i] : X3[i]), y = (n == 4 ? Y4[i] : Y3[i]);
        rainDrop(cx + U(r, x), cy + U(r, y), r);
    }
}

static void drizzleDots(int cx, int cy, int r) {
    static const float X[] = {-0.40f, 0.00f, 0.40f, -0.20f, 0.20f};
    static const float Y[] = { 0.42f, 0.36f, 0.42f,  0.74f, 0.74f};
    int d = max(2, U(r, 0.08f));
    ink();
    for (int i = 0; i < 5; i++) disc(cx + U(r, X[i]), cy + U(r, Y[i]), d);
}

static void snowRow(int cx, int cy, int r) {
    ink();
    snowFlake(cx - U(r, 0.42f), cy + U(r, 0.48f), r);
    snowFlake(cx + U(r, 0.42f), cy + U(r, 0.48f), r);
    snowFlake(cx,               cy + U(r, 0.80f), r);
}

// Freezing rain / sleet: drop, flake, drop
static void sleetRow(int cx, int cy, int r) {
    ink();
    rainDrop(cx - U(r, 0.38f), cy + U(r, 0.30f), r);
    snowFlake(cx,              cy + U(r, 0.62f), r);
    rainDrop(cx + U(r, 0.50f), cy + U(r, 0.30f), r);
}

static void hailRow(int cx, int cy, int r) {
    int d = max(2, U(r, 0.09f));
    ink();
    disc(cx - U(r, 0.50f), cy + U(r, 0.50f), d);
    disc(cx + U(r, 0.52f), cy + U(r, 0.42f), d);
    disc(cx + U(r, 0.40f), cy + U(r, 0.82f), d);
}

// Lightning bolt hanging from y = +0.05r, made of two filled triangles
static void bolt(int cx, int cy, int r) {
    ink();
    EPD->drawTriangle(cx + U(r, 0.16f), cy + U(r, 0.04f),
                      cx - U(r, 0.24f), cy + U(r, 0.60f),
                      cx + U(r, 0.08f), cy + U(r, 0.60f), true);
    EPD->drawTriangle(cx - U(r, 0.12f), cy + U(r, 0.48f),
                      cx + U(r, 0.24f), cy + U(r, 0.48f),
                      cx - U(r, 0.14f), cy + U(r, 1.00f), true);
}

// ─── Composite icons ─────────────────────────────────────────────────────────

static void iconClear(int cx, int cy, int r, bool night) {
    sunOrMoon(cx, cy, r, night);
}

// Mostly clear: big sun/moon, small cloud bottom-right
static void iconMostlyClear(int cx, int cy, int r, bool night) {
    sunOrMoon(cx - U(r, 0.14f), cy - U(r, 0.14f), U(r, 0.84f), night);
    cloudOutline(cx + U(r, 0.40f), cy + U(r, 0.50f), U(r, 0.62f), strokeW(r), strokeW(r));
}

static void iconPartlyCloudy(int cx, int cy, int r, bool night) {
    sunOrMoon(cx - U(r, 0.30f), cy - U(r, 0.32f), U(r, 0.66f), night);
    cloudOutline(cx + U(r, 0.12f), cy + U(r, 0.28f), U(r, 0.80f), strokeW(r), strokeW(r));
}

static void iconOvercast(int cx, int cy, int r) {
    cloudSolid(cx + U(r, 0.26f), cy - U(r, 0.30f), U(r, 0.74f), 0);
    cloudOutline(cx - U(r, 0.12f), cy + U(r, 0.26f), U(r, 0.80f), strokeW(r), strokeW(r));
}

// Fog: the WMO fog symbol, stacked horizontal bars
static void iconFog(int cx, int cy, int r) {
    int t = max(3, U(r, 0.14f));
    ink();
    for (int i = 0; i < 4; i++) {
        int y   = cy + U(r, -0.54f + i * 0.36f);
        bool od = i % 2;
        EPD->drawLine(cx - U(r, od ? 0.62f : 0.90f), y, cx + U(r, od ? 0.90f : 0.62f), y, t);
    }
}

// Cloud sitting in the top part of the box, leaving room for precipitation
static void topCloud(int cx, int cy, int r) {
    cloudOutline(cx, cy - U(r, 0.34f), U(r, 0.98f), strokeW(r), 0);
}

// Shower cloud: sun/moon peeking out behind a smaller top cloud
static void showerCloud(int cx, int cy, int r, bool night) {
    sunOrMoon(cx - U(r, 0.44f), cy - U(r, 0.52f), U(r, 0.48f), night);
    cloudOutline(cx + U(r, 0.10f), cy - U(r, 0.24f), U(r, 0.82f), strokeW(r), strokeW(r));
}

// ─── WMO weather code → icon ─────────────────────────────────────────────────
// https://open-meteo.com/en/docs (section "WMO Weather interpretation codes")
static void drawWeatherIcon(int cx, int cy, int r, int code, bool night = false) {
    switch (code) {
        case 0:            iconClear(cx, cy, r, night);                        break;
        case 1:            iconMostlyClear(cx, cy, r, night);                  break;
        case 2:            iconPartlyCloudy(cx, cy, r, night);                 break;
        case 3:            iconOvercast(cx, cy, r);                            break;
        case 45: case 48:  iconFog(cx, cy, r);                                 break;
        case 51: case 53:
        case 55:           topCloud(cx, cy, r); drizzleDots(cx, cy, r);        break;
        case 56: case 57:                                                      // freezing drizzle
        case 66: case 67:  topCloud(cx, cy, r); sleetRow(cx, cy, r);           break;   // freezing rain
        case 61: case 63:  topCloud(cx, cy, r); dropRow(cx, cy, r, 3);         break;
        case 65:           topCloud(cx, cy, r); dropRow(cx, cy, r, 4);         break;
        case 71: case 73:
        case 75: case 77:  topCloud(cx, cy, r); snowRow(cx, cy, r);            break;
        case 80: case 81:  showerCloud(cx, cy, r, night); dropRow(cx, cy, r, 3); break;
        case 82:           showerCloud(cx, cy, r, night); dropRow(cx, cy, r, 4); break;
        case 85: case 86:  showerCloud(cx, cy, r, night); snowRow(cx, cy, r);  break;
        case 95:           cloudSolid(cx, cy - U(r, 0.34f), U(r, 0.98f), 0);
                           bolt(cx, cy, r);                                    break;
        case 96: case 99:  cloudSolid(cx, cy - U(r, 0.34f), U(r, 0.98f), 0);
                           bolt(cx - U(r, 0.12f), cy, r); hailRow(cx, cy, r);  break;
        default:           cloudOutline(cx, cy + U(r, 0.08f), U(r, 1.0f), strokeW(r), 0); break;
    }
    ink();
}

// Arrow pointing where the wind blows TO (Open-Meteo reports where it comes FROM)
static void drawWindArrow(int cx, int cy, int r, int deg) {
    float a  = (float)((deg + 180) % 360) * (float)M_PI / 180.0f;
    float ux = sinf(a), uy = -cosf(a);          // unit vector, screen coordinates
    float hl = max(5.0f, r * 0.75f);            // head length
    float hw = max(4.0f, r * 0.55f);            // head half-width
    int tipX = cx + (int)lroundf(r * ux),   tipY = cy + (int)lroundf(r * uy);
    int tlX  = cx - (int)lroundf(r * ux),   tlY  = cy - (int)lroundf(r * uy);
    float bx = tipX - hl * ux, by = tipY - hl * uy;
    ink();
    EPD->drawLine(tlX, tlY, (int)lroundf(bx), (int)lroundf(by), r >= 12 ? 3 : 2);
    EPD->drawTriangle(tipX, tipY,
                      (int)lroundf(bx - hw * uy), (int)lroundf(by + hw * ux),
                      (int)lroundf(bx + hw * uy), (int)lroundf(by - hw * ux), true);
}

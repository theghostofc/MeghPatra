#pragma once
// Minimal Arduino stand-in so the drawing code builds on a desktop.
// Serial.write() sends the display's UART frames to stdout; render.py turns them into a PNG.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>
using std::min;
using std::max;

#define OUTPUT 1
#define LOW    0
#define HIGH   1
inline void pinMode(uint8_t, uint8_t) {}
inline void digitalWrite(uint8_t, uint8_t) {}
inline void delay(unsigned long) {}
inline void delayMicroseconds(unsigned int) {}

struct MockSerial {
    void   begin(long) {}
    size_t write(const uint8_t* p, size_t n) { return fwrite(p, 1, n, stdout); }
    void   flush() {}
};
struct MockESP { void wdtFeed() {} };
extern MockSerial Serial;
extern MockESP    ESP;

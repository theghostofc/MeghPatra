#pragma once
struct MockEEPROM {
    void begin(size_t) {}
    template <typename T> void get(int, T&) {}
    template <typename T> void put(int, const T&) {}
    bool commit() { return true; }
};
static MockEEPROM EEPROM;

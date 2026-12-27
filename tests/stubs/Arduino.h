// Minimal Arduino stand-in so the firmware modules can be tested on a PC.
#pragma once

#include <cstddef>
#include <cstdint>

#define SERIAL_8N1 0

extern uint32_t g_testMillis;
inline uint32_t millis() { return g_testMillis; }

extern const uint8_t* g_testRx;
extern size_t g_testRxLen;

struct HardwareSerial {
    explicit HardwareSerial(int) {}
    void begin(uint32_t, int, int, int) {}
    int available() { return static_cast<int>(g_testRxLen); }
    int read() { --g_testRxLen; return *g_testRx++; }
};

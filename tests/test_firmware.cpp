// Host tests for the drive mode and the CRSF parser.
// Build and run: see tests/README.md

#include "Arduino.h"
#include "crc.h"
#include "crsf.h"
#include "drive_mode.h"

#include <initializer_list>

uint32_t g_testMillis = 0;
const uint8_t* g_testRx = nullptr;
size_t g_testRxLen = 0;

static int g_checks = 0;

// Returns the failing line number from the test function.
#define CHECK(condition) do { ++g_checks; if (!(condition)) return __LINE__; } while (0)

static constexpr uint16_t D = 1000, P = 1500, R = 2000;
static constexpr uint16_t LOW_STICK = 1000, FULL = 2000;

/** Feeds DriveMode one frame every 10 ms. */
struct Car {
    DriveMode mode;
    uint32_t now = 0;

    uint16_t frame(uint16_t stick, uint16_t gear, bool brake = false)
    {
        now += 10;
        return mode.update(stick, gear, brake ? 2000 : 1000, now);
    }

    /** Lets time pass with the stick lowered. */
    void wait(uint32_t ms, uint16_t gear)
    {
        for (uint32_t t = 0; t < ms; t += 10) { frame(LOW_STICK, gear); }
    }
};

static int testForward()
{
    Car car;
    CHECK(car.frame(LOW_STICK, D) == 1500);
    CHECK(car.frame(1050, D) == 1500);
    CHECK(car.frame(1525, D) == 1750);
    CHECK(car.frame(FULL, D) == 2000);
    CHECK(car.frame(LOW_STICK, D) == 1500);
    return 0;
}

static int testParkIgnoresEverything()
{
    Car car;
    car.frame(LOW_STICK, D);
    car.frame(FULL, D);
    for (uint16_t stick = 1000; stick <= 2000; stick += 10) {
        CHECK(car.frame(stick, P) == 1500);
        CHECK(car.frame(stick, P, true) == 1500);
    }
    return 0;
}

static int testLockedUntilStickIsLowered()
{
    Car car;
    CHECK(car.frame(FULL, D) == 1500);           // power-up with the stick raised
    CHECK(car.mode.isLocked());
    car.frame(LOW_STICK, D);
    CHECK(car.frame(FULL, D) == 2000);
    CHECK(car.frame(FULL, R) == 1500);           // shifted at full throttle
    CHECK(car.frame(FULL, D) == 1500);
    car.frame(LOW_STICK, D);
    CHECK(car.frame(FULL, D) == 2000);
    car.mode.onLinkLost();
    CHECK(car.frame(FULL, D) == 1500);           // signal returned at full throttle
    car.frame(LOW_STICK, D);
    CHECK(car.frame(FULL, D) == 2000);
    return 0;
}

static int testReverseFromStandstill()
{
    Car car;
    car.frame(LOW_STICK, R);
    CHECK(car.frame(1525, R) == (1500 + REVERSE_FULL_US) / 2);
    CHECK(car.frame(FULL, R) == REVERSE_FULL_US);
    CHECK(car.frame(LOW_STICK, R) == 1500);
    return 0;
}

// The sequence runs as soon as R is selected, with the stick lowered or raised.
static int testReverseAfterForward()
{
    for (const uint16_t stick : {LOW_STICK, FULL}) {
        Car car;
        car.frame(LOW_STICK, D);
        car.frame(FULL, D);
        car.frame(LOW_STICK, D);
        car.wait(REVERSE_DELAY_MS, P);

        uint32_t tapMs = 0, neutralMs = 0;
        uint16_t us = car.frame(LOW_STICK, R);
        while (us == REVERSE_TAP_US && tapMs < 5000) { tapMs += 10; us = car.frame(stick, R); }
        while (us == 1500 && neutralMs < REVERSE_NEUTRAL_MS) { neutralMs += 10; us = car.frame(stick, R); }
        CHECK(tapMs == REVERSE_TAP_MS);
        CHECK(neutralMs == REVERSE_NEUTRAL_MS);
        CHECK(us == (stick == FULL ? REVERSE_FULL_US : 1500));

        for (int i = 0; i < 500; ++i) { CHECK(car.frame(LOW_STICK, R) == 1500); }
        CHECK(car.frame(FULL, R) == REVERSE_FULL_US);  // one push, no second tap
    }
    return 0;
}

static int testReverseWaitsAfterForward()
{
    for (int braked = 0; braked < 2; ++braked) {
        Car car;
        car.frame(LOW_STICK, D);
        car.frame(FULL, D);
        const uint32_t droveMs = car.now;
        if (braked) { car.frame(LOW_STICK, D, true); }
        car.frame(LOW_STICK, R);
        while (car.now + 10 - droveMs < REVERSE_DELAY_MS) {
            CHECK(car.frame(FULL, R) == 1500);
        }
        CHECK(car.frame(FULL, R) < 1500);
    }
    return 0;
}

static int testBrakeCanBeRepeated()
{
    Car car;
    car.frame(LOW_STICK, D);
    car.frame(FULL, D);
    for (int press = 0; press < 5; ++press) {
        CHECK(car.frame(LOW_STICK, D, true) == BRAKE_PULSE_US);
        for (uint32_t t = 0; t < BRAKE_REPEAT_MS; t += 10) {
            CHECK(car.frame(LOW_STICK, D) == BRAKE_HOLD_US);  // never neutral
        }
    }
    CHECK(car.frame(LOW_STICK, D) == 1500);        // hold ended
    CHECK(car.frame(LOW_STICK, D, true) == 1500);  // pressing now could reverse

    car.frame(LOW_STICK, D);
    car.frame(FULL, D);
    car.frame(LOW_STICK, D, true);
    car.frame(LOW_STICK, D);
    CHECK(car.frame(FULL, D) == 2000);             // throttle ends the hold
    car.frame(LOW_STICK, D, true);
    car.frame(LOW_STICK, D);
    CHECK(car.frame(LOW_STICK, P) == 1500);        // so does P
    car.frame(LOW_STICK, D);
    CHECK(car.frame(LOW_STICK, D, true) == 1500);
    return 0;
}

static int testBrake()
{
    Car car;
    car.frame(LOW_STICK, D);
    CHECK(car.frame(LOW_STICK, D, true) == 1500);  // standing still: must not reverse
    car.frame(LOW_STICK, D);
    car.frame(FULL, D);
    for (int i = 0; i < 500; ++i) {
        CHECK(car.frame(FULL, D, true) == 1000);   // brake beats the throttle
    }
    for (int i = 0; i < 500; ++i) {
        CHECK(car.frame(FULL, D) <= 1500);         // released with the throttle open
    }
    car.frame(LOW_STICK, D);
    car.frame(FULL, D);
    CHECK(car.frame(LOW_STICK, D, true) == 1000);  // works again after driving

    car.wait(REVERSE_DELAY_MS, R);
    CHECK(car.frame(FULL, R) < 1500);
    CHECK(car.frame(FULL, R, true) == 1500);       // reverse: motor off
    return 0;
}

// Random input against a model of a forward/brake/reverse ESC.
static int neverReversesInDriveOrPark(uint16_t deadBandUs)
{
    Car car;
    uint32_t seed = 12345;
    bool escForward = false, escBraked = false;
    uint16_t stick = LOW_STICK, gear = D;
    bool brake = false;
    int reverseFrames = 0;

    for (int i = 0; i < 300000; ++i) {
        seed = seed * 1664525u + 1013904223u;
        const uint32_t r = seed >> 8;
        if (r % 13 == 0) { stick = static_cast<uint16_t>(1000 + (r >> 6) % 1001); }
        if (r % 17 == 0) { stick = LOW_STICK; }
        if (r % 97 == 0) { gear = static_cast<uint16_t>(1000 + ((r >> 9) % 3) * 500); }
        if (r % 23 == 0) { brake = !brake; }

        const uint16_t us = car.frame(stick, gear, brake);
        CHECK(us >= 1000 && us <= 2000);
        if (gear == P) { CHECK(us == 1500); }
        if (gear == R) { CHECK(us <= 1500); }

        if (us >= 1500 + ESC_FORWARD_MARGIN_US) { escForward = true; escBraked = false; }
        else if (us < 1500 - deadBandUs) {
            if (escForward) { escForward = false; escBraked = true; }
            else if (!escBraked) { ++reverseFrames; CHECK(gear == R && stick > THROTTLE_IDLE_US); }
        } else { escBraked = false; }
    }
    CHECK(reverseFrames > 1000);
    return 0;
}

static int testNeverReversesInDriveOrPark()
{
    if (const int line = neverReversesInDriveOrPark(0)) { return line; }
    return neverReversesInDriveOrPark(80);
}

static void feed(CrsfParser& parser, const uint8_t* data, size_t length)
{
    g_testRx = data;
    g_testRxLen = length;
    parser.update();
}

static int testParser()
{
    uint8_t frame[26] = {0xC8, 24, 0x16};
    for (int ch = 0; ch < 16; ++ch) {
        const uint16_t raw = ch == 0 ? 172 : ch == 6 ? 1811 : 992;
        for (int bit = 0; bit < 11; ++bit) {
            const int pos = ch * 11 + bit;
            if (raw & (1u << bit)) { frame[3 + pos / 8] |= static_cast<uint8_t>(1u << (pos % 8)); }
        }
    }
    frame[25] = CRC8_DVBS2::compute(&frame[2], 23);

    CrsfParser parser;
    parser.begin();
    feed(parser, frame, sizeof frame);
    CHECK(parser.hasNewFrame());
    CHECK(!parser.hasNewFrame());
    CHECK(parser.getChannelUs(0) == 1000);
    CHECK(parser.getChannelUs(2) == 1500);
    CHECK(parser.getChannelUs(6) == 2000);

    // Every length byte that noise can produce must be survivable.
    static uint8_t noise[300];
    for (int length = 0; length < 256; ++length) {
        for (uint8_t& byte : noise) { byte = 0x55; }
        noise[0] = 0xC8;
        noise[1] = static_cast<uint8_t>(length);
        feed(parser, noise, sizeof noise);
        CHECK(!parser.hasNewFrame());
        feed(parser, frame, sizeof frame);
        CHECK(parser.hasNewFrame());
    }

    frame[10] ^= 1;
    feed(parser, frame, sizeof frame);
    CHECK(!parser.hasNewFrame());                  // bad CRC
    return 0;
}

/** Returns 0 on success or the line number of the first failed check. */
extern "C" int run_tests()
{
    int (*const tests[])() = {
        testForward, testParkIgnoresEverything, testLockedUntilStickIsLowered,
        testReverseFromStandstill, testReverseAfterForward, testReverseWaitsAfterForward,
        testBrake, testBrakeCanBeRepeated,
        testNeverReversesInDriveOrPark, testParser,
    };
    for (auto test : tests) {
        if (const int line = test()) { return line; }
    }
    return 0;
}

extern "C" int check_count() { return g_checks; }

#ifndef __wasm__
#include <cstdio>

int main()
{
    const int line = run_tests();
    if (line != 0) {
        std::printf("FAILED: tests/test_firmware.cpp:%d\n", line);
        return 1;
    }
    std::printf("All tests passed (%d checks)\n", check_count());
    return 0;
}
#endif

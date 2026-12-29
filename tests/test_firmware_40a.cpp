// Host tests for the one-way ESC version (firmware/OpenCRSF_40A).
// Build and run: see tests/README.md

#include "Arduino.h"
#include "drive_mode.h"

static int g_checks = 0;

// Returns the failing line number from the test function.
#define CHECK(condition) do { ++g_checks; if (!(condition)) return __LINE__; } while (0)

static constexpr uint16_t D = 1000, P = 1500, R = 2000;
static constexpr uint16_t LOW_STICK = 1000, FULL = 2000;
static constexpr uint16_t RELEASED = 1000, PRESSED = 2000;

static int testSwitchCutAndLock()
{
    CHECK(FAILSAFE_THROTTLE_US == 1000);              // 1500 would be half throttle

    DriveMode mode;
    CHECK(mode.update(FULL, D, RELEASED, 0) == 1000); // power-up with the stick raised
    CHECK(mode.update(LOW_STICK, D, RELEASED, 0) == 1000);
    CHECK(mode.update(1300, D, RELEASED, 0) == 1300);
    CHECK(mode.update(FULL, D, RELEASED, 0) == 2000);

    CHECK(mode.update(FULL, D, PRESSED, 0) == 1000);
    CHECK(mode.update(FULL, D, RELEASED, 0) == 1000); // released with the throttle open
    mode.update(LOW_STICK, D, RELEASED, 0);
    CHECK(mode.update(FULL, D, RELEASED, 0) == 2000);

    mode.onLinkLost();
    CHECK(mode.update(FULL, D, RELEASED, 0) == 1000); // signal returned at full throttle

    for (uint16_t stick = 1000; stick <= 2000; stick += 10) {
        CHECK(mode.update(stick, P, RELEASED, 0) == 1000);
        CHECK(mode.update(stick, R, RELEASED, 0) == 1000);
    }
    CHECK(mode.update(FULL, D, RELEASED, 0) == 1000); // shifted at full throttle
    return 0;
}

/** Returns 0 on success or the line number of the first failed check. */
extern "C" int run_tests() { return testSwitchCutAndLock(); }

extern "C" int check_count() { return g_checks; }

#ifndef __wasm__
#include <cstdio>

int main()
{
    const int line = run_tests();
    if (line != 0) {
        std::printf("FAILED: tests/test_firmware_40a.cpp:%d\n", line);
        return 1;
    }
    std::printf("All tests passed (%d checks)\n", check_count());
    return 0;
}
#endif

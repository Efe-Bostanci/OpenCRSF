/**
 * @file drive_mode.h
 * @brief Throttle switch and cut logic for a one-way ESC.
 *
 * For ESCs without reverse, where 1000 µs means stop and 2000 µs full throttle:
 *
 *   D     : stick passes through, 1000…2000 µs
 *   P, R  : always 1000 µs
 *   Brake : cuts the throttle (1000 µs) until the stick is lowered
 *
 * It has no Arduino dependency, so it is unit-tested on a PC (see tests/).
 *
 * @project OpenCRSF
 * @license MIT
 */

#pragma once

#include <cstdint>
#include "config.h"

/** Selected gear. */
enum class Gear : uint8_t { DRIVE, PARK, REVERSE };

/**
 * @class DriveMode
 * @brief Computes the ESC pulse width from the stick, gear and cut channels.
 */
class DriveMode {
public:
    /**
     * @brief Compute the throttle pulse. Call once per received RC frame.
     *
     * @param stickUs Throttle stick channel (1000…2000 µs).
     * @param gearUs  Gear switch channel (1000…2000 µs).
     * @param brakeUs Throttle cut channel (1000…2000 µs).
     * @param nowMs   Unused; keeps the interface of the two-way version.
     * @return uint16_t Pulse width for the ESC in microseconds.
     */
    uint16_t update(uint16_t stickUs, uint16_t gearUs, uint16_t brakeUs, uint32_t nowMs);

    /** @brief Lock the throttle after signal loss until the stick is lowered. */
    void onLinkLost();

    /** @brief Currently selected gear. */
    Gear gear() const { return _gear; }

    /** @brief True while the stick must be lowered before the motor can run. */
    bool isLocked() const { return _locked; }

private:
    static Gear decodeGear(uint16_t gearUs);

    Gear _gear   = Gear::PARK;
    bool _locked = true;   ///< Throttle blocked until the stick is lowered.
};

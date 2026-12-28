/**
 * @file drive_mode.h
 * @brief D / P / R gear selector and brake logic for the throttle output.
 *
 * Turns a non-centring throttle stick (0 % at the bottom) into car-like
 * controls for an ESC that uses 1500 µs as neutral:
 *
 *   Gear D : stick 0…100 %  →  1500…2000 µs  (forward)
 *   Gear P : always 1500 µs                   (stick and brake ignored)
 *   Gear R : stick 0…100 %  →  1500…1000 µs  (reverse)
 *   Brake  : brake pulse in D, neutral in P and R
 *
 * R stays in neutral for REVERSE_DELAY_MS after the last forward throttle.
 *
 * "Forward / brake / reverse" ESCs treat the first pulse below neutral after
 * driving forward as a brake, and the next one as reverse.  This class tracks
 * that so that R really reverses, and the brake never starts reverse.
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
 * @brief Computes the ESC pulse width from the stick, gear and brake channels.
 */
class DriveMode {
public:
    /**
     * @brief Compute the throttle pulse. Call once per received RC frame.
     *
     * @param stickUs Throttle stick channel (1000…2000 µs).
     * @param gearUs  Gear switch channel (1000…2000 µs).
     * @param brakeUs Brake button channel (1000…2000 µs).
     * @param nowMs   Current time in milliseconds.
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
    /** Steps used to get the ESC from forward into reverse. */
    enum class ReverseStep : uint8_t { IDLE, BRAKE_TAP, NEUTRAL, ACTIVE };

    static Gear decodeGear(uint16_t gearUs);
    static uint16_t scaleStick(uint16_t stickUs, uint16_t fullUs);
    uint16_t reversePulse(uint16_t stickUs, uint32_t nowMs);

    Gear        _gear       = Gear::PARK;
    ReverseStep _step       = ReverseStep::IDLE;
    uint32_t    _stepMs     = 0;
    bool        _locked     = true;   ///< Throttle blocked until the stick is lowered.
    bool        _braking    = false;  ///< Brake button is held and the ESC is braking.
    bool        _brakeHold  = false;  ///< Light brake kept so the brake can be repeated.
    uint32_t    _holdMs     = 0;      ///< Time the brake button was released.
    bool        _drove      = false;  ///< Forward throttle used; R must wait first.
    uint32_t    _droveMs    = 0;      ///< Time of the last forward throttle.
    bool        _escForward = false;  ///< ESC last ran forward: next low pulse brakes.
};

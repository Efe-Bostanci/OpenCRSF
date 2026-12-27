/**
 * @file servo.h
 * @brief Servo PWM output manager for ESP32-C3 using LEDC peripheral.
 *
 * Drives up to SERVO_CHANNEL_COUNT PWM outputs at 50 Hz with 14-bit
 * resolution using the ESP32-C3 LEDC hardware timer.  Each channel can
 * be set independently by pulse width in microseconds.
 *
 * The LEDC peripheral on ESP32-C3 provides a hardware timer that fires
 * every (1 / freq) seconds.  At 50 Hz with a 14-bit counter:
 *   Period   = 20 000 µs
 *   Steps    = 2^14 = 16 384
 *   µs/step  ≈ 1.22 µs   (well within servo tolerance)
 *
 * Mapping from µs to duty count:
 *   duty = (pulseUs * steps) / periodUs
 *        = (pulseUs * 16384) / 20000
 *
 * Architecture note
 * -----------------
 * This class is deliberately ignorant of CRSF or failsafe logic.  It only
 * accepts pulse widths and outputs them.  Higher-level decisions about what
 * pulse width to send belong in failsafe.cpp / the main sketch.
 *
 * @project OpenCRSF
 * @license MIT
 */

#pragma once

#include <Arduino.h>
#include "config.h"

/**
 * @class ServoManager
 * @brief Drives SERVO_CHANNEL_COUNT PWM servo outputs using ESP32-C3 LEDC.
 *
 * All channels share a single LEDC timer (timer 0) to guarantee isochronous
 * 50 Hz update across all outputs.  Each channel is assigned its own LEDC
 * channel (0 … SERVO_CHANNEL_COUNT-1).
 */
class ServoManager {
public:
    // ----------------------------------------------------------
    //  Lifecycle
    // ----------------------------------------------------------

    /**
     * @brief Initialise all LEDC channels and set outputs to neutral.
     *
     * Must be called once in setup() before any call to setChannel().
     * Configures the shared LEDC timer, attaches each GPIO, and drives
     * SERVO_PULSE_MID_US on every output so servos park at centre.
     */
    void begin();

    // ----------------------------------------------------------
    //  Channel control
    // ----------------------------------------------------------

    /**
     * @brief Set a single servo channel to the specified pulse width.
     *
     * The value is clamped internally to [SERVO_PULSE_MIN_US … SERVO_PULSE_MAX_US]
     * so callers need not guard against out-of-range values.
     *
     * @param channelIndex Zero-based servo index (0 … SERVO_CHANNEL_COUNT-1).
     * @param pulseUs      Desired pulse width in microseconds.
     */
    void setChannel(uint8_t channelIndex, uint16_t pulseUs);

    /**
     * @brief Set all servo channels to the same pulse width simultaneously.
     *
     * Useful for applying a uniform failsafe position in one call.
     *
     * @param pulseUs Pulse width in microseconds, applied to every channel.
     */
    void setAllChannels(uint16_t pulseUs);

    /**
     * @brief Centre all servo channels (SERVO_PULSE_MID_US).
     *
     * Convenience wrapper over setAllChannels(SERVO_PULSE_MID_US).
     */
    void centreAll();

    /**
     * @brief Retrieve the currently applied pulse width for a channel.
     *
     * @param channelIndex Zero-based servo index (0 … SERVO_CHANNEL_COUNT-1).
     * @return uint16_t Last pulse width written to that channel, in µs.
     */
    uint16_t getChannel(uint8_t channelIndex) const;

private:
    // ----------------------------------------------------------
    //  State
    // ----------------------------------------------------------

    /** Last written pulse width (µs) per channel, for readback. */
    uint16_t _pulseUs[SERVO_CHANNEL_COUNT] = {};

    // ----------------------------------------------------------
    //  Internal helpers
    // ----------------------------------------------------------

    /**
     * @brief Convert a pulse width in microseconds to an LEDC duty count.
     *
     * Uses integer arithmetic only.  The formula is:
     *   duty = (pulseUs * (2^SERVO_LEDC_RESOLUTION_BITS)) / periodUs
     * where periodUs = 1 000 000 / SERVO_FREQ_HZ.
     *
     * @param pulseUs Pulse width in microseconds.
     * @return uint32_t LEDC duty register value.
     */
    static uint32_t usToDuty(uint16_t pulseUs);

    /**
     * @brief Write a duty count directly to an LEDC channel.
     *
     * @param ledcChannel LEDC channel index (0 … SERVO_CHANNEL_COUNT-1).
     * @param duty        Duty count computed by usToDuty().
     */
    static void writeDuty(uint8_t ledcChannel, uint32_t duty);
};

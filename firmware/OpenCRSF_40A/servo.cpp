/**
 * @file    servo.cpp
 * @brief   Servo PWM output driver using ESP32-C3 LEDC peripheral.
 *          Compatible with ESP32 Arduino Core 3.x (new pin-centric LEDC API).
 *
 * Dependencies: servo.h, config.h, Arduino.h (ESP32 Core 3.x)
 *
 * ESP32 Arduino Core 3.x LEDC API change notice
 * -----------------------------------------------
 * Core 2.x used:  ledcSetup(channel, freq, res) + ledcAttachPin(pin, channel)
 * Core 3.x uses:  ledcAttach(pin, freq, res)    -- no explicit channel parameter
 *                 ledcWrite(pin, duty)           -- pin-addressed, not channel-addressed
 *                 ledcChangeFrequency(pin, freq, res)
 *                 ledcDetach(pin)
 *
 * All six servo outputs share the same frequency and resolution.
 * Duty count formula (integer arithmetic, no floating point):
 *   duty = (pulseUs * SERVO_LEDC_MAX_DUTY) / SERVO_PERIOD_US
 *
 * At 14-bit resolution / 50 Hz:
 *   SERVO_LEDC_MAX_DUTY = 16384 counts
 *   SERVO_PERIOD_US     = 20000 us
 *   Resolution          = 20000/16384 = ~1.22 us per count
 *
 * @project OpenCRSF
 * @license MIT
 */

#include "servo.h"
#include "config.h"
#include <Arduino.h>

// ============================================================
//  Compile-time derivations (from config.h constants)
// ============================================================

/** LEDC max duty count at the configured resolution. */
static constexpr uint32_t LEDC_FULL_DUTY =
    (1UL << SERVO_LEDC_RESOLUTION_BITS);   // 2^14 = 16384

/** PWM period in microseconds. */
static constexpr uint32_t PWM_PERIOD_US =
    1000000UL / static_cast<uint32_t>(SERVO_FREQ_HZ);  // 20000

// ============================================================
//  Lifecycle
// ============================================================

/**
 * @brief Initialise all LEDC channels using the Core 3.x pin-centric API.
 *
 * ledcAttach(pin, freq, resolution_bits) replaces the old
 * ledcSetup() + ledcAttachPin() two-step sequence.  The ESP32 Arduino
 * Core 3.x allocates LEDC channels internally; callers only deal with
 * GPIO pin numbers.
 */
void ServoManager::begin()
{
    for (uint8_t i = 0; i < SERVO_CHANNEL_COUNT; ++i) {
        // One-way ESC: the throttle output starts at 1000 us (stop).
        const uint16_t startUs = (i == THROTTLE_OUTPUT_INDEX) ? FAILSAFE_THROTTLE_US
                                                              : SERVO_PULSE_MID_US;
        _pulseUs[i] = startUs;

        // Attach the GPIO to a LEDC channel with the desired frequency and
        // resolution.  Core 3.x API — replaces ledcSetup/ledcAttachPin.
        ledcAttach(
            static_cast<uint8_t>(SERVO_PINS[i]),
            static_cast<uint32_t>(SERVO_FREQ_HZ),
            static_cast<uint8_t>(SERVO_LEDC_RESOLUTION_BITS)
        );

        // Drive the start position immediately on power-up.
        ledcWrite(
            static_cast<uint8_t>(SERVO_PINS[i]),
            usToDuty(startUs)
        );
    }
}

// ============================================================
//  Public channel control
// ============================================================

/**
 * @brief Set one servo channel to a pulse width in microseconds.
 *
 * The value is clamped to [SERVO_PULSE_MIN_US … SERVO_PULSE_MAX_US] before
 * writing, so callers need not guard against out-of-range inputs.
 *
 * @param index   Zero-based servo index (0 … SERVO_CHANNEL_COUNT-1).
 * @param pulseUs Desired pulse width in microseconds.
 */
void ServoManager::setChannel(uint8_t index, uint16_t pulseUs)
{
    if (index >= SERVO_CHANNEL_COUNT) {
        return;
    }

    // Clamp to valid servo range.
    if (pulseUs < SERVO_PULSE_MIN_US) { pulseUs = SERVO_PULSE_MIN_US; }
    if (pulseUs > SERVO_PULSE_MAX_US) { pulseUs = SERVO_PULSE_MAX_US; }

    _pulseUs[index] = pulseUs;

    // ledcWrite(pin, duty) — Core 3.x pin-addressed write.
    ledcWrite(
        static_cast<uint8_t>(SERVO_PINS[index]),
        usToDuty(pulseUs)
    );
}

/**
 * @brief Set all servo channels to the same pulse width simultaneously.
 *
 * @param pulseUs Pulse width in microseconds applied to every channel.
 */
void ServoManager::setAllChannels(uint16_t pulseUs)
{
    for (uint8_t i = 0; i < SERVO_CHANNEL_COUNT; ++i) {
        setChannel(i, pulseUs);
    }
}

/**
 * @brief Drive all channels to SERVO_PULSE_MID_US (1500 µs, centre).
 */
void ServoManager::centreAll()
{
    setAllChannels(SERVO_PULSE_MID_US);
}

/**
 * @brief Read back the last commanded pulse width for a channel.
 *
 * @param index Zero-based servo index (0 … SERVO_CHANNEL_COUNT-1).
 * @return uint16_t Last written pulse width in microseconds.
 */
uint16_t ServoManager::getChannel(uint8_t index) const
{
    if (index >= SERVO_CHANNEL_COUNT) {
        return SERVO_PULSE_MID_US;
    }
    return _pulseUs[index];
}

// ============================================================
//  Internal helpers
// ============================================================

/**
 * @brief Convert a pulse width in microseconds to an LEDC duty count.
 *
 * Uses integer arithmetic only to avoid any floating-point overhead.
 *
 *   duty = (pulseUs * LEDC_FULL_DUTY) / PWM_PERIOD_US
 *
 * Overflow safety:
 *   max intermediate = 2000 * 16384 = 32 768 000 < 2^32 (4 294 967 295). Safe.
 *
 * @param pulseUs Pulse width in microseconds (assumed already clamped).
 * @return uint32_t LEDC duty register value.
 */
uint32_t ServoManager::usToDuty(uint16_t pulseUs)
{
    return (static_cast<uint32_t>(pulseUs) * LEDC_FULL_DUTY) / PWM_PERIOD_US;
}

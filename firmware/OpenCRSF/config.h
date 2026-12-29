/**
 * @file config.h
 * @brief Central configuration for OpenCRSF — CRSF to PWM converter.
 *
 * All hardware pin assignments, timing constants, and tunable parameters
 * are defined here. Modify this file to adapt the firmware to different
 * hardware layouts without touching any logic files.
 *
 * @project OpenCRSF
 * @target  ESP32-C3 SuperMini
 * @license MIT
 */

#pragma once

#include <cstdint>

// ============================================================
//  UART / CRSF
// ============================================================

/** GPIO pin connected to the ELRS receiver TX line (ESP32 receives here). */
static constexpr uint8_t PIN_CRSF_RX = 20;

/** GPIO pin connected to the ELRS receiver RX line (ESP32 transmits here). */
static constexpr uint8_t PIN_CRSF_TX = 21;

/** CRSF protocol baud rate (ExpressLRS default). */
static constexpr uint32_t CRSF_BAUD = 420000;

/** UART hardware peripheral index used for CRSF. */
static constexpr uint8_t CRSF_UART_NUM = 1;

// ============================================================
//  CRSF Protocol Constants
// ============================================================

/** Sync byte that begins every CRSF frame. */
static constexpr uint8_t CRSF_SYNC_BYTE = 0xC8;

/** Frame type identifier for RC channels (packed 11-bit). */
static constexpr uint8_t CRSF_FRAMETYPE_RC_CHANNELS_PACKED = 0x16;

/** Frame type identifier for link statistics. */
static constexpr uint8_t CRSF_FRAMETYPE_LINK_STATISTICS = 0x14;

/** Maximum total CRSF frame length in bytes (sync + len + payload + CRC). */
static constexpr uint8_t CRSF_MAX_FRAME_LEN = 64;

/** Number of RC channels defined by the CRSF specification. */
static constexpr uint8_t CRSF_NUM_CHANNELS = 16;

/** Minimum valid CRSF channel value (11-bit). */
static constexpr uint16_t CRSF_CHANNEL_MIN = 172;

/** Center CRSF channel value (11-bit). */
static constexpr uint16_t CRSF_CHANNEL_MID = 992;

/** Maximum valid CRSF channel value (11-bit). */
static constexpr uint16_t CRSF_CHANNEL_MAX = 1811;

/**
 * Timeout in milliseconds after which a CRSF stream is considered lost.
 * ExpressLRS transmits at up to 500 Hz; 500 ms covers many missed frames.
 */
static constexpr uint32_t CRSF_TIMEOUT_MS = 500;

// ============================================================
//  PWM / Servo Output
// ============================================================

/** Number of servo PWM channels exported by this board. */
static constexpr uint8_t SERVO_CHANNEL_COUNT = 6;

/** PWM output GPIO pins in channel order CH1 … CH6. */
static constexpr uint8_t SERVO_PINS[SERVO_CHANNEL_COUNT] = {0, 1, 2, 3, 4, 6};

/** Servo PWM update frequency in Hz (standard analogue servo = 50 Hz). */
static constexpr uint16_t SERVO_FREQ_HZ = 50;

/** Minimum servo pulse width in microseconds. */
static constexpr uint16_t SERVO_PULSE_MIN_US = 1000;

/** Centre / neutral servo pulse width in microseconds. */
static constexpr uint16_t SERVO_PULSE_MID_US = 1500;

/** Maximum servo pulse width in microseconds. */
static constexpr uint16_t SERVO_PULSE_MAX_US = 2000;

/**
 * LEDC timer resolution in bits.
 * 14-bit at 50 Hz gives ~1.22 µs resolution per step, well within spec.
 */
static constexpr uint8_t SERVO_LEDC_RESOLUTION_BITS = 14;

// ============================================================
//  Status LED
// ============================================================

/** GPIO pin driving the status LED (active HIGH). */
static constexpr uint8_t PIN_STATUS_LED = 5;

/** LED blink period (ms) when no receiver is detected — slow blink. */
static constexpr uint32_t LED_BLINK_NO_SIGNAL_MS = 1000;

/** LED blink period (ms) during failsafe — fast blink. */
static constexpr uint32_t LED_BLINK_FAILSAFE_MS = 150;

// ============================================================
//  Failsafe
// ============================================================

/**
 * Pulse width applied to the throttle channel (CH3) during failsafe.
 * Set to neutral / disarmed position.
 */
static constexpr uint16_t FAILSAFE_THROTTLE_US = SERVO_PULSE_MID_US;

/**
 * Pulse width applied to all steering / control channels during failsafe.
 * Centre position ensures the vehicle / aircraft holds straight.
 */
static constexpr uint16_t FAILSAFE_STEERING_US = SERVO_PULSE_MID_US;

/**
 * Restart the ESP32 if the main loop stops for this long. The PWM hardware
 * keeps repeating the last throttle pulse on its own if the code freezes.
 */
static constexpr uint32_t WATCHDOG_TIMEOUT_MS = 1000;

// ============================================================
//  Mapping: CRSF input → ELRS/servo channel assignments
// ============================================================

/**
 * Maps SERVO output index [0..5] to CRSF channel index [0..15].
 * Default: servo 0 = CH1, servo 1 = CH2, … (identity mapping).
 * Modify here for custom channel ordering without touching logic.
 */
static constexpr uint8_t CHANNEL_MAP[SERVO_CHANNEL_COUNT] = {0, 1, 2, 3, 4, 5};

// ============================================================
//  Drive mode: D / P / R gear switch and brake button
// ============================================================

/**
 * true  = car mode: the throttle output follows the gear switch and brake.
 * false = plain converter: the throttle stick is passed through (v1 behaviour).
 */
static constexpr bool DRIVE_MODE_ENABLED = true;

/** Servo output index that drives the ESC (2 = CH3 connector). */
static constexpr uint8_t THROTTLE_OUTPUT_INDEX = 2;

/** CRSF channel index of the 3-position gear switch (6 = CH7). */
static constexpr uint8_t GEAR_CRSF_CHANNEL = 6;

/** CRSF channel index of the momentary brake button (7 = CH8). */
static constexpr uint8_t BRAKE_CRSF_CHANNEL = 7;

/** Gear switch: below GEAR_LOW_US = D, above GEAR_HIGH_US = R, between = P. */
static constexpr uint16_t GEAR_LOW_US  = 1250;
static constexpr uint16_t GEAR_HIGH_US = 1750;

/** Set to true if D and R are swapped on your switch. */
static constexpr bool GEAR_SWITCH_INVERTED = false;

/** Brake channel at or above this value means the button is pressed. */
static constexpr uint16_t BRAKE_PRESSED_US = 1700;

/** Stick at or below this value counts as zero throttle. */
static constexpr uint16_t THROTTLE_IDLE_US = 1050;

/** Pulse sent while braking. Raise towards 1500 for a softer brake. */
static constexpr uint16_t BRAKE_PULSE_US = SERVO_PULSE_MIN_US;

/**
 * After the brake is released, this light brake pulse is held for
 * BRAKE_REPEAT_MS. The ESC never sees neutral in that time, so pressing the
 * brake again brakes instead of starting reverse. The pulse must be outside
 * the ESC's neutral dead band. BRAKE_REPEAT_MS = 0 turns this off.
 */
static constexpr uint16_t BRAKE_HOLD_US   = 1400;
static constexpr uint32_t BRAKE_REPEAT_MS = 1000;

/**
 * Pulse at full stick in R: 1250 = half reverse.
 * Lower towards 1000 for faster reverse, raise towards 1500 for slower.
 */
static constexpr uint16_t REVERSE_FULL_US = 1250;

/**
 * R stays in neutral until this long after the last forward throttle.
 * There is no speed sensor, so this does not prove that the car has stopped.
 */
static constexpr uint32_t REVERSE_DELAY_MS = 1500;

/** Forward pulse above neutral at which the ESC is assumed to be driving. */
static constexpr uint16_t ESC_FORWARD_MARGIN_US = 60;

/**
 * Forward-to-reverse sequence: brake tap, then neutral, then reverse.
 * It starts when R is selected, before the throttle is raised.
 * Increase the times if the ESC brakes instead of reversing in R.
 */
static constexpr uint16_t REVERSE_TAP_US     = 1250;
static constexpr uint32_t REVERSE_TAP_MS     = 400;
static constexpr uint32_t REVERSE_NEUTRAL_MS = 400;

// ============================================================
//  Future extension hooks (compile-time feature flags)
// ============================================================

/** Enable SBUS output support (not yet implemented). */
static constexpr bool FEATURE_SBUS_OUT = false;

/** Enable IBUS output support (not yet implemented). */
static constexpr bool FEATURE_IBUS_OUT = false;

/** Enable PPM output support (not yet implemented). */
static constexpr bool FEATURE_PPM_OUT = false;

/** Enable battery telemetry forwarding (not yet implemented). */
static constexpr bool FEATURE_BATTERY_TELEMETRY = false;

/** Enable WiFi / web configuration portal (not yet implemented). */
static constexpr bool FEATURE_WIFI_CONFIG = false;

/** Enable OTA firmware update support (not yet implemented). */
static constexpr bool FEATURE_OTA = false;

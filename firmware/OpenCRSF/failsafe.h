/**
 * @file failsafe.h
 * @brief Failsafe and signal-loss state machine for OpenCRSF.
 *
 * Tracks the link state, drives the status LED, and tells the main
 * sketch what servo positions to command when the CRSF signal is absent.
 *
 * State transitions
 * -----------------
 *
 *   ┌──────────────┐    signal lost > CRSF_TIMEOUT_MS    ┌──────────────┐
 *   │   CONNECTED  │ ─────────────────────────────────── │  FAILSAFE    │
 *   │  LED solid   │ ◄─────────────────────────────────  │  LED fast    │
 *   └──────────────┘     valid frame received             │  blink       │
 *          ▲                                              └──────────────┘
 *          │  valid frame received
 *   ┌──────┴───────┐
 *   │  NO_SIGNAL   │   (boot state — receiver not yet seen)
 *   │  LED slow    │
 *   │  blink       │
 *   └──────────────┘
 *
 * The failsafe conditions applied to servo outputs are:
 *   - CH3 (throttle) → FAILSAFE_THROTTLE_US  (neutral / disarmed)
 *   - All other channels → FAILSAFE_STEERING_US (centre)
 *
 * @project OpenCRSF
 * @license MIT
 */

#pragma once

#include <Arduino.h>
#include "config.h"

// ============================================================
//  Link state enumeration
// ============================================================

/**
 * @enum LinkState
 * @brief Represents the three distinct link health states.
 */
enum class LinkState : uint8_t {
    NO_SIGNAL,  ///< Receiver has never been seen since boot.
    CONNECTED,  ///< Valid CRSF frames are being received.
    FAILSAFE    ///< Signal was present but has now been lost.
};

// ============================================================
//  FailsafeManager class
// ============================================================

/**
 * @class FailsafeManager
 * @brief Manages link state transitions, LED signalling, and failsafe logic.
 *
 * Usage (in main sketch):
 * @code
 *   FailsafeManager fs;
 *   fs.begin();
 *
 *   // In loop(), after crsf.update():
 *   if (crsf.hasNewFrame()) {
 *       fs.onFrameReceived();
 *   }
 *   fs.update();   // handles LED and state transitions
 *
 *   // Decide servo positions:
 *   if (fs.isFailsafe()) {
 *       servo.setChannel(2, fs.failsafeThrottleUs());
 *       // … etc.
 *   }
 * @endcode
 */
class FailsafeManager {
public:
    // ----------------------------------------------------------
    //  Lifecycle
    // ----------------------------------------------------------

    /**
     * @brief Initialise the status LED GPIO and reset internal state.
     *
     * Must be called once from setup().
     */
    void begin();

    /**
     * @brief Service the failsafe state machine and LED blink logic.
     *
     * Call every iteration of loop().  Non-blocking; uses millis() internally.
     */
    void update();

    // ----------------------------------------------------------
    //  Event input
    // ----------------------------------------------------------

    /**
     * @brief Notify the failsafe manager that a valid CRSF frame arrived.
     *
     * Transitions the state to CONNECTED and resets the loss timer.
     * Call this once per decoded RC frame.
     */
    void onFrameReceived();

    // ----------------------------------------------------------
    //  State queries
    // ----------------------------------------------------------

    /**
     * @brief Returns true when the link is currently in FAILSAFE state.
     *
     * In this state the caller should command the configured failsafe
     * servo positions instead of the live CRSF channel values.
     *
     * @return bool True → apply failsafe positions.
     */
    bool isFailsafe() const;

    /**
     * @brief Returns true when no receiver has been seen since boot.
     *
     * @return bool True → still in NO_SIGNAL state.
     */
    bool isNoSignal() const;

    /**
     * @brief Returns the current link state enum value.
     *
     * @return LinkState Current state.
     */
    LinkState linkState() const;

    // ----------------------------------------------------------
    //  Failsafe position helpers
    // ----------------------------------------------------------

    /**
     * @brief Failsafe pulse width for the throttle channel.
     *
     * Returns FAILSAFE_THROTTLE_US as defined in config.h.
     *
     * @return uint16_t Pulse width in microseconds.
     */
    static uint16_t failsafeThrottleUs();

    /**
     * @brief Failsafe pulse width for non-throttle channels.
     *
     * Returns FAILSAFE_STEERING_US as defined in config.h.
     *
     * @return uint16_t Pulse width in microseconds.
     */
    static uint16_t failsafeSteeringUs();

private:
    // ----------------------------------------------------------
    //  State
    // ----------------------------------------------------------

    /** Current link health state. */
    LinkState _state = LinkState::NO_SIGNAL;

    /** Timestamp when the last valid frame arrived (millis()). */
    uint32_t _lastFrameMs = 0;

    /** LED state: true = ON, false = OFF. */
    bool _ledOn = false;

    /** Timestamp of the last LED toggle (millis()). */
    uint32_t _lastLedToggleMs = 0;

    // ----------------------------------------------------------
    //  Internal helpers
    // ----------------------------------------------------------

    /**
     * @brief Evaluate whether a state transition is required.
     *
     * Checks elapsed time since _lastFrameMs and promotes state from
     * CONNECTED → FAILSAFE when CRSF_TIMEOUT_MS has elapsed.
     * NO_SIGNAL remains until the first frame is received.
     */
    void updateState();

    /**
     * @brief Drive the status LED according to the current state.
     *
     *  NO_SIGNAL → blink every LED_BLINK_NO_SIGNAL_MS ms
     *  CONNECTED → solid ON
     *  FAILSAFE  → blink every LED_BLINK_FAILSAFE_MS ms
     */
    void updateLed();

    /**
     * @brief Set the physical LED pin HIGH or LOW.
     *
     * @param on true = LED on, false = LED off.
     */
    static void setLed(bool on);
};

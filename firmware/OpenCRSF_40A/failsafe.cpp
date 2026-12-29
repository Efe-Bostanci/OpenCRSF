/**
 * @file failsafe.cpp
 * @brief Failsafe state machine and LED signalling implementation.
 *
 * This module is entirely timer-driven via millis(); no blocking calls
 * are used.  It co-operates with the CRSF parser (which detects frame
 * loss) but does not depend on it directly — the main sketch mediates.
 *
 * @project OpenCRSF
 * @license MIT
 */

#include "failsafe.h"
#include <Arduino.h>

// ============================================================
//  Lifecycle
// ============================================================

void FailsafeManager::begin()
{
    pinMode(PIN_STATUS_LED, OUTPUT);

    // Begin in the NO_SIGNAL state with the LED off.
    _state           = LinkState::NO_SIGNAL;
    _lastFrameMs     = 0;
    _ledOn           = false;
    _lastLedToggleMs = millis();

    setLed(false);
}

// ============================================================
//  Main update — call every loop iteration
// ============================================================

void FailsafeManager::update()
{
    updateState();
    updateLed();
}

// ============================================================
//  Event input
// ============================================================

void FailsafeManager::onFrameReceived()
{
    _lastFrameMs = millis();
    _state       = LinkState::CONNECTED;
}

// ============================================================
//  State queries
// ============================================================

bool FailsafeManager::isFailsafe() const
{
    return _state == LinkState::FAILSAFE;
}

bool FailsafeManager::isNoSignal() const
{
    return _state == LinkState::NO_SIGNAL;
}

LinkState FailsafeManager::linkState() const
{
    return _state;
}

// ============================================================
//  Static failsafe positions
// ============================================================

uint16_t FailsafeManager::failsafeThrottleUs()
{
    return FAILSAFE_THROTTLE_US;
}

uint16_t FailsafeManager::failsafeSteeringUs()
{
    return FAILSAFE_STEERING_US;
}

// ============================================================
//  Internal — state transition logic
// ============================================================

void FailsafeManager::updateState()
{
    // From NO_SIGNAL: stay here until onFrameReceived() is called.
    // (Transition handled inside onFrameReceived().)

    // From CONNECTED: check whether the timeout has elapsed.
    if (_state == LinkState::CONNECTED) {
        const uint32_t elapsed = millis() - _lastFrameMs;
        if (elapsed > CRSF_TIMEOUT_MS) {
            _state = LinkState::FAILSAFE;
        }
    }

    // FAILSAFE persists until onFrameReceived() is called again.
}

// ============================================================
//  Internal — LED blink logic
// ============================================================

void FailsafeManager::updateLed()
{
    const uint32_t now = millis();

    switch (_state) {

        case LinkState::NO_SIGNAL:
            // Slow blink — toggle every half-period.
            if ((now - _lastLedToggleMs) >= (LED_BLINK_NO_SIGNAL_MS / 2u)) {
                _ledOn           = !_ledOn;
                _lastLedToggleMs = now;
                setLed(_ledOn);
            }
            break;

        case LinkState::CONNECTED:
            // Solid ON — set once; no need to toggle repeatedly.
            if (!_ledOn) {
                _ledOn = true;
                setLed(true);
                _lastLedToggleMs = now;
            }
            break;

        case LinkState::FAILSAFE:
            // Fast blink — toggle every half-period.
            if ((now - _lastLedToggleMs) >= (LED_BLINK_FAILSAFE_MS / 2u)) {
                _ledOn           = !_ledOn;
                _lastLedToggleMs = now;
                setLed(_ledOn);
            }
            break;
    }
}

// ============================================================
//  Internal — physical LED driver
// ============================================================

void FailsafeManager::setLed(bool on)
{
    digitalWrite(PIN_STATUS_LED, on ? HIGH : LOW);
}

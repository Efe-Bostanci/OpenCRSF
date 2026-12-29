/**
 * @file drive_mode.cpp
 * @brief D / P / R gear selector and brake logic implementation.
 *
 * @project OpenCRSF
 * @license MIT
 */

#include "drive_mode.h"

uint16_t DriveMode::update(uint16_t stickUs, uint16_t gearUs, uint16_t brakeUs, uint32_t nowMs)
{
    const Gear requested = decodeGear(gearUs);
    if (requested != _gear) {
        _gear      = requested;
        _locked    = true;
        _braking   = false;
        _brakeHold = false;
        _step      = ReverseStep::IDLE;
    }

    if (_drove && nowMs - _droveMs >= REVERSE_DELAY_MS) {
        _drove = false;
    }

    const bool stickIdle = stickUs <= THROTTLE_IDLE_US;
    if (stickIdle) {
        _locked = false;
    }

    if (_gear == Gear::PARK) {
        return SERVO_PULSE_MID_US;
    }

    if (brakeUs >= BRAKE_PRESSED_US) {
        // Lower the stick before driving again, so releasing the brake
        // with the throttle open cannot launch the car.
        _locked = true;
        _step   = ReverseStep::IDLE;

        // Only the first low pulse after driving forward brakes. One sent after
        // neutral would start reverse, so once the hold below has ended the
        // brake stays off until the car drives again.
        if (_gear == Gear::DRIVE && (_braking || _brakeHold || _escForward)) {
            _braking    = true;
            _brakeHold  = false;
            _escForward = false;
            return BRAKE_PULSE_US;
        }
        return SERVO_PULSE_MID_US;
    }
    if (_braking) {
        _braking   = false;
        _brakeHold = true;
        _holdMs    = nowMs;
    }

    if (_gear == Gear::REVERSE && !_locked) {
        // Runs with the stick lowered too, so the ESC is already prepared for
        // reverse when the throttle is raised.
        return reversePulse(stickIdle ? THROTTLE_IDLE_US : stickUs, nowMs);
    }

    if (_locked || stickIdle) {
        _step = ReverseStep::IDLE;
        if (_brakeHold && nowMs - _holdMs < BRAKE_REPEAT_MS) {
            return BRAKE_HOLD_US > BRAKE_PULSE_US ? BRAKE_HOLD_US : BRAKE_PULSE_US;
        }
        _brakeHold = false;
        return SERVO_PULSE_MID_US;
    }
    _brakeHold = false;

    const uint16_t pulseUs = scaleStick(stickUs, SERVO_PULSE_MAX_US);
    _drove   = true;
    _droveMs = nowMs;
    if (pulseUs >= SERVO_PULSE_MID_US + ESC_FORWARD_MARGIN_US) {
        _escForward = true;
    }
    return pulseUs;
}

void DriveMode::onLinkLost()
{
    _locked    = true;
    _braking   = false;
    _brakeHold = false;
    _step      = ReverseStep::IDLE;
}

Gear DriveMode::decodeGear(uint16_t gearUs)
{
    if (gearUs < GEAR_LOW_US)  { return GEAR_SWITCH_INVERTED ? Gear::REVERSE : Gear::DRIVE; }
    if (gearUs > GEAR_HIGH_US) { return GEAR_SWITCH_INVERTED ? Gear::DRIVE : Gear::REVERSE; }
    return Gear::PARK;
}

/** Map stick travel above idle to neutral…fullUs (fullUs may be below neutral). */
uint16_t DriveMode::scaleStick(uint16_t stickUs, uint16_t fullUs)
{
    if (stickUs > SERVO_PULSE_MAX_US) { stickUs = SERVO_PULSE_MAX_US; }

    const int32_t travel = static_cast<int32_t>(stickUs) - THROTTLE_IDLE_US;
    const int32_t range  = static_cast<int32_t>(SERVO_PULSE_MAX_US) - THROTTLE_IDLE_US;
    const int32_t span   = static_cast<int32_t>(fullUs) - SERVO_PULSE_MID_US;
    return static_cast<uint16_t>(SERVO_PULSE_MID_US + (travel * span) / range);
}

uint16_t DriveMode::reversePulse(uint16_t stickUs, uint32_t nowMs)
{
    if (_step == ReverseStep::IDLE) {
        if (_drove) { return SERVO_PULSE_MID_US; }
        _step       = _escForward ? ReverseStep::BRAKE_TAP : ReverseStep::ACTIVE;
        _stepMs     = nowMs;
        _escForward = false;
    }
    if (_step == ReverseStep::BRAKE_TAP) {
        if (nowMs - _stepMs < REVERSE_TAP_MS) { return REVERSE_TAP_US; }
        _step   = ReverseStep::NEUTRAL;
        _stepMs = nowMs;
    }
    if (_step == ReverseStep::NEUTRAL) {
        if (nowMs - _stepMs < REVERSE_NEUTRAL_MS) { return SERVO_PULSE_MID_US; }
        _step = ReverseStep::ACTIVE;
    }
    return scaleStick(stickUs, REVERSE_FULL_US);
}

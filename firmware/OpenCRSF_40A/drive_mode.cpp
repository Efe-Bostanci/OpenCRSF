/**
 * @file drive_mode.cpp
 * @brief Throttle switch and cut logic for a one-way ESC.
 *
 * @project OpenCRSF
 * @license MIT
 */

#include "drive_mode.h"

uint16_t DriveMode::update(uint16_t stickUs, uint16_t gearUs, uint16_t brakeUs, uint32_t)
{
    const Gear requested = decodeGear(gearUs);
    if (requested != _gear) {
        _gear   = requested;
        _locked = true;
    }

    const bool stickIdle = stickUs <= THROTTLE_IDLE_US;
    if (stickIdle) {
        _locked = false;
    }
    if (brakeUs >= BRAKE_PRESSED_US) {
        _locked = true;
    }

    if (_gear != Gear::DRIVE || _locked || stickIdle) {
        return SERVO_PULSE_MIN_US;
    }
    return stickUs;
}

void DriveMode::onLinkLost()
{
    _locked = true;
}

Gear DriveMode::decodeGear(uint16_t gearUs)
{
    if (gearUs < GEAR_LOW_US)  { return GEAR_SWITCH_INVERTED ? Gear::REVERSE : Gear::DRIVE; }
    if (gearUs > GEAR_HIGH_US) { return GEAR_SWITCH_INVERTED ? Gear::DRIVE : Gear::REVERSE; }
    return Gear::PARK;
}

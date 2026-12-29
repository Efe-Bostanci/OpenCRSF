# Changelog

Firmware versions are independent of hardware revisions.

## [2.2.0] - 2026-12-29

### Added

- `OpenCRSF_40A`: a separate firmware for one-way ESCs, where 1000 µs means stop.

### Changed

- The brake tap and pause before reverse now start when R is selected, so one push of the
  throttle is enough. Both last 400 ms instead of 200 ms.

## [2.1.0] - 2026-12-28

### Added

- Watchdog: the ESP32 restarts if the main loop freezes for 1 second.
- R stays in neutral until 1.5 s after the last forward throttle (`REVERSE_DELAY_MS`).
- The brake can be pressed again within 1 s of releasing it. A light brake pulse is held
  in between (`BRAKE_HOLD_US`, `BRAKE_REPEAT_MS`).

### Changed

- Reverse is limited to half by default (`REVERSE_FULL_US` 1000 → 1250).

### Fixed

- A computer that stopped reading the USB serial port could block the main loop, and the
  failsafe with it, for seconds. Diagnostics are now dropped instead.

## [2.0.0] - 2026-12-27

### Added

- D / P / R gear selection on CH7 and a brake button on CH8.
- Automatic brake, neutral, reverse sequence for "forward / brake / reverse" ESCs.
- Throttle lock at power-up, after a gear change, after braking and after signal loss.
- Host tests and a GitHub Actions build.
- User guides in English and Turkish.

### Changed

- CH3 no longer passes the stick through: zero throttle is now at the bottom of the
  stick. Set `DRIVE_MODE_ENABLED = false` in `config.h` for the v1 behaviour.
- PWM outputs start immediately at power-up instead of after the 1.5 s USB wait.

### Fixed

- A corrupted CRSF length byte (254 or 255) overflowed an 8-bit sum and made the parser
  read outside its buffer, which could crash the ESP32.

## [1.0.0] - 2026-07-16

- CRSF parser, six 50 Hz PWM outputs, failsafe, status LED and serial diagnostics.

[2.2.0]: https://github.com/Efe-Bostanci/OpenCRSF/compare/32fa35f...ccad485
[2.1.0]: https://github.com/Efe-Bostanci/OpenCRSF/compare/16ab8aa...32fa35f
[2.0.0]: https://github.com/Efe-Bostanci/OpenCRSF/compare/v1.0.0...16ab8aa
[1.0.0]: https://github.com/Efe-Bostanci/OpenCRSF/tree/v1.0.0

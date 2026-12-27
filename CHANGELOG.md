# Changelog

Firmware versions are independent of hardware revisions.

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

[2.0.0]: https://github.com/Efe-Bostanci/OpenCRSF/compare/v1.0.0...v2.0.0
[1.0.0]: https://github.com/Efe-Bostanci/OpenCRSF/tree/v1.0.0

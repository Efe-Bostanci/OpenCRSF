# OpenCRSF

[![Firmware](https://github.com/Efe-Bostanci/OpenCRSF/actions/workflows/firmware.yml/badge.svg)](https://github.com/Efe-Bostanci/OpenCRSF/actions/workflows/firmware.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

**An ESP32-C3 board that connects an ExpressLRS receiver to standard RC servos and ESCs.**

OpenCRSF reads the receiver's CRSF signal and drives six PWM outputs. Firmware v2 adds
car-style controls: a D / P / R gear switch and a brake button.

📖 **User guide:** [English](docs/user-guide.md) · [Türkçe](docs/kullanim-kilavuzu.md)

![OpenCRSF system architecture](docs/diagrams/opencrsf-system-architecture.png)

## Features

- CRSF parser written from scratch, with no external libraries
- Six 50 Hz PWM outputs, 1000 to 2000 µs
- D / P / R gears and brake for "forward / brake / reverse" car ESCs
- Separate firmware for one-way ESCs
- Throttle lock at power-up, after gear changes and after signal loss
- Failsafe after 500 ms without a signal
- Status LED and USB serial diagnostics
- Automated tests and firmware build
- 3D-printable enclosure for the V2.1 board

## Quick start

1. Open the firmware for your ESC in Arduino IDE 2 with the esp32 board package 3.x:
   - Two-way car ESC: [`OpenCRSF.ino`](firmware/OpenCRSF/OpenCRSF.ino)
   - One-way ESC without reverse: [`OpenCRSF_40A.ino`](firmware/OpenCRSF_40A/OpenCRSF_40A.ino)
2. Select **ESP32C3 Dev Module**, enable **USB CDC On Boot** and upload.
3. On the radio, assign the gear switch to **CH7** and the brake button to **CH8**.
4. Follow the [user guide](docs/user-guide.md) for the first test, with the wheels off the
   ground.

> [!IMPORTANT]
> Upgrading from v1 changes CH3: zero throttle is now at the bottom of the stick, and the
> motor stays off until CH7 is set up. For a plain six-channel converter, set
> `DRIVE_MODE_ENABLED = false` in `config.h`.

## Controls in v2

| Control | Channel | Function |
|---|---|---|
| Throttle stick | CH3 | Zero at the bottom, full at the top |
| 3-position switch | CH7 | D (forward), P (motor off), R (reverse) |
| Momentary button | CH8 | Brake |

## Status

| Part | Version | Status |
|---|---|---|
| Firmware, two-way ESC | [2.2.0](CHANGELOG.md) | Forward and reverse work on a car with a 120A ESC |
| Firmware, one-way ESC | [2.2.0](CHANGELOG.md) | Works on the bench with a 40A ESC |
| Hardware V1 | 1.0 | Built and tested |
| Hardware V2 | 2.1 | Manufactured, assembled and working |
| Enclosure | for V2.1 | Printed and fits |
| Hardware V3 | – | Planned: buck-regulated electronics rail |

Next: publish the V2.1 schematic and production files.

## Documentation

| Document | Content |
|---|---|
| [User guide](docs/user-guide.md) | Radio setup, first test, driving, troubleshooting |
| [Firmware](docs/firmware.md) | Pins, channels, drive logic, settings |
| [Hardware](docs/hardware.md) | Revisions, power protection, connections |
| [Enclosure](hardware/enclosure/README.md) | 3D-print files, print settings, assembly |
| [Building](firmware/README.md) | Toolchain and source files |
| [Tests](tests/README.md) | Running the tests on a PC |
| [Changelog](CHANGELOG.md) | Version history |

## Background

I was moving an RC car from a FlySky FC-CT6B to a RadioMaster radio with an ELRS receiver.
The receiver outputs CRSF, but the servos and ESC need PWM. The converters I found were
expensive or hard to get, so I built one.

The first prototype worked with six servos and a motor. In a later test, connecting the BEC
damaged the ELRS receiver. That failure turned the project from a signal converter into a
board with its own power protection, which became V2.

## Author

**Efe Bostancı**, Electrical and Electronics Engineering student
[GitHub](https://github.com/Efe-Bostanci) · [LinkedIn](https://www.linkedin.com/in/efe-bostanci-0b3997233)

Released under the [MIT License](LICENSE).

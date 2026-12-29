# Firmware

Current version: **2.2.0** ([changelog](../CHANGELOG.md)). It runs on V1 and V2 hardware.

## Choose the firmware for your ESC

| Folder | ESC | CH3 at rest | Tested with |
|---|---|---|---|
| [`OpenCRSF`](OpenCRSF) | Two-way car ESC (forward / brake / reverse) | 1500 µs | 120A brushless ESC, on the car |
| [`OpenCRSF_40A`](OpenCRSF_40A) | One-way ESC without reverse | 1000 µs | 40A ESC, bench test |

> [!WARNING]
> Do not mix them. 1500 µs is half throttle for a one-way ESC, and 1000 µs can be full
> brake or reverse for a car ESC.

In `OpenCRSF_40A` the motor runs only in D. P, R, the CH8 button and signal loss stop it.

## Build and upload

1. Install Arduino IDE 2 and the **esp32 by Espressif Systems** board package, version 3.x
   (built with 3.3.10). No other libraries are needed.
2. Open `OpenCRSF/OpenCRSF.ino` or `OpenCRSF_40A/OpenCRSF_40A.ino`.
3. Select **ESP32C3 Dev Module** and set **USB CDC On Boot** to **Enabled**.
4. Select the port and upload.

With `arduino-cli`:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc firmware/OpenCRSF
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc firmware/OpenCRSF_40A
```

If the board is not detected, hold **BOOT** while pressing **RESET**.

## Source files

| File | Purpose |
|---|---|
| `OpenCRSF.ino`, `OpenCRSF_40A.ino` | Main loop; connects the modules |
| `config.h` | Pins, channels, timing and drive settings |
| `crsf.*` | CRSF frame parser |
| `crc.*` | CRC-8/DVB-S2 |
| `drive_mode.*` | D / P / R gears and brake |
| `servo.*` | PWM outputs |
| `failsafe.*` | Signal-loss handling and status LED |

To get v1 back, check out the [`v1.0.0`](https://github.com/Efe-Bostanci/OpenCRSF/tree/v1.0.0) tag.
See [firmware documentation](../docs/firmware.md) for how it works.

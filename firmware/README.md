# Firmware

Current version: **2.0.0** ([changelog](../CHANGELOG.md)). It runs on V1 and V2 hardware.

## Build and upload

1. Install Arduino IDE 2 and the **esp32 by Espressif Systems** board package, version 3.x
   (built with 3.3.10). No other libraries are needed.
2. Open `OpenCRSF/OpenCRSF.ino`.
3. Select **ESP32C3 Dev Module** and set **USB CDC On Boot** to **Enabled**.
4. Select the port and upload.

With `arduino-cli`:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc firmware/OpenCRSF
```

If the board is not detected, hold **BOOT** while pressing **RESET**.

## Source files

| File | Purpose |
|---|---|
| `OpenCRSF.ino` | Main loop; connects the modules |
| `config.h` | Pins, channels, timing and drive settings |
| `crsf.*` | CRSF frame parser |
| `crc.*` | CRC-8/DVB-S2 |
| `drive_mode.*` | D / P / R gears and brake |
| `servo.*` | PWM outputs |
| `failsafe.*` | Signal-loss handling and status LED |

To get v1 back, check out the [`v1.0.0`](https://github.com/Efe-Bostanci/OpenCRSF/tree/v1.0.0) tag.
See [firmware documentation](../docs/firmware.md) for how it works.

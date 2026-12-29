# Firmware documentation

This page describes the two-way car ESC version. For ESCs without reverse, see
[`OpenCRSF_40A`](../firmware/README.md#choose-the-firmware-for-your-esc).

```text
ELRS receiver → CRSF, 420000 baud → parser → drive mode (CH3) → 6 × PWM, 50 Hz
                                           → other channels   ↗
```

The main loop does not block. `failsafe` takes over when frames stop arriving.

## Pins

| GPIO | Function |
|---|---|
| 0, 1, 2, 3, 4, 6 | PWM outputs CH1 to CH6 |
| 5 | Status LED |
| 20 | CRSF RX (receiver TX) |
| 21 | CRSF TX (receiver RX) |

## Channels

| CRSF channel | Use |
|---|---|
| CH1, CH2, CH4, CH5, CH6 | Passed to the matching PWM output |
| CH3 | Throttle stick, processed by the drive mode |
| CH7 | Gear: below 1250 µs = D, above 1750 µs = R, between = P |
| CH8 | Brake: pressed at 1700 µs or more |

CRSF values 172 to 1811 map to 1000 to 2000 µs. If CH7 is not set up on the radio it
normally stays centred, which selects P.

## Drive mode

The ESC neutral is 1500 µs. In D the stick maps to 1500…2000 µs, in R to 1500…1250 µs.
P always outputs 1500 µs.

A "forward / brake / reverse" ESC treats the first pulse below neutral after driving
forward as a brake, and the next one as reverse. The firmware handles this in two places:

- **Reverse after forward:** R stays in neutral until 1.5 s after the last forward
  throttle. It then sends a brake tap (1250 µs, 400 ms) and neutral (400 ms) by itself,
  with the stick still lowered. After that the throttle drives backward directly.
- **Brake:** only one brake pulse is sent after each forward drive. It lasts as long as
  the button is held. After release a light brake pulse (1400 µs) is kept for 1 s. The
  ESC does not see neutral in that time, so the brake can be pressed again.

The board has no speed sensor. If the car is still rolling when R is used, the ESC may
brake instead of reversing until the stick is lowered and raised again.

The throttle is locked at neutral after power-up, a gear change, braking or signal loss.
Lowering the stick unlocks it.

## Settings

| Constant in `config.h` | Default | Purpose |
|---|---|---|
| `DRIVE_MODE_ENABLED` | `true` | `false` passes CH3 through as in v1 |
| `GEAR_CRSF_CHANNEL`, `BRAKE_CRSF_CHANNEL` | 6, 7 | Zero-based channels (CH7, CH8) |
| `GEAR_SWITCH_INVERTED` | `false` | Swaps D and R |
| `BRAKE_PULSE_US` | 1000 | Brake strength |
| `BRAKE_HOLD_US`, `BRAKE_REPEAT_MS` | 1400, 1000 | Light brake that allows a repeated press; 0 ms turns it off |
| `REVERSE_FULL_US` | 1250 | Reverse speed limit (1000 = full) |
| `REVERSE_DELAY_MS` | 1500 | Wait between forward throttle and reverse |
| `REVERSE_TAP_US`, `REVERSE_TAP_MS`, `REVERSE_NEUTRAL_MS` | 1250, 400, 400 | Reverse sequence |
| `CRSF_TIMEOUT_MS` | 500 | Failsafe delay |
| `WATCHDOG_TIMEOUT_MS` | 1000 | Restart delay if the main loop freezes |

## Failsafe and status LED

After 500 ms without a valid frame, every output goes to 1500 µs. This is neutral for a
car ESC, but **half throttle for a one-way ESC**: use
[`OpenCRSF_40A`](../firmware/README.md#choose-the-firmware-for-your-esc) with those.

| LED | Meaning |
|---|---|
| Slow blink | No receiver since power-up |
| Solid | Connected |
| Fast blink | Signal lost |

## Watchdog

The PWM hardware repeats the last pulse even if the code freezes. The ESP32 task watchdog
therefore restarts the chip when the main loop stops for 1 second. The throttle is locked
after the restart, and the serial port reports that the watchdog caused it.

## Diagnostics

The USB serial port prints the link state, frame and CRC counters, gear and output pulses
every 2 seconds at 115200 baud. Text is dropped if the computer does not read it, so
diagnostics cannot delay the main loop.

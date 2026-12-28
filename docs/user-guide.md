# OpenCRSF v2 user guide

**English** · [Türkçe](kullanim-kilavuzu.md)

This guide covers firmware v2.1.0 with a RadioMaster Pocket (EdgeTX) and a
"forward / brake / reverse" car ESC.

> **Do the first test with the wheels off the ground.** The v2 drive logic is tested
> on a PC, but the reverse timing differs between ESCs and must be confirmed on the car.

## Controls

| Control | Channel | Function |
|---|---|---|
| Throttle stick | CH3 | Zero at the bottom, faster as it moves up |
| SB (3-position) | CH7 | D / P / R gear |
| SE (momentary) | CH8 | Brake |
| Other channels | CH1, 2, 4, 5, 6 | Servos; active in every gear |

| Gear | SB position | Behaviour |
|---|---|---|
| **D** | Forward | Stick up drives forward |
| **P** | Middle | Motor ignores the stick and the brake; servos keep working |
| **R** | Back | Stick up drives backward |

## 1. Radio setup

1. Select the car's model and press **MDL**.
2. Use **PAGE** to reach **MIXES**.
3. Check **CH3**: `Source = Thr`, `Weight = 100`, `Offset = 0`.
4. Edit **CH7**: `Source = SB`, `Weight = 100`.
5. Edit **CH8**: `Source = SE`, `Weight = 100`.
6. Confirm the values in the channel monitor:

| Action | Expected |
|---|---|
| SB forward / middle / back | CH7: −100 / 0 / +100 |
| SE released / pressed | CH8: −100 / +100 |
| Stick at bottom / top | CH3: −100 / +100 |

If D and R are swapped, set the CH7 `Weight` to `-100`.

## 2. Upload the firmware

1. Disconnect the ESC battery. Connect the board by USB only.
2. Open `firmware/OpenCRSF/OpenCRSF.ino` in Arduino IDE.
3. Select **ESP32C3 Dev Module** and **USB CDC On Boot: Enabled**.
4. Select the port and press **Upload**.

## 3. First test (wheels off the ground)

1. Put SB in **P** and the stick at the bottom. Turn on the radio, then power the car.
2. The status LED should be solid. Move the stick in P: the motor must not turn.
3. Lower the stick, select **D** and add a little throttle: the wheels turn forward.
4. Hold **SE**: the wheels stop.
5. Lower the stick, select **R** and add a little throttle: at least 1.5 s after the
   last forward throttle there is a short brake and pause (about 0.4 s), then the wheels
   turn backward.
6. In **D**, add a little throttle, press SE, release it and press again within 1 second:
   the wheels must not turn backward. If they do, set `BRAKE_REPEAT_MS` to 0.
7. In **D**, turn off the radio while adding a little throttle: the motor must go to
   neutral after about half a second. If it does not, do not put the car on the ground.

## Driving

- **Changing gear:** lower the stick first. If you shift with the throttle open, the
  motor stays in neutral until the stick reaches the bottom. Stop before selecting R.
- **Reverse protection:** R does nothing for 1.5 s after the last forward throttle, and
  reverse is limited to half. The board cannot measure speed, so the car may still be
  rolling when that time ends.
- **Brake:** **hold** SE until the car stops. After release, a light brake stays on for
  1 second; press again in that time for full braking. A later press does not brake,
  because the ESC may read it as reverse. The brake is available again after you drive
  forward.
- **Brake in R:** SE only puts the motor in neutral and the car coasts.
- **P is not a parking brake.** The motor is in neutral and the car can roll on a slope.
- **Signal loss:** after 0.5 s without a signal the motor goes to neutral and the servos
  centre. Lower the stick once to drive again after the signal returns.
- **Firmware freeze:** the board restarts itself after about 1 second. Lower the stick to
  drive again.

## Troubleshooting

| Problem | Fix |
|---|---|
| Motor never turns | Check that SB is not in P, CH7 changes, and CH3 reaches −100 at the bottom |
| Car reverses in D | Check the SB direction first (CH7 `Weight = -100`). If it is correct, swap two of the three motor wires |
| R brakes instead of reversing | Lower the stick and try again. If it persists, set `REVERSE_TAP_MS` and `REVERSE_NEUTRAL_MS` to 400 |
| R never reverses | Check in the ESC manual that reverse is enabled |
| Brake is too strong | Move `BRAKE_PULSE_US` towards 1500 (for example 1200) |
| Car keeps braking lightly after SE is released | Normal, it lasts 1 second. Set `BRAKE_REPEAT_MS` to 0 to turn it off |
| Reverse is too fast or slow | `REVERSE_FULL_US`: slower towards 1500, full speed at 1000 |
| Receiver does not connect (slow LED blink) | Bind the receiver again; both sides need the same ELRS major version |

All settings are in `firmware/OpenCRSF/config.h`.

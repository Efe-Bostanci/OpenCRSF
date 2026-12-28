# Hardware

| Revision | Focus | Status |
|---|---|---|
| [V1](hardware-v1.md) | First CRSF-to-PWM converter | Built and tested |
| V2 | Power distribution and protection | V2.1 boards manufactured, assembled and working |
| V3 | Buck-regulated electronics rail | Planned |

The same firmware runs on V1 and V2. Do not mix their component lists.

## V2

V2 separates the servo power path from the ESP32 and the receiver.

![V2 power and protection](diagrams/opencrsf-v2-power-protection.png)

| Reference | Function in the design of 2026-10-10 |
|---|---|
| VBUS | Shared servo power bus |
| F1 | PTC resettable fuse |
| D1 | P6KE6.8CA bidirectional TVS |
| Q1 | AO3401A P-channel MOSFET for the electronics branch |
| F2, D2 | Branch protection and USB backfeed isolation |
| SYS_5V | Protected supply for the ESP32 and the receiver |

This table and the diagram describe the design of 2026-10-10. The schematic and production
files of the manufactured V2.1 board are not in this repository yet, so do not use this
page as a parts list for V2.1.

Two V2.1 boards have been assembled and tested with different BEC, ESC and servo
combinations.

A [3D-printed enclosure](../hardware/enclosure/README.md) is available for V2.1.

## Connections

| Connector | Connect to |
|---|---|
| CH1, CH2, CH4, CH5, CH6 | Servos |
| CH3 | ESC |
| Receiver | 5V, GND, receiver TX to CRSF RX, receiver RX to CRSF TX |

Check the BEC voltage and polarity before the first connection. Disconnect the ESC battery
before you upload firmware by USB.

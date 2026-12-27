# V1 hardware

V1 is the first working revision, dated 2026-07-11. It was built and tested.

![OpenCRSF V1 PCB](images/opencrsf-v1-pcb.png)

It contains an ESP32-C3 SuperMini, an ELRS receiver connector, six PWM connectors, power
and status LEDs, capacitors, and a 1x5 header with 3.3 V and GPIO 7 to 10.

## Known limitation

The power section used a PTC fuse, a TVS diode and bulk capacitors. The electronics were
not well isolated from the high-current servo path and there was no reverse-polarity
protection. An ELRS receiver was damaged in a later test when the BEC was connected.
V2 redesigns this section.

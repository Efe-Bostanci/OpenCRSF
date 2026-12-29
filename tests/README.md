# Tests

These tests run the drive mode and the CRSF parser on a PC, without an ESP32.
They need a C++17 compiler.

```bash
g++ -std=c++17 -Wall -Wextra -Itests/stubs -Ifirmware/OpenCRSF \
    tests/test_firmware.cpp firmware/OpenCRSF/drive_mode.cpp \
    firmware/OpenCRSF/crsf.cpp firmware/OpenCRSF/crc.cpp -o test_firmware
./test_firmware

g++ -std=c++17 -Wall -Wextra -Itests/stubs -Ifirmware/OpenCRSF_40A \
    tests/test_firmware_40a.cpp firmware/OpenCRSF_40A/drive_mode.cpp -o test_firmware_40a
./test_firmware_40a
```

They cover the gears, brake, throttle lock, reverse sequence, frame decoding and
corrupted frames. One test sends random inputs (2 × 300,000) to a simple ESC model, with and
without a neutral dead band, and checks that the car never reverses in D or P. They do not replace a test on the real ESC.

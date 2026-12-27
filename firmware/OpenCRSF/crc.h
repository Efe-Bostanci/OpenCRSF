/**
 * @file crc.h
 * @brief CRC-8/DVB-S2 implementation for CRSF frame verification.
 *
 * The CRSF protocol uses the CRC-8/DVB-S2 variant:
 *   - Polynomial : 0xD5
 *   - Init value : 0x00
 *   - Input/Output reflection: false
 *   - XOR out    : 0x00
 *
 * A look-up table is pre-computed at compile time for O(1) per-byte cost.
 *
 * @project OpenCRSF
 * @license MIT
 */

#pragma once

#include <cstddef>
#include <cstdint>

/**
 * @class CRC8_DVBS2
 * @brief Stateless CRC-8/DVB-S2 calculator.
 *
 * All methods are static — no instance is required.
 */
class CRC8_DVBS2 {
public:
    /**
     * @brief Compute CRC-8/DVB-S2 over an arbitrary byte buffer.
     *
     * @param data   Pointer to the first byte of the buffer.
     * @param length Number of bytes to process.
     * @return uint8_t Computed CRC value.
     */
    static uint8_t compute(const uint8_t* data, size_t length);

    /**
     * @brief Update a running CRC with a single new byte.
     *
     * Useful when data arrives piecemeal (e.g., from a UART ISR).
     *
     * @param crc  Current CRC accumulator (start with 0x00).
     * @param byte The new byte to fold into the CRC.
     * @return uint8_t Updated CRC value.
     */
    static uint8_t update(uint8_t crc, uint8_t byte);

private:
    /** Pre-computed look-up table for polynomial 0xD5. */
    static const uint8_t TABLE[256];
};

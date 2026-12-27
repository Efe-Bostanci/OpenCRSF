/**
 * @file crsf.h
 * @brief CRSF (Crossfire Serial Protocol) parser for ExpressLRS receivers.
 *
 * Implements a complete, spec-compliant CRSF parser without relying on any
 * third-party CRSF library.  The parser is a non-blocking state machine that
 * should be called repeatedly from the main loop; it never blocks or uses
 * delay().
 *
 * Frame structure (CRSF specification):
 *
 *   Byte 0   : Sync / Device address  (0xC8 for flight controller)
 *   Byte 1   : Frame length           (number of bytes after byte 1, incl. CRC)
 *   Byte 2   : Frame type
 *   Byte 3…N : Payload
 *   Byte N+1 : CRC-8/DVB-S2 (covers bytes 2…N, i.e. type + payload)
 *
 * RC_CHANNELS_PACKED (type 0x16) payload is 22 bytes carrying 16 × 11-bit
 * channels packed LSB-first into a 176-bit / 22-byte field.
 *
 * Channel value range  : 172 … 1811  (raw 11-bit)
 * Centre value         : 992
 * Equivalent µs range : 988 … 2012 µs (linear interpolation to 1000…2000 µs)
 *
 * @project OpenCRSF
 * @license MIT
 */

#pragma once

#include <Arduino.h>
#include "config.h"

// ============================================================
//  Constants
// ============================================================

/**
 * @brief Byte offset of the frame-length field within the raw buffer.
 *
 * Byte 0 = sync, byte 1 = length.
 */
static constexpr uint8_t CRSF_OFFSET_LEN  = 1;

/**
 * @brief Byte offset of the frame-type field within the raw buffer.
 */
static constexpr uint8_t CRSF_OFFSET_TYPE = 2;

/**
 * @brief Byte offset where the payload begins within the raw buffer.
 */
static constexpr uint8_t CRSF_OFFSET_PAYLOAD = 3;

/**
 * @brief Number of payload bytes in an RC_CHANNELS_PACKED frame.
 *
 * 16 channels × 11 bits = 176 bits = 22 bytes.
 */
static constexpr uint8_t CRSF_RC_CHANNELS_PAYLOAD_LEN = 22;

/**
 * @brief Total frame length (bytes 2…end including CRC) for RC_CHANNELS_PACKED.
 *
 * type(1) + payload(22) + CRC(1) = 24.
 */
static constexpr uint8_t CRSF_RC_FRAME_LEN = 24;

// ============================================================
//  Parser state machine
// ============================================================

/**
 * @enum CrsfState
 * @brief States of the CRSF frame receive state machine.
 */
enum class CrsfState : uint8_t {
    WAIT_SYNC,   ///< Waiting for the 0xC8 sync byte.
    WAIT_LEN,    ///< Waiting for the frame-length byte.
    RECEIVING,   ///< Accumulating payload + CRC bytes.
    FRAME_READY  ///< Complete frame in buffer, pending dispatch.
};

// ============================================================
//  Link statistics (optional future telemetry)
// ============================================================

/**
 * @struct CrsfLinkStats
 * @brief Snapshot of the most recently decoded link-statistics frame.
 *
 * Populated only when a LINK_STATISTICS frame (0x14) is received.
 * Reserved for future telemetry / display features.
 */
struct CrsfLinkStats {
    uint8_t uplinkRSSI1  = 0;  ///< RSSI antenna 1 (dBm, absolute value).
    uint8_t uplinkRSSI2  = 0;  ///< RSSI antenna 2 (dBm, absolute value).
    uint8_t uplinkQuality = 0; ///< Uplink link quality (0–100 %).
    int8_t  uplinkSNR    = 0;  ///< Uplink SNR (dB, signed).
    uint8_t activeAntenna = 0; ///< Currently selected diversity antenna.
    uint8_t rfMode       = 0;  ///< ExpressLRS RF mode index.
    uint8_t uplinkTxPower = 0; ///< Transmitter power level.
    uint8_t downlinkRSSI = 0;  ///< Downlink RSSI (dBm, absolute value).
    uint8_t downlinkQuality = 0; ///< Downlink link quality (0–100 %).
    int8_t  downlinkSNR  = 0;  ///< Downlink SNR (dB, signed).
};

// ============================================================
//  CRSF Parser class
// ============================================================

/**
 * @class CrsfParser
 * @brief Non-blocking CRSF frame parser for ExpressLRS receivers.
 *
 * Usage:
 * @code
 *   CrsfParser crsf;
 *   crsf.begin();          // called once in setup()
 *
 *   // In loop():
 *   crsf.update();         // feed the state machine
 *
 *   if (crsf.hasNewFrame()) {
 *       uint16_t ch1 = crsf.getChannelUs(0);  // microseconds
 *   }
 *
 *   bool lost = crsf.isSignalLost();
 * @endcode
 */
class CrsfParser {
public:
    // ----------------------------------------------------------
    //  Lifecycle
    // ----------------------------------------------------------

    /**
     * @brief Initialise the CRSF UART peripheral and reset parser state.
     *
     * Must be called once from setup() before any call to update().
     * Configures UART1 at 420 000 baud 8N1 with the GPIO pins defined
     * in config.h.
     */
    void begin();

    /**
     * @brief Service the UART receive buffer and advance the parser FSM.
     *
     * Call this every iteration of loop().  The function is non-blocking;
     * it drains all bytes currently available in the UART FIFO and updates
     * internal state.  When a complete, CRC-verified frame is detected the
     * internal "new frame" flag is set and channel values are updated.
     */
    void update();

    // ----------------------------------------------------------
    //  Frame / channel access
    // ----------------------------------------------------------

    /**
     * @brief Returns true if a new, fully decoded RC frame is available.
     *
     * The flag is cleared automatically after it is read.
     *
     * @return bool True once per successfully decoded RC_CHANNELS_PACKED frame.
     */
    bool hasNewFrame();

    /**
     * @brief Retrieve the most recently decoded value for a channel.
     *
     * The raw 11-bit CRSF value is linearly mapped to microseconds using
     * the standard ExpressLRS range:
     *   CRSF 172 → 1000 µs
     *   CRSF 992 → 1500 µs
     *   CRSF 1811 → 2000 µs
     *
     * @param channelIndex Zero-based channel index (0–15).
     * @return uint16_t Servo pulse width in microseconds, clamped to
     *                  [SERVO_PULSE_MIN_US … SERVO_PULSE_MAX_US].
     */
    uint16_t getChannelUs(uint8_t channelIndex) const;

    /**
     * @brief Retrieve the raw 11-bit CRSF channel value.
     *
     * @param channelIndex Zero-based channel index (0–15).
     * @return uint16_t Raw value in the range [172 … 1811].
     */
    uint16_t getChannelRaw(uint8_t channelIndex) const;

    // ----------------------------------------------------------
    //  Signal health
    // ----------------------------------------------------------

    /**
     * @brief Returns true when no valid CRSF frame has been received
     *        within the timeout window defined by CRSF_TIMEOUT_MS.
     *
     * @return bool True → signal lost / failsafe should be active.
     */
    bool isSignalLost() const;

    /**
     * @brief Returns the elapsed time in milliseconds since the last
     *        valid RC frame was received.
     *
     * @return uint32_t Milliseconds since last good frame.
     */
    uint32_t msSinceLastFrame() const;

    /**
     * @brief Total count of successfully decoded RC frames since boot.
     *
     * Useful for diagnostics / telemetry.
     *
     * @return uint32_t Frame counter.
     */
    uint32_t frameCount() const;

    /**
     * @brief Total count of frames discarded due to CRC errors since boot.
     *
     * @return uint32_t CRC error counter.
     */
    uint32_t crcErrorCount() const;

    /**
     * @brief Access the most recently decoded link statistics.
     *
     * @return const CrsfLinkStats& Reference to the stats snapshot.
     */
    const CrsfLinkStats& linkStats() const;

private:
    // ----------------------------------------------------------
    //  Parser state
    // ----------------------------------------------------------

    /** Current FSM state. */
    CrsfState _state = CrsfState::WAIT_SYNC;

    /** Raw byte buffer accumulating the current in-progress frame. */
    uint8_t _buf[CRSF_MAX_FRAME_LEN] = {};

    /** Number of bytes written into _buf so far. */
    uint8_t _bufPos = 0;

    /** Expected total frame length once the length byte is known. */
    uint8_t _expectedLen = 0;

    // ----------------------------------------------------------
    //  Channel storage
    // ----------------------------------------------------------

    /** Decoded raw 11-bit CRSF values for all 16 channels. */
    uint16_t _channels[CRSF_NUM_CHANNELS] = {};

    /** Flag: a fresh RC frame has been decoded and not yet consumed. */
    bool _newFrame = false;

    // ----------------------------------------------------------
    //  Diagnostics
    // ----------------------------------------------------------

    /** Timestamp of the last successfully decoded RC frame (millis()). */
    uint32_t _lastFrameMs = 0;

    /** Cumulative count of successfully decoded RC frames. */
    uint32_t _frameCount = 0;

    /** Cumulative count of frames rejected due to CRC mismatch. */
    uint32_t _crcErrors = 0;

    /** Most recently decoded link statistics frame. */
    CrsfLinkStats _linkStats;

    // ----------------------------------------------------------
    //  Internal helpers
    // ----------------------------------------------------------

    /**
     * @brief Process a single incoming byte through the FSM.
     *
     * Advances _state, fills _buf, and dispatches a complete frame to
     * dispatchFrame() when _bufPos reaches _expectedLen.
     *
     * @param byte The byte just read from the UART FIFO.
     */
    void processByte(uint8_t byte);

    /**
     * @brief Validate and decode a fully accumulated frame buffer.
     *
     * Verifies the CRC, then routes to the appropriate decode function
     * based on the frame type byte.  Resets the parser FSM on return.
     */
    void dispatchFrame();

    /**
     * @brief Decode an RC_CHANNELS_PACKED payload into _channels[].
     *
     * Unpacks 16 × 11-bit channel values from the 22-byte payload using
     * the LSB-first bit-packing format defined by the CRSF specification.
     *
     * @param payload Pointer to the first byte of the 22-byte payload.
     */
    void decodeRcChannels(const uint8_t* payload);

    /**
     * @brief Decode a LINK_STATISTICS payload into _linkStats.
     *
     * @param payload Pointer to the 10-byte link statistics payload.
     */
    void decodeLinkStats(const uint8_t* payload);

    /**
     * @brief Map a raw CRSF 11-bit channel value to microseconds.
     *
     * Uses integer arithmetic only.  The mapping is:
     *   µs = (raw - CRSF_CHANNEL_MIN) * (SERVO_MAX - SERVO_MIN)
     *         / (CRSF_CHANNEL_MAX - CRSF_CHANNEL_MIN) + SERVO_MIN
     *
     * Result is clamped to [SERVO_PULSE_MIN_US … SERVO_PULSE_MAX_US].
     *
     * @param raw Raw 11-bit CRSF value.
     * @return uint16_t Equivalent servo pulse width in microseconds.
     */
    static uint16_t rawToUs(uint16_t raw);

    /**
     * @brief Reset the FSM to WAIT_SYNC and clear the buffer.
     */
    void resetParser();
};

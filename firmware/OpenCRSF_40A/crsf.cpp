/**
 * @file crsf.cpp
 * @brief CRSF parser implementation.
 *
 * This file contains the complete non-blocking state-machine parser for the
 * CRSF (Crossfire Serial Protocol) as used by ExpressLRS receivers.
 *
 * The parser processes one UART byte at a time inside processByte().  When a
 * complete frame is collected it is handed to dispatchFrame() which performs
 * CRC verification and then routes the payload to the appropriate decoder.
 *
 * No memory is allocated on the heap.  No blocking calls (delay / while-wait)
 * are used anywhere in this file.
 *
 * @project OpenCRSF
 * @license MIT
 */

#include "crsf.h"
#include "crc.h"
#include <Arduino.h>

// ============================================================
//  UART reference
// ============================================================

/** HardwareSerial instance wired to the CRSF GPIO pins. */
static HardwareSerial CrsfSerial(CRSF_UART_NUM);

// ============================================================
//  Lifecycle
// ============================================================

void CrsfParser::begin()
{
    // Initialise channel array to centre values so servos start at neutral.
    for (uint8_t i = 0; i < CRSF_NUM_CHANNELS; ++i) {
        _channels[i] = CRSF_CHANNEL_MID;
    }

    resetParser();

    // Configure UART1: 420 000 baud, 8N1, swap RX/TX to the assigned GPIO pins.
    CrsfSerial.begin(CRSF_BAUD, SERIAL_8N1, PIN_CRSF_RX, PIN_CRSF_TX);
}

// ============================================================
//  Main update — drain UART FIFO
// ============================================================

void CrsfParser::update()
{
    // Drain every byte currently waiting in the UART hardware FIFO.
    // This is deliberately non-blocking: we only process what is already there.
    while (CrsfSerial.available() > 0) {
        const uint8_t byte = static_cast<uint8_t>(CrsfSerial.read());
        processByte(byte);
    }
}

// ============================================================
//  Public accessors
// ============================================================

bool CrsfParser::hasNewFrame()
{
    if (_newFrame) {
        _newFrame = false;
        return true;
    }
    return false;
}

uint16_t CrsfParser::getChannelRaw(uint8_t channelIndex) const
{
    if (channelIndex >= CRSF_NUM_CHANNELS) {
        return CRSF_CHANNEL_MID;
    }
    return _channels[channelIndex];
}

uint16_t CrsfParser::getChannelUs(uint8_t channelIndex) const
{
    return rawToUs(getChannelRaw(channelIndex));
}

bool CrsfParser::isSignalLost() const
{
    return (millis() - _lastFrameMs) > CRSF_TIMEOUT_MS;
}

uint32_t CrsfParser::msSinceLastFrame() const
{
    return millis() - _lastFrameMs;
}

uint32_t CrsfParser::frameCount() const
{
    return _frameCount;
}

uint32_t CrsfParser::crcErrorCount() const
{
    return _crcErrors;
}

const CrsfLinkStats& CrsfParser::linkStats() const
{
    return _linkStats;
}

// ============================================================
//  State machine
// ============================================================

void CrsfParser::processByte(uint8_t byte)
{
    switch (_state) {

        // ----------------------------------------------------
        case CrsfState::WAIT_SYNC:
        // ----------------------------------------------------
            if (byte == CRSF_SYNC_BYTE) {
                resetParser();
                _buf[_bufPos++] = byte;   // store sync byte at position 0
                _state = CrsfState::WAIT_LEN;
            }
            // Any non-sync byte is silently discarded — protocol-correct.
            break;

        // ----------------------------------------------------
        case CrsfState::WAIT_LEN:
        // ----------------------------------------------------
            {
                // Length byte specifies how many bytes follow it:
                // type (1) + payload (N) + CRC (1).
                // Total buffer size = sync (1) + length_byte (1) + length_value bytes.
                const uint8_t frameLen = byte;

                // Sanity check: CRSF frames are never shorter than 4 bytes total
                // (sync + len + type + CRC) and never longer than CRSF_MAX_FRAME_LEN.
                // Compare before adding: 2 + 254 would wrap around in 8 bits.
                if (frameLen < 2u || frameLen > CRSF_MAX_FRAME_LEN - 2u) {
                    // Malformed length — resync.
                    resetParser();
                    _state = CrsfState::WAIT_SYNC;
                    break;
                }

                _buf[_bufPos++] = byte;
                _expectedLen = static_cast<uint8_t>(2u + frameLen);   // total bytes we need in _buf
                _state = CrsfState::RECEIVING;
            }
            break;

        // ----------------------------------------------------
        case CrsfState::RECEIVING:
        // ----------------------------------------------------
            _buf[_bufPos++] = byte;

            if (_bufPos >= _expectedLen) {
                // All expected bytes received — dispatch for CRC check and decode.
                dispatchFrame();
                // Parser is reset inside dispatchFrame().
            }
            break;

        // FRAME_READY is handled synchronously; we should never land here.
        default:
            resetParser();
            _state = CrsfState::WAIT_SYNC;
            break;
    }
}

// ============================================================
//  Frame dispatch and CRC verification
// ============================================================

void CrsfParser::dispatchFrame()
{
    // Layout in _buf:
    //   [0]  sync byte  (0xC8)
    //   [1]  length     (covers bytes [2 … _expectedLen-1])
    //   [2]  frame type
    //   [3 … _expectedLen-2]  payload
    //   [_expectedLen-1]      CRC

    const uint8_t frameType = _buf[CRSF_OFFSET_TYPE];
    const uint8_t receivedCrc = _buf[_expectedLen - 1u];

    // CRC is computed over type + payload (bytes [2 … expectedLen-2]).
    const uint8_t* crcStart = &_buf[CRSF_OFFSET_TYPE];
    const size_t   crcLen   = static_cast<size_t>(_expectedLen - 3u); // exclude sync, len, crc bytes

    const uint8_t computedCrc = CRC8_DVBS2::compute(crcStart, crcLen);

    if (computedCrc != receivedCrc) {
        ++_crcErrors;
        resetParser();
        _state = CrsfState::WAIT_SYNC;
        return;
    }

    // CRC OK — route by frame type.
    const uint8_t* payload = &_buf[CRSF_OFFSET_PAYLOAD];

    switch (frameType) {

        case CRSF_FRAMETYPE_RC_CHANNELS_PACKED:
            // Payload must be exactly 22 bytes.
            if (_expectedLen == static_cast<uint8_t>(CRSF_RC_FRAME_LEN + 2u)) {
                decodeRcChannels(payload);
                _newFrame = true;
                _lastFrameMs = millis();
                ++_frameCount;
            }
            break;

        case CRSF_FRAMETYPE_LINK_STATISTICS:
            // 10-byte link statistics payload.
            decodeLinkStats(payload);
            break;

        default:
            // Unknown frame type — ignore payload, no error counted.
            break;
    }

    resetParser();
    _state = CrsfState::WAIT_SYNC;
}

// ============================================================
//  RC channel decoder
// ============================================================

void CrsfParser::decodeRcChannels(const uint8_t* payload)
{
    /**
     * CRSF RC_CHANNELS_PACKED bit layout
     * ------------------------------------
     * 16 channels × 11 bits = 176 bits packed LSB-first into 22 bytes.
     *
     * Channel N occupies bits [N*11 … N*11+10] in the 176-bit stream.
     * The byte index and bit offset for channel N:
     *   startBit  = N * 11
     *   byteIndex = startBit / 8
     *   bitShift  = startBit % 8
     *
     * We read up to 3 bytes spanning the 11-bit window and mask out the
     * 11 relevant bits.
     */

    for (uint8_t ch = 0; ch < CRSF_NUM_CHANNELS; ++ch) {
        const uint16_t startBit  = static_cast<uint16_t>(ch) * 11u;
        const uint8_t  byteIndex = static_cast<uint8_t>(startBit / 8u);
        const uint8_t  bitShift  = static_cast<uint8_t>(startBit % 8u);

        // Build a 32-bit window from up to 3 consecutive bytes.
        // Bytes past index 21 are zero-padded (channel 15 ends at bit 175, byte 21).
        uint32_t window = static_cast<uint32_t>(payload[byteIndex]);
        if (byteIndex + 1u < CRSF_RC_CHANNELS_PAYLOAD_LEN) {
            window |= static_cast<uint32_t>(payload[byteIndex + 1u]) << 8u;
        }
        if (byteIndex + 2u < CRSF_RC_CHANNELS_PAYLOAD_LEN) {
            window |= static_cast<uint32_t>(payload[byteIndex + 2u]) << 16u;
        }

        // Extract the 11-bit value and clamp to valid CRSF range.
        const uint16_t raw = static_cast<uint16_t>((window >> bitShift) & 0x07FFu);
        _channels[ch] = raw;
    }
}

// ============================================================
//  Link statistics decoder
// ============================================================

void CrsfParser::decodeLinkStats(const uint8_t* payload)
{
    /**
     * LINK_STATISTICS payload layout (10 bytes):
     *   [0]  Uplink RSSI antenna 1   (dBm absolute, negate for dBm)
     *   [1]  Uplink RSSI antenna 2
     *   [2]  Uplink link quality     (0–100 %)
     *   [3]  Uplink SNR              (signed dB)
     *   [4]  Active antenna          (0 = ant1, 1 = ant2)
     *   [5]  RF mode
     *   [6]  Uplink TX power         (enum)
     *   [7]  Downlink RSSI           (dBm absolute)
     *   [8]  Downlink link quality   (0–100 %)
     *   [9]  Downlink SNR            (signed dB)
     */
    _linkStats.uplinkRSSI1     = payload[0];
    _linkStats.uplinkRSSI2     = payload[1];
    _linkStats.uplinkQuality   = payload[2];
    _linkStats.uplinkSNR       = static_cast<int8_t>(payload[3]);
    _linkStats.activeAntenna   = payload[4];
    _linkStats.rfMode          = payload[5];
    _linkStats.uplinkTxPower   = payload[6];
    _linkStats.downlinkRSSI    = payload[7];
    _linkStats.downlinkQuality = payload[8];
    _linkStats.downlinkSNR     = static_cast<int8_t>(payload[9]);
}

// ============================================================
//  Channel value conversion
// ============================================================

uint16_t CrsfParser::rawToUs(uint16_t raw)
{
    /**
     * Linear map:
     *   CRSF_CHANNEL_MIN (172)  →  SERVO_PULSE_MIN_US (1000)
     *   CRSF_CHANNEL_MAX (1811) →  SERVO_PULSE_MAX_US (2000)
     *
     * Formula (integer arithmetic, no float):
     *   us = SERVO_PULSE_MIN_US
     *        + (raw - CRSF_CHANNEL_MIN) * (SERVO_PULSE_MAX_US - SERVO_PULSE_MIN_US)
     *          / (CRSF_CHANNEL_MAX - CRSF_CHANNEL_MIN)
     *
     * The result is clamped to [SERVO_PULSE_MIN_US … SERVO_PULSE_MAX_US].
     */

    // Clamp raw input to valid CRSF range first.
    if (raw < CRSF_CHANNEL_MIN) raw = CRSF_CHANNEL_MIN;
    if (raw > CRSF_CHANNEL_MAX) raw = CRSF_CHANNEL_MAX;

    constexpr uint32_t CRSF_RANGE = CRSF_CHANNEL_MAX - CRSF_CHANNEL_MIN;  // 1639
    constexpr uint32_t SERVO_RANGE = SERVO_PULSE_MAX_US - SERVO_PULSE_MIN_US; // 1000

    const uint32_t offset = static_cast<uint32_t>(raw - CRSF_CHANNEL_MIN);
    const uint32_t us = SERVO_PULSE_MIN_US + (offset * SERVO_RANGE) / CRSF_RANGE;

    // Clamp output to servo pulse range.
    if (us < SERVO_PULSE_MIN_US) return SERVO_PULSE_MIN_US;
    if (us > SERVO_PULSE_MAX_US) return SERVO_PULSE_MAX_US;
    return static_cast<uint16_t>(us);
}

// ============================================================
//  Internal helpers
// ============================================================

void CrsfParser::resetParser()
{
    _bufPos      = 0;
    _expectedLen = 0;
    _state       = CrsfState::WAIT_SYNC;
}

#ifndef TITAN_PROTOCOL_H
#define TITAN_PROTOCOL_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TITAN_SIGNATURE             0x5442  // 'TB' (Titan Binary 24-byte macro packet)
#define TITAN_SISO_SIGNATURE        0x5349  // 'SI' (Titan Serial In / Serial Out 6-byte micro packet)
#define TITAN_SISO_SECURE_SIGNATURE 0x5353  // 'SS' (Titan Secure SISO 7-byte micro packet with 8-bit rolling token)
#define TITAN_VERSION               0x02    // Titan Protocol v2
#define TITAN_HEADER_SIZE           24      // Fixed 24-Byte Big-Endian Header
#define TITAN_SISO_PACKET_LEN       6       // Fixed 6-Byte Micro SISO Packet: ['S','I', reg_hi, reg_lo, val_hi, val_lo]
#define TITAN_SISO_SECURE_PACKET_LEN 7      // Fixed 7-Byte Secure SISO Packet: ['S','S', token, reg_hi, reg_lo, val_hi, val_lo]
#define TITAN_DEFAULT_PORT          9092    // Core Binary TCP Relay Port

// 🛡️ Security Flags
#define TITAN_FLAG_JSON             0x01    // Payload is JSON
#define TITAN_FLAG_ENCRYPTED        0x02    // In-Binary Encrypted with 8-bit Rolling Token
#define TITAN_FLAG_AUTH_HEARTBEAT   0x04    // Authenticated Heartbeat packet
#define TITAN_DEFAULT_SECRET_SEED   0xA596  // Shared 16-bit Seed for 8-bit Rolling Key

// 📋 Standardized Command Opcodes (CMD)
typedef enum {
    TITAN_CMD_REGISTER       = 0x08,
    TITAN_CMD_REGISTER_ACK   = 0x09,
    TITAN_CMD_SISO_STREAM    = 0x0A,  // Unified SISO Serial In / Serial Out Register Packet
    TITAN_CMD_INVITE         = 0x10,  // VoIP Call / SIP
    TITAN_CMD_ACCEPT         = 0x11,
    TITAN_CMD_REJECT         = 0x12,
    TITAN_CMD_HANGUP         = 0x13,
    TITAN_CMD_AUDIO_FRAME    = 0x14,  // Zero-Copy Realtime Audio
    TITAN_CMD_VIDEO_FRAME    = 0x15,
    TITAN_CMD_CHAT_MESSAGE   = 0x20,
    TITAN_CMD_KEYPAD_EVENT   = 0x21,  // Key press/release event
    TITAN_CMD_DISPLAY_WRITE  = 0x22,  // 16x2 LCD / Screen text write
    TITAN_CMD_RELAY_SET      = 0x23,  // Relay GPIO toggle
    TITAN_CMD_SENSOR_STREAM  = 0x24,  // Realtime Telemetry ADC
    TITAN_CMD_HEARTBEAT      = 0x30,
    TITAN_CMD_HEARTBEAT_ACK  = 0x31,
    TITAN_CMD_CUSTOM_ACTION  = 0x40,
    TITAN_CMD_ERROR          = 0xFF
} TitanCmdType;

// 🚨 Standardized Error Severities
typedef enum {
    TITAN_SEV_INFO           = 0x01,
    TITAN_SEV_WARN           = 0x02,
    TITAN_SEV_ERROR          = 0x03,
    TITAN_SEV_FATAL          = 0x04
} TitanErrorSeverity;

// 🚨 Standardized Error Codes
typedef enum {
    TITAN_ERR_NONE           = 0x0000,
    TITAN_ERR_GENERIC        = 0x0001,
    TITAN_ERR_TIMEOUT        = 0x0002,
    TITAN_ERR_NETWORK        = 0x0003,
    TITAN_ERR_PARSER         = 0x0004,
    TITAN_ERR_HARDWARE_I2C   = 0x0010,
    TITAN_ERR_SENSOR_FAIL    = 0x0011,
    TITAN_ERR_WATCHDOG       = 0x0012,
    TITAN_ERR_OUT_OF_MEMORY  = 0x0013,
    TITAN_ERR_AUTH_FAIL      = 0x0020,
    TITAN_ERR_UI_EVENT       = 0x0021,
    TITAN_ERR_UI_RENDER      = 0x0022,
    TITAN_ERR_UNCAUGHT       = 0x0030
} TitanErrorCode;

// 🧱 Packed 24-Byte Titan Binary Header
#pragma pack(push, 1)
typedef struct {
    uint16_t signature;   // 0x5442 ('TB')
    uint8_t  version;     // 0x02
    uint8_t  cmdType;     // TitanCmdType
    int32_t  senderExt;   // Sender Extension / Node ID (Big-Endian Signed 32-bit)
    int32_t  targetExt;   // Target Extension / Node ID (Big-Endian Signed 32-bit)
    int32_t  payloadLen;  // Length of following payload in bytes (Signed 32-bit)
    int32_t  seqNo;       // Sequence Number (Signed 32-bit)
    uint16_t sessionId;   // Stream / Session ID
    uint8_t  flags;       // 0x00 = Pure Binary, 0x01 = JSON Sub-code
    uint8_t  checksum;    // CRC8 / Sum
} TitanHeader;
#pragma pack(pop)

// ═════════════════════════════════════════════════════════════════════
// ⚡ SIGNED 32-BIT TWO'S COMPLEMENT BIG-ENDIAN SERIALIZATION HELPERS
// ═════════════════════════════════════════════════════════════════════

/**
 * Reads signed 32-bit integer from big-endian buffer preserving two's complement.
 */
static inline int32_t titan_get_int32_be(const uint8_t* buf) {
    uint32_t uval = ((uint32_t)buf[0] << 24) |
                    ((uint32_t)buf[1] << 16) |
                    ((uint32_t)buf[2] << 8)  |
                    ((uint32_t)buf[3]);
    return (int32_t)uval;
}

/**
 * Writes signed 32-bit integer into big-endian buffer preserving two's complement.
 */
static inline void titan_set_int32_be(uint8_t* buf, int32_t val) {
    uint32_t uval = (uint32_t)val;
    buf[0] = (uint8_t)((uval >> 24) & 0xFF);
    buf[1] = (uint8_t)((uval >> 16) & 0xFF);
    buf[2] = (uint8_t)((uval >> 8) & 0xFF);
    buf[3] = (uint8_t)(uval & 0xFF);
}

/**
 * Reads signed 16-bit integer from big-endian buffer preserving two's complement.
 */
static inline int16_t titan_get_int16_be(const uint8_t* buf) {
    uint16_t uval = ((uint16_t)buf[0] << 8) |
                    ((uint16_t)buf[1]);
    return (int16_t)uval;
}

/**
 * Writes signed 16-bit integer into big-endian buffer preserving two's complement.
 */
static inline void titan_set_int16_be(uint8_t* buf, int16_t val) {
    uint16_t uval = (uint16_t)val;
    buf[0] = (uint8_t)((uval >> 8) & 0xFF);
    buf[1] = (uint8_t)(uval & 0xFF);
}

/**
 * 🛡️ Computes the deterministic 8-bit rolling token for a given 16-bit seed and epoch second.
 * Rotates every 1000ms with zero memory allocation.
 */
static inline uint8_t titan_compute_rolling_token(uint16_t seed, uint32_t epochSec) {
    uint32_t mixed = ((uint32_t)seed ^ (epochSec & 0xFFFF)) * 109u + 89u;
    return (uint8_t)(mixed & 0xFF);
}

/**
 * 🛡️ In-Binary stream mask for 6/7-byte SISO payloads (0 ns in-place reversible XOR).
 */
static inline void titan_mask_siso_payload(uint8_t token, uint16_t* reg, int16_t* val) {
    uint16_t mask = ((uint16_t)token << 8) | (uint16_t)token;
    if (reg) *reg ^= mask;
    if (val) *val = (int16_t)((uint16_t)(*val) ^ mask);
}

/**
 * 🛡️ In-Binary stream mask for 24-byte macro packet payloads (0 ns in-place reversible XOR).
 */
static inline void titan_mask_macro_payload(uint8_t token, uint8_t* payload, size_t len) {
    if (!payload || len == 0) return;
    for (size_t i = 0; i < len; ++i) {
        payload[i] ^= (token ^ (uint8_t)(i & 0xFF));
    }
}

#ifdef __cplusplus
}
#endif

#endif // TITAN_PROTOCOL_H


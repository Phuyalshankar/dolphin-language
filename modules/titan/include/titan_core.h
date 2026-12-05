/**
 * 🐬 TITAN BINARY PROTOCOL CORE ENGINE (v2.0 - 24-Byte Universal Fixed Header)
 * ═══════════════════════════════════════════════════════════════════════════════
 * Pure C/C++ Header with ZERO dynamic allocations (0 bytes Heap RAM).
 * Compatible with 8-bit AVR (Arduino Uno 2KB RAM), ESP32, STM32, Android NDK,
 * Node.js C++ Addons, and Dolphin Language.
 *
 * Signature: 0x5442 ('TB' - Titan Binary)
 * Header Size: Exact 24 Bytes (Fixed, Big-Endian Network Byte Order)
 */

#ifndef TITAN_CORE_H
#define TITAN_CORE_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ─── Protocol Constants ─────────────────────────────────────────────────── */
#define TITAN_SIGNATURE    0x5442  /* 'TB' */
#define TITAN_VERSION      0x02    /* Version 2.0 */
#define TITAN_HEADER_SIZE  24      /* Fixed 24 Bytes */

/* ─── Titan Command Opcodes ──────────────────────────────────────────────── */
typedef enum {
    /* Session & Registration (0x00 - 0x0F) */
    TITAN_CMD_REGISTER       = 0x08,
    TITAN_CMD_REGISTER_ACK   = 0x09,

    /* Signaling & Telecom PBX (0x10 - 0x13) */
    TITAN_CMD_INVITE         = 0x10,
    TITAN_CMD_ACCEPT         = 0x11,
    TITAN_CMD_REJECT         = 0x12,
    TITAN_CMD_HANGUP         = 0x13,

    /* Real-Time Audio & Intercom PTT (0x14) */
    TITAN_CMD_AUDIO_FRAME    = 0x14,

    /* Real-Time Video & CCTV NVR (0x15) */
    TITAN_CMD_VIDEO_FRAME    = 0x15,

    /* Instant Messaging & Chat (0x20) */
    TITAN_CMD_CHAT_MESSAGE   = 0x20,

    /* Connection Lifecycle & Latency (0x30 - 0x31) */
    TITAN_CMD_HEARTBEAT      = 0x30,
    TITAN_CMD_HEARTBEAT_ACK  = 0x31,

    /* IoT Sensors, ADC/PWM & Actuators (0x40 - 0x4F) */
    TITAN_CMD_SENSOR_TELEMETRY = 0x40,
    TITAN_CMD_ACTUATOR_COMMAND = 0x41,
    TITAN_CMD_GPIO_CONTROL     = 0x42,

    /* Dolphin HotPatch & Live UI Sync (0x70 - 0x72) */
    TITAN_CMD_HOTPATCH_CHUNK = 0x70,
    TITAN_CMD_HOTPATCH_APPLY = 0x71,

    /* P2P Direct Mesh & LoRa / UDP Hole Punching (0x80 - 0x84) */
    TITAN_CMD_P2P_OFFER      = 0x80,
    TITAN_CMD_P2P_ANSWER     = 0x81,
    TITAN_CMD_P2P_CANDIDATE  = 0x82,
    TITAN_CMD_P2P_PING       = 0x83,
    TITAN_CMD_P2P_PONG       = 0x84,

    /* Error & Unknown (0xFF) */
    TITAN_CMD_ERROR          = 0xFF
} TitanCmd;

/* ─── 24-Byte Memory-Packed Header Struct ────────────────────────────────── */
#pragma pack(push, 1)
typedef struct {
    uint16_t signature;   /* Offset 0  | 2B | 0x5442 ('TB')                  */
    uint8_t  version;     /* Offset 2  | 1B | Protocol Version (0x02)        */
    uint8_t  cmd;         /* Offset 3  | 1B | Command Opcode (TitanCmd)      */
    uint32_t sender;      /* Offset 4  | 4B | Sender Extension / Node ID     */
    uint32_t target;      /* Offset 8  | 4B | Target Extension / Node ID     */
    uint32_t length;      /* Offset 12 | 4B | Payload Length in Bytes        */
    uint32_t seq;         /* Offset 16 | 4B | Sequence Number                */
    uint16_t session;     /* Offset 20 | 2B | Call / Stream Session ID       */
    uint8_t  flags;       /* Offset 22 | 1B | QoS / Encryption / P2P Flags   */
    uint8_t  crc;         /* Offset 23 | 1B | Header CRC8 / Checksum         */
} TitanHeader;
#pragma pack(pop)

/* ─── Endian Helpers (Big-Endian Network Byte Order) ─────────────────────── */
static inline uint16_t titan_htons(uint16_t val) {
    return (uint16_t)((val << 8) | (val >> 8));
}
static inline uint16_t titan_ntohs(uint16_t val) {
    return titan_htons(val);
}

static inline uint32_t titan_htonl(uint32_t val) {
    return ((val >> 24) & 0x000000FF) |
           ((val >> 8)  & 0x0000FF00) |
           ((val << 8)  & 0x00FF0000) |
           ((val << 24) & 0xFF000000);
}
static inline uint32_t titan_ntohl(uint32_t val) {
    return titan_htonl(val);
}

/* ─── CRC8 Checksum Calculator ───────────────────────────────────────────── */
static inline uint8_t titan_calc_crc8(const uint8_t* data, size_t len) {
    uint8_t crc = 0x00;
    size_t i, j;
    for (i = 0; i < len; ++i) {
        crc ^= data[i];
        for (j = 0; j < 8; ++j) {
            if (crc & 0x80)
                crc = (uint8_t)((crc << 1) ^ 0x07);
            else
                crc <<= 1;
        }
    }
    return crc;
}

/* ─── Zero-Allocation Packet Packing (In-Place) ──────────────────────────── */
static inline int titan_pack_header(
    uint8_t* buffer,
    size_t buffer_size,
    uint8_t cmd,
    uint32_t sender,
    uint32_t target,
    uint32_t payload_len,
    uint32_t seq,
    uint16_t session,
    uint8_t flags
) {
    if (!buffer || buffer_size < TITAN_HEADER_SIZE) return 0;

    TitanHeader* h = (TitanHeader*)buffer;
    h->signature = titan_htons(TITAN_SIGNATURE);
    h->version   = TITAN_VERSION;
    h->cmd       = cmd;
    h->sender    = titan_htonl(sender);
    h->target    = titan_htonl(target);
    h->length    = titan_htonl(payload_len);
    h->seq       = titan_htonl(seq);
    h->session   = titan_htons(session);
    h->flags     = flags;
    h->crc       = 0;

    /* Calculate CRC8 across first 23 bytes */
    h->crc = titan_calc_crc8(buffer, TITAN_HEADER_SIZE - 1);
    return TITAN_HEADER_SIZE;
}

/* ─── Zero-Allocation Packet Parsing (In-Place) ──────────────────────────── */
static inline int titan_unpack_header(
    const uint8_t* buffer,
    size_t buffer_len,
    TitanHeader* out_header
) {
    if (!buffer || buffer_len < TITAN_HEADER_SIZE || !out_header) return 0;

    const TitanHeader* raw = (const TitanHeader*)buffer;

    /* Validate Signature */
    uint16_t sig = titan_ntohs(raw->signature);
    if (sig != TITAN_SIGNATURE) return 0;

    /* Validate Checksum */
    uint8_t expected_crc = titan_calc_crc8(buffer, TITAN_HEADER_SIZE - 1);
    if (raw->crc != expected_crc) return 0;

    out_header->signature = sig;
    out_header->version   = raw->version;
    out_header->cmd       = raw->cmd;
    out_header->sender    = titan_ntohl(raw->sender);
    out_header->target    = titan_ntohl(raw->target);
    out_header->length    = titan_ntohl(raw->length);
    out_header->seq       = titan_ntohl(raw->seq);
    out_header->session   = titan_ntohs(raw->session);
    out_header->flags     = raw->flags;
    out_header->crc       = raw->crc;

    return 1;
}

#ifdef __cplusplus
}
#endif

#endif /* TITAN_CORE_H */

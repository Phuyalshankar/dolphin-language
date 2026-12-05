#ifndef DOLPHIN_TITAN_BUS_HPP
#define DOLPHIN_TITAN_BUS_HPP

#include "titan_protocol.h"
#include "titan_registers.h"
#include <string>
#include <functional>
#include <map>
#include <vector>
#include <cstring>
#include <cstdlib>
#include <chrono>

namespace Dolphin {
namespace Titan {

typedef std::function<void(uint8_t cmd, uint32_t senderId, const uint8_t* payload, uint32_t len)> NodeHandler;
typedef std::function<void(uint16_t reg, const std::string& value)> RegisterListener;

class TitanBus {
public:
    static TitanBus& instance() {
        static TitanBus s_instance;
        return s_instance;
    }

    void init() {
        m_registers.clear();
        m_urlRoutes.clear();
        m_commandHandlers.clear();
        m_registerListeners.clear();
        m_rxHead = 0;
        m_seqNo = 1;
        m_securitySeed = TITAN_DEFAULT_SECRET_SEED;
        m_securityEnabled = false;
        m_lastHeartbeatTime = getSystemEpochSec();
        m_authFailures = 0;

        writeInt(REG_BUS_STATUS, 1); // Online
        writeInt(REG_BUS_HEARTBEAT, 0);
        writeInt(REG_SECURITY_TOKEN, 0);
        writeInt(REG_SECURITY_STATUS, 0); // Open
        writeInt(REG_SECURITY_FAILURES, 0);
        writeInt(REG_ACTIVE_SCREEN, 10);
        write(REG_KEYPAD_DIAL_BUFFER, "");
    }

    // 1. Core 24-Byte Macro Packet Emission
    bool emit(uint32_t targetId, uint8_t cmd, const uint8_t* payload, uint32_t len, uint8_t flags = 0, uint16_t session = 0) {
        TitanHeader hdr;
        hdr.signature = TITAN_SIGNATURE;
        hdr.version = TITAN_VERSION;
        hdr.cmdType = cmd;
        hdr.senderExt = 101;
        hdr.targetExt = targetId;
        hdr.payloadLen = len;
        hdr.seqNo = m_seqNo++;
        hdr.sessionId = session;
        hdr.flags = flags;
        hdr.checksum = (uint8_t)getRollingToken();

        auto it = m_commandHandlers.find(cmd);
        if (it != m_commandHandlers.end()) {
            for (auto& handler : it->second) {
                handler(cmd, hdr.senderExt, payload, len);
            }
        }
        return true;
    }

    void subscribe(uint8_t cmd, NodeHandler handler) {
        m_commandHandlers[cmd].push_back(handler);
    }

    // 🌟 Unified 6-Byte Micro SISO (Serial In / Serial Out)
    void packSisoPacket(uint8_t outBuf[6], uint16_t reg, int16_t value) {
        outBuf[0] = (uint8_t)((TITAN_SISO_SIGNATURE >> 8) & 0xFF); // 'S' (0x53)
        outBuf[1] = (uint8_t)(TITAN_SISO_SIGNATURE & 0xFF);        // 'I' (0x49)
        outBuf[2] = (uint8_t)((reg >> 8) & 0xFF);
        outBuf[3] = (uint8_t)(reg & 0xFF);
        outBuf[4] = (uint8_t)(((uint16_t)value >> 8) & 0xFF);
        outBuf[5] = (uint8_t)((uint16_t)value & 0xFF);
    }

    bool emitSiso(uint16_t reg, int16_t value) {
        uint8_t sisoBuf[TITAN_SISO_PACKET_LEN];
        packSisoPacket(sisoBuf, reg, value);
        writeInt(reg, (int32_t)value);

        auto it = m_commandHandlers.find(TITAN_CMD_SISO_STREAM);
        if (it != m_commandHandlers.end()) {
            for (auto& handler : it->second) {
                handler(TITAN_CMD_SISO_STREAM, 101, sisoBuf, TITAN_SISO_PACKET_LEN);
            }
        }
        return true;
    }

    // 🛡️ Titan-Shield 7-Byte Secure SISO (2FA Rolling Token + In-Binary Obfuscation)
    void packSecureSisoPacket(uint8_t outBuf[7], uint16_t reg, int16_t value, uint8_t token) {
        outBuf[0] = (uint8_t)((TITAN_SISO_SECURE_SIGNATURE >> 8) & 0xFF); // 'S'
        outBuf[1] = (uint8_t)(TITAN_SISO_SECURE_SIGNATURE & 0xFF);        // 'S'
        outBuf[2] = token;
        uint16_t maskedReg = reg;
        int16_t maskedVal = value;
        titan_mask_siso_payload(token, &maskedReg, &maskedVal);
        outBuf[3] = (uint8_t)((maskedReg >> 8) & 0xFF);
        outBuf[4] = (uint8_t)(maskedReg & 0xFF);
        outBuf[5] = (uint8_t)(((uint16_t)maskedVal >> 8) & 0xFF);
        outBuf[6] = (uint8_t)((uint16_t)maskedVal & 0xFF);
    }

    bool emitSecureSiso(uint16_t reg, int16_t value) {
        uint8_t token = getRollingToken();
        uint8_t buf[TITAN_SISO_SECURE_PACKET_LEN];
        packSecureSisoPacket(buf, reg, value, token);
        writeInt(reg, (int32_t)value);
        writeInt(REG_SECURITY_TOKEN, token);
        writeInt(REG_BUS_HEARTBEAT, token);
        writeInt(REG_BUS_STATUS, 1);
        m_lastHeartbeatTime = getSystemEpochSec();

        auto it = m_commandHandlers.find(TITAN_CMD_SISO_STREAM);
        if (it != m_commandHandlers.end()) {
            for (auto& handler : it->second) {
                handler(TITAN_CMD_SISO_STREAM, 101, buf, TITAN_SISO_SECURE_PACKET_LEN);
            }
        }
        return true;
    }

    // 2. 16-Bit Memory Register Operations
    void write(uint16_t reg, const std::string& value) {
        m_registers[reg] = value;
        auto it = m_registerListeners.find(reg);
        if (it != m_registerListeners.end()) {
            for (auto& listener : it->second) {
                listener(reg, value);
            }
        }
    }

    void writeInt(uint16_t reg, int32_t value) {
        write(reg, std::to_string(value));
    }

    std::string read(uint16_t reg) {
        auto it = m_registers.find(reg);
        return (it != m_registers.end()) ? it->second : "";
    }

    int32_t readInt(uint16_t reg, int32_t defaultValue = 0) {
        auto it = m_registers.find(reg);
        if (it == m_registers.end() || it->second.empty()) return defaultValue;
        return (int32_t)std::strtol(it->second.c_str(), nullptr, 10);
    }

    // Hardware Clamping & Typing
    void writeAnalog(uint16_t reg, uint8_t value) { writeInt(reg, (int32_t)value); }
    uint8_t readAnalog(uint16_t reg, uint8_t defaultValue = 0) {
        return titan_reg_clamp_u8(readInt(reg, defaultValue));
    }
    void writeSigned(uint16_t reg, int8_t value) { writeInt(reg, (int32_t)value); }
    int8_t readSigned(uint16_t reg, int8_t defaultValue = 0) {
        return titan_reg_clamp_i8(readInt(reg, defaultValue));
    }
    void writeBit(uint16_t reg, bool value) { writeInt(reg, value ? 1 : 0); }
    bool readBit(uint16_t reg, bool defaultValue = false) {
        return readInt(reg, defaultValue ? 1 : 0) != 0;
    }
    void writeWord(uint16_t reg, uint16_t value) { writeInt(reg, (int32_t)value); }
    uint16_t readWord(uint16_t reg, uint16_t defaultValue = 0) {
        return titan_reg_clamp_u16(readInt(reg, defaultValue));
    }
    void writeAnalog16(uint16_t reg, uint16_t value) { writeWord(reg, value); }
    uint16_t readAnalog16(uint16_t reg, uint16_t defaultValue = 0) {
        return readWord(reg, defaultValue);
    }

    // 🚨 Master Error Diagnostics
    void reportError(uint16_t errorCode, uint8_t severity = TITAN_SEV_ERROR, uint32_t moduleId = 101, const char* msg = nullptr) {
        writeInt(REG_ERROR_MASTER, (int32_t)severity);
        writeInt(REG_ERROR_MODULE, (int32_t)moduleId);
        writeInt(REG_ERROR_CODE, (int32_t)errorCode);
        writeInt(REG_ERROR_SEVERITY, (int32_t)severity);
        int32_t count = readInt(REG_ERROR_COUNT, 0);
        writeInt(REG_ERROR_COUNT, count + 1);

        if (msg != nullptr) {
            write(REG_ERROR_JSON, std::string(msg));
            emit(0, TITAN_CMD_ERROR, (const uint8_t*)msg, (uint32_t)std::strlen(msg));
        } else {
            emit((uint32_t)errorCode, TITAN_CMD_ERROR, nullptr, 0);
        }
    }

    void clearError() {
        writeInt(REG_ERROR_MASTER, 0);
        writeInt(REG_ERROR_CODE, 0);
        writeInt(REG_ERROR_SEVERITY, 0);
        write(REG_ERROR_JSON, "");
    }

    void onRegisterChange(uint16_t reg, RegisterListener listener) {
        m_registerListeners[reg].push_back(listener);
    }

    // 🛡️ Security / Titan-Shield
    void setSecuritySeed(uint16_t seed) { m_securitySeed = seed; }
    uint16_t getSecuritySeed() const { return m_securitySeed; }
    void setSecurityEnabled(bool enabled) {
        m_securityEnabled = enabled;
        writeInt(REG_SECURITY_STATUS, enabled ? 1 : 0);
    }
    bool isSecurityEnabled() const { return m_securityEnabled; }
    int getSecurityFailures() const { return m_authFailures; }
    bool isLockedOut() const { return m_authFailures >= 3; }
    void resetSecurityFailures() {
        m_authFailures = 0;
        writeInt(REG_SECURITY_FAILURES, 0);
    }

    uint8_t getRollingToken(uint32_t epochSec = 0) {
        if (epochSec == 0) epochSec = getSystemEpochSec();
        return titan_compute_rolling_token(m_securitySeed, epochSec);
    }

    bool verifyToken(uint8_t token, uint32_t epochSec = 0) {
        if (epochSec == 0) epochSec = getSystemEpochSec();
        uint8_t t0 = titan_compute_rolling_token(m_securitySeed, epochSec);
        uint8_t t1 = titan_compute_rolling_token(m_securitySeed, epochSec - 1);
        return (token == t0 || token == t1);
    }

    void checkHeartbeatWatchdog(uint32_t timeoutMs = 3000) {
        uint32_t now = getSystemEpochSec();
        if (m_lastHeartbeatTime > 0 && (now - m_lastHeartbeatTime) * 1000 > timeoutMs) {
            writeInt(REG_BUS_STATUS, 0); // OFFLINE
        }
    }

    // 🌐 Zero-Overhead URL Routing Index
    void setRoutingUrl(uint16_t id, const std::string& url) {
        m_urlRoutes[id] = url;
    }
    std::string getRoutingUrl(uint16_t id) {
        auto it = m_urlRoutes.find(id);
        return (it != m_urlRoutes.end()) ? it->second : "";
    }

    // ⚡ Unified Incoming Stream Processor (SS, SI, TB)
    void processIncomingBytes(const uint8_t* data, size_t len) {
        if (data == nullptr || len == 0) return;
        if (m_rxHead + len > sizeof(m_rxBuffer)) m_rxHead = 0;

        std::memcpy(&m_rxBuffer[m_rxHead], data, len);
        m_rxHead += len;

        while (m_rxHead >= 2) {
            // 1. 🛡️ Titan-Shield 7-Byte Secure SISO: 'SS' (0x5353)
            if (m_rxBuffer[0] == 0x53 && m_rxBuffer[1] == 0x53) {
                if (m_rxHead < TITAN_SISO_SECURE_PACKET_LEN) break;

                uint8_t token = m_rxBuffer[2];
                bool validAuth = !m_securityEnabled || verifyToken(token);

                if (!validAuth) {
                    m_authFailures++;
                    writeInt(REG_SECURITY_FAILURES, m_authFailures);
                    if (m_authFailures >= 3) {
                        writeInt(REG_SECURITY_STATUS, 2); // Locked out
                        reportError(TITAN_ERR_AUTH_FAIL, TITAN_SEV_ERROR, 0, "Titan-Shield Auth Failed - Locked Out");
                    }
                } else {
                    m_authFailures = 0;
                    writeInt(REG_SECURITY_FAILURES, 0);
                    writeInt(REG_SECURITY_TOKEN, token);
                    writeInt(REG_BUS_HEARTBEAT, token);
                    writeInt(REG_BUS_STATUS, 1);
                    m_lastHeartbeatTime = getSystemEpochSec();

                    uint16_t reg = ((uint16_t)m_rxBuffer[3] << 8) | (uint16_t)m_rxBuffer[4];
                    int16_t val = (int16_t)(((uint16_t)m_rxBuffer[5] << 8) | (uint16_t)m_rxBuffer[6]);
                    titan_mask_siso_payload(token, &reg, &val);
                    writeInt(reg, (int32_t)val);

                    auto it = m_commandHandlers.find(TITAN_CMD_SISO_STREAM);
                    if (it != m_commandHandlers.end()) {
                        for (auto& handler : it->second) {
                            handler(TITAN_CMD_SISO_STREAM, 0, &m_rxBuffer[0], TITAN_SISO_SECURE_PACKET_LEN);
                        }
                    }
                }

                size_t remaining = m_rxHead - TITAN_SISO_SECURE_PACKET_LEN;
                if (remaining > 0) {
                    std::memmove(&m_rxBuffer[0], &m_rxBuffer[TITAN_SISO_SECURE_PACKET_LEN], remaining);
                }
                m_rxHead = remaining;
                continue;
            }

            // 2. Open 6-Byte Micro SISO: 'SI' (0x5349)
            if (m_rxBuffer[0] == 0x53 && m_rxBuffer[1] == 0x49) {
                if (m_rxHead < TITAN_SISO_PACKET_LEN) break;

                if (m_securityEnabled) {
                    m_authFailures++;
                    writeInt(REG_SECURITY_FAILURES, m_authFailures);
                } else {
                    uint16_t reg = ((uint16_t)m_rxBuffer[2] << 8) | (uint16_t)m_rxBuffer[3];
                    int16_t val = (int16_t)(((uint16_t)m_rxBuffer[4] << 8) | (uint16_t)m_rxBuffer[5]);
                    writeInt(reg, (int32_t)val);
                    writeInt(REG_BUS_STATUS, 1);
                    m_lastHeartbeatTime = getSystemEpochSec();

                    auto it = m_commandHandlers.find(TITAN_CMD_SISO_STREAM);
                    if (it != m_commandHandlers.end()) {
                        for (auto& handler : it->second) {
                            handler(TITAN_CMD_SISO_STREAM, 0, &m_rxBuffer[0], TITAN_SISO_PACKET_LEN);
                        }
                    }
                }

                size_t remaining = m_rxHead - TITAN_SISO_PACKET_LEN;
                if (remaining > 0) {
                    std::memmove(&m_rxBuffer[0], &m_rxBuffer[TITAN_SISO_PACKET_LEN], remaining);
                }
                m_rxHead = remaining;
                continue;
            }

            // 3. 24-Byte Macro Packet: 'TB' (0x5442)
            if (m_rxBuffer[0] == 0x54 && m_rxBuffer[1] == 0x42) {
                if (m_rxHead < TITAN_HEADER_SIZE) break;

                uint8_t cmd = m_rxBuffer[3];
                int32_t payloadLen = (m_rxBuffer[12] << 24) | (m_rxBuffer[13] << 16) | (m_rxBuffer[14] << 8) | m_rxBuffer[15];
                uint8_t flags = m_rxBuffer[22];
                uint8_t token = m_rxBuffer[23];

                if (payloadLen < 0 || payloadLen > 4096) {
                    m_rxHead = 0;
                    break;
                }

                size_t totalPacketSize = TITAN_HEADER_SIZE + payloadLen;
                if (m_rxHead < totalPacketSize) break;

                uint8_t* payloadPtr = &m_rxBuffer[TITAN_HEADER_SIZE];
                int32_t sender = (m_rxBuffer[4] << 24) | (m_rxBuffer[5] << 16) | (m_rxBuffer[6] << 8) | m_rxBuffer[7];

                if ((flags & TITAN_FLAG_ENCRYPTED) && payloadLen > 0) {
                    titan_mask_macro_payload(token, payloadPtr, (size_t)payloadLen);
                }

                auto it = m_commandHandlers.find(cmd);
                if (it != m_commandHandlers.end()) {
                    for (auto& handler : it->second) {
                        handler(cmd, sender, payloadPtr, payloadLen);
                    }
                }

                size_t remaining = m_rxHead - totalPacketSize;
                if (remaining > 0) {
                    std::memmove(&m_rxBuffer[0], &m_rxBuffer[totalPacketSize], remaining);
                }
                m_rxHead = remaining;
                continue;
            }

            // Framing recovery
            std::memmove(&m_rxBuffer[0], &m_rxBuffer[1], m_rxHead - 1);
            m_rxHead--;
        }
    }

private:
    TitanBus() { init(); }

    static uint32_t getSystemEpochSec() {
        return (uint32_t)std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count();
    }

    std::map<uint16_t, std::string> m_registers;
    std::map<uint16_t, std::string> m_urlRoutes;
    std::map<uint8_t, std::vector<NodeHandler>> m_commandHandlers;
    std::map<uint16_t, std::vector<RegisterListener>> m_registerListeners;
    uint8_t m_rxBuffer[512];
    size_t m_rxHead;
    uint32_t m_seqNo;
    uint16_t m_securitySeed;
    bool m_securityEnabled;
    uint32_t m_lastHeartbeatTime;
    int m_authFailures;
};

} // namespace Titan
} // namespace Dolphin

#endif // DOLPHIN_TITAN_BUS_HPP

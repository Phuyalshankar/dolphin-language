#ifndef DOLPHIN_DANPHE_SISO_HPP
#define DOLPHIN_DANPHE_SISO_HPP

#include <cstdint>
#include <array>
#include <functional>
#include <unordered_map>
#include <vector>

namespace DanpheReg {
    // MCU & Hardware Bus (register-plan/16_TITAN_SERVER_AND_MCU_REGISTERS.md)
    constexpr uint16_t MCU_BUS_STATUS         = 0x01A0;
    constexpr uint16_t MCU_GPIO_MASK          = 0x01B0;
    constexpr uint16_t MCU_PWM_BASE           = 0x01C0;
    constexpr uint16_t MCU_ADC_BASE           = 0x01D0;

    // Embedded Storage & WAL (register-plan/07 & RegSymbols.hpp)
    constexpr uint16_t REG_STORAGE_CTRL       = 0x0300;
    constexpr uint16_t REG_WAL_CTRL           = 0x0320;

    // Relay & Telemetry
    constexpr uint16_t RELAY_STATUS           = 0x0400;
    constexpr uint16_t GATEWAY_CMD            = 0x0401;
    constexpr uint16_t GATEWAY_INBOUND_STATUS = 0x0402;
    constexpr uint16_t RELAY_INDUSTRIAL_BASE  = 0x0460;

    // Navigation & App DSL Base
    constexpr uint16_t REG_NAV_CTRL           = 0x0500;
    constexpr uint16_t REG_NAV_STATUS         = 0x0501;
    constexpr uint16_t APP_DSL_BASE           = 0x8000;
}

namespace DanpheSiso {

struct Frame6 {
    uint8_t bytes[6];
};

struct Frame7 {
    uint8_t bytes[7];
};

inline Frame6 encode6(uint16_t reg, int16_t val) {
    Frame6 f{};
    f.bytes[0] = 0x53; // 'S'
    f.bytes[1] = 0x49; // 'I'
    f.bytes[2] = static_cast<uint8_t>((reg >> 8) & 0xFF);
    f.bytes[3] = static_cast<uint8_t>(reg & 0xFF);
    f.bytes[4] = static_cast<uint8_t>((static_cast<uint16_t>(val) >> 8) & 0xFF);
    f.bytes[5] = static_cast<uint8_t>(static_cast<uint16_t>(val) & 0xFF);
    return f;
}

inline Frame7 encode7(uint16_t reg, uint8_t slot, int16_t val) {
    Frame7 f{};
    f.bytes[0] = 0x53; // 'S'
    f.bytes[1] = 0x49; // 'I'
    f.bytes[2] = static_cast<uint8_t>((reg >> 8) & 0xFF);
    f.bytes[3] = static_cast<uint8_t>(reg & 0xFF);
    f.bytes[4] = slot;
    f.bytes[5] = static_cast<uint8_t>((static_cast<uint16_t>(val) >> 8) & 0xFF);
    f.bytes[6] = static_cast<uint8_t>(static_cast<uint16_t>(val) & 0xFF);
    return f;
}

inline bool decode6(const uint8_t* data, size_t len, uint16_t& reg, int16_t& val) {
    if (!data || len < 6 || data[0] != 0x53 || data[1] != 0x49) return false;
    reg = static_cast<uint16_t>((static_cast<uint16_t>(data[2]) << 8) | data[3]);
    val = static_cast<int16_t>((static_cast<uint16_t>(data[4]) << 8) | data[5]);
    return true;
}

inline bool decode7(const uint8_t* data, size_t len, uint16_t& reg, uint8_t& slot, int16_t& val) {
    if (!data || len < 7 || data[0] != 0x53 || data[1] != 0x49) return false;
    reg  = static_cast<uint16_t>((static_cast<uint16_t>(data[2]) << 8) | data[3]);
    slot = data[4];
    val  = static_cast<int16_t>((static_cast<uint16_t>(data[5]) << 8) | data[6]);
    return true;
}

class RegisterBus {
public:
    using Callback = std::function<void(uint16_t reg, uint8_t slot, int16_t val)>;

    void write(uint16_t reg, uint8_t slot, int16_t val) {
        uint32_t key = (static_cast<uint32_t>(reg) << 8) | slot;
        m_regs[key] = val;
        if (m_sink) m_sink(reg, slot, val);
        auto it = m_listeners.find(reg);
        if (it != m_listeners.end()) {
            for (const auto& cb : it->second) cb(reg, slot, val);
        }
    }

    int16_t read(uint16_t reg, uint8_t slot = 0) const {
        uint32_t key = (static_cast<uint32_t>(reg) << 8) | slot;
        auto it = m_regs.find(key);
        return (it != m_regs.end()) ? it->second : 0;
    }

    void onReg(uint16_t reg, Callback cb) {
        m_listeners[reg].push_back(std::move(cb));
    }

    void setSink(Callback sink) {
        m_sink = std::move(sink);
    }

    bool ingest6(const uint8_t* data, size_t len) {
        uint16_t reg = 0; int16_t val = 0;
        if (!decode6(data, len, reg, val)) return false;
        write(reg, 0, val);
        return true;
    }

    bool ingest7(const uint8_t* data, size_t len) {
        uint16_t reg = 0; uint8_t slot = 0; int16_t val = 0;
        if (!decode7(data, len, reg, slot, val)) return false;
        write(reg, slot, val);
        return true;
    }

private:
    std::unordered_map<uint32_t, int16_t> m_regs;
    std::unordered_map<uint16_t, std::vector<Callback>> m_listeners;
    Callback m_sink;
};

} // namespace DanpheSiso

#endif // DOLPHIN_DANPHE_SISO_HPP

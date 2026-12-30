#pragma once
/**
 * runtime/danphe_core.hpp
 * Portable Danphe-Native Pro SISO & 16-Bit Register Bridge for Dolphin-CPP
 * Works across PC, Embedded Linux, Android NDK (.so), and MCU targets.
 */

#if __has_include("danphe_siso.hpp")
  #include "danphe_siso.hpp"
#elif __has_include("dolphin/danphe_siso.hpp")
  #include "dolphin/danphe_siso.hpp"
#elif __has_include("include/dolphin/danphe_siso.hpp")
  #include "include/dolphin/danphe_siso.hpp"
#elif __has_include("../include/dolphin/danphe_siso.hpp")
  #include "../include/dolphin/danphe_siso.hpp"
#else
  #error "danphe_core.hpp: cannot locate danphe_siso.hpp"
#endif

#ifndef DOLPHIN_DANPHE_VAR_DEFINED
#include "core.hpp"
#include "async.hpp"
#include "builtins.hpp"
#endif

struct DanpheBridgeClass {
    DanpheSiso::RegisterBus bus;

    var tx(const var& reg, const var& val, const var& slot = var(0)) {
        uint16_t r = static_cast<uint16_t>(reg.toInt());
        uint8_t s  = static_cast<uint8_t>(slot.toInt());
        int16_t v  = static_cast<int16_t>(val.toInt());
        bus.write(r, s, v);
        return var(v);
    }

    var rx(const var& reg, const var& slot = var(0)) const {
        uint16_t r = static_cast<uint16_t>(reg.toInt());
        uint8_t s  = static_cast<uint8_t>(slot.toInt());
        return var(static_cast<int>(bus.read(r, s)));
    }

    var reg(const var& regAddr, const var& val = var(), const var& slot = var(0)) {
        if (val.isNull()) return rx(regAddr, slot);
        return tx(regAddr, val, slot);
    }

    var siso6(const var& regAddr, const var& val) const {
        auto f = DanpheSiso::encode6(
            static_cast<uint16_t>(regAddr.toInt()),
            static_cast<int16_t>(val.toInt())
        );
        std::vector<var> arr;
        arr.reserve(6);
        for (int i = 0; i < 6; ++i) arr.push_back(var(static_cast<int>(f.bytes[i])));
        return var(arr);
    }

    var siso7(const var& regAddr, const var& slot, const var& val) const {
        auto f = DanpheSiso::encode7(
            static_cast<uint16_t>(regAddr.toInt()),
            static_cast<uint8_t>(slot.toInt()),
            static_cast<int16_t>(val.toInt())
        );
        std::vector<var> arr;
        arr.reserve(7);
        for (int i = 0; i < 7; ++i) arr.push_back(var(static_cast<int>(f.bytes[i])));
        return var(arr);
    }

    // Zero-Magic-Number Named SSOT Helpers (backed by DanpheReg::*)
    var gpio(const var& val = var(), const var& slot = var(0)) {
        return reg(var(static_cast<int>(DanpheReg::MCU_GPIO_MASK)), val, slot);
    }

    var pwm(const var& channel, const var& val = var()) {
        return reg(var(static_cast<int>(DanpheReg::MCU_PWM_BASE)), val, channel);
    }

    var adc(const var& channel = var(0)) const {
        return rx(var(static_cast<int>(DanpheReg::MCU_ADC_BASE)), channel);
    }

    var nav(const var& val = var()) {
        return reg(var(static_cast<int>(DanpheReg::REG_NAV_CTRL)), val, var(0));
    }

    var app(const var& slot, const var& val = var()) {
        return reg(var(static_cast<int>(DanpheReg::APP_DSL_BASE)), val, slot);
    }

    var sisoGpio(const var& val) const {
        return siso6(var(static_cast<int>(DanpheReg::MCU_GPIO_MASK)), val);
    }

    var sisoApp(const var& slot, const var& val) const {
        return siso7(var(static_cast<int>(DanpheReg::APP_DSL_BASE)), slot, val);
    }
};

inline DanpheBridgeClass DolphinDanphe;

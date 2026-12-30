#include <cassert>
#include <cstdint>
#include <iostream>
#include "include/dolphin/danphe_siso.hpp"

extern "C" {
void danphe_logic_init();
void danphe_logic_tick();
void danphe_reg_write(uint16_t reg, uint8_t slot, int16_t val);
int16_t danphe_reg_read(uint16_t reg, uint8_t slot);
bool danphe_siso_ingest6(const uint8_t* data, size_t len);
bool danphe_siso_ingest7(const uint8_t* data, size_t len);
}

int main() {
    danphe_logic_init();
    assert(danphe_reg_read(DanpheReg::MCU_GPIO_MASK, 0) == 5);
    assert(danphe_reg_read(DanpheReg::APP_DSL_BASE, 1) == 15);

    auto f6 = DanpheSiso::encode6(DanpheReg::MCU_PWM_BASE, 128);
    assert(danphe_siso_ingest6(f6.bytes, 6));
    assert(danphe_reg_read(DanpheReg::MCU_PWM_BASE, 0) == 128);

    auto f7 = DanpheSiso::encode7(DanpheReg::APP_DSL_BASE, 3, 42);
    assert(danphe_siso_ingest7(f7.bytes, 7));
    assert(danphe_reg_read(DanpheReg::APP_DSL_BASE, 3) == 42);

    danphe_logic_tick();
    std::cout << "[PASS] Zero-Magic-Number Danphe-Native NDK C++ ABI & SISO bus verified!" << std::endl;
    return 0;
}

# 🐬 test-mcu

Bare-metal & Embedded Microcontroller Firmware written in **Dolphin Language v2.0**.

## 📁 Architecture
- `src/main.dolphin` — Main Firmware Kernel & Hardware Event Loop
- `src/drivers/` — Modular Sensor, Actuator & Bus Drivers (SPI, I2C, UART)
- `src/hex/` — Exported `.hex` binaries for Proteus Simulator

## ⚡ Commands
```bash
# 1. Simulate on PC
dolphin run src/main.dolphin

# 2. Flash to ESP32
dolphin flash src/main.dolphin esp32 COM3

# 3. Flash to Arduino Uno
dolphin flash src/main.dolphin uno COM3

# 4. Export .hex for Proteus Simulation
dolphin hex src/main.dolphin uno
```

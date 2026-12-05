# 📦 Dolphin Language — Package Manager & Toolchain Guide

Dolphin Language includes an automatic, Node.js (`npm`) compatible **Package Manager** (`dolphin install`) and a **Third-Party Toolchain & Compiler Auto-Installer** (`dolphin toolchain`).

---

## 🚀 Quick Command Summary

```bash
# Project Initialization (npm-style)
dolphin init                     # Creates package.json and src/main.dolphin

# Installing Libraries (Automatic C++ Header Parser & Wrapper Generator)
dolphin install lcd              # Install LiquidCrystal (16x2 / 20x4 LCD)
dolphin install dht              # Install DHT11 / DHT22 Sensor library
dolphin install bmp280           # Install BMP280 Pressure/Temp Sensor
dolphin install oled             # Install SSD1306 OLED Display library
dolphin install servo            # Install Servo Motor library
dolphin install lvgl             # Install LVGL Touchscreen GUI library
dolphin install                  # Restore all dependencies listed in package.json

# Toolchain & Backend Compiler Installer
dolphin toolchain list           # List installed and available microcontrollers
dolphin toolchain install 8051   # Install SDCC Compiler for Intel 8051 (AT89C51)
dolphin toolchain install pic    # Install SDCC / XC8 for Microchip PIC16/18
dolphin toolchain install avr    # Install AVR-GCC for Arduino Uno/Nano/Mega
dolphin toolchain install esp32  # Install Xtensa/RISC-V toolchain for ESP32
dolphin toolchain install stm32  # Install ARM GCC for STM32 Microcontrollers
```

---

## 📦 How `dolphin install` Works (Dynamic Header Parser)

When you run `dolphin install <alias_or_libname>`, Dolphin performs 3 automated steps:

```
1. Download & Install via arduino-cli / package manager
              ↓
2. Header Parsing Engine (lib_parser.cpp)
   Scans the installed header (.h) file using regex lexer,
   extracting classes, constructors, and public methods.
              ↓
3. Wrapper Generation & package.json Update
   Creates ~/.dolphin/wrappers/<alias>.dlib and adds:
   "dependencies": { "<alias>": "latest" } into your package.json!
```

---

## 📄 `package.json` Integration

Just like Node.js, Dolphin tracks both **libraries** and **compilers** in `package.json`:

```json
{
  "name": "my-dolphin-app",
  "version": "1.0.0",
  "description": "Dolphin IoT & Embedded Application",
  "main": "src/main.dolphin",
  "scripts": {
    "start": "dolphin run src/main.dolphin",
    "hex": "dolphin hex src/main.dolphin uno"
  },
  "dependencies": {
    "lcd": "latest",
    "dht": "latest",
    "servo": "latest"
  },
  "toolchains": {
    "avr": "latest",
    "pic": "latest"
  }
}
```

When sharing a project with a teammate, they simply run `dolphin install` to restore all libraries and toolchains automatically!

---

## 📚 Supported Library Categories

### 1. Hardware & Sensors
- `lcd` / `i2c-lcd` — LiquidCrystal Displays (16x2, 20x4)
- `dht` / `dht11` — Temperature & Humidity Sensors
- `bmp280` / `bmp180` — Barometric Pressure & Altitude Sensors
- `servo` / `stepper` — Motor Drivers
- `rfid` — MFRC522 RFID Card Readers
- `mpu6050` — Accelerometer & Gyroscope
- `gps` — TinyGPSPlus GPS Module

### 2. Displays & Graphics
- `oled` — SSD1306 / SH1106 OLED Displays
- `lvgl` — Light and Versatile Graphics Library (Touchscreen GUI)
- `neopixel` / `fastled` — RGB LED Strips
- `tm1637` / `max7219` — 7-Segment & Matrix Displays

### 3. PC Software, Data & Backend (for `dolphin run`)
- `crow` — Fast Micro-web framework for C++ Backend REST APIs
- `sqlite3` / `mysql` — Embedded and Relational Databases
- `opencv` — Computer Vision & Camera AI
- `raylib` / `sdl2` — 2D/3D Desktop Game Engine

---

## 🛠️ Toolchain & Microcontroller Matrix

| Target Name | Architecture / MCU | Backend Compiler | Proteus Component | Command |
|---|---|---|---|---|
| **`8051`** / **`sdcc`** | Intel 8051 (AT89C51 / AT89S52) | SDCC | `AT89C51` | `dolphin toolchain install 8051` |
| **`pic`** | Microchip PIC16 / PIC18 | SDCC / XC8 | `PIC16F877A` | `dolphin toolchain install pic` |
| **`avr`** / **`uno`** | Atmel AVR (ATMEGA328P) | AVR-GCC | `ATMEGA328P` | `dolphin toolchain install avr` |
| **`esp8266`** | Xtensa LX106 | Xtensa GCC | `ESP8266` | `dolphin toolchain install esp8266` |
| **`esp32`** | Xtensa LX7 / RISC-V | Xtensa GCC | `ESP32` | `dolphin toolchain install esp32` |
| **`stm32`** / **`arm`** | ARM Cortex-M | ARM-None-EABI-GCC | `STM32F103C8` | `dolphin toolchain install stm32` |

---

*Generated for Dolphin Programming Language Framework (v2.0)*

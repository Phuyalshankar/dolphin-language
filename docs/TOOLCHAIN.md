# 🐬 Dolphin Toolchain & Universal Hardware Programming Guide

Dolphin provides a unified, cross-architecture programming language and toolchain manager. Write code once in Dolphin, and transpile it directly to optimized machine code (HEX/BIN/ELF) for any microcontroller architecture from 8-bit ultra-low-power chips to 64-bit processors.

---

## 🛠️ 1. Toolchain Manager (`dolphin toolchain`)

Dolphin includes a built-in toolchain manager that installs, configures, and links third-party compilers automatically.

### Basic Commands
```bash
# List all supported and installed toolchains
dolphin toolchain list

# Install a toolchain for a specific chip / architecture
dolphin toolchain install <target>

# Remove an installed toolchain
dolphin toolchain remove <target>
```

---

## 📋 2. Supported Architectures & Install Names

| Target Name (`<target>`) | Supported Chip Families | Backend Compiler | Install Command |
| :--- | :--- | :--- | :--- |
| **`pic`** | Microchip PIC10F, PIC12F, PIC16F, PIC18F | SDCC / Microchip XC8 | `dolphin toolchain install pic` |
| **`8051`** / **`sdcc`** | Intel 8051 (AT89C51, AT89S52, STC89C52) | SDCC (Small Device C) | `dolphin toolchain install 8051` |
| **`avr`** / **`uno`** | ATmega328P (Arduino Uno), ATtiny85 | AVR-GCC Toolchain | `dolphin toolchain install avr` |
| **`nano`** | Arduino Nano (ATmega328P) | AVR-GCC Toolchain | `dolphin toolchain install nano` |
| **`mega`** | Arduino Mega 2560 (ATmega2560) | AVR-GCC Toolchain | `dolphin toolchain install mega` |
| **`esp32`** | ESP32 WROOM, ESP32-S2/S3, ESP32-C3 | Xtensa / RISC-V GCC | `dolphin toolchain install esp32` |
| **`esp8266`** | NodeMCU v2, ESP-12E, ESP-01 | Xtensa LX106 GCC | `dolphin toolchain install esp8266` |
| **`stm32`** / **`arm`** | STM32 (F103 "BluePill", F401), ARM Cortex-M | ARM-None-EABI-GCC | `dolphin toolchain install stm32` |

---

## ⚡ 3. Compiling & Generating HEX/BIN Files

Use the `dolphin hex` command to transpile Dolphin code and generate ready-to-flash or Proteus-ready simulation binaries:

```bash
dolphin hex <source_file.dolphin> <board_or_chip>
```

### Examples:
```bash
# Compile for Microchip PIC (e.g. PIC10F200 / PIC16F877A)
dolphin hex src/blink.dolphin pic

# Compile for Intel 8051 (e.g. AT89C51)
dolphin hex src/blink.dolphin 8051

# Compile for Arduino Uno (ATmega328P)
dolphin hex src/blink.dolphin uno

# Compile for STM32 (ARM Cortex-M)
dolphin hex src/blink.dolphin stm32

# Compile for ESP32
dolphin hex src/blink.dolphin esp32
```

All compiled binaries are generated in the `src/hex/` directory:
- `.hex` (Intel HEX for Proteus simulation and chip programmers)
- `.bin` / `.elf` (Raw binary and debugging symbols)

---

## 🔌 4. Universal Syntax & Pin Mapping Rules

Dolphin allows you to write the exact same logic across all architectures.

### Universal Blink Example
```dolphin
# Unified GPIO Control
pin led = pin(0, OUTPUT)

loop {
    led.write(HIGH)
    sleep(500)
    led.write(LOW)
    sleep(500)
}
```

### Pin Matching by Architecture
You can reference pins either by **Index Number** or **Native Alias**:

| Pin Alias | PIC (10F/16F) | 8051 (AT89C51) | Arduino (Uno) | STM32 (ARM) | ESP32 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `pin(0)` | `GP0` / `RA0` | `P1_0` / `P0_0` | `D0` (RX) | `PA0` | `GPIO0` |
| `pin(1)` | `GP1` / `RA1` | `P1_1` | `D1` (TX) | `PA1` | `GPIO1` |
| `pin(13)` | `RB5` | `P2_5` | `D13` (Built-in) | `PC13` | `GPIO13` |

---

## 🌐 5. Full-Stack IoT Bridge (MCU + Web Dashboard)

Dolphin bridges physical hardware and modern Web APIs with zero friction:

```dolphin
# Hardware Gateway Server in Dolphin
import "Titan"
import "HTTP"

var web = HTTP.Server()
var mcu = Titan.SerialServer("COM1", 9600)

var currentTemp = "25.0"

mcu.on("videoFrame", fn(ctx) {
    currentTemp = ctx.payload
})

web.get("/api/temp", fn(req, res) {
    res.json({ "temp": currentTemp })
})

web.listen(3000)
```

---

## 📦 6. Package Manifest Integration

When you install a toolchain via CLI, Dolphin records the dependency in `dolphin.json` / `package.json` for reproducible builds:

```json
{
  "name": "my-embedded-app",
  "version": "1.0.0",
  "toolchains": {
    "pic": "latest",
    "avr": "latest",
    "esp32": "latest"
  }
}
```

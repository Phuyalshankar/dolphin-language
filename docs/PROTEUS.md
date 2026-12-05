# 🐬 Dolphin Language — Proteus VSM Simulation Guide

This guide explains how to compile Dolphin scripts into `.hex` or `.bin` binaries and simulate them in **Labcenter Proteus VSM (ISIS)** without physical hardware.

---

## 🚀 Quick Command Overview

| Target Board | Architecture | Output File | Command |
|---|---|---|---|
| **Arduino Uno** | AVR (ATMEGA328P) | `src/hex/main.hex` | `dolphin hex main.dolphin uno` |
| **Arduino Nano** | AVR (ATMEGA328P) | `src/hex/main.hex` | `dolphin hex main.dolphin nano` |
| **Arduino Mega** | AVR (ATMEGA2560) | `src/hex/main.hex` | `dolphin hex main.dolphin mega` |
| **ESP8266** | Xtensa | `src/hex/main.bin` | `dolphin hex main.dolphin esp8266` |
| **ESP32** | Xtensa | `src/hex/main.bin` | `dolphin hex main.dolphin esp32` |

> **Note for AVR (Uno/Nano/Mega):** Proteus VSM strictly requires `.hex` files for AVR microcontrollers. Dolphin automatically converts binary outputs into standard `.hex` format placed in `src/hex/main.hex`.

---

## 🖥️ Example 1: 20x4 LCD Display Simulation (Arduino Uno)

### 1. Dolphin Code (`main.dolphin`)

```dolphin
# 🖥️ 20x4 LCD Display Simulation for Arduino Uno (Proteus)
# RS = 10, E = 11, D4 = 2, D5 = 3, D6 = 4, D7 = 5

import LCD from "lcd"

var lcd = LCD(10, 11, 2, 3, 4, 5)

lcd.begin(20, 4)

lcd.setCursor(0, 0)
lcd.print("=== DOLPHIN OS ===")

lcd.setCursor(0, 1)
lcd.print("Proteus 20x4 LCD OK")

lcd.setCursor(0, 2)
lcd.print("Pins: RS=10, E=11")

lcd.setCursor(0, 3)
lcd.print("Data: 2, 3, 4, 5")
```

### 2. Generate HEX File

Run the following command in your project directory:

```bash
dolphin hex main.dolphin uno
```

The output file will be created at:
```
your_project/src/hex/main.hex
```

### 3. Proteus Circuit Wiring (LM044L / 20x4 LCD + ATMEGA328P)

Add **ATMEGA328P** and **LM044L** (20x4 Alphanumeric LCD) in Proteus:

| LCD Pin Name | LCD Pin No | Arduino Uno / ATMEGA328P | Description |
|---|---|---|---|
| **VSS** | 1 | **GND** | Ground |
| **VDD** | 2 | **+5V** | Power (+5V) |
| **V0** | 3 | **GND** | Contrast (GND or 10K Pot) |
| **RS** | 4 | **Pin 10** | Register Select |
| **RW** | 5 | **GND** | Read/Write to GND |
| **E** | 6 | **Pin 11** | Enable Signal |
| **D4** | 11 | **Pin 2** | Data Bit 4 |
| **D5** | 12 | **Pin 3** | Data Bit 5 |
| **D6** | 13 | **Pin 4** | Data Bit 6 |
| **D7** | 14 | **Pin 5** | Data Bit 7 |

---

## 🎲 Example 2: Random LED Blinker (Pins 5–13)

### 1. Dolphin Code (`main.dolphin`)

```dolphin
# Random LED Blinker across Pins 5 to 13

pin l5  = pin(5, OUTPUT)
pin l6  = pin(6, OUTPUT)
pin l7  = pin(7, OUTPUT)
pin l8  = pin(8, OUTPUT)
pin l9  = pin(9, OUTPUT)
pin l10 = pin(10, OUTPUT)
pin l11 = pin(11, OUTPUT)
pin l12 = pin(12, OUTPUT)
pin l13 = pin(13, OUTPUT)

loop {
    var target = random(5, 13)
    if (target == 5)  { l5.write(HIGH); sleep(200); l5.write(LOW); }
    if (target == 6)  { l6.write(HIGH); sleep(200); l6.write(LOW); }
    if (target == 7)  { l7.write(HIGH); sleep(200); l7.write(LOW); }
    if (target == 8)  { l8.write(HIGH); sleep(200); l8.write(LOW); }
    if (target == 9)  { l9.write(HIGH); sleep(200); l9.write(LOW); }
    if (target == 10) { l10.write(HIGH); sleep(200); l10.write(LOW); }
    if (target == 11) { l11.write(HIGH); sleep(200); l11.write(LOW); }
    if (target == 12) { l12.write(HIGH); sleep(200); l12.write(LOW); }
    if (target == 13) { l13.write(HIGH); sleep(200); l13.write(LOW); }
    
    sleep(50)
}
```

### 2. Compile & Load

```bash
dolphin hex main.dolphin uno
```

In Proteus:
1. Double-click **ATMEGA328P**.
2. Set `Program File` → `src/hex/main.hex`.
3. Set `Clock Frequency` → `16MHz`.
4. Press **Play ▶**.

---

## 🛠️ Step-by-Step Proteus Setup Guide

1. **Open Proteus ISIS** and create a New Project.
2. **Pick Components**:
   - `ATMEGA328P` (or `ARDUINO UNO` VSM library)
   - `LM016L` (16x2 LCD) or `LM044L` (20x4 LCD)
   - `LED-RED` / `LED-GREEN`
   - `RES` (220Ω Resistor)
   - `BUTTON`
3. **Wire Circuit** as per pinout tables above.
4. **Load HEX Binary**:
   - Double-click the Microcontroller / Arduino component.
   - Click the Folder icon under **Program File**.
   - Browse to your Dolphin project: `src/hex/main.hex`.
5. **Run Simulation**: Click the lower-left **Play ▶** button.

---

## ❓ Troubleshooting Common Errors

### Error: `File extension '.bin' not recognized in PROGRAM property`
- **Cause:** You loaded a `.bin` file into an AVR (Arduino Uno/Nano/Mega) component in Proteus. AVR requires `.hex`.
- **Fix:** Ensure you use `dolphin hex <file> uno` which generates `src/hex/main.hex`.

### Error: `Real Time Simulation failed to start / RAM Out of Memory`
- **Cause:** Complex dynamic data structures (`var` array/map) exceeded Arduino Uno's 2KB RAM.
- **Fix:** Keep script logic lightweight for 2KB AVR targets, or target **ESP8266 / ESP32** for memory-heavy scripts.

---

*Generated for Dolphin Programming Language Framework (v2.0)*

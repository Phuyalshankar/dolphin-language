# ⚡ Dolphin Direct Hardware Port & Bit-Array Programming Guide (`PortProgram.md`)

This comprehensive tutorial covers **Direct Hardware Port Manipulation**, **Bit-Array Indexing**, **Bitwise Shift Operations**, **Parallel 8-Bit Bus Control**, and **Integration with Dolphin Arrays, Objects, & Functional Iterators** (`forEach`, `map`).

---

## 📖 1. What is Port Programming?

Standard pin manipulation (`pin(13).write(HIGH)`) operates on one GPIO pin at a time and introduces software overhead. **Port Programming** interacts directly with an entire 8-bit hardware register (such as `PORTB`, `PORTD`, `P1`, `GPIO`) in a **single CPU clock cycle (62.5 nanoseconds at 16MHz)**.

### Key Advantages:
- ⚡ **Ultra-High Speed**: Controls up to 8 pins simultaneously in 1 instruction cycle.
- 🎯 **Synchronous Output**: Zero timing jitter or skew across parallel data lines (ideal for DACs, LCDs, and Multiplexed displays).
- 🧹 **Clean Code**: Replaces 8 individual pin declarations with a single unified 8-bit `Port` object.

---

## 🛠️ 2. Core `Port` / `BitPort` Syntax

In Dolphin, `Port` (aliased to `BitPort`) wraps hardware registers or simulated 8-bit ports with an array-like interface:

```dolphin
# Create a Port initialized to all zeros (0b00000000)
var portD = Port(0x00)

# Set full 8-bit byte directly
portD.setByte(0xFF)        # All 8 pins HIGH (0b11111111)
portD.setByte(0x00)        # All 8 pins LOW  (0b00000000)

# Read full 8-bit byte
var state = portD.getByte()
print("Current Port Byte: " + state)
```

---

## 🗂️ 3. Array-Style Bit Indexing (`port[bitIndex]`)

You can read and write individual bits of a port just like an array:

```dolphin
var portB = Port(0x00)

# 1. Turn ON specific bits (Index 0 to 7)
portB[0] = 1   # Pin 0 HIGH
portB[5] = 1   # Pin 5 (Arduino D13 Built-in LED) HIGH
portB[7] = 0   # Pin 7 LOW

# 2. Read specific bit state
var isLedOn = portB[5]
if (isLedOn == 1) {
    print("LED on Pin 5 is ACTIVE")
}
```

---

## 🔄 4. Bitwise Shift Operations (`<<`, `>>`, `&`, `|`, `^`, `~`)

Dolphin supports all standard bitwise operators for high-speed bit masking and manipulation:

```dolphin
var portD = Port(0x00)

# 1. Left Shift (<<) — Bit Chaser / LED Knight Rider effect
loop {
    for var i = 0; i < 8; i++ {
        portD.setByte(1 << i)      # Activates only bit i
        sleep(100)
    }
    # 2. Right Shift (>>) — Backward Chaser
    for var j = 6; j > 0; j-- {
        portD.setByte(1 << j)
        sleep(100)
    }
}

# 3. Bitwise OR (|) — Set Bit Mask without disturbing others
var current = portD.getByte()
portD.setByte(current | 0b00000101)  # Turn ON bits 0 and 2

# 4. Bitwise AND (&) — Mask / Clear Bits
portD.setByte(current & 0b11110000)  # Keep upper 4 bits, clear lower 4

# 5. Bitwise XOR (^) — Toggle Specific Bits
portD.setByte(current ^ 0b00100000)  # Toggle bit 5

# 6. Bitwise NOT (~) — Invert all 8 bits
portD.setByte(~current)
```

---

## 🧩 5. Integration with Arrays & Look-Up Tables (7-Segment & DAC)

### A. 7-Segment Display Decoder (0 to 9)
```dolphin
# Common Cathode 7-Segment Hex Table: [0, 1, 2, 3, 4, 5, 6, 7, 8, 9]
var SEGMENT_LUT = [
    0x3F, # 0 -> 0b00111111
    0x06, # 1 -> 0b00000110
    0x5B, # 2 -> 0b01011011
    0x4F, # 3 -> 0b01001111
    0x66, # 4 -> 0b01100110
    0x6D, # 5 -> 0b01101101
    0x7D, # 6 -> 0b01111101
    0x07, # 7 -> 0b00000111
    0x7F, # 8 -> 0b01111111
    0x6F  # 9 -> 0b01101111
]

var portD = Port(0x00)

fn showDigit(digit) {
    if (digit >= 0 && digit <= 9) {
        portD.setByte(SEGMENT_LUT[digit])
    }
}

loop {
    for var n = 0; n < 10; n++ {
        showDigit(n)
        sleep(500)
    }
}
```

### B. High-Speed 8-bit R-2R DAC (Sine Wave Synthesis)
```dolphin
# Generate 50Hz Sine Wave Table in Dolphin Array
var SINE_TABLE = []
var resolution = 64

for var i = 0; i < resolution; i++ {
    var angle = (i * 2.0 * 3.14159265) / resolution
    var dac_value = to_int(127.5 + (127.5 * sin(angle)))
    SINE_TABLE.push(dac_value)
}

var dacPort = Port(0x00)

# Output pure analog sine wave over 8 parallel pins
loop {
    for var k = 0; k < resolution; k++ {
        dacPort.setByte(SINE_TABLE[k])
    }
}
```

---

## 📦 6. Integration with Objects & Config Mappings

You can structure complex hardware port layouts using Dolphin dynamic objects:

```dolphin
# Hardware Port Configuration Object
var HardwareConfig = {
    "statusLedBit": 5,
    "relay1Bit": 0,
    "relay2Bit": 1,
    "buzzerBit": 2,
    "allOffMask": 0x00,
    "allOnMask": 0xFF
}

var portB = Port(HardwareConfig.allOffMask)

# Control relays via object properties
fn setRelay(index, state) {
    if (index == 1) {
        portB[HardwareConfig.relay1Bit] = state ? 1 : 0
    } else if (index == 2) {
        portB[HardwareConfig.relay2Bit] = state ? 1 : 0
    }
}

# Turn ON Relay 1 and Status LED
setRelay(1, true)
portB[HardwareConfig.statusLedBit] = 1
```

---

## 🔁 7. Functional Iterators on Ports (`forEach` & `map`)

Dolphin Ports support functional programming iterators:

### A. `port.forEach(callback)`
Iterates through all 8 bits from bit 0 to bit 7:

```dolphin
var portD = Port(0b10100101)

portD.forEach(fn(bitValue, bitIndex) {
    print("Bit " + bitIndex + " is currently: " + bitValue)
})
```

### B. `port.map(callback)`
Transforms each bit based on a transformation rule and updates the hardware register:

```dolphin
var portD = Port(0b00001111)

# Invert all bits using functional map
var mappedResult = portD.map(fn(bitValue, bitIndex) {
    return bitValue == 1 ? 0 : 1
})

print("Inverted Port Byte: " + portD.getByte()) # Outputs 240 (0b11110000)
```

---

## ⏱️ 8. Universal Smart `count()` Function

Dolphin provides a built-in versatile `count()` iterator designed for hardware loops, PWM brightness fades, binary counting, and reverse countdowns with automatic fallback for omitted parameters:

```dolphin
# 1. Simple count from 0 to 10 (step 1, delay 0ms)
count(10, fn(i) {
    print(i)
})

# 2. 8-Bit Binary Counter from 0 to 255 with 50ms delay
count(0, 255, 50, fn(val) {
    portD.setByte(val)
})

# 3. LED PWM Fading with Step Jump (+5) and 20ms delay
count(0, 255, 5, 20, fn(brightness) {
    pwm.write(led, brightness)
})

# 4. Reverse Countdown with Step Jump (-10) and 1000ms delay
count(100, 0, -10, 1000, fn(sec) {
    print("Countdown: " + sec)
})

# 5. Automatic reverse detection (from > to)
count(10, 0, fn(i) {
    print(i) # Automatically steps by -1
})
```

---

## 👑 9. The Two Universal Super-Methods: `watch()` & `pulse()`

Dolphin reduces nearly all complex embedded and timer patterns to just **two universal methods**:

### 🔍 `watch(target, condition_or_config, callback)`
Handles button clicks, long presses, sensor threshold alerts, and non-blocking background timers:

```dolphin
# 1. Non-blocking Timer: Every 500ms
watch(500, fn() {
    led.toggle()
})

# 2. Button Debounce & Click
watch(pin(2), "click", fn() {
    print("Button Clicked!")
})

# 3. Sensor Threshold Monitor
watch(analog(A0), "> 50", fn(val) {
    print("High Temperature Alert: " + val)
})
```

### ⚡ `pulse(target, pattern_or_count, delayMs)`
Generates single pulses, multi-beeps, bit-pattern waves, and smooth PWM fading in 1 line:

```dolphin
# 1. Single 100ms Pulse
pulse(led, 100)

# 2. 3-Beep Alarm (100ms ON / 100ms OFF x 3 times)
pulse(buzzer, 3, 100)

# 3. Bit-Pattern Pulse (Shift Register or Morse Code)
pulse(portD, [1, 0, 1, 1, 0], 50)

# 4. Smooth PWM Breathing Fade (0 -> 255 -> 0)
pulse(led, "fade", 15)
```

---

## 🔋 10. World-Class Battery Saving & Deep Sleep Modes (`Sleep`)

For battery-operated IoT nodes, solar loggers, and long-life remote sensors, Dolphin provides hardware-level ultra-low-power sleep states:

```dolphin
# 1. Light Sleep (Saves ~90% battery, quick instant wake)
Sleep.light(5000)

# 2. Deep Sleep (Saves ~99.9% battery, RTC timer wakeup)
Sleep.deep(60000)   # Sleep 1 minute (Draws only 10-15 uA)

# 3. Wake-on-Interrupt / Wake-on-Pin (Zero battery draw until button press)
Sleep.until(pin(2), "LOW")

# 4. Hibernate (Micro-ampere deep freeze)
Sleep.hibernate()

# 5. Standard callable delay
sleep(1000)
```

---

## 📟 11. Digital Display & Hardware Conversions (`toHex`, `toBin`, `toBcd`)

For driving 7-Segment Displays, BCD Decoders (7447/CD4511), Binary Bitmasks, and Hex Port registers, Dolphin provides direct conversion methods on all numbers and variables:

```dolphin
# 1. toHex(width) -> Hexadecimal string representation
var n = 255
print(n.toHex())       # "FF"
print(n.toHex(4))      # "00FF" (with zero-padding)

# 2. toBin(width) -> Binary bit string representation
var b = 13
print(b.toBin())       # "1101"
print(b.toBin(8))      # "00001101" (8-bit byte view)

# 3. toBcd() -> Binary-Coded Decimal for 7-Segment Driver ICs
# e.g., Decimal 45 becomes (4 << 4) | 5 = 0x45
var decimalNum = 45
var bcdVal = decimalNum.toBcd()
print(bcdVal.toHex(2)) # "45"

# 4. Direct 7-Segment Display Lookup Table Mapping:
var bcdDigits = count(0, 9).map(fn(d) {
    return d.toBcd().toHex(2)
})
```

---

## ⚡ 12. Target Hardware Port Mappings

| Microcontroller | Target Flag | Port Register Names | Physical Pins |
| :--- | :--- | :--- | :--- |
| **Arduino Uno (AVR)** | `uno` | `PORTD`, `PORTB`, `PORTC` | D0-D7, D8-D13, A0-A5 |
| **PIC16F877A / PIC18F** | `pic` | `PORTA`, `PORTB`, `PORTC`, `PORTD` | 8-bit GPIO Banks A, B, C, D |
| **Intel 8051 (AT89C51)** | `8051` | `P0`, `P1`, `P2`, `P3` | 8-bit Parallel Ports 0, 1, 2, 3 |
| **STM32 (ARM Cortex-M)** | `stm32` | `GPIOA`, `GPIOB`, `GPIOC` | 16-bit Ports (`ODR` register) |
| **ESP32** | `esp32` | `GPIO.out`, `GPIO.out_w1ts` | 32-bit Fast GPIO Register |

---

## 🎯 9. Full Working Example: 8-Bit Matrix Keypad Scanner

```dolphin
# 4x4 Matrix Keypad Scanning with Dolphin Port
# Port upper 4 bits = Inputs (Columns), Lower 4 bits = Outputs (Rows)

var keyPort = Port(0x00)

var KEYMAP = [
    ["1", "2", "3", "A"],
    ["4", "5", "6", "B"],
    ["7", "8", "9", "C"],
    ["*", "0", "#", "D"]
]

fn scanKeypad() {
    for var row = 0; row < 4; row++ {
        # Drive only the current row LOW (active low)
        keyPort.setByte(~(1 << row) & 0x0F)
        
        # Read columns from upper 4 bits
        var cols = (keyPort.getByte() >> 4) & 0x0F
        for var col = 0; col < 4; col++ {
            if (((cols >> col) & 1) == 0) {
                return KEYMAP[row][col]
            }
        }
    }
    return null
}

loop {
    var key = scanKeypad()
    if (key != null) {
        print("Key Pressed: " + key)
        sleep(200) # Simple debounce
    }
}
```

---

## 🚀 10. How to Compile & Simulate in Proteus

```bash
# 1. Compile for Arduino Uno simulation
dolphin hex src/port_demo.dolphin uno

# 2. Compile for PIC Microcontroller simulation
dolphin hex src/port_demo.dolphin pic

# 3. Compile for 8051 Microcontroller simulation
dolphin hex src/port_demo.dolphin 8051
```

Load the resulting `src/hex/port_demo.hex` directly into Proteus and connect an 8-LED bar or 7-Segment display to verify lightning-fast parallel port execution!

# 🔌 Dolphin Language — Microcontroller (MCU) Development Master Guide
> **From 0 to Advanced**: Comprehensive Manual for ESP8266, ESP32, Arduino (Uno/Nano/Mega), and STM32 using Dolphin Language.

---

## 📋 Table of Contents
1. [Introduction to Dolphin Embedded](#1-introduction-to-dolphin-embedded)
2. [Supported Microcontrollers & Architectures](#2-supported-microcontrollers--architectures)
3. [Dolphin Hardware Syntax vs Classic C++](#3-dolphin-hardware-syntax-vs-classic-c)
4. [CLI Command Reference (`dolphin hex` & `dolphin flash`)](#4-cli-command-reference-dolphin-hex--dolphin-flash)
5. [Basic Hardware Control (GPIO Digital I/O)](#5-basic-hardware-control-gpio-digital-io)
6. [Analog Inputs & PWM Signals](#6-analog-inputs--pwm-signals)
7. [WiFi & Wireless Hotspot (SoftAP) Engine](#7-wifi--wireless-hotspot-softap-engine)
8. [Embedded Web Servers & Control Dashboards](#8-embedded-web-servers--control-dashboards)
9. [Industrial & IoT Protocols (Bluetooth, CAN, Modbus, Zigbee)](#9-industrial--iot-protocols-bluetooth-can-modbus-zigbee)
10. [Advanced Hardware Projects (Step-by-Step)](#10-advanced-hardware-projects-step-by-step)

---

## 1. Introduction to Dolphin Embedded

Dolphin Language brings **JavaScript-like expressiveness and productivity** directly to **Microcontrollers** without any runtime interpreter, virtual machine, or Garbage Collection overhead.

When compiled for hardware (`dolphin hex main.dolphin uno` or `dolphin flash main.dolphin esp32 COM3`), Dolphin transpiles your high-level code directly into **pure native C++ (`.ino` / `.hex` / `.bin`)**, bringing:
- **100% C++ Execution Speed**
- **Microsecond Response Times**
- **Low Memory Footprint (< 5MB RAM, < 30KB Flash Overhead)**

---

## 2. Supported Microcontrollers & Architectures

| Target Board | CLI Identifier | Core FQBN | Key Features |
|---|---|---|---|
| **Arduino Uno** | `uno` | `arduino:avr:uno` | 16MHz ATmega328P, 5V Logic, Standard Robotics |
| **Arduino Nano** | `nano` | `arduino:avr:nano` | Compact Robotics, Breadboard-friendly |
| **Arduino Mega 2560** | `mega` | `arduino:avr:mega` | 54 Digital I/O, 16 Analog Inputs, 4 UARTs |
| **ESP8266 (NodeMCU/Wemos)** | `esp8266` | `esp8266:esp8266:nodemcuv2` | Built-in WiFi, Web Server, SoftAP, GPIOs |
| **ESP32 (DevKit v1, WROOM)** | `esp32` | `esp32:esp32:esp32dev` | Dual-Core, WiFi, BLE, Touch, DAC, CAN Bus |
| **STM32 (Blue Pill F103)** | `stm32` | `STMicroelectronics:stm32:GenF1` | 72MHz ARM Cortex-M3, Industrial Automation |

---

## 3. Dolphin Hardware Syntax vs Classic C++

### Classic Arduino C++ (Complex & Boilerplate):
```cpp
#include <Arduino.h>
const int LED = 2;
void setup() {
    pinMode(LED, OUTPUT);
}
void loop() {
    digitalWrite(LED, LOW);
    delay(1000);
    digitalWrite(LED, HIGH);
    delay(1000);
}
```

### Dolphin Language (Clean & Modern):
```dolphin
pin led = pin(2, OUTPUT)

loop {
    led.write(LOW)
    sleep(1000)
    led.write(HIGH)
    sleep(1000)
}
```

---

## 4. CLI Command Reference (`dolphin hex` & `dolphin flash`)

Dolphin provides two primary MCU compilation commands:
1. **`dolphin hex`** — Compiles code and generates ready-to-simulate `.hex` / `.bin` binaries in `src/hex/` (for Proteus VSM, AVRDUDE, or hardware programmers).
2. **`dolphin flash`** — Compiles code and flashes it directly to connected hardware over USB/Serial.

### ⚡ 1. Generating HEX Binaries (`dolphin hex`):
```powershell
dolphin hex <filename.dolphin> <board_alias>
```

#### Examples:
```powershell
# Generate ATmega328P HEX for Arduino Uno (Proteus Simulation)
dolphin hex src/main.dolphin uno

# Generate HEX for Arduino Nano
dolphin hex src/main.dolphin nano

# Generate HEX for Arduino Mega 2560
dolphin hex src/main.dolphin mega

# Generate Binary for ESP8266 / NodeMCU
dolphin hex src/main.dolphin esp8266

# Generate Binary for ESP32
dolphin hex src/main.dolphin esp32

# Generate Binary for STM32 ARM Cortex
dolphin hex src/main.dolphin stm32
```
All generated binaries are saved to:
- `src/hex/<filename>.hex` (for AVR boards / Proteus simulation)
- `src/hex/<filename>.bin` (for ESP32, ESP8266, STM32)

---

### 🔥 2. Flashing Directly to Hardware (`dolphin flash`):
```powershell
dolphin flash <filename.dolphin> <board_alias> <serial_port>
```

#### Examples:
```powershell
# Flash Arduino Uno on COM4
dolphin flash src/main.dolphin uno COM4

# Flash ESP8266 on COM5
dolphin flash src/main.dolphin esp8266 COM5

# Flash ESP32 on COM3
dolphin flash src/main.dolphin esp32 COM3
```

---

## 5. Basic Hardware Control (GPIO Digital I/O)

### Digital Write (Blink LED):
```dolphin
pin led = pin(2, OUTPUT)

loop {
    led.write(LOW)   # Turn ON (Active Low on NodeMCU)
    sleep(500)
    led.write(HIGH)  # Turn OFF
    sleep(500)
}
```

### Digital Read (Button & Relay):
```dolphin
pin button = pin(4, INPUT_PULLUP)
pin relay  = pin(5, OUTPUT)

loop {
    var val = button.read()
    if (val == LOW) {
        print("Button Pressed -> Turning Relay ON")
        relay.write(HIGH)
    } else {
        relay.write(LOW)
    }
    sleep(100)
}
```

---

## 6. Analog Inputs & PWM Signals

### Analog Read (Sensor / Potentiometer):
```dolphin
loop {
    # Read Analog Value (0 - 1023 on ESP8266, 0 - 4095 on ESP32)
    var raw_value = GPIO.analogRead(34)
    print("Analog Sensor Value: " + raw_value)
    sleep(500)
}
```

### PWM Fading (Analog Write):
```dolphin
pin led_pwm = pin(12, OUTPUT)

loop {
    # Fade In
    var i = 0
    while (i <= 255) {
        GPIO.analogWrite(12, i)
        sleep(10)
        i = i + 5
    }
    
    # Fade Out
    while (i >= 0) {
        GPIO.analogWrite(12, i)
        sleep(10)
        i = i - 5
    }
}
```

---

## 7. WiFi & Wireless Hotspot (SoftAP) Engine

### Connecting to Existing WiFi:
```dolphin
WiFi.connect("MyHomeWiFi", "MyPassword123")

print("Connected to WiFi!")
print("Local IP Address: " + WiFi.ip())
```

### Starting Standalone Hotspot (SoftAP):
```dolphin
WiFi.softAP("Dolphin_Hotspot", "12345678")

print("Hotspot Broadcast Active!")
print("AP IP Address: " + WiFi.softAPIP())
```

---

## 8. Embedded Web Servers & Control Dashboards

Dolphin allows embedding full **HTML5 Control Dashboards with Template Engines** directly into the Microcontroller's Flash memory:

```dolphin
# Complete Standalone Embedded Web Server in Dolphin Language
pin led = pin(2, OUTPUT)
var led_status = "OFF"

# Create WiFi Access Point
WiFi.softAP("Dolphin_ESP8266", "12345678")

# HTML Template with Dynamic Placeholders
var tpl = `<!DOCTYPE html>
<html>
<head>
    <meta name='viewport' content='width=device-width, initial-scale=1.0'>
    <title>🐬 Dolphin Embedded Controller</title>
    <style>
        body { font-family: sans-serif; text-align: center; background: #0a0a1a; color: #fff; padding-top: 40px; }
        .card { background: #161b26; display: inline-block; padding: 30px; border-radius: 12px; border: 1px solid #00ff8844; }
        h1 { color: #00ff88; }
        .btn { padding: 14px 28px; font-size: 18px; border: none; border-radius: 8px; cursor: pointer; margin: 10px; text-decoration: none; font-weight: bold; }
        .btn-on { background: #00ff88; color: #000; }
        .btn-off { background: #ff4466; color: #fff; }
    </style>
</head>
<body>
    <div class='card'>
        <h1>🐬 Dolphin Controller</h1>
        <p>Current Status: <strong>{{ status }}</strong></p>
        <a href='/on' class='btn btn-on'>💡 TURN ON</a>
        <a href='/off' class='btn btn-off'>🔌 TURN OFF</a>
    </div>
</body>
</html>`

var server = HTTP.Server()

server.get("/", fn(req, res) {
    var page = Template.render(tpl, { "status": led_status })
    res.html(page)
})

server.get("/on", fn(req, res) {
    led.write(LOW)
    led_status = "ON 💡"
    var page = Template.render(tpl, { "status": led_status })
    res.html(page)
})

server.get("/off", fn(req, res) {
    led.write(HIGH)
    led_status = "OFF 🔌"
    var page = Template.render(tpl, { "status": led_status })
    res.html(page)
})

server.listen(80)

loop {
    sleep(10)
}
```

---

## 9. Industrial & IoT Protocols (Bluetooth, CAN, Modbus, Zigbee)

### Bluetooth Serial (ESP32):
```dolphin
bt = Bluetooth.Serial()

bt.on("data", fn(data) {
    print("Received Command via Bluetooth: " + data)
    if (data == "LIGHT_ON")  { GPIO.write(2, LOW)  }
    if (data == "LIGHT_OFF") { GPIO.write(2, HIGH) }
})

bt.start("Dolphin_Robotic_Arm")
```

### CAN Bus Diagnostic Engine:
```dolphin
can = CAN.begin(500) # 500kbps Baudrate

can.on("message", fn(frame) {
    print("CAN Frame Received -> ID: " + frame.id)
})
```

---

## 10. Advanced Hardware Projects (Step-by-Step)

### Project: Automatic Temperature & Humidity Monitoring Station

```dolphin
# Multi-Sensor Environment Station
import "DHT.h"

pin relay = pin(5, OUTPUT)

WiFi.softAP("Environment_Station", "station123")

loop {
    var temp = GPIO.analogRead(34) # Simulated Temp Sensor
    print("Current Temperature: " + temp + " °C")
    
    if (temp > 35) {
        print("ALERT: Temperature High! Activating Cooling Fan...")
        relay.write(HIGH)
    } else {
        relay.write(LOW)
    }
    
    sleep(2000)
}
```

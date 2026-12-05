# 🐬 Dolphin Language - MCU/Arduino Development Guide

## ✅ MCU Features काम गर्छ!

Dolphin मा Arduino/ESP32 programming गर्न सकिन्छ!

---

## 🚀 Quick Start - MCU Project

### **1. New MCU Project बनाउनुहोस्:**

```bash
cd d:\dolphin-cpp
.\dolphin.exe new my-iot-project --mcu
cd my-iot-project
```

**वा Current Directory मा:**

```bash
mkdir my-mcu-app
cd my-mcu-app
..\dolphin.exe init mcu
```

---

## 📁 Project Structure:

```
my-iot-project/
├── src/
│   ├── main.dolphin        ← Main firmware code
│   └── drivers/
│       └── led.dolphin     ← Hardware drivers
├── include/                ← Header files
├── dolphin.json            ← Project config
└── README.md
```

---

## 💡 Basic MCU Code:

### **LED Blink (Arduino/ESP32):**

```javascript
// src/main.dolphin
import "drivers/led.dolphin"

# Pin setup
pin led = pin(13, OUTPUT)  # Built-in LED

print("🐬 Dolphin MCU Started!")

# Main loop
loop {
    led.write(HIGH)
    sleep(1000)  # 1 second
    
    led.write(LOW)
    sleep(1000)
    
    print("Blink!")
}
```

---

## 🔌 Supported Boards:

- ✅ **Arduino Uno**
- ✅ **Arduino Nano**
- ✅ **Arduino Mega**
- ✅ **ESP32**
- ✅ **ESP8266**
- ✅ **NodeMCU**

---

## ⚡ Flash to Hardware:

### **ESP32 मा Upload:**

```bash
.\dolphin.exe flash src/main.dolphin esp32 COM3
```

### **Arduino Uno मा Upload:**

```bash
.\dolphin.exe flash src/main.dolphin uno COM3
```

**Note:** COM3 तपाईंको port हो (Device Manager मा check गर्नुहोस्)

---

## 🧪 Proteus Simulation:

### **Generate .hex file for Proteus:**

```bash
.\dolphin.exe hex src/main.dolphin uno
```

Output: `src/hex/main.hex`

Proteus मा यो .hex file load गर्नुहोस्!

---

## 📝 MCU Examples:

### **Example 1: Temperature Sensor (DHT11)**

```javascript
import "@dolphin/mcu"

pin dht = pin(7, INPUT)

loop {
    var temp = dht.readTemperature()
    var humidity = dht.readHumidity()
    
    print("Temp: " + temp + "°C")
    print("Humidity: " + humidity + "%")
    
    sleep(2000)
}
```

### **Example 2: Servo Motor**

```javascript
import "@dolphin/mcu"

pin servo = pin(9, OUTPUT)

loop {
    servo.write(0)    # 0 degrees
    sleep(1000)
    
    servo.write(90)   # 90 degrees
    sleep(1000)
    
    servo.write(180)  # 180 degrees
    sleep(1000)
}
```

### **Example 3: LCD Display**

```javascript
import "@dolphin/mcu"

LCD lcd = LCD(16, 2)  # 16x2 LCD

lcd.begin()
lcd.print("Hello Dolphin!")
lcd.setCursor(0, 1)
lcd.print("MCU Ready!")

loop {
    # Your code here
    sleep(100)
}
```

---

## 🛠️ Install Arduino Libraries:

```bash
# Search library
.\dolphin.exe lib search DHT

# Install library
.\dolphin.exe lib install DHT

# List installed
.\dolphin.exe lib list
```

---

## 📦 Install MCU Module:

```bash
.\dolphin.exe install mcu
```

यसले MCU-specific functions install गर्छ:
- Pin control
- PWM
- I2C/SPI
- Interrupts
- Timers

---

## 🎯 Development Workflow:

### **Testing on PC:**

```bash
# Simulate (console output only)
.\dolphin.exe run src/main.dolphin
```

### **Upload to Hardware:**

```bash
# Find COM port (Device Manager मा)
# Flash to board
.\dolphin.exe flash src/main.dolphin esp32 COM5
```

### **Proteus Simulation:**

```bash
# Generate hex
.\dolphin.exe hex src/main.dolphin uno

# Load src/hex/main.hex in Proteus
```

---

## 📚 dolphin.json Scripts:

```json
{
  "scripts": {
    "run": "dolphin run src/main.dolphin",
    "flash:esp32": "dolphin flash src/main.dolphin esp32 COM3",
    "flash:uno": "dolphin flash src/main.dolphin uno COM3",
    "hex": "dolphin hex src/main.dolphin uno",
    "monitor": "dolphin monitor COM3 115200"
  }
}
```

**Usage:**
```bash
npm run flash:esp32
npm run hex
```

---

## 🔧 Pin Modes:

```javascript
pin led = pin(13, OUTPUT)
pin button = pin(2, INPUT)
pin sensor = pin(A0, INPUT)  # Analog

led.write(HIGH)
var state = button.read()
var value = sensor.analogRead()
```

---

## ⚠️ Important Notes:

1. **COM Port**: Device Manager मा check गर्नुहोस्
2. **Drivers**: CH340/CP2102 drivers install गर्नुहोस्
3. **Board Selection**: सही board name use गर्नुहोस् (esp32, uno, nano, mega)
4. **Loop Required**: MCU code मा `loop {}` अनिवार्य छ

---

## 🎉 Summary:

| Command | Purpose |
|---------|---------|
| `init mcu` | MCU project बनाउन |
| `run` | PC मा simulate गर्न |
| `flash` | Hardware मा upload गर्न |
| `hex` | Proteus simulation file बनाउन |
| `lib install` | Arduino library install गर्न |

---

**Dolphin ले Arduino/ESP32 programming एकदम सजिलो बनाउँछ!** 🚀

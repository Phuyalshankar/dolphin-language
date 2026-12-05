# 🐬 Dolphin Language v2.0: Hardware Drivers & Sensors Reference
## Complete Built-in Driver Guide (No External Libraries Required)

Dolphin includes full zero-boilerplate native drivers for **Sensors, SD Card Storage, GPS Satellites, Wireless Comms (Bluetooth/WiFi/Zigbee), Automotive CAN Bus, and Pin Registers**.

---

## 📑 Hardware Driver Index

| Hardware Component | Native Namespace | Real Hardware Target | Built-in Capabilities |
| :--- | :--- | :--- | :--- |
| **🛰️ GPS (Satellite Location)** | `GPS` | NEO-6M, NEO-8M, SIM808 | Lat/Lon coordinates, altitude, satellites, speed, NMEA parser |
| **💾 SD Card Storage** | `SDCard / SD` | Micro SD SPI Modules | FAT32 Storage, reading, writing, appending log files |
| **🌡️ Temperature & Humidity** | `Sensor.dht` | DHT11, DHT22, AM2302 | Temperature (°C), Humidity (%), Heat Index |
| **📏 Distance Ultrasonic** | `Sensor.ultrasonic` | HC-SR04, JSN-SR04T | Distance measurement in cm and inches |
| **🛢️ Gas & Smoke Sensors** | `Sensor.mq` | MQ-2, MQ-3, MQ-7, MQ-135 | Analog PPM concentration, flammable gas alerts |
| **📶 Bluetooth Serial / BLE** | `Bluetooth` | ESP32, HC-05, HC-06 | SPP Serial comms, Smartphone wireless pairing |
| **🌐 WiFi & Hotspot AP** | `WiFi` | ESP32, ESP8266 | Station WiFi connect, SoftAP Hotspot hosting |
| **🏎️ Automotive CAN Bus** | `CAN` | MCP2515, ESP32 TWAI | 500kbps / 250kbps OBD-II ECU telemetry |
| **📻 Wireless Mesh Radio** | `Zigbee` | CC2530, XBee | 2.4GHz IEEE 802.15.4 packet routing |
| **⚡ Microcontroller Ports** | `PORTA - PORTD` | AVR / STM32 / ESP32 | Direct 1-Clock Cycle hardware register manipulation |
| **🔌 Digital & Analog GPIO** | `GPIO` | All Microcontrollers | Pin modes (INPUT, OUTPUT, PULLUP), Digital/Analog I/O, PWM |

---

## 1. 🛰️ GPS Satellite Navigation (`GPS`)

Read live satellite latitude, longitude, altitude, and ground speed in 1 line:

```dolphin
# Read GPS data connected to RX=Pin 16, TX=Pin 17 (Baud 9600)
var loc = GPS.read(16, 17, 9600)

print("📍 Latitude:  " + loc["latitude"])
print("📍 Longitude: " + loc["longitude"])
print("⛰️ Altitude:  " + loc["altitude"] + " meters")
print("🛰️ Satellites in view: " + loc["satellites"])
print("🚗 Ground Speed: " + loc["speed"] + " km/h")
```

---

## 2. 💾 Micro SD Card Storage (`SDCard / SD`)

Save telemetry, blackbox logs, or serve offline web pages directly from SD Card:

```dolphin
# 1. Mount SD Card on Hardware SPI Chip Select (CS = Pin 5)
SD.mount(5)

# 2. Write and Append CSV Data Logs
SD.write("/sdcard/flight_log.csv", "timestamp,lat,lon,alt\n")
SD.append("/sdcard/flight_log.csv", "12:30:00,27.7172,85.3240,1400\n")

# 3. Read File Contents
var logData = SD.read("/sdcard/flight_log.csv")
print("SD Card Log: " + logData)
```

---

## 3. 🌡️ Temperature & Humidity Sensor (`Sensor.dht`)

Direct driver for DHT11 and DHT22 environment sensors:

```dolphin
# Read DHT11 on GPIO Pin 4
var env = Sensor.dht(4, 11)

print("Temperature: " + env["temperature"] + " °C")
print("Humidity:    " + env["humidity"] + " %")
print("Heat Index:  " + env["heat_index"] + " °C")
```

---

## 4. 📏 Ultrasonic Distance Sensor (`Sensor.ultrasonic`)

Read obstacle distance using HC-SR04 sonar module:

```dolphin
# Read HC-SR04 (Trig=Pin 5, Echo=Pin 18)
var dist = Sensor.ultrasonic(5, 18)

print("Distance: " + dist["cm"] + " cm (" + dist["inch"] + " inches)")

if (dist["cm"] < 20) {
    print("⚠️ OBSTACLE WARNING: Object too close!")
}
```

---

## 5. 🛢️ Gas, Smoke & Air Quality Sensor (`Sensor.mq`)

Analog gas concentration monitor for MQ-2 (Smoke/LPG), MQ-7 (Carbon Monoxide), and MQ-135 (Air Quality):

```dolphin
# Read MQ-2 Smoke sensor on Analog Pin 34
var gas = Sensor.mq(34, "MQ-2")

print("Raw ADC Value: " + gas["raw"])
print("Gas Level:     " + gas["ppm"] + " PPM")

if (gas["alert"]) {
    print("🚨 DANGER: Smoke / Flammable Gas Leak Detected!")
}
```

---

## 6. 📶 Bluetooth SPP & Smartphone Pairing (`Bluetooth`)

Connect to Android/iOS smartphones wirelessly:

```dolphin
var bt = Bluetooth.Serial()
bt.start("Dolphin-Robot-Node")

bt.on("data", fn(msg) {
    print("📱 Mobile Command Received: " + msg)
    if (msg == "LIGHT_ON") {
        GPIO.write(2, GPIO.HIGH)
    }
})

bt.write("ACK: Node Ready\n")
```

---

## 7. 🌐 WiFi Station & Hotspot Access Point (`WiFi`)

Host local hotspot or connect to home router:

```dolphin
# Mode A: Connect to WiFi Router
WiFi.connect("MyHomeWiFi", "password123")
print("Connected with IP: " + WiFi.ip())

# Mode B: Host Standalone Offline Hotspot
WiFi.startAP("Dolphin-Field-Node", "admin888")
```

---

## 8. 🏎️ Automotive CAN Bus (TWAI) (`CAN`)

Communicate with car ECUs, engine diagnostic computers, and robotics:

```dolphin
# Initialize CAN Bus at 500 kbps
var can = CAN.begin(500)

# Send standard OBD-II Engine Speed (RPM) Request
can.write(0x7DF, [0x02, 0x01, 0x0C, 0x00, 0x00, 0x00, 0x00, 0x00])

can.on("message", fn(frame) {
    print("CAN Packet ID: " + frame["id"] + " | Payload: " + frame["data"])
})
```

---

## 9. ⚡ Direct Hardware Port Registers (`PORTA - PORTD`)

Zero-overhead 1-clock-cycle CPU register control for microcontrollers:

```dolphin
# Set all Port B pins as Output
DDRB = 0xFF

# Write raw 8-bit binary value to Port B pins
PORTB = 0b11001100

# Bit-level pin access
var led = BitPort(PORTB)
led[5] = 1 # Toggle single bit
```

---

**© 2026 Dolphin Language Project • Ultra-High-Performance Fullstack & IoT Engine 🐬🚀**

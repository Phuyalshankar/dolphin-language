# 🐬 Dolphin Language v2.0: Official Native Modules & Hardware Drivers Reference

This document provides the complete, authoritative reference for all **Native Built-in Namespaces, Hardware Drivers, Storage Systems, Industrial Protocols, and Fullstack Web Engines** in Dolphin Language.

**Zero External Dependencies Required (`0 KB node_modules / 0 external pip packages`)**. Everything listed here is compiled directly into the C++17 runtime.

---

## 📑 Table of Modules & Drivers

| Category | Native Module | Description | Target Platforms |
| :--- | :--- | :--- | :--- |
| **Fullstack Web & UI** | [`HTTP / Http`](#1-http--http-native-web-server) | Non-blocking SSR Web Server, Routing, Form Parser | PC, Linux, Server, ESP32 |
| | [`UI`](#2-ui-reactive-page-component-engine) | Component Variable Engine (`UI.page()`, SSR) | PC, Server, Microcontrollers |
| | [`WebSocket`](#3-websocket-real-time-engine) | Full-duplex bidirectional streaming | PC, Server, ESP32 |
| **Databases & Storage**| [`DB`](#4-db-high-speed-embedded-document-store) | High-speed Embedded JSON Document Database | All Platforms |
| | [`Mongo / MongoDB`](#5-mongo--mongodb-native-driver) | MongoDB-compatible Document Collections & Queries | All Platforms |
| | [`File`](#6-file-storage--hardware-sd-card-driver) | File I/O, Appending, and Hardware SPI SD Card Driver | PC, Linux, ESP32, STM32 |
| **Microcontrollers** | [`GPIO / DolphinGPIO`](#7-gpio--dolphingpio-pin-controller) | Digital Pin Mode, Read/Write, Analog ADC, PWM | AVR, ESP32, STM32, Arduino |
| | [`PORTA - PORTD`](#8-porta---portd-direct-hardware-registers) | Zero-overhead 8-bit Microcontroller Hardware Port Registers | AVR (Uno/Nano/Mega), STM32 |
| | [`BitPort`](#9-bitport-bit-level-register-proxy) | Bitwise register control (e.g. `PORTB[5] = 1`) | Microcontrollers |
| | [`watch / pulse`](#10-watch--pulse-hardware-timing--interrupts) | Interrupt-driven Pin Observers & PWM frequency analyzer | Microcontrollers & PC Sim |
| **Industrial & IoT** | [`Titan (0x5442)`](#11-titan-high-throughput-binary-telemetry) | 8-byte ultra-compressed industrial telemetry protocol | All Platforms |
| | [`CAN`](#12-can-bus-automotive--robotics) | Controller Area Network (TWAI) Automotive bus | ESP32, STM32, Linux SocketCAN |
| | [`Zigbee`](#13-zigbee-wireless-mesh) | Low-power wireless mesh network controller | ESP32, CC2530, Serial Radios |
| | [`Bluetooth`](#14-bluetooth--ble) | Bluetooth Classic & BLE Peripheral/Central | ESP32, PC, Linux |
| | [`HL7`](#15-hl7-medical-data-protocol) | Hospital information systems & medical telemetry | PC, Medical Gateways, Server |
| **Math & AI** | [`Matrix`](#16-matrix-simd-linear-algebra) | SIMD vectorized 2D matrices (`matmul`, `transpose`) | All Platforms |
| | [`ML`](#17-ml-tinyml-neural-networks) | Neural Network Layers (`dense`, `relu`, `sigmoid`) | All Platforms, TinyML |
| | [`Math`](#18-math-standard-mathematics) | Trigonometry, logarithms, rounding, constants | All Platforms |
| **System & Utils** | [`JSON`](#19-json-zero-dependency-parser) | Native JSON Serialization and Parsing | All Platforms |
| | [`Date`](#20-date-time-engine) | Timestamps, ISO formats, high-resolution clocks | All Platforms |
| | [`Random`](#21-random-number-engine) | Uniform distribution, floating ranges | All Platforms |
| | [`Audio`](#22-audio-voice-synthesis--playback) | Native text-to-speech & audio playback | PC, Windows, macOS, Linux |

---

## 1. `HTTP / Http` (Native Web Server)
```dolphin
var app = HTTP()
app.get("/", fn(req, res) {
    res.send("<h1>Hello Dolphin!</h1>")
})
app.post("/api/login", fn(req, res) {
    var body = req.body # Auto-parsed JSON or Form urlencoded
    res.json({"status": "success"})
})
app.listen(3000)
```

## 2. `UI` (Reactive Page Component Engine)
```dolphin
var HomePage = UI.page("views/home.html")
app.get("/", fn(req, res) {
    res.render(HomePage, {
        "title": "Dolphin Portal",
        "users": [{"name": "Aayush"}, {"name": "Pooja"}]
    })
})
```

## 3. `WebSocket` (Real-Time Engine)
```dolphin
var ws = WebSocket.Server(8080)
ws.on("connection", fn(client) {
    client.send("Connected to Dolphin Realtime Engine")
    client.on("message", fn(msg) {
        ws.broadcast("Broadcast: " + msg)
    })
})
```

## 4. `DB` (High-Speed Embedded Document Store)
```dolphin
var db = DB.open("app.db")
var users = db.collection("users")
users.insert({"name": "Shankar", "role": "Admin"})
var admins = users.find().filter(fn(u) { return u["role"] == "Admin" })
```

## 5. `Mongo / MongoDB` (Native Driver)
```dolphin
var db = Mongo.connect("mongodb://localhost:27017/school_db")
var students = db.collection("students")
students.insert({"name": "Rohan", "grade": "Grade 10", "fee": 5000})
students.remove(fn(s) { return s["name"] == "Rohan" })
```

## 6. `File` (Storage & Hardware SD Card Driver)
```dolphin
# PC File System or Microcontroller SPI SD Card
File.write("logs.txt", "Sensor initialized\n")
File.append("logs.txt", "Temp: 28.5 C\n")
var data = File.read("logs.txt")
var exists = File.exists("logs.txt")
```

## 7. `GPIO / DolphinGPIO` (Pin Controller)
```dolphin
GPIO.mode(2, GPIO.OUTPUT)        # LED Pin
GPIO.mode(4, GPIO.INPUT_PULLUP)  # Pushbutton
GPIO.write(2, GPIO.HIGH)
var pinState = GPIO.read(4)
var analogVal = GPIO.analogRead(34) # ADC Voltage (0-4095)
GPIO.analogWrite(12, 128)          # PWM 50% duty cycle
```

## 8. `PORTA - PORTD` (Direct Hardware Registers)
```dolphin
# 1-Clock Cycle Microcontroller Hardware Execution
DDRB = 0xFF   # Set entire Port B as Output
PORTB = 0b10101010 # Write binary pin states instantly
var inPins = PINC  # Read Port C input pins
```

## 9. `BitPort` (Bit-Level Register Proxy)
```dolphin
var ledPin = BitPort(PORTB)
ledPin[5] = 1 # Turn ON Pin 5 of Port B (Pin 13 on Arduino Uno)
```

## 10. `watch / pulse` (Hardware Timing & Interrupts)
```dolphin
# Interrupt-driven pin state observer
watch(A0, fn(val) {
    if (val > 500) print("High voltage detected on A0: " + val)
})

# Hardware PWM Pulse generator
pulse(2, 500) # Toggle Pin 2 every 500ms
```

## 11. `Titan` (High-Throughput Binary Telemetry)
```dolphin
# 0x5442 Industrial standard packet telemetry
var stream = Titan.stream(0x5442)
stream.on("data", fn(packet) {
    print("Telemetry from node: " + packet["id"])
})
Titan.emit(0x5442, {"temp": 32.4, "pressure": 1013})
```

## 12. `CAN` (Bus Automotive & Robotics)
```dolphin
var can = CAN.begin(500) # 500 kbps
can.write(0x7DF, [0x02, 0x01, 0x0D, 0x00, 0x00, 0x00, 0x00, 0x00]) # OBD-II RPM query
can.on("message", fn(frame) {
    print("CAN Frame ID: " + frame["id"])
})
```

## 13. `Zigbee` (Wireless Mesh)
```dolphin
var zigbee = Zigbee.start(11, 0x1234) # Channel 11, PAN ID 0x1234
zigbee.send("0x0001", {"cmd": "LIGHT_ON"})
```

## 14. `Bluetooth` (Classic & BLE)
```dolphin
var ble = Bluetooth.start("Dolphin-BLE-Node")
ble.write("Ready")
```

## 15. `HL7` (Medical Data Protocol)
```dolphin
var hl7 = HL7.parse("MSH|^~\\&|HOSPITAL|DEPT|DOLPHIN|EMR|20260814||ADT^A01|MSG001|P|2.5\rPID|1||PAT001^^^MRN||DOE^JOHN")
print("Patient: " + hl7.getPatientName())
```

## 16. `Matrix` (SIMD Linear Algebra)
```dolphin
var A = Matrix.create(2, 2, [1, 2, 3, 4])
var B = Matrix.create(2, 2, [5, 6, 7, 8])
var C = A.matmul(B)
print(C)
```

## 17. `ML` (TinyML Neural Networks)
```dolphin
var layer = ML.dense(4, 2) # 4 inputs, 2 output neurons
var output = layer["weights"].relu()
```

## 18. `Math` (Standard Mathematics)
```dolphin
var s = Math.sin(Math.PI / 2)
var r = Math.round(45.67)
var p = Math.pow(2, 10)
```

## 19. `JSON` (Zero-Dependency Parser)
```dolphin
var str = JSON.stringify({"name": "Dolphin", "ver": 2.0})
var obj = JSON.parse(str)
```

## 20. `Date` (Time Engine)
```dolphin
var now = Date.now() # Millisecond epoch
var iso = Date.toISOString()
```

## 21. `Random` (Random Number Engine)
```dolphin
var dice = Random.range(1, 6)
var floatVal = Random.float()
```

## 22. `Audio` (Voice Synthesis & Playback)
```dolphin
Audio.speak("Dolphin Language Ready")
Audio.play("assets/alarm.wav")
```

---

**© 2026 Dolphin Language Project • Ultra-High-Performance Fullstack, Hardware & AI Engine 🐬🚀**

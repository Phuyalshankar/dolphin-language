# 🐬 Dolphin Programming Language (v2.0)

[![Build & Tests](https://github.com/Phuyalshankar/dolphin-language/actions/workflows/release.yml/badge.svg)](https://github.com/Phuyalshankar/dolphin-language/actions)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![Native C++17](https://img.shields.io/badge/Compile%20Target-Native%20C%2B%2B17-green.svg)](https://en.cppreference.com/w/cpp/17)
[![Titan Protocol](https://img.shields.io/badge/Protocol-Titan%200x5442-orange.svg)](https://github.com/Phuyalshankar/dolphin-language)

Dolphin is a high-performance, lightweight, transpiled programming language engineered for **Commercial Appliances, Smart NVRs, PBX Intercoms, Full-Stack Web Servers, Industrial IoT, and Embedded Microcontrollers**. It combines a clean, modern JavaScript-like syntax with direct compilation to **native C++17 machine code** to achieve zero-cost abstractions, an ultra-low memory footprint (~5MB RAM), and instant native execution speed.

---

## ⚡ Installation (Simple & Fast)

### 🪟 Windows (PowerShell)

**Quick Install (Recommended):**
```powershell
# Clone repository
git clone https://github.com/Phuyalshankar/dolphin-language.git
cd dolphin-language

# Auto-fix and setup
.\fix-dolphin.ps1

# Test installation
.\dolphin.exe --version
```

**Desktop Shortcuts (Optional):**
```powershell
# Run this to create easy-access shortcuts
.\dolphin-launcher.bat
```

### 🐧 Linux / 🍎 macOS (Terminal)
```bash
# Clone repository
git clone https://github.com/Phuyalshankar/dolphin-language.git
cd dolphin-language

# Build compiler
g++ -std=c++17 -O2 -I. -Isrc/compiler -Isrc/cli \
    src/cli/dolphin.cpp src/cli/repl.cpp src/cli/toolchain_installer.cpp \
    src/compiler/*.cpp -static -o dolphin

# Install globally
sudo cp dolphin /usr/local/bin/
export DOLPHIN_RUNTIME=$(pwd)/runtime

# Test
dolphin --version
```

### ✅ Verify Installation:
```bash
# Check version
dolphin --version

# Run REPL
dolphin repl

# Test program
echo 'println("Hello Dolphin!")' > test.dolphin
dolphin run test.dolphin
```

---

## 🚀 Quick Start

### **Your First Program:**

```javascript
// hello.dolphin
println("नमस्ते! Welcome to Dolphin!")

var name = "Shankar"
var age = 25

println("Name: " + name)
println("Age: " + age)

fn greet(n) {
    return "Hello, " + n + "!"
}

println(greet(name))
```

**Run it:**
```bash
dolphin run hello.dolphin
```

### **VS Code Integration:**

```bash
# Open in VS Code
code .

# Press Ctrl + Shift + R to run any .dolphin file
```

### **MCU/Arduino Programming:**

```javascript
// blink.dolphin
pin led = pin(13, OUTPUT)

print("🐬 MCU Started!")

loop {
    led.write(HIGH)
    sleep(1000)
    led.write(LOW)
    sleep(1000)
}
```

**Flash to hardware:**
```bash
dolphin flash blink.dolphin esp32 COM3
```

---

## 🚀 Native Stack & Key Innovations

* 🎨 **Dolphin UB (Universal Blocks & Dynamic UI Engine)**: Zero-framework reactive UI generator (`UB.page()`, `UB.card()`, `UB.grid()`, `UB.stat()`, `UB.button()`) with built-in Tailwind-style responsive CSS, SSR, and live hot-reloading.
* 📡 **Titan Protocol v2.0 (24-Byte Binary Universal Engine)**: Ultra low-latency signaling & binary video/audio relay protocol featuring 24-byte zero-allocation headers (`0x5442`), CRC8 checksums, and native support across **C/C++, Arduino/ESP32, Android Kotlin, and Node.js**.
* 📐 **Titan Geometry & Everest Bus Engine (`0x5442`)**: High-performance C++20 2D affine transform, OBB 8-handle gizmo hit-testing, and zero-allocation binary TCP relay for **Drag, Duplicate, Scale, Rotate, Crop, and Vector CAD Draw** across Video NLE, SCADA, and PLC HMI.
* 🔔 **Multi-Path Offline Push Notifications**: Integrated support for **Local WiFi, Bluetooth BLE (0x48), LoRa 8-10 km (0x47), and Security Sirens (0x49)** without cloud dependencies.
* 🇳🇵 **Native 100-Year Nepali Bikram Sambat Date (वि.सं. २००० - २१००)**: Zero-dependency high-precision calendar engine with direct global functions `miti()`, `gate()`, `bar()`, `samaya()`, `mahina()`, `barsa()`, and `aja()` with live NPT Time (UTC+05:45).
* 🖥️ **Live System & Kernel Performance Metrics**: Direct OS-level memory and CPU diagnostic APIs (`System.memory()`, `System.cpu()`, `System.disk()`) reading real-time kernel metrics via Win32 PSAPI and Linux `/proc`.
* 🌐 **Native WebSocket & HTTP Stack**: Pure C++ RFC 6455 WebSockets with SHA-1/Base64 handshakes, static file serving, and REST API routing.
* 🏭 **Industrial PLC & IoT Protocols**: First-class support for **Modbus TCP/RTU**, **CAN Bus**, **HL7 Medical Protocol**, and GPIO `Pin` hardware state listeners.
* 📦 **Modular Package Ecosystem (`dolphin.json`)**: Built-in package management with official decoupled modules (`@dolphin/web`, `@dolphin/titan`, `@dolphin/patro`, `@dolphin/data`, `@dolphin/ub`, `@dolphin/mcu`).

---

## 🛠️ CLI Usage & Commands

### 🌟 Project Creation & Modules
```bash
# Create a new Fullstack Web application
dolphin new my_web_app --web

# Create a new Embedded MCU firmware project
dolphin new my_iot_node --mcu

# Add official modular packages
dolphin add @dolphin/titan
dolphin add @dolphin/web
dolphin add @dolphin/ub
```

### ⚡ Execution, Build & System Commands
```bash
# Fast launch project in current directory
dolphin start

# Run a Dolphin script immediately
dolphin run src/main.dolphin

# Build a standalone native C++ executable (.exe / ELF)
dolphin build src/main.dolphin -o app.exe

# Check syntax and static semantics without compiling
dolphin check src/main.dolphin

# Launch interactive REPL shell
dolphin repl

# Run system diagnostic and toolchain health check
dolphin doctor

# Flash firmware directly to an ESP32 or Arduino board
dolphin flash src/main.dolphin esp32 COM3
```

---

## 💻 Code Example: Full-Stack Smart Appliance with Titan & UB

```javascript
// Load official modules
import "@dolphin/web"
import "@dolphin/titan"

println("🐬 Starting Smart NVR Appliance on " + aja().miti)

// 1. Titan 24-Byte Binary Server (Audio / Video / Sensor Relay)
var titanServer = Titan.Server()
titanServer.listen(8888)

titanServer.on("packet", fn(packet) {
    if (packet.cmd == 0x47) {
        println("🚨 Security Alert from Ext " + packet.senderExt)
    }
})

// 2. High-Performance Web & Admin Dashboard
var app = HTTP.Server()

app.get("/api/status", fn(req, res) {
    var mem = System.memory()
    var cpu = System.cpu()
    var disk = System.disk()
    
    res.json({
        nepali_miti: aja().miti,
        samaya: aja().samaya,
        ram_usage: mem.formatted,
        cpu_usage: cpu.formatted,
        disk_free: disk.formatted
    })
})

app.listen(8080)
println("🚀 Live at http://localhost:8080")
```

---

## 📖 Documentation

### **Getting Started:**
* 📄 [START_HERE.md](START_HERE.md) - Quick start guide (Begin here!)
* 📝 [USAGE_GUIDE.md](USAGE_GUIDE.md) - Complete syntax reference
* 💻 [VS-CODE-GUIDE.md](VS-CODE-GUIDE.md) - VS Code setup & shortcuts
* 🐛 [WHY_IT_BREAKS.md](WHY_IT_BREAKS.md) - Troubleshooting guide

### **Advanced Topics:**
* 📘 [Language Tutorial & Syntax Guide](docs/tutorial.md)
* 🎨 [Dolphin UB (Universal Blocks & Dynamic UI)](docs/TUTORIAL_FULLSTACK_WEB.md)
* 📡 [Titan Protocol Specification](docs/titan_protocol.md)
* 🔌 [MCU/Arduino Programming](MCU-GUIDE.md)
* ⚡ [Speed Optimization](SPEED-TIPS.md)

### **Nepali Guides (नेपाली):**
* 📄 [सजिलो-तरिका.txt](सजिलो-तरिका.txt) - Simple guide
* 💻 [VS-CODE-NEPALI.txt](VS-CODE-NEPALI.txt) - VS Code guide
* 🔧 [MCU-नेपाली.txt](MCU-नेपाली.txt) - Arduino guide
* ⚡ [छिटो-बनाउने.txt](छिटो-बनाउने.txt) - Speed tips

---

## 📄 License

Dolphin Language is open-source software licensed under the **MIT License**.

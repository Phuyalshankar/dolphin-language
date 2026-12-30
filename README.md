# 🐬 Dolphin Programming Language (v2.0)

[![Build & Tests](https://github.com/Phuyalshankar/dolphin-language/actions/workflows/ci.yml/badge.svg)](https://github.com/Phuyalshankar/dolphin-language/actions)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![Native C++17](https://img.shields.io/badge/Compile%20Target-Native%20C%2B%2B17-green.svg)](https://en.cppreference.com/w/cpp/17)
[![Titan Protocol](https://img.shields.io/badge/Protocol-Titan%200x5442-orange.svg)](https://github.com/Phuyalshankar/dolphin-language)

Dolphin is a high-performance, lightweight, transpiled programming language engineered for **Commercial Appliances, Smart NVRs, PBX Intercoms, Full-Stack Web Servers, Industrial IoT, and Embedded Microcontrollers**. It combines a clean, modern JavaScript-like syntax with direct compilation to **native C++17 machine code** to achieve zero-cost abstractions, an ultra-low memory footprint (~5MB RAM), and instant native execution speed.

---

## ⚡ Download & Quick Install (One Command)

### 🪟 Windows (PowerShell)
```powershell
irm https://raw.githubusercontent.com/Phuyalshankar/dolphin-language/main/install-windows.ps1 | iex
```

### 🐧 Linux / 🍎 macOS (Terminal)
```bash
curl -fsSL https://raw.githubusercontent.com/Phuyalshankar/dolphin-language/main/install.sh | bash
```

> The installer downloads the prebuilt binary from [GitHub Releases](https://github.com/Phuyalshankar/dolphin-language/releases/latest) automatically (no `git clone` required). It falls back to a safe shallow source build only if no prebuilt release exists.

### ✅ Verify Installation:
```bash
dolphin --version
dolphin doctor
dolphin repl
```

### 🔧 Build from Source (Optional)
```powershell
# Clone repository
git clone https://github.com/Phuyalshankar/dolphin-language.git
cd dolphin-language

# Run hardened installer (builds from local source)
.\install-windows.ps1
```

Linux / macOS:
```bash
git clone https://github.com/Phuyalshankar/dolphin-language.git
cd dolphin-language
chmod +x install.sh && ./install.sh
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
* **Danphe-Native Pro NDK Bridge**: Zero-magic-number register helpers (`Danphe.*`), SISO 6/7-byte ingest, and deterministic offline C++ code generation with a verified C ABI harness (`tests/test_danphe_ndk_harness.cpp`).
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

### 📦 Modular Installation (Install Each Part Separately)

Every official module is fully **decoupled** and can be installed on its own —
`core`, `mcu`, and `web` do not require anything else to be present:

```bash
# Only the language core (dynamic var, builtins, event loop, Patro calendar)
dolphin add core

# Only the embedded / hardware runtime (Arduino, ESP32, ESP8266, Proteus)
dolphin add mcu

# Only the web stack — core + data are pulled in automatically
dolphin add web

# Manage what is installed in ./dolphin_modules/
dolphin list
dolphin remove web
```

* Installed headers live in **`./dolphin_modules/<name>/include/`** and each
  module carries its own **`dolphin.json`** manifest with declared dependencies.
* `dolphin add <pkg>` resolves **transitive dependencies recursively** and breaks
  cycles automatically (e.g. `web → data → core`) — you never install `core` by hand.
* Modularity is enforced at compile time: a project that installs **only `core`**
  does **not** silently gain `web`/`mcu`. A program that uses a module you have
  not installed fails with a clear error instead of compiling against bundled code.

**Module dependency graph:**

```
@dolphin/core   (always the base)
  ├── @dolphin/data   → @dolphin/web, @dolphin/ub
  ├── @dolphin/mcu    (standalone leaf)
  ├── @dolphin/patro  (always bundled with core)
  └── @dolphin/titan  → depends on web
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

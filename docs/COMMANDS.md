# 🐬 Dolphin Language — CLI Command Reference (v2.0)

> **Unified Developer Toolchain**: Project Scaffolding, Native C++17 Builds, Microcontroller Flashing, Toolchain Auto-Installer, and Package Management.

---

## 📑 Command Categories
1. [Project Scaffolding (`new`, `init`)](#1-project-scaffolding)
2. [Running & Execution (`run`, `start`)](#2-running--execution)
3. [Native Compiling & Build (`build`, `check`)](#3-native-compiling--build)
4. [Modular Package Management (`add`, `install`)](#4-modular-package-management)
5. [Automated Toolchain & Diagnostics (`toolchain`, `doctor`)](#5-automated-toolchain--diagnostics)
6. [Hardware Flashing & Proteus Simulation (`flash`, `hex`)](#6-hardware-flashing--proteus-simulation)
7. [Interactive REPL & Shell (`repl`)](#7-interactive-repl--shell)

---

## 1. Project Scaffolding

| Command | Description | Example |
| :--- | :--- | :--- |
| `dolphin new <name>` | Standard general-purpose project | `dolphin new my_app` |
| `dolphin new <name> --web` | Fullstack Web app (UB, Views, REST) | `dolphin new my_portal --web` |
| `dolphin new <name> --mcu` | Embedded IoT / Microcontroller firmware | `dolphin new smart_node --mcu` |
| `dolphin init` | Initialize standard project in current directory | `dolphin init` |
| `dolphin init web` | Initialize Fullstack Web in current directory | `dolphin init web` |
| `dolphin init mcu` | Initialize MCU firmware in current directory | `dolphin init mcu` |

---

## 2. Running & Execution

| Command | Description | Example |
| :--- | :--- | :--- |
| `dolphin run <file.dolphin>` | Transpile & run script immediately | `dolphin run src/main.dolphin` |
| `dolphin <file.dolphin>` | Shorthand execution | `dolphin app.dolphin` |
| `dolphin start` | Fast-launch project defined in `dolphin.json` | `dolphin start` |

---

## 3. Native Compiling & Build

| Command | Description | Example |
| :--- | :--- | :--- |
| `dolphin build <file.dolphin>` | Compile to standalone native C++17 `.exe` | `dolphin build src/main.dolphin` |
| `dolphin build <file> -o <name>` | Build binary with custom output name | `dolphin build backend/server.dolphin -o nvr.exe` |
| `dolphin check <file.dolphin>` | Static syntax & type validation | `dolphin check src/main.dolphin` |

---

## 4. Modular Package Management

| Command | Description | Example |
| :--- | :--- | :--- |
| `dolphin add @dolphin/titan` | Add Titan 24-Byte Binary Protocol & Intercom | `dolphin add @dolphin/titan` |
| `dolphin add @dolphin/web` | Add HTTP Server, WebSocket RFC 6455 & REST | `dolphin add @dolphin/web` |
| `dolphin add @dolphin/ub` | Add Universal Blocks Reactive UI Engine | `dolphin add @dolphin/ub` |
| `dolphin add @dolphin/patro` | Add 100-Year Bikram Sambat Nepali Patro | `dolphin add @dolphin/patro` |
| `dolphin add @dolphin/data` | Add Embedded SQL & JSON Document Store | `dolphin add @dolphin/data` |
| `dolphin add @dolphin/mcu` | Add Microcontroller Hardware Drivers | `dolphin add @dolphin/mcu` |

---

## 5. Automated Toolchain & Diagnostics

| Command | Description | Example |
| :--- | :--- | :--- |
| `dolphin toolchain install` | Automatically downloads & configures C++17 compiler | `dolphin toolchain install` |
| `dolphin doctor` | Runs complete environment health & toolchain diagnostic | `dolphin doctor` |

---

## 6. Hardware Flashing & Proteus Simulation

| Command | Description | Example |
| :--- | :--- | :--- |
| `dolphin flash <file> <board> <port>` | Flash code directly to MCU (ESP32/Arduino/STM32) | `dolphin flash src/main.dolphin esp32 COM3` |
| `dolphin hex <file> <board>` | Generate `.hex` binary for Proteus Simulation | `dolphin hex src/main.dolphin uno` |

---

## 7. Interactive REPL & Shell

```bash
# Launch interactive REPL
dolphin repl
```
```
🐬 Dolphin Interactive REPL v2.0 (Type .exit to quit)
>> var today = aja()
>> today.miti
"२०८३ भाद्र २, मंगलबार"
>> System.memory().formatted
"8 MB / 15.4 GB"
```

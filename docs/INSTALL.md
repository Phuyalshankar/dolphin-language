# 🐬 Dolphin Programming Language — Installation & Setup Guide

Dolphin is designed to be **zero-config, portable, and instant**. It compiles directly to native C++17 binaries with zero runtime dependencies.

---

## ⚡ 1-Click Installation (Public & Private Repos)

### 🪟 Windows (PowerShell)

**Option 1: 1-Click Authenticated Git Install (Works on Private & Public Repos):**
```powershell
git clone https://github.com/Phuyalshankar/dolphin-language.git "$env:TEMP\dolphin-lang"; & "$env:TEMP\dolphin-lang\scripts\install-windows.ps1"; Remove-Item "$env:TEMP\dolphin-lang" -Recurse -Force
```

**Option 2: 1-Click Direct Script (Public Repos):**
```powershell
irm https://raw.githubusercontent.com/Phuyalshankar/dolphin-language/main/dolphin-language/install-windows.ps1 | iex
```

**Option 3: Private Repos with GitHub Token:**
```powershell
irm https://raw.githubusercontent.com/Phuyalshankar/dolphin-language/main/dolphin-language/install-windows.ps1 -Headers @{Authorization="Bearer $env:GH_TOKEN"} | iex
```

### 🐧 Linux / 🍎 macOS (Terminal)
```bash
# Public Repos:
curl -fsSL https://raw.githubusercontent.com/Phuyalshankar/dolphin-language/main/dolphin-language/install.sh | bash

# Private Repos (Git Clone):
git clone https://github.com/Phuyalshankar/dolphin-language.git /tmp/dolphin-lang && bash /tmp/dolphin-lang/scripts/install.sh && rm -rf /tmp/dolphin-lang
```

---

## 🛠️ Zero-Config C++17 Toolchain Setup

If your system does not have `g++` / GCC installed, Dolphin includes an automated toolchain installer:

```bash
# Automatically detects OS and downloads/configures standalone MinGW-w64 (Windows) or build-essential (Linux)
dolphin toolchain install

# Verify your complete environment health
dolphin doctor
```

### Output of `dolphin doctor`:
```
🐬 Dolphin Doctor — System Diagnostic
  [✓] Operating System:   Windows 64-bit (x86_64)
  [✓] C++17 Compiler:     g++ 14.2.0 (Detected)
  [✓] Runtime Headers:    ~/.dolphin/runtime_headers (Installed)
  [✓] Standard Modules:   @dolphin/web, @dolphin/titan, @dolphin/ub, @dolphin/patro, @dolphin/data
  [✓] VS Code Extension:  Active (vscode-dolphin)
✨ Dolphin environment is 100% ready for native development!
```

---

## 📦 Building from Source (Git Clone)

```bash
# 1. Clone the repository
git clone https://github.com/Phuyalshankar/dolphin-language.git
cd dolphin-language

# 2. Build dolphin executable with g++
g++ -std=c++17 -O2 -Iinclude -I. -o dolphin.exe src/cli/dolphin.cpp src/cli/repl.cpp src/cli/toolchain_installer.cpp src/compiler/lexer.cpp src/compiler/parser.cpp src/compiler/checker.cpp src/compiler/generator.cpp src/compiler/lib_parser.cpp src/compiler/utils.cpp -lws2_32 -lpsapi

# 3. Add to PATH or copy to ~/.local/bin / C:\Program Files\Dolphin
```

---

## 🧩 Installing & Managing Modular Packages

Dolphin features a built-in modular package manager powered by `dolphin.json`:

```bash
# Initialize a new project
dolphin new my_app --web
cd my_app

# Add official modules
dolphin add @dolphin/titan   # 24-byte binary protocol & intercom SDK
dolphin add @dolphin/web     # HTTP server, WebSocket RFC 6455 & REST
dolphin add @dolphin/ub      # Universal Blocks reactive UI engine
dolphin add @dolphin/patro   # 100-Year Bikram Sambat Nepali Patro
dolphin add @dolphin/data    # Lightweight embedded SQL & document store
dolphin add @dolphin/mcu     # Microcontroller Arduino/ESP32 hardware drivers
```

---

## 💻 VS Code Extension Setup

The repository includes a dedicated VS Code extension (`vscode-dolphin`):

1. Syntax highlighting for `.dolphin` files.
2. Auto-completion snippets for `HTTP.Server()`, `Titan.Server()`, `UB.page()`, `Pin()`, `miti()`.
3. Code formatting and bracket matching.

### Install via Command Line:
```bash
code --install-extension vscode-dolphin
```

---

## ❓ Troubleshooting & Support

* **Compiler not found?** Run `dolphin toolchain install`.
* **Port in use error?** Change port in `dolphin.json` or config file.
* **Microcontroller flashing?** Run `dolphin flash src/main.dolphin esp32 COM3`.

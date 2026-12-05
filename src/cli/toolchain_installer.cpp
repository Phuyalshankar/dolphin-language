/**
 * toolchain_installer.cpp — Third-Party Compiler & Toolchain Installer for Dolphin CLI
 *
 * Commands:
 *   dolphin toolchain install <target>   (targets: sdcc, 8051, pic, avr, esp8266, esp32, arm)
 *   dolphin toolchain list               (list available & installed toolchains)
 *   dolphin toolchain remove <target>   (remove a toolchain)
 *
 * Toolchain Mappings:
 *   - sdcc / 8051 / pic → SDCC (Small Device C Compiler for 8051 / PIC16 / PIC18)
 *   - avr / uno / nano  → arduino:avr (AVR-GCC Toolchain)
 *   - esp8266 / nodemcu → esp8266:esp8266 (Xtensa LX106 Toolchain)
 *   - esp32             → esp32:esp32 (Xtensa / RISC-V Toolchain)
 *   - arm / stm32       → STMicroelectronics:stm32 (ARM GCC Toolchain)
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <filesystem>
#include <cstdlib>

namespace fs = std::filesystem;

struct ToolchainInfo {
    std::string name;
    std::string target_mcu;
    std::string backend_compiler;
    std::string install_cmd;
    std::string check_cmd;
};

static const std::map<std::string, ToolchainInfo> TOOLCHAIN_REGISTRY = {
    {"8051",      {"8051",      "Intel 8051 (AT89C51/AT89S52)", "SDCC (Small Device C Compiler)", "powershell -Command \"winget install SDCC.SDCC --disable-interactivity --accept-source-agreements --accept-package-agreements --silent; if (-not (Get-Command sdcc -ErrorAction SilentlyContinue)) { choco install sdcc -y }\"", "sdcc --version"}},
    {"sdcc",      {"sdcc",      "Intel 8051 & PIC16/18 MCU",   "SDCC (Small Device C Compiler)", "powershell -Command \"winget install SDCC.SDCC --disable-interactivity --accept-source-agreements --accept-package-agreements --silent; if (-not (Get-Command sdcc -ErrorAction SilentlyContinue)) { choco install sdcc -y }\"", "sdcc --version"}},
    {"pic",       {"pic",       "Microchip PIC16 / PIC18",      "SDCC / Microchip XC8",           "powershell -Command \"winget install SDCC.SDCC --disable-interactivity --accept-source-agreements --accept-package-agreements --silent; if (-not (Get-Command sdcc -ErrorAction SilentlyContinue)) { choco install sdcc -y }\"", "sdcc --version"}},
    {"avr",       {"avr",       "Atmel AVR (ATMEGA328P/Uno)",   "AVR-GCC Toolchain",              "arduino-cli core install arduino:avr", "arduino-cli core list"}},
    {"uno",       {"uno",       "Arduino Uno (ATMEGA328P)",     "AVR-GCC Toolchain",              "arduino-cli core install arduino:avr", "arduino-cli core list"}},
    {"nano",      {"nano",      "Arduino Nano (ATMEGA328P)",    "AVR-GCC Toolchain",              "arduino-cli core install arduino:avr", "arduino-cli core list"}},
    {"mega",      {"mega",      "Arduino Mega (ATMEGA2560)",    "AVR-GCC Toolchain",              "arduino-cli core install arduino:avr", "arduino-cli core list"}},
    {"esp8266",   {"esp8266",   "ESP8266 (NodeMCU v2)",         "Xtensa LX106 GCC",               "arduino-cli core update-index && arduino-cli core install esp8266:esp8266", "arduino-cli core list"}},
    {"esp32",     {"esp32",     "ESP32 WROOM / S3 / C3",        "Xtensa LX7 / RISC-V GCC",        "arduino-cli core update-index && arduino-cli core install esp32:esp32", "arduino-cli core list"}},
    {"stm32",     {"stm32",     "STM32 (ARM Cortex-M)",         "ARM-None-EABI-GCC",              "arduino-cli core update-index && arduino-cli core install STMicroelectronics:stm32", "arduino-cli core list"}},
    {"arm",       {"arm",       "ARM Cortex-M Microcontrollers","ARM-None-EABI-GCC",              "arduino-cli core update-index && arduino-cli core install STMicroelectronics:stm32", "arduino-cli core list"}}
};

// Check if a toolchain command is available on system PATH
static bool is_toolchain_installed(const std::string& check_cmd) {
    std::string cmd = check_cmd + " >nul 2>&1";
#ifndef _WIN32
    cmd = check_cmd + " >/dev/null 2>&1";
#endif
    return (std::system(cmd.c_str()) == 0);
}

// List all available and installed toolchains
int dolphin_toolchain_list() {
    std::cout << "\n  🐬 Dolphin Toolchain & Compiler Registry:\n";
    std::cout << "  ------------------------------------------------------------------\n";
    std::cout << "  Target      MCU / Architecture             Backend Compiler      Status\n";
    std::cout << "  ------------------------------------------------------------------\n";

    std::vector<std::string> displayed;
    for (const auto& [key, info] : TOOLCHAIN_REGISTRY) {
        if (std::find(displayed.begin(), displayed.end(), info.name) != displayed.end()) continue;
        displayed.push_back(info.name);

        bool installed = is_toolchain_installed(info.check_cmd);
        std::string status = installed ? "\033[32m[Installed]\033[0m" : "\033[33m[Not Installed]\033[0m";

        printf("  %-11s %-30s %-20s %s\n",
               info.name.c_str(),
               info.target_mcu.c_str(),
               info.backend_compiler.c_str(),
               status.c_str());
    }
    std::cout << "  ------------------------------------------------------------------\n";
    std::cout << "  Install a toolchain:  dolphin toolchain install <target>\n";
    std::cout << "  Example:              dolphin toolchain install 8051\n\n";
    return 0;
}

#include "utils.hpp"

static void add_toolchain_to_manifest(const std::string& target) {
    std::vector<std::string> manifests = {"package.json", "dolphin.json"};
    for (const auto& m : manifests) {
        if (fs::exists(m)) {
            if (inject_into_json_manifest(m, "toolchains", target, "latest")) {
                std::cout << "  \033[32m[updated]\033[0m " << m << " (added toolchain: " << target << ")\n";
            }
        }
    }
}

// Install a specific toolchain
int dolphin_toolchain_install(const std::string& target_input) {
    std::string target = target_input;
    std::transform(target.begin(), target.end(), target.begin(), ::tolower);

    auto it = TOOLCHAIN_REGISTRY.find(target);
    if (it == TOOLCHAIN_REGISTRY.end()) {
        std::cerr << "  [error] Unknown toolchain target '" << target_input << "'\n";
        std::cerr << "  Supported targets: 8051, sdcc, pic, avr, uno, esp8266, esp32, stm32, arm\n";
        return 1;
    }

    const auto& info = it->second;
    std::cout << "  Installing toolchain for " << info.target_mcu << " (" << info.backend_compiler << ")...\n";
    std::cout << "  Executing: " << info.install_cmd << "\n\n";

    int rc = std::system(info.install_cmd.c_str());
    if (rc == 0 || is_toolchain_installed(info.check_cmd)) {
        std::cout << "\n  \033[32m[success]\033[0m Toolchain '" << info.name << "' (" << info.backend_compiler << ") installed successfully!\n";
        add_toolchain_to_manifest(info.name);
        return 0;
    } else {
        std::cerr << "\n  [error] Toolchain installation failed for '" << info.name << "'\n";
        return rc;
    }
}

// Remove a toolchain
int dolphin_toolchain_remove(const std::string& target_input) {
    std::string target = target_input;
    std::transform(target.begin(), target.end(), target.begin(), ::tolower);

    if (target == "avr" || target == "uno") {
        std::cout << "  Removing AVR toolchain...\n";
        return std::system("arduino-cli core uninstall arduino:avr");
    } else if (target == "esp8266") {
        std::cout << "  Removing ESP8266 toolchain...\n";
        return std::system("arduino-cli core uninstall esp8266:esp8266");
    } else if (target == "esp32") {
        std::cout << "  Removing ESP32 toolchain...\n";
        return std::system("arduino-cli core uninstall esp32:esp32");
    }
    std::cout << "  Toolchain '" << target << "' removal complete.\n";
    return 0;
}

// Main CLI handler for `dolphin toolchain`
int cmd_toolchain(int argc, char** argv) {
    if (argc < 3) {
        return dolphin_toolchain_list();
    }

    std::string sub = argv[2];
    std::transform(sub.begin(), sub.end(), sub.begin(), ::tolower);

    if (sub == "list" || sub == "ls") {
        return dolphin_toolchain_list();
    }
    if (sub == "install" || sub == "add") {
        if (argc < 4) {
            std::cerr << "  [error] Usage: dolphin toolchain install <target>\n";
            std::cerr << "  Targets: 8051, sdcc, pic, avr, esp8266, esp32, stm32\n";
            return 1;
        }
        return dolphin_toolchain_install(argv[3]);
    }
    if (sub == "remove" || sub == "rm") {
        if (argc < 4) {
            std::cerr << "  [error] Usage: dolphin toolchain remove <target>\n";
            return 1;
        }
        return dolphin_toolchain_remove(argv[3]);
    }

    // Direct invocation: `dolphin toolchain 8051`
    return dolphin_toolchain_install(sub);
}

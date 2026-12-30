/**
 * toolchain_installer.cpp - Direct MCU toolchain manager for Dolphin CLI
 *
 * Commands:
 *   dolphin toolchain list                 (list boards & toolchain status)
 *   dolphin toolchain info <target>        (show discovery details/paths)
 *   dolphin toolchain install <target>     (install into ~/.dolphin/toolchains)
 *   dolphin toolchain remove <target>      (remove Dolphin-managed toolchain)
 *
 * arduino-cli is not required: board metadata comes from mcu_toolchain's
 * registry, toolchains are discovered from Dolphin-managed directories,
 * existing Arduino15 package folders or PATH, and AVR toolchains can be
 * downloaded directly (with SHA-256 verification) by Dolphin itself.
 */

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "mcu_toolchain.hpp"
#include "utils.hpp"

namespace fs = std::filesystem;

static std::string lower_copy(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

static bool is_sdcc_target(const dolphin_mcu::BoardSpec& board) {
    return board.family == dolphin_mcu::Family::SDCC;
}

// List all boards and whether a usable toolchain was discovered.
int dolphin_toolchain_list() {
    using namespace dolphin_mcu;
    std::cout << "\n  Dolphin MCU Board / Toolchain Registry:\n";
    std::cout << "  ------------------------------------------------------------------------------\n";
    std::cout << "  " << std::left << std::setw(10) << "Target"
              << std::setw(32) << "Board / MCU"
              << std::setw(22) << "Compiler"
              << "Status\n";
    std::cout << "  ------------------------------------------------------------------------------\n";

    std::map<std::string, ToolchainLocation> family_cache;
    for (const auto& board : all_boards()) {
        std::string backend = is_sdcc_target(board)
            ? std::string("sdcc")
            : board.compiler_prefix + "-g++";
        std::string status;
        if (is_sdcc_target(board)) {
            std::string sdcc = find_on_path("sdcc");
            status = sdcc.empty() ? "[Not Installed]"
                                  : "[Installed: sdcc on PATH]";
        } else {
            auto it = family_cache.find(board.family_name);
            if (it == family_cache.end()) {
                it = family_cache.emplace(board.family_name,
                                          discover_toolchain(board)).first;
            }
            const ToolchainLocation& tc = it->second;
            status = tc.found ? "[Installed: " + tc.source + "]" : "[Not Installed]";
        }
        std::cout << "  " << std::left << std::setw(10) << board.id
                  << std::setw(32) << board.name
                  << std::setw(22) << backend
                  << status << "\n";
    }
    std::cout << "  ------------------------------------------------------------------------------\n";
    std::cout << "  Toolchain root: " << toolchain_root_dir() << "\n";
    std::cout << "  Install a toolchain:  dolphin toolchain install <target>\n";
    std::cout << "  Show details:         dolphin toolchain info <target>\n\n";
    return 0;
}

static int dolphin_toolchain_info(const std::string& target) {
    using namespace dolphin_mcu;
    const BoardSpec* board = find_board(target);
    if (!board) {
        std::cerr << "  [error] Unknown target '" << target << "'\n";
        return 1;
    }
    std::cout << "  Board:        " << board->id << " (" << board->name << ")\n";
    std::cout << "  Family:       " << board->family_name << "\n";
    std::cout << "  FQBN:         " << board->fqbn << "\n";
    std::cout << "  MCU / F_CPU:  " << board->mcu << " / " << board->f_cpu << "\n";
    std::cout << "  Variant:      " << board->variant << "\n";
    std::cout << "  Compiler:     " << board->compiler_prefix << "-g++\n";
    std::cout << "  Uploader:     " << board->upload_tool
              << " (protocol " << board->upload_protocol
              << ", " << board->upload_speed << " baud)\n";
    if (is_sdcc_target(*board)) {
        std::string sdcc = find_on_path("sdcc");
        std::cout << "  Status:       " << (sdcc.empty() ? "not installed (sdcc not on PATH)"
                                                       : "installed at " + sdcc) << "\n";
        return 0;
    }
    ToolchainLocation tc = discover_toolchain(*board);
    if (!tc.found) {
        std::cout << "  Status:       not available\n";
        std::cout << "  Hint:         " << tc.error_hint << "\n";
        return 0;
    }
    std::cout << "  Status:       available (" << tc.source << ")\n";
    std::cout << "  Platform:     " << tc.root << "\n";
    std::cout << "  Core:         " << tc.core_dir << "\n";
    if (!tc.variant_dir.empty()) std::cout << "  Variant dir:  " << tc.variant_dir << "\n";
    std::cout << "  Compiler:     " << tc.compiler_cpp << "\n";
    if (!tc.sdk_dir.empty()) std::cout << "  SDK dir:      " << tc.sdk_dir << "\n";
    if (!tc.python_bin.empty()) std::cout << "  Python:       " << tc.python_bin << "\n";
    if (!tc.uploader.empty()) std::cout << "  Uploader:     " << tc.uploader << "\n";
    if (!tc.uploader_config.empty())
        std::cout << "  Uploader cfg: " << tc.uploader_config << "\n";
    return 0;
}

static void add_toolchain_to_manifest(const std::string& target) {
    std::vector<std::string> manifests = {"package.json", "dolphin.json"};
    for (const auto& m : manifests) {
        if (fs::exists(m)) {
            if (inject_into_json_manifest(m, "toolchains", target, "latest")) {
                std::cout << "  \033[32m[updated]\033[0m " << m
                          << " (added toolchain: " << target << ")\n";
            }
        }
    }
}

int dolphin_toolchain_install(const std::string& target_input) {
    std::string target = lower_copy(target_input);
    bool verbose = (std::getenv("DOLPHIN_VERBOSE") != nullptr);
    std::cout << "  Installing toolchain for '" << target << "'...\n";
    std::string error;
    if (!dolphin_mcu::install_toolchain(target, error, verbose)) {
        std::cerr << "  [error] " << error << "\n";
        return 1;
    }
    std::cout << "  \033[32m[success]\033[0m Toolchain '" << target << "' is ready.\n";
    add_toolchain_to_manifest(target);
    return 0;
}

int dolphin_toolchain_remove(const std::string& target_input) {
    std::string error;
    if (!dolphin_mcu::remove_toolchain(target_input, error)) {
        std::cerr << "  [error] " << error << "\n";
        return 1;
    }
    return 0;
}

// Main CLI handler for `dolphin toolchain`
int cmd_toolchain(int argc, char** argv) {
    if (argc < 3) {
        return dolphin_toolchain_list();
    }

    std::string sub = lower_copy(argv[2]);

    if (sub == "list" || sub == "ls") {
        return dolphin_toolchain_list();
    }
    if (sub == "info" || sub == "path" || sub == "show") {
        if (argc < 4) {
            std::cerr << "  [error] Usage: dolphin toolchain info <target>\n";
            return 1;
        }
        return dolphin_toolchain_info(argv[3]);
    }
    if (sub == "install" || sub == "add") {
        if (argc < 4) {
            std::cerr << "  [error] Usage: dolphin toolchain install <target>\n";
            std::cerr << "  Targets: avr, uno, nano, mega, esp32, esp8266, stm32, sdcc\n";
            return 1;
        }
        return dolphin_toolchain_install(argv[3]);
    }
    if (sub == "remove" || sub == "rm" || sub == "uninstall") {
        if (argc < 4) {
            std::cerr << "  [error] Usage: dolphin toolchain remove <target>\n";
            return 1;
        }
        return dolphin_toolchain_remove(argv[3]);
    }

    // Direct invocation: `dolphin toolchain 8051`
    return dolphin_toolchain_install(sub);
}

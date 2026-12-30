// Unit tests for the MCU board registry and direct-toolchain discovery/build.
// Build: g++ -std=c++17 -O2 -I src/cli tests/test_mcu_toolchain.cpp
//          src/cli/mcu_toolchain.cpp -o tests/test_mcu_toolchain
#include "mcu_toolchain.hpp"
#include "library_manager.hpp"

#include <cassert>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace dolphin_mcu;
namespace fs = std::filesystem;

int main() {
    // Board registry lookups.
    const BoardSpec* uno = find_board("uno");
    assert(uno != nullptr);
    assert(uno->family == Family::AVR);
    assert(uno->mcu == "atmega328p");
    assert(uno->fqbn == "arduino:avr:uno");
    assert(uno->upload_protocol == "arduino");
    assert(uno->compiler_prefix == "avr");

    // Aliases stay compatible with the old toolchain command.
    const BoardSpec* avr_alias = find_board("avr");
    assert(avr_alias != nullptr && avr_alias->id == "uno");
    const BoardSpec* arm_alias = find_board("arm");
    assert(arm_alias != nullptr && arm_alias->id == "stm32");
    assert(find_board("does-not-exist") == nullptr);

    const BoardSpec* esp32 = find_board("esp32");
    assert(esp32 != nullptr);
    assert(esp32->family == Family::ESP32);
    assert(esp32->compiler_prefix == "xtensa-esp32-elf");

    // Nano/Mega metadata must match AVR board definitions.
    const BoardSpec* nano = find_board("nano");
    assert(nano != nullptr && nano->variant == "eightanaloginputs");
    const BoardSpec* mega = find_board("mega");
    assert(mega != nullptr && mega->mcu == "atmega2560" &&
           mega->variant == "mega" && mega->upload_protocol == "wiring");

    assert(!board_ids().empty());
    assert(!family_names().empty());

    // Command formatting only needs shell-like quoting for display.
    std::vector<std::string> cmd = {"avr-g++", "-Ipath with space", "-Os"};
    std::string formatted = format_command(cmd);
    assert(formatted.find("avr-g++") != std::string::npos);
    assert(formatted.find("\"") != std::string::npos);

    // PATH lookup of a guaranteed-missing tool must fail cleanly.
    assert(find_on_path("dolphin_definitely_missing_tool_zz").empty());

    // Discovery must be non-throwing and provide a hint when unavailable.
    ToolchainLocation tc = discover_toolchain(*uno);
    if (tc.found) {
        assert(!tc.root.empty());
        assert(!tc.core_dir.empty());
        assert(!tc.compiler_cpp.empty());
        assert(fs::exists(tc.compiler_cpp));
        std::cout << "[info] AVR toolchain discovered: " << tc.root
                  << " (" << tc.source << ")\n";

        // End-to-end direct AVR build smoke test (no arduino-cli involved).
        if (!tc.compiler_c.empty() && !tc.objcopy.empty()) {
            auto stamp = std::chrono::high_resolution_clock::now()
                             .time_since_epoch().count();
            fs::path dir = fs::temp_directory_path() /
                           ("dolphin_mcu_test_" + std::to_string(stamp));
            fs::create_directories(dir);
            fs::path sketch = dir / "smoke.ino";
            {
                std::ofstream out(sketch);
                out << "#include <Arduino.h>\n"
                       "void setup() { pinMode(13, OUTPUT); digitalWrite(13, HIGH); }\n"
                       "void loop() {}\n";
            }
            fs::path hex = dir / "smoke.hex";
            std::string error;
            bool ok = build_avr(*uno, tc, sketch.string(), hex.string(), error, false);
            if (!ok) {
                std::cerr << "[error] direct AVR build failed: " << error << "\n";
                return 1;
            }
            assert(fs::exists(hex));
            assert(fs::file_size(hex) > 0);
            std::cout << "[info] direct AVR hex build passed ("
                      << fs::file_size(hex) << " bytes)\n";

            // Arduino library discovery + compilation + recursive dependency
            // resolution using a temporary library directory (no network or
            // preinstalled libraries required).
            fs::path libs_root = dir / "libraries";
            fs::path dep_src = libs_root / "DepLib" / "src";
            fs::path test_src = libs_root / "TestLib" / "src";
            fs::create_directories(dep_src);
            fs::create_directories(test_src);
            auto write_text = [](const fs::path& path, const std::string& text) {
                std::ofstream out(path);
                out << text;
            };
            write_text(dep_src / "DepLib.h",
                       "#pragma once\nint dolphin_dep_value();\n");
            write_text(dep_src / "DepLib.cpp",
                       "#include \"DepLib.h\"\n"
                       "int dolphin_dep_value() { return 42; }\n");
            write_text(test_src / "TestLib.h",
                       "#pragma once\n"
                       "#include <Arduino.h>\n"
                       "#include <DepLib.h>\n"
                       "class DolphinTestLib {\n"
                       "public:\n"
                       "  DolphinTestLib(int pin) : pin_(pin) {}\n"
                       "  void begin() { pinMode(pin_, OUTPUT); digitalWrite(pin_, HIGH); }\n"
                       "  int value() const;\n"
                       "private:\n"
                       "  int pin_;\n"
                       "};\n");
            write_text(test_src / "TestLib.cpp",
                       "#include \"TestLib.h\"\n"
                       "int DolphinTestLib::value() const { return dolphin_dep_value(); }\n");
            fs::path lib_sketch = dir / "lib_smoke.ino";
            write_text(lib_sketch,
                       "#include <Arduino.h>\n"
                       "#include <TestLib.h>\n"
                       "void setup() {\n"
                       "  DolphinTestLib lib(13);\n"
                       "  lib.begin();\n"
                       "  if (lib.value() != 42) digitalWrite(13, LOW);\n"
                       "}\n"
                       "void loop() {}\n");
#ifdef _WIN32
            _putenv_s("DOLPHIN_ARDUINO_LIBS", libs_root.string().c_str());
#else
            setenv("DOLPHIN_ARDUINO_LIBS", libs_root.string().c_str(), 1);
#endif
            fs::path lib_hex = dir / "lib_smoke.hex";
            std::string lib_error;
            bool lib_ok = build_avr(*uno, tc, lib_sketch.string(), lib_hex.string(),
                                    lib_error, false);
            if (!lib_ok) {
                std::cerr << "[error] direct AVR library build failed: "
                          << lib_error << "\n";
                return 1;
            }
            assert(fs::exists(lib_hex));
            assert(fs::file_size(lib_hex) > 0);
            std::cout << "[info] Arduino library resolution + compile passed ("
                      << fs::file_size(lib_hex) << " bytes)\n";

            std::error_code ec;
            fs::remove_all(dir, ec);
        }
    } else {
        assert(!tc.error_hint.empty());
        std::cout << "[info] AVR toolchain not installed: " << tc.error_hint << "\n";
    }

    // Direct ESP8266 build smoke test (runs when ESP8266 toolchain is installed).
    {
        const BoardSpec* esp8266 = find_board("esp8266");
        assert(esp8266 != nullptr);
        ToolchainLocation tc8266 = discover_toolchain(*esp8266);
        if (tc8266.found && !tc8266.sdk_dir.empty() && !tc8266.python_bin.empty()) {
            auto stamp = std::chrono::high_resolution_clock::now()
                             .time_since_epoch().count();
            fs::path dir = fs::temp_directory_path() /
                           ("dolphin_esp8266_test_" + std::to_string(stamp));
            fs::create_directories(dir);
            fs::path sketch = dir / "smoke.ino";
            {
                std::ofstream out(sketch);
                out << "#include <Arduino.h>\n"
                       "void setup() { pinMode(2, OUTPUT); digitalWrite(2, LOW); }\n"
                       "void loop() {}\n";
            }
            fs::path bin = dir / "smoke.bin";
            std::string error;
            if (!build_esp8266(*esp8266, tc8266, sketch.string(), bin.string(), error, false)) {
                std::cerr << "[error] direct ESP8266 build failed: " << error << "\n";
                return 1;
            }
            assert(fs::exists(bin));
            assert(fs::file_size(bin) > 0);
            std::cout << "[info] direct ESP8266 bin build passed ("
                      << fs::file_size(bin) << " bytes)\n";
            std::error_code ec;
            fs::remove_all(dir, ec);
        }
    }

    // Direct ESP32 build smoke test (runs when ESP32 toolchain is installed).
    {
        const BoardSpec* esp32_b = find_board("esp32");
        assert(esp32_b != nullptr);
        ToolchainLocation tc32 = discover_toolchain(*esp32_b);
        if (tc32.found && !tc32.sdk_dir.empty() && !tc32.uploader.empty()) {
            auto stamp = std::chrono::high_resolution_clock::now()
                             .time_since_epoch().count();
            fs::path dir = fs::temp_directory_path() /
                           ("dolphin_esp32_test_" + std::to_string(stamp));
            fs::create_directories(dir);
            fs::path sketch = dir / "smoke.ino";
            {
                std::ofstream out(sketch);
                out << "#include <Arduino.h>\n"
                       "void setup() { pinMode(2, OUTPUT); digitalWrite(2, HIGH); }\n"
                       "void loop() {}\n";
            }
            fs::path bin = dir / "smoke.bin";
            std::string error;
            if (!build_esp32(*esp32_b, tc32, sketch.string(), bin.string(), error, false)) {
                std::cerr << "[error] direct ESP32 build failed: " << error << "\n";
                return 1;
            }
            assert(fs::exists(bin));
            assert(fs::file_size(bin) > 0);
            assert(fs::exists(dir / "smoke.bootloader.bin"));
            assert(fs::exists(dir / "smoke.partitions.bin"));
            std::cout << "[info] direct ESP32 bin build passed ("
                      << fs::file_size(bin) << " bytes)\n";
            std::error_code ec;
            fs::remove_all(dir, ec);
        }
    }

    // Native Arduino library manager: index parsing (including dependencies),
    // search ranking, alias resolution, listing and removal. Uses a synthetic
    // index and temp library dir, so no network or preinstalled libs required.
    {
        auto stamp = std::chrono::high_resolution_clock::now()
                         .time_since_epoch().count();
        fs::path dir = fs::temp_directory_path() /
                       ("dolphin_libmgr_test_" + std::to_string(stamp));
        fs::create_directories(dir);
        fs::path index = dir / "library_index.json";
        fs::path libdir = dir / "libs";
        fs::create_directories(libdir / "DHT_sensor_library");
        {
            std::ofstream out(index);
            out << R"({"libraries":[
                {"name":"Servo","version":"1.2.9","author":"Old","sentence":"Old servo",
                 "architectures":["avr"],"url":"https://example.invalid/Servo-1.2.9.zip",
                 "archiveFileName":"Servo-1.2.9.zip","checksum":"SHA-256:aaaa","size":10},
                {"name":"Servo","version":"1.3.0","author":"Arduino","sentence":"Servo library",
                 "architectures":["avr","sam"],"url":"https://example.invalid/Servo-1.3.0.zip",
                 "archiveFileName":"Servo-1.3.0.zip","checksum":"SHA-256:bbbb","size":20},
                {"name":"DHT sensor library","version":"1.4.7","author":"Adafruit",
                 "sentence":"DHT temp sensor","dependencies":[{"name":"Adafruit Unified Sensor"}],
                 "url":"https://example.invalid/DHT-1.4.7.zip",
                 "archiveFileName":"DHT-1.4.7.zip","checksum":"SHA-256:cccc","size":30},
                {"name":"Adafruit Unified Sensor","version":"1.1.15","author":"Adafruit",
                 "sentence":"Unified sensor abstraction","url":"https://example.invalid/AUS.zip",
                 "archiveFileName":"AUS.zip","checksum":"SHA-256:dddd","size":40}
            ]})";
        }
        {
            std::ofstream out(libdir / "DHT_sensor_library" / "library.properties");
            out << "name=DHT sensor library\nversion=1.4.7\nauthor=Adafruit\n";
        }
#ifdef _WIN32
        _putenv_s("DOLPHIN_LIBRARY_INDEX", index.string().c_str());
        _putenv_s("DOLPHIN_LIBRARY_DIR", libdir.string().c_str());
#else
        setenv("DOLPHIN_LIBRARY_INDEX", index.string().c_str(), 1);
        setenv("DOLPHIN_LIBRARY_DIR", libdir.string().c_str(), 1);
#endif
        std::vector<dolphin_lib::LibraryInfo> entries;
        std::string err;
        assert(dolphin_lib::parse_library_index_file(index.string(), entries, err));
        assert(entries.size() == 4);

        std::vector<dolphin_lib::LibraryInfo> results;
        assert(dolphin_lib::search_library_index_file(index.string(), "servo",
                                                      results, 10, err));
        assert(results.size() == 1);
        assert(results[0].name == "Servo" && results[0].version == "1.3.0");

        dolphin_lib::LibraryInfo dht;
        std::vector<std::string> ambiguous;
        assert(dolphin_lib::resolve_library("dht", dht, ambiguous, err, false));
        assert(dht.name == "DHT sensor library");
        assert(dht.dependencies.size() == 1);
        assert(dht.dependencies[0] == "Adafruit Unified Sensor");

        dolphin_lib::LibraryInfo old_servo;
        assert(dolphin_lib::resolve_library("Servo@1.2.9", old_servo,
                                            ambiguous, err, false));
        assert(old_servo.version == "1.2.9");

        auto installed = dolphin_lib::list_installed_libraries();
        assert(installed.size() == 1);
        assert(installed[0].name == "DHT sensor library");
        assert(dolphin_lib::remove_library("DHT sensor library", err));
        assert(dolphin_lib::list_installed_libraries().empty());
        std::cout << "[info] native Arduino library manager tests passed\n";

        std::error_code ec;
        fs::remove_all(dir, ec);
    }

    std::cout << "[PASS] MCU toolchain registry & discovery tests passed!\n";
    return 0;
}

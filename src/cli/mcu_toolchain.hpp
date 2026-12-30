#pragma once
// MCU board registry, direct toolchain discovery and AVR build/flash helpers.
//
// This module is the foundation for removing the runtime dependency on
// `arduino-cli`. It can discover already-installed Arduino cores/toolchains
// (e.g. under Arduino15) and Dolphin-managed toolchains without executing any
// external tool, then invoke compilers/flashers directly with an argv vector
// (never through a shell string).

#include <string>
#include <vector>

namespace dolphin_mcu {

enum class Family {
    AVR,
    ESP8266,
    ESP32,
    STM32,
    SDCC
};

struct BoardSpec {
    std::string id;            // CLI board id: uno, nano, mega, esp32, ...
    std::string name;          // Human readable name
    Family family = Family::AVR;
    std::string family_name;   // "avr", "esp8266", "esp32", "stm32", "sdcc"
    std::string fqbn;          // Arduino FQBN (used by temporary arduino-cli fallback)
    std::string mcu;           // e.g. atmega328p
    std::string f_cpu;         // e.g. 16000000L
    std::string variant;       // e.g. standard
    std::string core_name;     // e.g. arduino
    std::string arch;          // e.g. AVR
    std::string board_define;  // e.g. AVR_UNO -> -DARDUINO_AVR_UNO
    std::string upload_protocol;
    std::string upload_speed;
    std::string upload_tool;
    std::string compiler_prefix; // e.g. avr, xtensa-lx106-elf
};

const std::vector<BoardSpec>& all_boards();
const BoardSpec* find_board(const std::string& id);
std::vector<std::string> board_ids();
std::vector<std::string> family_names();

struct ToolchainLocation {
    bool found = false;
    Family family = Family::AVR;
    std::string source;          // "dolphin", "arduino15" or "PATH"
    std::string root;            // platform root containing cores/ and variants/
    std::string core_dir;
    std::string variant_dir;
    std::string bin_dir;
    std::string compiler_cpp;    // full path to <prefix>-g++ (or empty)
    std::string compiler_c;      // full path to <prefix>-gcc
    std::string compiler_ar;     // full path to <prefix>-ar / gcc-ar
    std::string objcopy;         // full path to <prefix>-objcopy
    std::string sdk_dir;         // ESP8266 tools/sdk or ESP32 esp32-libs dir
    std::string python_bin;      // python3 executable (for ESP8266 elf2bin/upload)
    std::string uploader;        // full path to avrdude / esptool / upload.py
    std::string uploader_config; // avrdude.conf (if known)
    std::string error_hint;      // human readable reason when !found
};

// Discover a usable toolchain for the given board without invoking
// arduino-cli. Searches Dolphin-managed toolchains first, then Arduino15
// package directories and finally PATH.
ToolchainLocation discover_toolchain(const BoardSpec& board);

// Locate an executable on PATH. Returns empty string when not found.
std::string find_on_path(const std::string& name);

// Run a program directly from an argv vector. No shell is involved, so paths
// containing spaces/quotes and serial port names are passed verbatim.
// Returns the process exit code (127 when the program cannot be started).
int run_process(const std::vector<std::string>& args, bool verbose = false);

// Format a command line for verbose logging (display only, not for execution).
std::string format_command(const std::vector<std::string>& args);

// Direct AVR build: compiles core + variant + generated sketch with avr-gcc
// and emits an Intel HEX file at out_hex. No arduino-cli invocation.
bool build_avr(const BoardSpec& board, const ToolchainLocation& tc,
               const std::string& sketch_source, const std::string& out_hex,
               std::string& error, bool verbose = false);

// Direct AVR upload using avrdude. Returns the process exit code (0 on success).
int upload_avr(const BoardSpec& board, const ToolchainLocation& tc,
               const std::string& hex_path, const std::string& port,
               bool verbose = false);

// Direct ESP8266 build: compiles core + variant + libraries + sketch with
// xtensa-lx106-elf-gcc and emits a flashable firmware .bin via elf2bin.py.
bool build_esp8266(const BoardSpec& board, const ToolchainLocation& tc,
                   const std::string& sketch_source, const std::string& out_bin,
                   std::string& error, bool verbose = false);

// Direct ESP8266 upload using tools/upload.py (no arduino-cli).
int upload_esp8266(const BoardSpec& board, const ToolchainLocation& tc,
                   const std::string& bin_path, const std::string& port,
                   bool verbose = false);

// Direct ESP32 build: compiles core + variant + libraries + sketch with
// xtensa-esp32-elf-gcc and emits app .bin (+ bootloader/partitions/boot_app0
// sidecar files next to out_bin) via esptool elf2image.
bool build_esp32(const BoardSpec& board, const ToolchainLocation& tc,
                 const std::string& sketch_source, const std::string& out_bin,
                 std::string& error, bool verbose = false);

// Direct ESP32 upload using esptool (no arduino-cli).
int upload_esp32(const BoardSpec& board, const ToolchainLocation& tc,
                 const std::string& bin_path, const std::string& port,
                 bool verbose = false);

// Directory where Dolphin-managed toolchains are stored.
std::string toolchain_root_dir();

// Download + install a direct toolchain into the Dolphin-managed directory.
// Currently implements the AVR family (Arduino AVR core + avr-gcc + avrdude).
bool install_toolchain(const std::string& target, std::string& error,
                       bool verbose = false);

// Remove a Dolphin-managed toolchain directory for a board/family target.
bool remove_toolchain(const std::string& target, std::string& error);

// Shared download/extract/hash helpers (used by the toolchain and library
// managers).
bool http_download(const std::string& url, const std::string& dest,
                   const std::string& expected_sha256, std::string& error,
                   bool verbose = false);
bool extract_archive_to(const std::string& archive_path,
                        const std::string& dest_dir, std::string& error,
                        bool verbose = false);
std::string file_sha256(const std::string& path);

} // namespace dolphin_mcu

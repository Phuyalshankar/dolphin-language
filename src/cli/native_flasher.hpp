#pragma once
// Native serial bootloader flasher module for Dolphin CLI (Phase 2).
//
// Zero external dependencies (no avrdude / esptool / arduino-cli required):
//   - Intel HEX parser with checksum verification and extended-address support
//   - Abstract SerialTransport (real Windows/POSIX port + mockable for tests)
//   - AVR STK500v1 / Optiboot flash & verify protocol (Arduino Uno / Nano)
//   - ESP32/ESP8266 SLIP framing and ROM command packet builders

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace dolphin_flash {

class SerialTransport {
public:
    virtual ~SerialTransport() = default;
    virtual bool write_bytes(const uint8_t* data, size_t len) = 0;
    virtual size_t read_bytes(uint8_t* buf, size_t max_len, int timeout_ms) = 0;
    virtual void flush() = 0;
    virtual bool set_dtr_rts(bool dtr, bool rts) = 0;
};

// Open a real OS serial port (e.g. "COM3", "COM12", "/dev/ttyUSB0").
std::unique_ptr<SerialTransport> open_serial_port(const std::string& port,
                                                  uint32_t baud_rate,
                                                  std::string& error);

struct FirmwareImage {
    uint32_t base_address = 0;
    std::vector<uint8_t> data;
};

// Parse an Intel HEX string or file into a contiguous byte image (gaps filled
// with 0xFF). Validates line formatting and checksums on every record.
bool parse_intel_hex(const std::string& hex_text, FirmwareImage& out,
                     std::string& error);
bool load_intel_hex_file(const std::string& path, FirmwareImage& out,
                         std::string& error);

struct Stk500Options {
    uint32_t page_size = 128;   // ATmega328P flash page size
    bool reset_pulse = true;    // DTR/RTS pulse to enter Optiboot
    bool verify = true;         // Read back pages to verify
    int sync_retries = 8;
    int timeout_ms = 500;
    std::vector<uint8_t> expected_signature; // optional 3-byte device signature
    std::function<void(size_t done, size_t total)> on_progress;
};

// Flash (and optionally verify) an AVR image using STK500v1 / Optiboot.
bool flash_stk500v1(SerialTransport& port, const FirmwareImage& image,
                    const Stk500Options& opts, std::string& error);

// Convenience helper: open OS port, load Intel HEX file, flash ATmega328P.
bool flash_avr_hex_native(const std::string& port_name, uint32_t baud_rate,
                          const std::string& hex_path, const Stk500Options& opts,
                          std::string& error);

// ─── ESP32 / ESP8266 SLIP & ROM bootloader helpers ───────────────────────────
constexpr uint8_t SLIP_END = 0xC0;
constexpr uint8_t SLIP_ESC = 0xDB;
constexpr uint8_t SLIP_ESC_END = 0xDC;
constexpr uint8_t SLIP_ESC_ESC = 0xDD;

std::vector<uint8_t> slip_encode(const std::vector<uint8_t>& payload);
bool slip_decode(const std::vector<uint8_t>& frame,
                 std::vector<uint8_t>& payload, std::string& error);
uint8_t esp_checksum(const uint8_t* data, size_t len);
std::vector<uint8_t> esp_build_command(uint8_t opcode,
                                       const std::vector<uint8_t>& payload,
                                       uint32_t checksum = 0);

// ESP ROM bootloader opcodes
constexpr uint8_t ESP_FLASH_BEGIN = 0x02;
constexpr uint8_t ESP_FLASH_DATA  = 0x03;
constexpr uint8_t ESP_FLASH_END   = 0x04;
constexpr uint8_t ESP_SYNC        = 0x08;
constexpr uint8_t ESP_SPI_ATTACH  = 0x0D;

struct EspSegment {
    uint32_t offset = 0;
    std::vector<uint8_t> data;
};

struct EspFlashOptions {
    bool is_esp32 = false;
    bool enter_bootloader = true;
    bool hard_reset_after = true;
    uint32_t block_size = 1024;   // Safe ROM block size (works without stub)
    int sync_retries = 10;
    int timeout_ms = 2000;
    std::function<void(size_t done, size_t total)> on_progress;
};

// Read a single SLIP-framed packet from transport with timeout.
bool esp_read_slip_frame(SerialTransport& port, std::vector<uint8_t>& payload,
                         int timeout_ms, std::string& error);

// Flash one or more segments directly via the ESP8266/ESP32 ROM bootloader
// protocol (no esptool / upload.py / python required).
bool flash_esp_rom(SerialTransport& port,
                   const std::vector<EspSegment>& segments,
                   const EspFlashOptions& opts, std::string& error);

// Convenience helpers: open OS serial port, load .bin file(s), and flash.
bool flash_esp8266_native(const std::string& port_name, uint32_t baud_rate,
                          const std::string& bin_path,
                          const EspFlashOptions& opts, std::string& error);
bool flash_esp32_native(const std::string& port_name, uint32_t baud_rate,
                        const std::vector<std::pair<uint32_t, std::string>>& images,
                        const EspFlashOptions& opts, std::string& error);

} // namespace dolphin_flash

// Unit tests for the Phase 2 native serial flasher module:
//   - Intel HEX parsing (extended addresses, gaps, bad checksum rejection)
//   - AVR STK500v1 / Optiboot flash + verify against an in-memory bootloader
//   - ESP32/ESP8266 SLIP encode/decode round-trip and ROM command checksums
#include "native_flasher.hpp"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <deque>
#include <iostream>
#include <string>
#include <vector>

using namespace dolphin_flash;

namespace {

class MockOptiboot : public SerialTransport {
public:
    std::vector<uint8_t> flash;
    std::vector<uint8_t> signature = {0x1E, 0x95, 0x0F}; // ATmega328P
    bool in_prog = false;
    bool left_prog = false;
    bool reset_seen = false;
    bool corrupt_next_read = false;

    explicit MockOptiboot(size_t flash_size = 4096) : flash(flash_size, 0xFF) {}

    bool write_bytes(const uint8_t* data, size_t len) override {
        rx_.insert(rx_.end(), data, data + len);
        process();
        return true;
    }

    size_t read_bytes(uint8_t* buf, size_t max_len, int /*timeout_ms*/) override {
        size_t n = std::min(max_len, tx_.size());
        for (size_t i = 0; i < n; ++i) {
            buf[i] = tx_.front();
            tx_.pop_front();
        }
        return n;
    }

    void flush() override {
        rx_.clear();
        tx_.clear();
    }

    bool set_dtr_rts(bool dtr, bool rts) override {
        if (dtr && rts) reset_seen = true;
        return true;
    }

private:
    std::vector<uint8_t> rx_;
    std::deque<uint8_t> tx_;
    uint32_t byte_addr_ = 0;

    void reply_ok() {
        tx_.push_back(0x14);
        tx_.push_back(0x10);
    }

    void process() {
        while (!rx_.empty()) {
            uint8_t cmd = rx_[0];
            if (cmd == 0x30 || cmd == 0x50 || cmd == 0x51 || cmd == 0x75) {
                if (rx_.size() < 2) return;
                assert(rx_[1] == 0x20);
                rx_.erase(rx_.begin(), rx_.begin() + 2);
                if (cmd == 0x30) {
                    reply_ok();
                } else if (cmd == 0x50) {
                    in_prog = true;
                    reply_ok();
                } else if (cmd == 0x51) {
                    in_prog = false;
                    left_prog = true;
                    reply_ok();
                } else if (cmd == 0x75) {
                    tx_.push_back(0x14);
                    for (uint8_t s : signature) tx_.push_back(s);
                    tx_.push_back(0x10);
                }
            } else if (cmd == 0x55) { // LOAD_ADDRESS
                if (rx_.size() < 4) return;
                assert(rx_[3] == 0x20);
                uint16_t word_addr = static_cast<uint16_t>(rx_[1] | (rx_[2] << 8));
                byte_addr_ = static_cast<uint32_t>(word_addr) * 2;
                rx_.erase(rx_.begin(), rx_.begin() + 4);
                reply_ok();
            } else if (cmd == 0x64) { // PROG_PAGE
                if (rx_.size() < 4) return;
                uint16_t n = static_cast<uint16_t>((rx_[1] << 8) | rx_[2]);
                if (rx_.size() < static_cast<size_t>(n) + 5) return;
                assert(rx_[3] == 'F');
                assert(rx_[4 + n] == 0x20);
                assert(in_prog);
                for (uint16_t i = 0; i < n; ++i) {
                    flash[byte_addr_ + i] = rx_[4 + i];
                }
                rx_.erase(rx_.begin(), rx_.begin() + 5 + n);
                reply_ok();
            } else if (cmd == 0x74) { // READ_PAGE
                if (rx_.size() < 5) return;
                uint16_t n = static_cast<uint16_t>((rx_[1] << 8) | rx_[2]);
                assert(rx_[3] == 'F');
                assert(rx_[4] == 0x20);
                rx_.erase(rx_.begin(), rx_.begin() + 5);
                tx_.push_back(0x14);
                for (uint16_t i = 0; i < n; ++i) {
                    uint8_t b = flash[byte_addr_ + i];
                    if (corrupt_next_read && i == 0) b ^= 0xFF;
                    tx_.push_back(b);
                }
                corrupt_next_read = false;
                tx_.push_back(0x10);
            } else {
                assert(false && "unexpected STK500 command");
            }
        }
    }
};

std::string hex_line(uint16_t addr, uint8_t type, const std::vector<uint8_t>& data) {
    static const char* digits = "0123456789ABCDEF";
    std::vector<uint8_t> raw;
    raw.push_back(static_cast<uint8_t>(data.size()));
    raw.push_back(static_cast<uint8_t>((addr >> 8) & 0xFFu));
    raw.push_back(static_cast<uint8_t>(addr & 0xFFu));
    raw.push_back(type);
    raw.insert(raw.end(), data.begin(), data.end());
    uint32_t sum = 0;
    for (uint8_t b : raw) sum += b;
    raw.push_back(static_cast<uint8_t>((0x100u - (sum & 0xFFu)) & 0xFFu));
    std::string out = ":";
    for (uint8_t b : raw) {
        out.push_back(digits[(b >> 4) & 0xFu]);
        out.push_back(digits[b & 0xFu]);
    }
    return out;
}

uint32_t read_le32(const std::vector<uint8_t>& v, size_t off) {
    return static_cast<uint32_t>(v[off]) |
           (static_cast<uint32_t>(v[off + 1]) << 8) |
           (static_cast<uint32_t>(v[off + 2]) << 16) |
           (static_cast<uint32_t>(v[off + 3]) << 24);
}

class MockEspRom : public SerialTransport {
public:
    bool is_esp32 = false;
    bool synced = false;
    bool spi_attached = false;
    bool flash_ended = false;
    bool bootloader_pulsed = false;
    bool hard_reset_done = false;
    uint8_t fail_next_opcode = 0;
    std::vector<EspSegment> written;

    explicit MockEspRom(bool esp32) : is_esp32(esp32) {}

    bool write_bytes(const uint8_t* data, size_t len) override {
        for (size_t i = 0; i < len; ++i) {
            uint8_t b = data[i];
            if (b == SLIP_END) {
                if (in_frame_ && !frame_buf_.empty()) {
                    handle_frame(frame_buf_);
                    frame_buf_.clear();
                }
                in_frame_ = true;
                escaped_ = false;
                continue;
            }
            if (!in_frame_) continue;
            if (escaped_) {
                escaped_ = false;
                if (b == SLIP_ESC_END) frame_buf_.push_back(SLIP_END);
                else if (b == SLIP_ESC_ESC) frame_buf_.push_back(SLIP_ESC);
                else assert(false && "bad slip escape");
            } else if (b == SLIP_ESC) {
                escaped_ = true;
            } else {
                frame_buf_.push_back(b);
            }
        }
        return true;
    }

    size_t read_bytes(uint8_t* buf, size_t max_len, int /*timeout_ms*/) override {
        size_t n = std::min(max_len, tx_.size());
        for (size_t i = 0; i < n; ++i) {
            buf[i] = tx_.front();
            tx_.pop_front();
        }
        return n;
    }

    void flush() override {
        frame_buf_.clear();
        in_frame_ = false;
        escaped_ = false;
        tx_.clear();
    }

    bool set_dtr_rts(bool dtr, bool rts) override {
        if (dtr && !rts) bootloader_pulsed = true;
        if (!dtr && rts && flash_ended) hard_reset_done = true;
        return true;
    }

private:
    bool in_frame_ = false;
    bool escaped_ = false;
    std::vector<uint8_t> frame_buf_;
    std::deque<uint8_t> tx_;
    uint32_t cur_offset_ = 0;
    uint32_t cur_block_size_ = 0;
    std::vector<uint8_t> cur_data_;

    void send_reply(uint8_t opcode, uint8_t status, uint8_t err_code) {
        size_t status_len = is_esp32 ? 4 : 2;
        std::vector<uint8_t> pkt(8 + status_len, 0);
        pkt[0] = 0x01; // response
        pkt[1] = opcode;
        pkt[2] = static_cast<uint8_t>(status_len & 0xFFu);
        pkt[3] = 0x00;
        pkt[8] = status;
        pkt[9] = err_code;
        auto enc = slip_encode(pkt);
        for (uint8_t b : enc) tx_.push_back(b);
    }

    void handle_frame(const std::vector<uint8_t>& pkt) {
        assert(pkt.size() >= 8 && pkt[0] == 0x00);
        uint8_t op = pkt[1];
        uint16_t size = static_cast<uint16_t>(pkt[2] | (pkt[3] << 8));
        uint32_t chk = read_le32(pkt, 4);
        assert(pkt.size() == 8 + static_cast<size_t>(size));

        if (fail_next_opcode == op) {
            fail_next_opcode = 0;
            send_reply(op, 1, 0x05);
            return;
        }

        if (op == ESP_SYNC) {
            assert(size == 36 && pkt[8] == 0x07 && pkt[9] == 0x07);
            synced = true;
            send_reply(op, 0, 0);
        } else if (op == ESP_SPI_ATTACH) {
            assert(is_esp32 && size == 8);
            spi_attached = true;
            send_reply(op, 0, 0);
        } else if (op == ESP_FLASH_BEGIN) {
            assert(size == 16);
            cur_block_size_ = read_le32(pkt, 16);
            cur_offset_ = read_le32(pkt, 20);
            cur_data_.clear();
            send_reply(op, 0, 0);
        } else if (op == ESP_FLASH_DATA) {
            assert(size == 16 + cur_block_size_);
            uint32_t data_sz = read_le32(pkt, 8);
            assert(data_sz == cur_block_size_);
            uint8_t actual_chk = esp_checksum(pkt.data() + 24, data_sz);
            assert(actual_chk == static_cast<uint8_t>(chk & 0xFFu));
            cur_data_.insert(cur_data_.end(), pkt.begin() + 24, pkt.end());
            uint32_t seq = read_le32(pkt, 12);
            (void)seq;
            // Track segment
            bool found = false;
            for (auto& seg : written) {
                if (seg.offset == cur_offset_) {
                    seg.data = cur_data_;
                    found = true;
                }
            }
            if (!found) written.push_back({cur_offset_, cur_data_});
            send_reply(op, 0, 0);
        } else if (op == ESP_FLASH_END) {
            assert(size == 4);
            flash_ended = true;
            send_reply(op, 0, 0);
        } else {
            assert(false && "unexpected ESP ROM opcode");
        }
    }
};

} // namespace

int main() {
    // 1. Intel HEX parsing (valid records, gap fill, EOF).
    {
        std::string text =
            hex_line(0x0000, 0x00, {0x0C, 0x94, 0x34, 0x00}) + "\n" +
            hex_line(0x0008, 0x00, {0xDE, 0xAD, 0xBE, 0xEF}) + "\n" +
            ":00000001FF\n";
        FirmwareImage img;
        std::string err;
        assert(parse_intel_hex(text, img, err));
        assert(img.base_address == 0);
        assert(img.data.size() == 12);
        assert(img.data[0] == 0x0C && img.data[3] == 0x00);
        assert(img.data[4] == 0xFF && img.data[7] == 0xFF); // gap filled with 0xFF
        assert(img.data[8] == 0xDE && img.data[11] == 0xEF);
    }

    // 2. Extended linear address support.
    {
        std::string text =
            hex_line(0x0000, 0x04, {0x00, 0x01}) + "\n" + // 0x00010000
            hex_line(0x0020, 0x00, {0xAA, 0x55}) + "\n" +
            ":00000001FF\n";
        FirmwareImage img;
        std::string err;
        assert(parse_intel_hex(text, img, err));
        assert(img.base_address == 0x10020);
        assert(img.data.size() == 2 && img.data[0] == 0xAA && img.data[1] == 0x55);
    }

    // 3. Reject corrupted checksum.
    {
        FirmwareImage img;
        std::string err;
        assert(!parse_intel_hex(":02000000123400\n:00000001FF\n", img, err));
        assert(err.find("checksum") != std::string::npos);
    }

    // 4. Full STK500v1 flash + verify against mock Optiboot.
    {
        MockOptiboot boot;
        FirmwareImage img;
        img.base_address = 0;
        img.data.resize(300);
        for (size_t i = 0; i < img.data.size(); ++i)
            img.data[i] = static_cast<uint8_t>((i * 37 + 11) & 0xFFu);

        Stk500Options opts;
        opts.page_size = 128;
        opts.verify = true;
        opts.expected_signature = {0x1E, 0x95, 0x0F};
        size_t last_done = 0;
        opts.on_progress = [&](size_t done, size_t total) {
            assert(total == img.data.size());
            last_done = done;
        };

        std::string err;
        assert(flash_stk500v1(boot, img, opts, err));
        assert(boot.reset_seen);
        assert(boot.left_prog);
        assert(last_done == img.data.size());
        for (size_t i = 0; i < img.data.size(); ++i)
            assert(boot.flash[i] == img.data[i]);

        // Verify failure must be caught.
        boot.corrupt_next_read = true;
        assert(!flash_stk500v1(boot, img, opts, err));
        assert(err.find("verify mismatch") != std::string::npos);
    }

    // 5. SLIP encode/decode round-trip + ESP ROM command checksum.
    {
        std::vector<uint8_t> payload = {0x00, SLIP_END, 0x42, SLIP_ESC, 0xFF, SLIP_ESC_END};
        auto encoded = slip_encode(payload);
        assert(encoded.front() == SLIP_END && encoded.back() == SLIP_END);
        std::vector<uint8_t> decoded;
        std::string err;
        assert(slip_decode(encoded, decoded, err));
        assert(decoded == payload);

        uint8_t sample[2] = {0x01, 0x02};
        assert(esp_checksum(sample, 2) == static_cast<uint8_t>(0xEF ^ 0x01 ^ 0x02));

        auto pkt = esp_build_command(0x08, {0x07, 0x07, 0x12, 0x20}, 0x11223344u);
        assert(pkt.size() == 12);
        assert(pkt[0] == 0x00 && pkt[1] == 0x08);
        assert(pkt[2] == 0x04 && pkt[3] == 0x00);
        assert(pkt[4] == 0x44 && pkt[7] == 0x11);
    }

    // 6. Full ESP8266 ROM flasher (single segment at 0x0, 2-byte status).
    {
        MockEspRom rom(false);
        EspSegment seg;
        seg.offset = 0x0;
        seg.data.resize(1500);
        for (size_t i = 0; i < seg.data.size(); ++i)
            seg.data[i] = static_cast<uint8_t>((i * 29 + 3) & 0xFFu);
        // Include SLIP special bytes to verify framing end-to-end.
        seg.data[10] = SLIP_END;
        seg.data[11] = SLIP_ESC;

        EspFlashOptions opts;
        opts.is_esp32 = false;
        opts.block_size = 1024;
        size_t last_done = 0;
        opts.on_progress = [&](size_t done, size_t total) {
            assert(total == seg.data.size());
            last_done = done;
        };

        std::string err;
        assert(flash_esp_rom(rom, {seg}, opts, err));
        assert(rom.bootloader_pulsed && rom.synced && !rom.spi_attached);
        assert(rom.flash_ended && rom.hard_reset_done);
        assert(last_done == seg.data.size());
        assert(rom.written.size() == 1 && rom.written[0].offset == 0x0);
        assert(rom.written[0].data.size() == 2048); // padded to 2 blocks
        for (size_t i = 0; i < seg.data.size(); ++i)
            assert(rom.written[0].data[i] == seg.data[i]);
        assert(rom.written[0].data[1500] == 0xFF);
    }

    // 7. Full ESP32 ROM flasher (SPI_ATTACH + multi-segment + 4-byte status + error check).
    {
        MockEspRom rom(true);
        EspSegment boot{0x1000, {0xE9, 0x01, 0x02, 0x03}};
        EspSegment app{0x10000, std::vector<uint8_t>(1100, 0xA5)};
        EspFlashOptions opts;
        opts.is_esp32 = true;
        opts.block_size = 1024;
        std::string err;
        assert(flash_esp_rom(rom, {boot, app}, opts, err));
        assert(rom.synced && rom.spi_attached && rom.flash_ended && rom.hard_reset_done);
        assert(rom.written.size() == 2);
        assert(rom.written[0].offset == 0x1000 && rom.written[0].data[0] == 0xE9);
        assert(rom.written[1].offset == 0x10000 && rom.written[1].data[0] == 0xA5);

        // Ensure ROM error status propagates cleanly.
        MockEspRom fail_rom(true);
        fail_rom.fail_next_opcode = ESP_FLASH_BEGIN;
        assert(!flash_esp_rom(fail_rom, {boot}, opts, err));
        assert(err.find("failed") != std::string::npos);
    }

    std::cout << "[PASS] Native flasher (Intel HEX, STK500v1, ESP8266/ESP32 ROM) tests passed!\n";
    return 0;
}

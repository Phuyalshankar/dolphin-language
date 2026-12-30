#include "native_flasher.hpp"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstring>
#include <fstream>
#include <sstream>
#include <thread>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace dolphin_flash {

namespace {

// STK500v1 / Optiboot constants
constexpr uint8_t STK_OK = 0x10;
constexpr uint8_t STK_INSYNC = 0x14;
constexpr uint8_t CRC_EOP = 0x20;
constexpr uint8_t STK_GET_SYNC = 0x30;
constexpr uint8_t STK_ENTER_PROGMODE = 0x50;
constexpr uint8_t STK_LEAVE_PROGMODE = 0x51;
constexpr uint8_t STK_LOAD_ADDRESS = 0x55;
constexpr uint8_t STK_PROG_PAGE = 0x64;
constexpr uint8_t STK_READ_PAGE = 0x74;
constexpr uint8_t STK_READ_SIGN = 0x75;

int hex_nibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

bool hex_byte(const std::string& s, size_t pos, uint8_t& out) {
    if (pos + 2 > s.size()) return false;
    int hi = hex_nibble(s[pos]);
    int lo = hex_nibble(s[pos + 1]);
    if (hi < 0 || lo < 0) return false;
    out = static_cast<uint8_t>((hi << 4) | lo);
    return true;
}

bool read_exact(SerialTransport& port, uint8_t* dst, size_t len, int timeout_ms) {
    auto deadline = std::chrono::steady_clock::now() +
                    std::chrono::milliseconds(timeout_ms);
    size_t got = 0;
    while (got < len) {
        auto now = std::chrono::steady_clock::now();
        if (now >= deadline) return false;
        int remain = static_cast<int>(
            std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count());
        if (remain < 1) remain = 1;
        size_t n = port.read_bytes(dst + got, len - got, remain);
        if (n == 0) {
            if (std::chrono::steady_clock::now() >= deadline) return false;
            continue;
        }
        got += n;
    }
    return true;
}

bool expect_insync_ok(SerialTransport& port, int timeout_ms) {
    uint8_t resp[2] = {0, 0};
    if (!read_exact(port, resp, 2, timeout_ms)) return false;
    return resp[0] == STK_INSYNC && resp[1] == STK_OK;
}

void drain_input(SerialTransport& port) {
    uint8_t scratch[64];
    while (port.read_bytes(scratch, sizeof(scratch), 15) > 0) {}
}

void sleep_ms(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

#ifdef _WIN32
class WinSerialPort : public SerialTransport {
public:
    explicit WinSerialPort(HANDLE h) : handle_(h) {}
    ~WinSerialPort() override {
        if (handle_ != INVALID_HANDLE_VALUE) CloseHandle(handle_);
    }
    bool write_bytes(const uint8_t* data, size_t len) override {
        size_t sent = 0;
        while (sent < len) {
            DWORD written = 0;
            if (!WriteFile(handle_, data + sent, static_cast<DWORD>(len - sent),
                           &written, nullptr)) {
                return false;
            }
            if (written == 0) return false;
            sent += written;
        }
        return true;
    }
    size_t read_bytes(uint8_t* buf, size_t max_len, int timeout_ms) override {
        COMMTIMEOUTS to{};
        to.ReadIntervalTimeout = 10;
        to.ReadTotalTimeoutConstant = static_cast<DWORD>(timeout_ms > 0 ? timeout_ms : 1);
        to.ReadTotalTimeoutMultiplier = 0;
        SetCommTimeouts(handle_, &to);
        DWORD got = 0;
        if (!ReadFile(handle_, buf, static_cast<DWORD>(max_len), &got, nullptr))
            return 0;
        return static_cast<size_t>(got);
    }
    void flush() override {
        FlushFileBuffers(handle_);
        PurgeComm(handle_, PURGE_RXCLEAR | PURGE_TXCLEAR);
    }
    bool set_dtr_rts(bool dtr, bool rts) override {
        BOOL ok1 = EscapeCommFunction(handle_, dtr ? SETDTR : CLRDTR);
        BOOL ok2 = EscapeCommFunction(handle_, rts ? SETRTS : CLRRTS);
        return ok1 && ok2;
    }
private:
    HANDLE handle_;
};
#else
speed_t to_termios_baud(uint32_t baud) {
    switch (baud) {
        case 9600: return B9600;
        case 19200: return B19200;
        case 38400: return B38400;
        case 57600: return B57600;
        case 115200: return B115200;
#ifdef B230400
        case 230400: return B230400;
#endif
#ifdef B460800
        case 460800: return B460800;
#endif
#ifdef B921600
        case 921600: return B921600;
#endif
        default: return B115200;
    }
}

class PosixSerialPort : public SerialTransport {
public:
    explicit PosixSerialPort(int fd) : fd_(fd) {}
    ~PosixSerialPort() override {
        if (fd_ >= 0) close(fd_);
    }
    bool write_bytes(const uint8_t* data, size_t len) override {
        size_t sent = 0;
        while (sent < len) {
            ssize_t n = ::write(fd_, data + sent, len - sent);
            if (n < 0) {
                if (errno == EINTR) continue;
                return false;
            }
            sent += static_cast<size_t>(n);
        }
        return true;
    }
    size_t read_bytes(uint8_t* buf, size_t max_len, int timeout_ms) override {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(fd_, &rfds);
        struct timeval tv;
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;
        int rc = select(fd_ + 1, &rfds, nullptr, nullptr, &tv);
        if (rc <= 0) return 0;
        ssize_t n = ::read(fd_, buf, max_len);
        return n > 0 ? static_cast<size_t>(n) : 0;
    }
    void flush() override {
        tcflush(fd_, TCIOFLUSH);
    }
    bool set_dtr_rts(bool dtr, bool rts) override {
        int status = 0;
        if (ioctl(fd_, TIOCMGET, &status) != 0) return false;
        if (dtr) status |= TIOCM_DTR; else status &= ~TIOCM_DTR;
        if (rts) status |= TIOCM_RTS; else status &= ~TIOCM_RTS;
        return ioctl(fd_, TIOCMSET, &status) == 0;
    }
private:
    int fd_;
};
#endif

} // namespace

std::unique_ptr<SerialTransport> open_serial_port(const std::string& port,
                                                  uint32_t baud_rate,
                                                  std::string& error) {
#ifdef _WIN32
    std::string device = port;
    if (device.rfind("\\\\.\\", 0) != 0 && device.size() >= 3) {
        std::string upper = device;
        std::transform(upper.begin(), upper.end(), upper.begin(),
                       [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        if (upper.rfind("COM", 0) == 0) device = "\\\\.\\" + device;
    }
    HANDLE h = CreateFileA(device.c_str(), GENERIC_READ | GENERIC_WRITE, 0,
                           nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        error = "cannot open serial port '" + port + "' (Win32 error " +
                std::to_string(GetLastError()) + ")";
        return nullptr;
    }
    DCB dcb{};
    dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(h, &dcb)) {
        CloseHandle(h);
        error = "GetCommState failed for '" + port + "'";
        return nullptr;
    }
    dcb.BaudRate = baud_rate;
    dcb.ByteSize = 8;
    dcb.Parity = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    dcb.fBinary = TRUE;
    dcb.fDtrControl = DTR_CONTROL_ENABLE;
    dcb.fRtsControl = RTS_CONTROL_ENABLE;
    if (!SetCommState(h, &dcb)) {
        CloseHandle(h);
        error = "SetCommState failed for '" + port + "'";
        return nullptr;
    }
    PurgeComm(h, PURGE_RXCLEAR | PURGE_TXCLEAR);
    return std::make_unique<WinSerialPort>(h);
#else
    int fd = ::open(port.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) {
        error = "cannot open serial port '" + port + "': " + std::strerror(errno);
        return nullptr;
    }
    struct termios tty{};
    if (tcgetattr(fd, &tty) != 0) {
        close(fd);
        error = "tcgetattr failed for '" + port + "'";
        return nullptr;
    }
    cfmakeraw(&tty);
    speed_t speed = to_termios_baud(baud_rate);
    cfsetispeed(&tty, speed);
    cfsetospeed(&tty, speed);
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~PARENB;
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;
    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        close(fd);
        error = "tcsetattr failed for '" + port + "'";
        return nullptr;
    }
    tcflush(fd, TCIOFLUSH);
    return std::make_unique<PosixSerialPort>(fd);
#endif
}

bool parse_intel_hex(const std::string& hex_text, FirmwareImage& out,
                     std::string& error) {
    out = {};
    struct Segment {
        uint32_t addr;
        std::vector<uint8_t> bytes;
    };
    std::vector<Segment> segments;
    uint32_t upper_addr = 0;
    bool saw_eof = false;
    size_t line_no = 0;

    std::istringstream in(hex_text);
    std::string line;
    while (std::getline(in, line)) {
        ++line_no;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t'))
            line.pop_back();
        if (line.empty()) continue;
        if (line[0] != ':') {
            error = "Intel HEX line " + std::to_string(line_no) + ": missing ':' prefix";
            return false;
        }
        if (line.size() < 11 || ((line.size() - 1) % 2) != 0) {
            error = "Intel HEX line " + std::to_string(line_no) + ": invalid record length";
            return false;
        }
        size_t byte_count = (line.size() - 1) / 2;
        std::vector<uint8_t> raw(byte_count);
        uint32_t sum = 0;
        for (size_t i = 0; i < byte_count; ++i) {
            if (!hex_byte(line, 1 + i * 2, raw[i])) {
                error = "Intel HEX line " + std::to_string(line_no) + ": invalid hex digit";
                return false;
            }
            sum += raw[i];
        }
        if ((sum & 0xFFu) != 0) {
            error = "Intel HEX line " + std::to_string(line_no) + ": checksum mismatch";
            return false;
        }
        uint8_t count = raw[0];
        if (byte_count != static_cast<size_t>(count) + 5) {
            error = "Intel HEX line " + std::to_string(line_no) + ": byte count mismatch";
            return false;
        }
        uint16_t addr16 = static_cast<uint16_t>((raw[1] << 8) | raw[2]);
        uint8_t type = raw[3];
        if (type == 0x00) { // Data record
            Segment seg;
            seg.addr = upper_addr + addr16;
            seg.bytes.assign(raw.begin() + 4, raw.begin() + 4 + count);
            segments.push_back(std::move(seg));
        } else if (type == 0x01) { // EOF
            saw_eof = true;
            break;
        } else if (type == 0x02 && count == 2) { // Extended segment address
            upper_addr = static_cast<uint32_t>((raw[4] << 8) | raw[5]) << 4;
        } else if (type == 0x04 && count == 2) { // Extended linear address
            upper_addr = static_cast<uint32_t>((raw[4] << 8) | raw[5]) << 16;
        }
    }

    if (!saw_eof) {
        error = "Intel HEX missing EOF record (:00000001FF)";
        return false;
    }
    if (segments.empty()) {
        error = "Intel HEX contains no data records";
        return false;
    }

    uint32_t min_addr = segments.front().addr;
    uint32_t max_end = min_addr;
    for (const auto& s : segments) {
        min_addr = std::min(min_addr, s.addr);
        max_end = std::max(max_end, s.addr + static_cast<uint32_t>(s.bytes.size()));
    }
    out.base_address = min_addr;
    out.data.assign(max_end - min_addr, 0xFF);
    for (const auto& s : segments) {
        std::copy(s.bytes.begin(), s.bytes.end(),
                  out.data.begin() + (s.addr - min_addr));
    }
    return true;
}

bool load_intel_hex_file(const std::string& path, FirmwareImage& out,
                         std::string& error) {
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        error = "cannot open Intel HEX file: " + path;
        return false;
    }
    std::ostringstream ss;
    ss << f.rdbuf();
    return parse_intel_hex(ss.str(), out, error);
}

bool flash_stk500v1(SerialTransport& port, const FirmwareImage& image,
                    const Stk500Options& opts, std::string& error) {
    if (image.data.empty()) {
        error = "firmware image is empty";
        return false;
    }
    if (opts.page_size == 0 || (opts.page_size % 2) != 0) {
        error = "invalid STK500 page size";
        return false;
    }

    if (opts.reset_pulse) {
        // Classic Arduino auto-reset sequence to drop into Optiboot.
        port.set_dtr_rts(false, false);
        sleep_ms(50);
        port.set_dtr_rts(true, true);
        sleep_ms(50);
        port.flush();
        drain_input(port);
    }

    // 1. Sync with bootloader.
    bool synced = false;
    const uint8_t sync_cmd[2] = {STK_GET_SYNC, CRC_EOP};
    for (int i = 0; i < std::max(1, opts.sync_retries); ++i) {
        if (!port.write_bytes(sync_cmd, sizeof(sync_cmd))) {
            error = "failed writing STK_GET_SYNC";
            return false;
        }
        if (expect_insync_ok(port, opts.timeout_ms)) {
            synced = true;
            break;
        }
        drain_input(port);
        sleep_ms(50);
    }
    if (!synced) {
        error = "STK500v1 bootloader sync failed (check port, board, and reset)";
        return false;
    }

    // 2. Optional device signature verification.
    if (opts.expected_signature.size() == 3) {
        const uint8_t sig_cmd[2] = {STK_READ_SIGN, CRC_EOP};
        if (!port.write_bytes(sig_cmd, sizeof(sig_cmd))) {
            error = "failed writing STK_READ_SIGN";
            return false;
        }
        uint8_t resp[5] = {};
        if (!read_exact(port, resp, 5, opts.timeout_ms) ||
            resp[0] != STK_INSYNC || resp[4] != STK_OK) {
            error = "invalid STK_READ_SIGN response";
            return false;
        }
        if (resp[1] != opts.expected_signature[0] ||
            resp[2] != opts.expected_signature[1] ||
            resp[3] != opts.expected_signature[2]) {
            error = "unexpected MCU signature from bootloader";
            return false;
        }
    }

    // 3. Enter programming mode.
    const uint8_t enter_cmd[2] = {STK_ENTER_PROGMODE, CRC_EOP};
    if (!port.write_bytes(enter_cmd, sizeof(enter_cmd)) ||
        !expect_insync_ok(port, opts.timeout_ms)) {
        error = "failed to enter STK500v1 programming mode";
        return false;
    }

    auto load_word_address = [&](uint32_t byte_addr) -> bool {
        uint16_t word_addr = static_cast<uint16_t>(byte_addr / 2);
        uint8_t cmd[4] = {
            STK_LOAD_ADDRESS,
            static_cast<uint8_t>(word_addr & 0xFFu),
            static_cast<uint8_t>((word_addr >> 8) & 0xFFu),
            CRC_EOP,
        };
        if (!port.write_bytes(cmd, sizeof(cmd)) ||
            !expect_insync_ok(port, opts.timeout_ms)) {
            error = "failed to load address " + std::to_string(byte_addr);
            return false;
        }
        return true;
    };

    // 4. Write pages.
    const size_t total = image.data.size();
    for (size_t offset = 0; offset < total; offset += opts.page_size) {
        size_t chunk = std::min<size_t>(opts.page_size, total - offset);
        uint32_t byte_addr = image.base_address + static_cast<uint32_t>(offset);
        if (!load_word_address(byte_addr)) return false;

        std::vector<uint8_t> cmd;
        cmd.reserve(chunk + 5);
        cmd.push_back(STK_PROG_PAGE);
        cmd.push_back(static_cast<uint8_t>((chunk >> 8) & 0xFFu));
        cmd.push_back(static_cast<uint8_t>(chunk & 0xFFu));
        cmd.push_back('F');
        cmd.insert(cmd.end(), image.data.begin() + static_cast<ptrdiff_t>(offset),
                   image.data.begin() + static_cast<ptrdiff_t>(offset + chunk));
        cmd.push_back(CRC_EOP);

        if (!port.write_bytes(cmd.data(), cmd.size()) ||
            !expect_insync_ok(port, opts.timeout_ms)) {
            error = "failed writing flash page at offset " + std::to_string(offset);
            return false;
        }
        if (opts.on_progress) opts.on_progress(offset + chunk, total);
    }

    // 5. Optional read-back verify.
    if (opts.verify) {
        for (size_t offset = 0; offset < total; offset += opts.page_size) {
            size_t chunk = std::min<size_t>(opts.page_size, total - offset);
            uint32_t byte_addr = image.base_address + static_cast<uint32_t>(offset);
            if (!load_word_address(byte_addr)) return false;

            uint8_t cmd[5] = {
                STK_READ_PAGE,
                static_cast<uint8_t>((chunk >> 8) & 0xFFu),
                static_cast<uint8_t>(chunk & 0xFFu),
                'F',
                CRC_EOP,
            };
            if (!port.write_bytes(cmd, sizeof(cmd))) {
                error = "failed sending STK_READ_PAGE";
                return false;
            }
            std::vector<uint8_t> resp(chunk + 2);
            if (!read_exact(port, resp.data(), resp.size(), opts.timeout_ms) ||
                resp[0] != STK_INSYNC || resp[chunk + 1] != STK_OK) {
                error = "invalid STK_READ_PAGE response at offset " + std::to_string(offset);
                return false;
            }
            for (size_t i = 0; i < chunk; ++i) {
                if (resp[1 + i] != image.data[offset + i]) {
                    error = "flash verify mismatch at byte offset " +
                            std::to_string(offset + i);
                    return false;
                }
            }
        }
    }

    // 6. Leave programming mode.
    const uint8_t leave_cmd[2] = {STK_LEAVE_PROGMODE, CRC_EOP};
    if (!port.write_bytes(leave_cmd, sizeof(leave_cmd)) ||
        !expect_insync_ok(port, opts.timeout_ms)) {
        error = "failed to leave STK500v1 programming mode";
        return false;
    }
    return true;
}

bool flash_avr_hex_native(const std::string& port_name, uint32_t baud_rate,
                          const std::string& hex_path, const Stk500Options& opts,
                          std::string& error) {
    FirmwareImage image;
    if (!load_intel_hex_file(hex_path, image, error)) return false;
    auto port = open_serial_port(port_name, baud_rate, error);
    if (!port) return false;
    return flash_stk500v1(*port, image, opts, error);
}

// ─── ESP32 / ESP8266 SLIP & ROM command helpers ──────────────────────────────

std::vector<uint8_t> slip_encode(const std::vector<uint8_t>& payload) {
    std::vector<uint8_t> out;
    out.reserve(payload.size() + 8);
    out.push_back(SLIP_END);
    for (uint8_t b : payload) {
        if (b == SLIP_END) {
            out.push_back(SLIP_ESC);
            out.push_back(SLIP_ESC_END);
        } else if (b == SLIP_ESC) {
            out.push_back(SLIP_ESC);
            out.push_back(SLIP_ESC_ESC);
        } else {
            out.push_back(b);
        }
    }
    out.push_back(SLIP_END);
    return out;
}

bool slip_decode(const std::vector<uint8_t>& frame,
                 std::vector<uint8_t>& payload, std::string& error) {
    payload.clear();
    if (frame.size() < 2 || frame.front() != SLIP_END || frame.back() != SLIP_END) {
        error = "invalid SLIP frame delimiters";
        return false;
    }
    for (size_t i = 1; i + 1 < frame.size(); ++i) {
        uint8_t b = frame[i];
        if (b == SLIP_ESC) {
            if (i + 2 >= frame.size()) {
                error = "truncated SLIP escape sequence";
                return false;
            }
            uint8_t next = frame[++i];
            if (next == SLIP_ESC_END) payload.push_back(SLIP_END);
            else if (next == SLIP_ESC_ESC) payload.push_back(SLIP_ESC);
            else {
                error = "invalid SLIP escape byte";
                return false;
            }
        } else if (b == SLIP_END) {
            error = "unexpected SLIP_END inside frame";
            return false;
        } else {
            payload.push_back(b);
        }
    }
    return true;
}

uint8_t esp_checksum(const uint8_t* data, size_t len) {
    uint8_t chk = 0xEF;
    for (size_t i = 0; i < len; ++i) chk ^= data[i];
    return chk;
}

std::vector<uint8_t> esp_build_command(uint8_t opcode,
                                       const std::vector<uint8_t>& payload,
                                       uint32_t checksum) {
    uint16_t size = static_cast<uint16_t>(payload.size());
    std::vector<uint8_t> pkt;
    pkt.reserve(8 + payload.size());
    pkt.push_back(0x00); // direction: request
    pkt.push_back(opcode);
    pkt.push_back(static_cast<uint8_t>(size & 0xFFu));
    pkt.push_back(static_cast<uint8_t>((size >> 8) & 0xFFu));
    pkt.push_back(static_cast<uint8_t>(checksum & 0xFFu));
    pkt.push_back(static_cast<uint8_t>((checksum >> 8) & 0xFFu));
    pkt.push_back(static_cast<uint8_t>((checksum >> 16) & 0xFFu));
    pkt.push_back(static_cast<uint8_t>((checksum >> 24) & 0xFFu));
    pkt.insert(pkt.end(), payload.begin(), payload.end());
    return pkt;
}

namespace {

void append_le32(std::vector<uint8_t>& out, uint32_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFFu));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFFu));
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFFu));
}

bool load_binary_file(const std::string& path, std::vector<uint8_t>& out,
                      std::string& error) {
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        error = "cannot open firmware binary: " + path;
        return false;
    }
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    if (out.empty()) {
        error = "firmware binary is empty: " + path;
        return false;
    }
    return true;
}

bool esp_send_cmd(SerialTransport& port, uint8_t opcode,
                  const std::vector<uint8_t>& payload, uint32_t checksum,
                  bool is_esp32, int timeout_ms, std::string& error) {
    auto pkt = esp_build_command(opcode, payload, checksum);
    auto frame = slip_encode(pkt);
    if (!port.write_bytes(frame.data(), frame.size())) {
        error = "failed writing ESP ROM command";
        return false;
    }

    const size_t status_len = is_esp32 ? 4 : 2;
    auto deadline = std::chrono::steady_clock::now() +
                    std::chrono::milliseconds(timeout_ms);
    while (true) {
        auto now = std::chrono::steady_clock::now();
        if (now >= deadline) {
            error = "timed out waiting for ESP ROM response";
            return false;
        }
        int remain = static_cast<int>(
            std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count());
        if (remain < 1) remain = 1;
        std::vector<uint8_t> resp;
        if (!esp_read_slip_frame(port, resp, remain, error)) return false;
        if (resp.size() < 8 || resp[0] != 0x01 || resp[1] != opcode) {
            // Skip stray log frames or stale replies from earlier retries.
            continue;
        }
        uint16_t size = static_cast<uint16_t>(resp[2] | (resp[3] << 8));
        if (resp.size() < 8 + static_cast<size_t>(size) || size < status_len) {
            error = "ESP ROM response too short";
            return false;
        }
        uint8_t status = resp[8 + size - status_len];
        uint8_t err_code = resp[8 + size - status_len + 1];
        if (status != 0) {
            error = "ESP ROM command 0x" +
                    std::to_string(static_cast<unsigned>(opcode)) +
                    " failed (status=" + std::to_string(status) +
                    ", error=" + std::to_string(err_code) + ")";
            return false;
        }
        return true;
    }
}

void esp_pulse_bootloader(SerialTransport& port) {
    // Classic NodeMCU/CH340/CP2102 auto-reset into ROM download mode.
    port.set_dtr_rts(false, true);  // IO0=HIGH, EN=LOW (reset)
    sleep_ms(100);
    port.set_dtr_rts(true, false);  // IO0=LOW, EN=HIGH (boot into ROM loader)
    sleep_ms(50);
    port.set_dtr_rts(false, false);
    port.flush();
    drain_input(port);
}

void esp_pulse_hard_reset(SerialTransport& port) {
    port.set_dtr_rts(false, true);
    sleep_ms(100);
    port.set_dtr_rts(false, false);
}

} // namespace

bool esp_read_slip_frame(SerialTransport& port, std::vector<uint8_t>& payload,
                         int timeout_ms, std::string& error) {
    payload.clear();
    auto deadline = std::chrono::steady_clock::now() +
                    std::chrono::milliseconds(timeout_ms);
    bool in_frame = false;
    bool escaped = false;
    uint8_t b = 0;

    while (true) {
        auto now = std::chrono::steady_clock::now();
        if (now >= deadline) {
            error = "timed out reading SLIP frame";
            return false;
        }
        int remain = static_cast<int>(
            std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count());
        if (remain < 1) remain = 1;
        if (port.read_bytes(&b, 1, remain) == 0) {
            if (std::chrono::steady_clock::now() >= deadline) {
                error = "timed out reading SLIP frame";
                return false;
            }
            continue;
        }
        if (b == SLIP_END) {
            if (in_frame && !payload.empty()) return true;
            in_frame = true;
            escaped = false;
            payload.clear();
            continue;
        }
        if (!in_frame) continue;
        if (escaped) {
            escaped = false;
            if (b == SLIP_ESC_END) payload.push_back(SLIP_END);
            else if (b == SLIP_ESC_ESC) payload.push_back(SLIP_ESC);
            else {
                error = "invalid SLIP escape byte from ESP ROM";
                return false;
            }
        } else if (b == SLIP_ESC) {
            escaped = true;
        } else {
            payload.push_back(b);
        }
    }
}

bool flash_esp_rom(SerialTransport& port,
                   const std::vector<EspSegment>& segments,
                   const EspFlashOptions& opts, std::string& error) {
    if (segments.empty()) {
        error = "no firmware segments to flash";
        return false;
    }
    if (opts.block_size == 0) {
        error = "invalid ESP ROM block size";
        return false;
    }

    if (opts.enter_bootloader) {
        esp_pulse_bootloader(port);
    }

    // 1. Sync with ROM bootloader (0x07 0x07 0x12 0x20 + 32x 0x55).
    std::vector<uint8_t> sync_payload = {0x07, 0x07, 0x12, 0x20};
    sync_payload.insert(sync_payload.end(), 32, 0x55);
    bool synced = false;
    for (int i = 0; i < std::max(1, opts.sync_retries); ++i) {
        std::string sync_err;
        if (esp_send_cmd(port, ESP_SYNC, sync_payload, 0, opts.is_esp32,
                         std::min(opts.timeout_ms, 300), sync_err)) {
            synced = true;
            drain_input(port);
            break;
        }
        sleep_ms(50);
    }
    if (!synced) {
        error = "ESP ROM bootloader sync failed (hold BOOT/FLASH button or check port)";
        return false;
    }

    // 2. ESP32 ROM requires SPI_ATTACH before flash commands.
    if (opts.is_esp32) {
        std::vector<uint8_t> spi_payload(8, 0);
        if (!esp_send_cmd(port, ESP_SPI_ATTACH, spi_payload, 0, true,
                          opts.timeout_ms, error)) {
            return false;
        }
    }

    size_t total_bytes = 0;
    for (const auto& s : segments) total_bytes += s.data.size();
    size_t done_bytes = 0;

    // 3. Flash each segment: FLASH_BEGIN -> FLASH_DATA blocks.
    for (size_t si = 0; si < segments.size(); ++si) {
        const auto& seg = segments[si];
        if (seg.data.empty()) continue;

        uint32_t num_blocks = static_cast<uint32_t>(
            (seg.data.size() + opts.block_size - 1) / opts.block_size);
        uint32_t erase_size = static_cast<uint32_t>(
            ((seg.data.size() + 0xFFFu) / 0x1000u) * 0x1000u);

        std::vector<uint8_t> begin_payload;
        begin_payload.reserve(16);
        append_le32(begin_payload, erase_size);
        append_le32(begin_payload, num_blocks);
        append_le32(begin_payload, opts.block_size);
        append_le32(begin_payload, seg.offset);
        if (!esp_send_cmd(port, ESP_FLASH_BEGIN, begin_payload, 0, opts.is_esp32,
                          std::max(opts.timeout_ms, 5000), error)) {
            return false;
        }

        for (uint32_t seq = 0; seq < num_blocks; ++seq) {
            size_t start = static_cast<size_t>(seq) * opts.block_size;
            size_t copy_len = std::min<size_t>(opts.block_size, seg.data.size() - start);
            std::vector<uint8_t> block(opts.block_size, 0xFF);
            std::copy_n(seg.data.begin() + static_cast<ptrdiff_t>(start),
                        copy_len, block.begin());

            uint32_t chk = esp_checksum(block.data(), block.size());
            std::vector<uint8_t> data_payload;
            data_payload.reserve(16 + block.size());
            append_le32(data_payload, opts.block_size);
            append_le32(data_payload, seq);
            append_le32(data_payload, 0);
            append_le32(data_payload, 0);
            data_payload.insert(data_payload.end(), block.begin(), block.end());

            if (!esp_send_cmd(port, ESP_FLASH_DATA, data_payload, chk,
                              opts.is_esp32, opts.timeout_ms, error)) {
                return false;
            }
            done_bytes += copy_len;
            if (opts.on_progress) opts.on_progress(done_bytes, total_bytes);
        }
    }

    // 4. FLASH_END.
    // On ESP8266 ROM (without stub), sending reboot=0 after larger images can
    // return status=1, error=6 before the chip re-maps flash. When we follow
    // with an RTS hardware reset, always pass reboot=1 (stay in loader) and
    // let esp_pulse_hard_reset() cleanly boot the newly written image.
    std::vector<uint8_t> end_payload;
    uint32_t end_flag = (opts.hard_reset_after && !opts.is_esp32) ? 1u : (opts.hard_reset_after ? 0u : 1u);
    append_le32(end_payload, end_flag);
    std::string end_err;
    if (!esp_send_cmd(port, ESP_FLASH_END, end_payload, 0, opts.is_esp32,
                      opts.timeout_ms, end_err)) {
        if (!(!opts.is_esp32 && opts.hard_reset_after &&
              end_err.find("error=6") != std::string::npos)) {
            error = end_err;
            return false;
        }
    }

    if (opts.hard_reset_after) {
        esp_pulse_hard_reset(port);
    }
    return true;
}

bool flash_esp8266_native(const std::string& port_name, uint32_t baud_rate,
                          const std::string& bin_path,
                          const EspFlashOptions& opts_in, std::string& error) {
    EspSegment seg;
    seg.offset = 0x0;
    if (!load_binary_file(bin_path, seg.data, error)) return false;
    auto port = open_serial_port(port_name, baud_rate, error);
    if (!port) return false;
    EspFlashOptions opts = opts_in;
    opts.is_esp32 = false;
    return flash_esp_rom(*port, {seg}, opts, error);
}

bool flash_esp32_native(const std::string& port_name, uint32_t baud_rate,
                        const std::vector<std::pair<uint32_t, std::string>>& images,
                        const EspFlashOptions& opts_in, std::string& error) {
    std::vector<EspSegment> segments;
    segments.reserve(images.size());
    for (const auto& entry : images) {
        EspSegment seg;
        seg.offset = entry.first;
        if (!load_binary_file(entry.second, seg.data, error)) return false;
        segments.push_back(std::move(seg));
    }
    auto port = open_serial_port(port_name, baud_rate, error);
    if (!port) return false;
    EspFlashOptions opts = opts_in;
    opts.is_esp32 = true;
    return flash_esp_rom(*port, segments, opts, error);
}

} // namespace dolphin_flash

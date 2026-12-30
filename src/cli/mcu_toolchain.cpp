#include "mcu_toolchain.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <process.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace dolphin_mcu {

namespace {

std::string getenv_str(const char* name) {
    const char* v = std::getenv(name);
    return v ? std::string(v) : std::string();
}

fs::path home_dir() {
    std::string h = getenv_str("HOME");
    if (h.empty()) h = getenv_str("USERPROFILE");
    if (h.empty()) h = ".";
    return fs::path(h);
}

std::string exe_name(const std::string& base) {
#ifdef _WIN32
    return base + ".exe";
#else
    return base;
#endif
}

bool file_exists(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}

bool dir_exists(const fs::path& p) {
    std::error_code ec;
    return fs::is_directory(p, ec);
}

bool version_greater(const std::string& a, const std::string& b) {
    auto chunks = [](const std::string& s) {
        std::vector<long long> out;
        long long cur = 0;
        bool in_num = false;
        for (char c : s) {
            if (std::isdigit(static_cast<unsigned char>(c))) {
                cur = cur * 10 + (c - '0');
                in_num = true;
            } else if (in_num) {
                out.push_back(cur);
                cur = 0;
                in_num = false;
            }
        }
        if (in_num) out.push_back(cur);
        return out;
    };
    auto va = chunks(a);
    auto vb = chunks(b);
    size_t n = std::max(va.size(), vb.size());
    for (size_t i = 0; i < n; ++i) {
        long long x = i < va.size() ? va[i] : 0;
        long long y = i < vb.size() ? vb[i] : 0;
        if (x != y) return x > y;
    }
    return a > b;
}

fs::path latest_subdir(const fs::path& parent) {
    std::error_code ec;
    if (!fs::is_directory(parent, ec)) return {};
    fs::path best;
    std::string best_name;
    for (const auto& entry : fs::directory_iterator(parent, ec)) {
        if (ec) break;
        if (!entry.is_directory(ec)) continue;
        std::string name = entry.path().filename().string();
        if (best.empty() || version_greater(name, best_name)) {
            best = entry.path();
            best_name = name;
        }
    }
    return best;
}

bool looks_like_platform_root(const fs::path& dir) {
    return file_exists(dir / "platform.txt") && dir_exists(dir / "cores");
}

std::string platform_root_in(const fs::path& base) {
    if (looks_like_platform_root(base)) return base.string();
    if (looks_like_platform_root(base / "platform")) return (base / "platform").string();
    std::error_code ec;
    if (!fs::is_directory(base, ec)) return "";
    // Up to two levels of nesting covers archives extracted with their
    // top-level directory intact (e.g. platform/ArduinoCore-avr-1.8.8/cores).
    for (const auto& entry : fs::directory_iterator(base, ec)) {
        if (ec) break;
        if (!entry.is_directory(ec)) continue;
        if (looks_like_platform_root(entry.path())) return entry.path().string();
        std::error_code ec2;
        for (const auto& nested : fs::directory_iterator(entry.path(), ec2)) {
            if (ec2) break;
            if (nested.is_directory(ec2) && looks_like_platform_root(nested.path()))
                return nested.path().string();
        }
    }
    return "";
}

std::vector<std::string> arduino15_roots() {
    std::vector<std::string> roots;
    auto add = [&](const std::string& p) {
        if (p.empty()) return;
        fs::path path(p);
        std::error_code ec;
        if (!fs::exists(path, ec)) return;
        std::string norm = path.string();
        if (std::find(roots.begin(), roots.end(), norm) == roots.end())
            roots.push_back(norm);
    };

    add(getenv_str("DOLPHIN_ARDUINO15"));
#ifdef _WIN32
    std::string local = getenv_str("LOCALAPPDATA");
    if (!local.empty()) add(local + "\\Arduino15");
    std::string user = getenv_str("USERPROFILE");
    if (!user.empty()) add(user + "\\AppData\\Local\\Arduino15");
    if (!user.empty()) add(user + "\\.arduino15");
#elif defined(__APPLE__)
    add((home_dir() / "Library" / "Arduino15").string());
    add((home_dir() / ".arduino15").string());
#else
    add((home_dir() / ".arduino15").string());
    std::string xdg = getenv_str("XDG_DATA_HOME");
    if (!xdg.empty()) add((fs::path(xdg) / "arduino15").string());
    add((home_dir() / ".local" / "share" / "arduino15").string());
#endif
    return roots;
}

fs::path dolphin_toolchains_root() {
    std::string dir = getenv_str("DOLPHIN_TOOLCHAIN_DIR");
    if (!dir.empty()) return fs::path(dir);
    std::string home = getenv_str("DOLPHIN_HOME");
    if (!home.empty()) return fs::path(home) / "toolchains";
    return home_dir() / ".dolphin" / "toolchains";
}

std::string find_tree_executable(const fs::path& root, const std::string& filename) {
    std::error_code ec;
    if (!fs::is_directory(root, ec)) return "";
    std::vector<std::string> matches;
    for (auto it = fs::recursive_directory_iterator(
             root, fs::directory_options::skip_permission_denied, ec);
         !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        const auto& p = it->path();
        if (p.filename().string() == filename && file_exists(p)) {
            matches.push_back(p.string());
        }
    }
    if (matches.empty()) return "";
    std::sort(matches.begin(), matches.end());
    return matches.back();
}

std::string find_compiler_in_arduino15(const std::string& vendor,
                                       const std::string& prefix) {
    const std::string gpp_name = exe_name(prefix + "-g++");
    std::string best;
    std::string best_ver;
    for (const auto& d15_str : arduino15_roots()) {
        fs::path tools = fs::path(d15_str) / "packages" / vendor / "tools";
        std::error_code ec;
        if (!fs::is_directory(tools, ec)) continue;
        for (const auto& tool_entry : fs::directory_iterator(tools, ec)) {
            if (ec) break;
            if (!tool_entry.is_directory(ec)) continue;
            for (const auto& ver_entry : fs::directory_iterator(tool_entry.path(), ec)) {
                if (ec) break;
                if (!ver_entry.is_directory(ec)) continue;
                fs::path candidate = ver_entry.path() / "bin" / gpp_name;
                if (file_exists(candidate)) {
                    std::string ver = ver_entry.path().filename().string();
                    if (best.empty() || version_greater(ver, best_ver)) {
                        best = candidate.string();
                        best_ver = ver;
                    }
                }
            }
        }
        if (!best.empty()) break;
    }
    return best;
}

std::string sibling_tool(const std::string& compiler_cpp, const std::string& tool_suffix) {
    if (compiler_cpp.empty()) return "";
    fs::path p(compiler_cpp);
    fs::path dir = p.parent_path();
    std::string fname = p.filename().string();
    std::string ext;
    if (fname.size() > 4 && fname.substr(fname.size() - 4) == ".exe") {
        ext = ".exe";
        fname = fname.substr(0, fname.size() - 4);
    }
    // Strip trailing "g++" from e.g. "avr-g++" -> "avr-".
    std::string prefix = fname;
    if (prefix.size() >= 3 && prefix.substr(prefix.size() - 3) == "g++")
        prefix = prefix.substr(0, prefix.size() - 3);
    fs::path candidate = dir / (prefix + tool_suffix + ext);
    if (file_exists(candidate)) return candidate.string();
    return "";
}

std::string find_avrdude_for_family(const std::string& family_dir,
                                    std::string& conf_out) {
    std::string exe = exe_name("avrdude");
    // 1. Dolphin-managed toolchain layout.
    if (!family_dir.empty()) {
        fs::path managed = fs::path(family_dir) / "avrdude";
        std::vector<fs::path> candidates = {
            managed / "bin" / exe,
            managed / exe,
        };
        std::error_code ec;
        if (fs::is_directory(managed, ec)) {
            fs::path newest = latest_subdir(managed);
            if (!newest.empty()) {
                candidates.push_back(newest / "bin" / exe);
            }
        }
        for (const auto& c : candidates) {
            if (file_exists(c)) {
                fs::path conf = c.parent_path().parent_path() / "etc" / "avrdude.conf";
                if (file_exists(conf)) conf_out = conf.string();
                else if (file_exists(c.parent_path().parent_path() / "avrdude.conf"))
                    conf_out = (c.parent_path().parent_path() / "avrdude.conf").string();
                return c.string();
            }
        }
        std::string tree = find_tree_executable(fs::path(family_dir), exe);
        if (!tree.empty()) {
            fs::path base = fs::path(tree).parent_path().parent_path();
            if (file_exists(base / "etc" / "avrdude.conf"))
                conf_out = (base / "etc" / "avrdude.conf").string();
            else if (file_exists(base / "avrdude.conf"))
                conf_out = (base / "avrdude.conf").string();
            return tree;
        }
    }
    // 2. Arduino15 packages/arduino/tools/avrdude/<ver>/bin/avrdude
    for (const auto& d15_str : arduino15_roots()) {
        fs::path tools = fs::path(d15_str) / "packages" / "arduino" / "tools" / "avrdude";
        fs::path newest = latest_subdir(tools);
        if (newest.empty()) continue;
        fs::path candidate = newest / "bin" / exe;
        if (file_exists(candidate)) {
            fs::path conf = newest / "etc" / "avrdude.conf";
            if (file_exists(conf)) conf_out = conf.string();
            return candidate.string();
        }
    }
    // 3. PATH
    std::string in_path = find_on_path("avrdude");
    return in_path;
}

std::string find_python_for_esp8266(const std::string& family_dir) {
    std::string py_exe = exe_name("python3");
    if (!family_dir.empty()) {
        fs::path managed = fs::path(family_dir) / "python3";
        if (file_exists(managed / py_exe)) return (managed / py_exe).string();
        fs::path newest = latest_subdir(managed);
        if (!newest.empty() && file_exists(newest / py_exe))
            return (newest / py_exe).string();
        if (!newest.empty() && file_exists(newest / "bin" / py_exe))
            return (newest / "bin" / py_exe).string();
        std::string tree = find_tree_executable(managed, py_exe);
        if (!tree.empty()) return tree;
    }
    for (const auto& d15_str : arduino15_roots()) {
        fs::path tools = fs::path(d15_str) / "packages" / "esp8266" / "tools" / "python3";
        fs::path newest = latest_subdir(tools);
        if (newest.empty()) continue;
        if (file_exists(newest / py_exe)) return (newest / py_exe).string();
        if (file_exists(newest / "bin" / py_exe)) return (newest / "bin" / py_exe).string();
    }
    std::string in_path = find_on_path("python3");
    if (!in_path.empty()) return in_path;
    return find_on_path("python");
}

std::string find_esptool_for_esp32(const std::string& family_dir) {
    std::string exe = exe_name("esptool");
    if (!family_dir.empty()) {
        fs::path managed = fs::path(family_dir) / "esptool";
        if (file_exists(managed / exe)) return (managed / exe).string();
        if (file_exists(managed / "bin" / exe)) return (managed / "bin" / exe).string();
        fs::path newest = latest_subdir(managed);
        if (!newest.empty() && file_exists(newest / exe))
            return (newest / exe).string();
        std::string tree = find_tree_executable(managed, exe);
        if (!tree.empty()) return tree;
    }
    for (const auto& d15_str : arduino15_roots()) {
        fs::path tools = fs::path(d15_str) / "packages" / "esp32" / "tools" / "esptool_py";
        fs::path newest = latest_subdir(tools);
        if (newest.empty()) continue;
        if (file_exists(newest / exe)) return (newest / exe).string();
        if (file_exists(newest / "bin" / exe)) return (newest / "bin" / exe).string();
    }
    std::string in_path = find_on_path("esptool");
    if (!in_path.empty()) return in_path;
    return find_on_path("esptool.py");
}

std::string find_esp32_sdk(const std::string& family_dir, const std::string& mcu) {
    auto looks_like_sdk = [](const fs::path& d) {
        return file_exists(d / "flags" / "defines") &&
               file_exists(d / "flags" / "ld_libs") &&
               dir_exists(d / "include");
    };
    if (!family_dir.empty()) {
        fs::path s1 = fs::path(family_dir) / "sdk";
        if (looks_like_sdk(s1)) return s1.string();
        if (looks_like_sdk(s1 / mcu)) return (s1 / mcu).string();
        fs::path nested = latest_subdir(s1);
        if (!nested.empty()) {
            if (looks_like_sdk(nested)) return nested.string();
            if (looks_like_sdk(nested / mcu)) return (nested / mcu).string();
        }
    }
    std::string libs_pkg = mcu + "-libs";
    for (const auto& d15_str : arduino15_roots()) {
        fs::path tools = fs::path(d15_str) / "packages" / "esp32" / "tools";
        fs::path newest_chip = latest_subdir(tools / libs_pkg);
        if (!newest_chip.empty() && looks_like_sdk(newest_chip))
            return newest_chip.string();
        fs::path newest_legacy = latest_subdir(tools / "esp32-arduino-libs");
        if (!newest_legacy.empty() && looks_like_sdk(newest_legacy / mcu))
            return (newest_legacy / mcu).string();
    }
    return "";
}

struct TempBuildGuard {
    fs::path path;
    explicit TempBuildGuard(fs::path p) : path(std::move(p)) {}
    ~TempBuildGuard() {
        if (!path.empty()) {
            std::error_code ec;
            fs::remove_all(path, ec);
        }
    }
};

} // namespace

const std::vector<BoardSpec>& all_boards() {
    static const std::vector<BoardSpec> boards = {
        {"uno", "Arduino Uno (ATmega328P)", Family::AVR, "avr",
         "arduino:avr:uno", "atmega328p", "16000000L", "standard", "arduino",
         "AVR", "AVR_UNO", "arduino", "115200", "avrdude", "avr"},
        {"nano", "Arduino Nano (ATmega328P)", Family::AVR, "avr",
         "arduino:avr:nano", "atmega328p", "16000000L", "eightanaloginputs", "arduino",
         "AVR", "AVR_NANO", "arduino", "115200", "avrdude", "avr"},
        {"mega", "Arduino Mega 2560 (ATmega2560)", Family::AVR, "avr",
         "arduino:avr:mega", "atmega2560", "16000000L", "mega", "arduino",
         "AVR", "AVR_MEGA2560", "wiring", "115200", "avrdude", "avr"},
        {"esp32", "ESP32 Dev Module", Family::ESP32, "esp32",
         "esp32:esp32:esp32", "esp32", "240000000L", "esp32", "esp32",
         "ESP32", "ESP32_DEV", "serial", "921600", "esptool",
         "xtensa-esp32-elf"},
        {"esp8266", "NodeMCU 1.0 (ESP-12E)", Family::ESP8266, "esp8266",
         "esp8266:esp8266:nodemcuv2", "esp8266", "80000000L", "nodemcu", "esp8266",
         "ESP8266", "ESP8266_NODEMCU_ESP12E", "esp", "115200", "esptool",
         "xtensa-lx106-elf"},
        {"stm32", "STM32 (ARM Cortex-M, GenF1)", Family::STM32, "stm32",
         "STMicroelectronics:stm32:GenF1", "stm32f103c8", "72000000L",
         "Generic_F103C8", "arduino", "STM32", "STM32F1", "serial", "115200",
         "dfu-util", "arm-none-eabi"},
        {"8051", "Intel 8051 (AT89C51/AT89S52)", Family::SDCC, "sdcc",
         "sdcc:mcs51", "mcs51", "12000000L", "", "", "MCS51", "MCS51",
         "", "", "sdcc", "sdcc"},
        {"sdcc", "Intel 8051 / PIC (SDCC)", Family::SDCC, "sdcc",
         "sdcc:mcs51", "mcs51", "12000000L", "", "", "MCS51", "MCS51",
         "", "", "sdcc", "sdcc"},
        {"pic", "Microchip PIC16 (SDCC)", Family::SDCC, "sdcc",
         "sdcc:pic16", "pic16", "20000000L", "", "", "PIC16", "PIC16",
         "", "", "sdcc", "sdcc"},
    };
    return boards;
}

const BoardSpec* find_board(const std::string& id_in) {
    std::string id = id_in;
    std::transform(id.begin(), id.end(), id.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    // Friendly aliases kept from the old toolchain registry.
    if (id == "avr") id = "uno";
    if (id == "arm") id = "stm32";
    if (id == "nodemcu") id = "esp8266";
    for (const auto& b : all_boards()) {
        if (b.id == id) return &b;
    }
    return nullptr;
}

std::vector<std::string> board_ids() {
    std::vector<std::string> ids;
    for (const auto& b : all_boards()) ids.push_back(b.id);
    return ids;
}

std::vector<std::string> family_names() {
    std::vector<std::string> names;
    for (const auto& b : all_boards()) {
        if (std::find(names.begin(), names.end(), b.family_name) == names.end())
            names.push_back(b.family_name);
    }
    return names;
}

std::string format_command(const std::vector<std::string>& args) {
    std::ostringstream ss;
    for (size_t i = 0; i < args.size(); ++i) {
        if (i) ss << ' ';
        const std::string& a = args[i];
        bool needs_quote = a.find(' ') != std::string::npos || a.find('"') != std::string::npos;
        if (needs_quote) {
            ss << '"';
            for (char c : a) {
                if (c == '"') ss << '\\';
                ss << c;
            }
            ss << '"';
        } else {
            ss << a;
        }
    }
    return ss.str();
}

std::string find_on_path(const std::string& name) {
    std::string path_env = getenv_str("PATH");
    char sep = ':';
#ifdef _WIN32
    sep = ';';
#endif
    std::string exe = name;
#ifdef _WIN32
    if (exe.size() < 4 || exe.substr(exe.size() - 4) != ".exe") exe += ".exe";
#endif
    size_t start = 0;
    while (start <= path_env.size()) {
        size_t end = path_env.find(sep, start);
        std::string dir = (end == std::string::npos)
            ? path_env.substr(start)
            : path_env.substr(start, end - start);
        if (!dir.empty()) {
            fs::path candidate = fs::path(dir) / exe;
            if (file_exists(candidate)) return candidate.string();
        }
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return "";
}

int run_process(const std::vector<std::string>& args, bool verbose) {
    if (args.empty()) return 1;
    if (verbose) {
        std::cout << "  exec: " << format_command(args) << "\n";
    }
    std::vector<const char*> argv;
    argv.reserve(args.size() + 1);
    for (const auto& a : args) argv.push_back(a.c_str());
    argv.push_back(nullptr);

#ifdef _WIN32
    intptr_t rc;
    bool has_sep = args[0].find('/') != std::string::npos ||
                   args[0].find('\\') != std::string::npos;
    if (has_sep) rc = _spawnv(_P_WAIT, args[0].c_str(), argv.data());
    else rc = _spawnvp(_P_WAIT, args[0].c_str(), argv.data());
    if (rc == -1) {
        std::cerr << "error: cannot execute '" << args[0] << "'\n";
        return 127;
    }
    return static_cast<int>(rc);
#else
    pid_t pid = fork();
    if (pid < 0) {
        std::cerr << "error: cannot fork to execute '" << args[0] << "'\n";
        return 127;
    }
    if (pid == 0) {
        std::vector<char*> raw_argv;
        raw_argv.reserve(args.size() + 1);
        for (const auto& a : args) raw_argv.push_back(const_cast<char*>(a.c_str()));
        raw_argv.push_back(nullptr);
        execvp(args[0].c_str(), raw_argv.data());
        _exit(127);
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) return 1;
    }
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
    return 1;
#endif
}

ToolchainLocation discover_toolchain(const BoardSpec& board) {
    ToolchainLocation tc;
    tc.family = board.family;
    if (board.family == Family::SDCC || board.compiler_prefix == "sdcc") {
        tc.error_hint = "SDCC boards use the sdcc compiler directly (install with 'dolphin toolchain install sdcc').";
        return tc;
    }

    const std::string family_dir =
        (dolphin_toolchains_root() / board.family_name).string();

    // 1. Dolphin-managed toolchain (preferred).
    std::string platform_root = platform_root_in(fs::path(family_dir));
    std::string source;
    if (!platform_root.empty()) source = "dolphin";

    // 2. Arduino15 packages installed by the Arduino IDE/CLI (we only read
    //    their layout; arduino-cli itself is never executed).
    std::string vendor;
    if (board.family == Family::AVR) vendor = "arduino";
    else if (board.family == Family::ESP8266) vendor = "esp8266";
    else if (board.family == Family::ESP32) vendor = "esp32";
    else if (board.family == Family::STM32) vendor = "STMicroelectronics";

    if (platform_root.empty()) {
        for (const auto& d15 : arduino15_roots()) {
            fs::path plat_parent = fs::path(d15) / "packages" / vendor / "hardware" /
                                   board.arch;
            std::error_code ec;
            if (!fs::is_directory(plat_parent, ec)) continue;
            std::vector<fs::path> versions;
            for (const auto& e : fs::directory_iterator(plat_parent, ec)) {
                if (ec) break;
                if (e.is_directory(ec) && looks_like_platform_root(e.path()))
                    versions.push_back(e.path());
            }
            std::sort(versions.begin(), versions.end(),
                      [](const fs::path& a, const fs::path& b) {
                          return version_greater(a.filename().string(),
                                                 b.filename().string());
                      });
            if (!versions.empty()) {
                platform_root = versions.front().string();
                source = "arduino15";
                break;
            }
        }
    }

    if (!platform_root.empty()) {
        tc.root = platform_root;
        fs::path root(platform_root);
        fs::path core = root / "cores" / board.core_name;
        if (!dir_exists(core)) {
            // Fallback: use the first available core directory.
            std::error_code ec;
            fs::path cores = root / "cores";
            if (fs::is_directory(cores, ec)) {
                for (const auto& e : fs::directory_iterator(cores, ec)) {
                    if (e.is_directory(ec)) { core = e.path(); break; }
                }
            }
        }
        if (dir_exists(core)) tc.core_dir = core.string();
        if (!board.variant.empty()) {
            fs::path variant = root / "variants" / board.variant;
            if (dir_exists(variant)) tc.variant_dir = variant.string();
        }
        tc.source = source;
    }

    // Compiler search: Dolphin-managed -> Arduino15 -> PATH.
    std::string compiler;
    if (dir_exists(family_dir)) {
        fs::path direct = fs::path(family_dir) / "compiler" / "bin" /
                          exe_name(board.compiler_prefix + "-g++");
        if (file_exists(direct)) compiler = direct.string();
        if (compiler.empty()) {
            compiler = find_tree_executable(fs::path(family_dir),
                                            exe_name(board.compiler_prefix + "-g++"));
        }
    }
    if (compiler.empty()) {
        compiler = find_compiler_in_arduino15(vendor, board.compiler_prefix);
    }
    if (compiler.empty()) {
        compiler = find_on_path(board.compiler_prefix + "-g++");
    }
    if (!compiler.empty()) {
        tc.compiler_cpp = compiler;
        tc.bin_dir = fs::path(compiler).parent_path().string();
        tc.compiler_c = sibling_tool(compiler, "gcc");
        tc.objcopy = sibling_tool(compiler, "objcopy");
        tc.compiler_ar = sibling_tool(compiler, "gcc-ar");
        if (tc.compiler_ar.empty()) tc.compiler_ar = sibling_tool(compiler, "ar");
    }

    if (board.family == Family::AVR) {
        std::string conf;
        tc.uploader = find_avrdude_for_family(family_dir, conf);
        tc.uploader_config = conf;
    } else if (board.family == Family::ESP8266) {
        if (!tc.root.empty()) {
            fs::path sdk = fs::path(tc.root) / "tools" / "sdk";
            if (dir_exists(sdk)) tc.sdk_dir = sdk.string();
            fs::path up = fs::path(tc.root) / "tools" / "upload.py";
            if (file_exists(up)) tc.uploader = up.string();
        }
        tc.python_bin = find_python_for_esp8266(family_dir);
    } else if (board.family == Family::ESP32) {
        tc.sdk_dir = find_esp32_sdk(family_dir, board.mcu);
        tc.uploader = find_esptool_for_esp32(family_dir);
    }

    tc.found = !tc.root.empty() && !tc.core_dir.empty() && !tc.compiler_cpp.empty();
    if (!tc.found) {
        std::ostringstream ss;
        ss << "No usable " << board.family_name << " toolchain found.";
        if (tc.root.empty()) ss << " Missing board core (platform.txt/cores).";
        if (tc.compiler_cpp.empty())
            ss << " Missing compiler '" << board.compiler_prefix << "-g++'.";
        ss << " Run 'dolphin toolchain install " << board.family_name << "', or "
           << "install the Arduino core for this board.";
        tc.error_hint = ss.str();
    }
    return tc;
}

namespace {

std::string to_lower_ascii(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string trim_spaces(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

struct PreprocCond {
    bool parent_active = true;
    bool self_active = true;
    bool any_taken = false;
    bool is_platform = false;
};

// Returns -1 if not a recognized platform guard, 0 if inactive, 1 if active.
int eval_platform_guard(const std::string& expr, Family family) {
    bool has_avr = expr.find("__AVR__") != std::string::npos;
    bool has_8266 = expr.find("ESP8266") != std::string::npos;
    bool has_32 = expr.find("ESP32") != std::string::npos;
    if (!has_avr && !has_8266 && !has_32) return -1;
    // Only evaluate simple checks / OR combinations of platform macros.
    if (expr.find("&&") != std::string::npos || expr.find('!') != std::string::npos)
        return -1;
    bool match = false;
    if (has_avr && family == Family::AVR) match = true;
    if (has_8266 && family == Family::ESP8266) match = true;
    if (has_32 && family == Family::ESP32) match = true;
    return match ? 1 : 0;
}

void collect_library_includes(const fs::path& file, Family family,
                              std::set<std::string>& out) {
    std::ifstream f(file);
    if (!f) return;
    std::vector<PreprocCond> stack;
    auto is_active = [&]() {
        return stack.empty() || (stack.back().parent_active && stack.back().self_active);
    };
    std::string line;
    while (std::getline(f, line)) {
        size_t pos = line.find_first_not_of(" \t");
        if (pos == std::string::npos || line[pos] != '#') continue;
        size_t i = pos + 1;
        while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
        size_t kw_end = i;
        while (kw_end < line.size() && std::isalpha(static_cast<unsigned char>(line[kw_end])))
            ++kw_end;
        std::string kw = line.substr(i, kw_end - i);
        std::string rest = trim_spaces(line.substr(kw_end));

        if (kw == "ifdef" || kw == "if") {
            bool parent = is_active();
            int ev = eval_platform_guard(rest, family);
            if (ev >= 0) {
                bool act = (ev == 1);
                stack.push_back({parent, act, act, true});
            } else {
                stack.push_back({parent, true, true, false});
            }
            continue;
        }
        if (kw == "ifndef") {
            bool parent = is_active();
            int ev = eval_platform_guard(rest, family);
            if (ev >= 0) {
                bool act = (ev == 0);
                stack.push_back({parent, act, act, true});
            } else {
                stack.push_back({parent, true, true, false});
            }
            continue;
        }
        if (kw == "elif" && !stack.empty()) {
            PreprocCond& top = stack.back();
            if (top.is_platform) {
                if (top.any_taken) {
                    top.self_active = false;
                } else {
                    int ev = eval_platform_guard(rest, family);
                    bool act = (ev != 0);
                    top.self_active = act;
                    if (act) top.any_taken = true;
                }
            } else {
                top.self_active = true;
            }
            continue;
        }
        if (kw == "else" && !stack.empty()) {
            PreprocCond& top = stack.back();
            if (top.is_platform) {
                top.self_active = !top.any_taken;
                top.any_taken = true;
            } else {
                top.self_active = true;
            }
            continue;
        }
        if (kw == "endif" && !stack.empty()) {
            stack.pop_back();
            continue;
        }
        if (kw != "include" || !is_active()) continue;
        if (rest.empty()) continue;
        char open = rest[0];
        if (open != '<' && open != '"') continue;
        char close = (open == '<') ? '>' : '"';
        size_t end = rest.find(close, 1);
        if (end == std::string::npos) continue;
        std::string header = trim_spaces(rest.substr(1, end - 1));
        if (!header.empty()) out.insert(header);
    }
}

void add_library_root(std::vector<fs::path>& roots, const fs::path& p) {
    if (p.empty()) return;
    std::error_code ec;
    if (!fs::is_directory(p, ec)) return;
    fs::path norm = fs::weakly_canonical(p, ec);
    if (ec) norm = p;
    for (const auto& existing : roots) {
        std::error_code ec2;
        fs::path e = fs::weakly_canonical(existing, ec2);
        if (ec2) e = existing;
        if (e == norm) return;
    }
    roots.push_back(p);
}

void add_path_list_roots(std::vector<fs::path>& roots, const char* env_name) {
    std::string raw = getenv_str(env_name);
    if (raw.empty()) return;
#ifdef _WIN32
    char sep = ';';
#else
    char sep = ':';
#endif
    size_t start = 0;
    while (start <= raw.size()) {
        size_t end = raw.find(sep, start);
        std::string item = (end == std::string::npos)
            ? raw.substr(start) : raw.substr(start, end - start);
        if (!item.empty()) add_library_root(roots, fs::path(item));
        if (end == std::string::npos) break;
        start = end + 1;
    }
}

// Directories that may contain Arduino libraries. Order matters: project and
// user libraries are preferred over platform-bundled libraries.
std::vector<fs::path> arduino_library_roots(const ToolchainLocation& tc,
                                            const fs::path& sketch_dir) {
    std::vector<fs::path> roots;
    add_library_root(roots, sketch_dir / "libraries");
    add_library_root(roots, fs::current_path() / "libraries");
    // `dolphin lib install` writes into the standard Arduino user libraries
    // directory by default; DOLPHIN_LIBRARY_DIR overrides it.
    add_library_root(roots, fs::path(getenv_str("DOLPHIN_LIBRARY_DIR")));
    add_path_list_roots(roots, "DOLPHIN_ARDUINO_LIBS");
    add_path_list_roots(roots, "DOLPHIN_LIBRARIES");

    std::string user = getenv_str("USERPROFILE");
    if (user.empty()) user = getenv_str("HOME");
#ifdef _WIN32
    if (!user.empty()) {
        add_library_root(roots, fs::path(user) / "Documents" / "Arduino" / "libraries");
        add_library_root(roots, fs::path(user) / "Arduino" / "libraries");
    }
    std::string local = getenv_str("LOCALAPPDATA");
    if (!local.empty())
        add_library_root(roots, fs::path(local) / "Arduino15" / "libraries");
#elif defined(__APPLE__)
    if (!user.empty()) {
        add_library_root(roots, fs::path(user) / "Documents" / "Arduino" / "libraries");
        add_library_root(roots, fs::path(user) / "Library" / "Arduino15" / "libraries");
    }
#else
    if (!user.empty()) {
        add_library_root(roots, fs::path(user) / "Arduino" / "libraries");
        add_library_root(roots, fs::path(user) / ".arduino15" / "libraries");
        add_library_root(roots, fs::path(user) / ".local" / "share" / "arduino15" / "libraries");
    }
#endif

    // Dolphin-managed libraries (e.g. ~/.dolphin/libraries).
    add_library_root(roots, dolphin_toolchains_root().parent_path() / "libraries");
    for (const auto& d15 : arduino15_roots()) {
        add_library_root(roots, fs::path(d15) / "libraries");
    }
    // Libraries bundled with the board core (Wire, SPI, EEPROM, ...).
    if (!tc.root.empty()) add_library_root(roots, fs::path(tc.root) / "libraries");
    return roots;
}

void collect_library_sources(const fs::path& root, const fs::path& include_dir,
                             std::vector<fs::path>& out) {
    std::error_code ec;
    const fs::path scan = (include_dir.empty() ? root : include_dir);
    if (!fs::is_directory(scan, ec)) return;
    static const std::set<std::string> skip_dirs = {
        "examples", "extras", "docs", "doc", "tests", "test", "tools", "keywords"
    };
    for (auto it = fs::recursive_directory_iterator(
             scan, fs::directory_options::skip_permission_denied, ec);
         !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (it->is_directory(ec)) {
            if (skip_dirs.count(to_lower_ascii(it->path().filename().string()))) {
                it.disable_recursion_pending();
            }
            continue;
        }
        if (!it->is_regular_file(ec)) continue;
        std::string ext = it->path().extension().string();
        if (ext == ".c" || ext == ".cpp" || ext == ".S") out.push_back(it->path());
    }
}

struct LibraryResolution {
    std::vector<std::string> include_dirs;
    std::vector<fs::path> sources;
    std::vector<std::string> names;
};

std::vector<std::string> read_lib_architectures(const fs::path& lib_root) {
    std::vector<std::string> archs;
    fs::path props = lib_root / "library.properties";
    std::ifstream f(props);
    if (!f) return archs;
    std::string line;
    while (std::getline(f, line)) {
        std::string t = trim_spaces(line);
        if (t.rfind("architectures=", 0) != 0) continue;
        std::string val = t.substr(14);
        size_t start = 0;
        while (start <= val.size()) {
            size_t end = val.find(',', start);
            std::string item = to_lower_ascii(trim_spaces(
                end == std::string::npos ? val.substr(start) : val.substr(start, end - start)));
            if (!item.empty()) archs.push_back(item);
            if (end == std::string::npos) break;
            start = end + 1;
        }
        break;
    }
    return archs;
}

// Returns 2 for exact arch match, 1 for wildcard/unspecified, 0 for incompatible.
int lib_arch_score(const std::vector<std::string>& archs, Family family) {
    if (archs.empty()) return 1;
    std::string target;
    switch (family) {
        case Family::AVR: target = "avr"; break;
        case Family::ESP8266: target = "esp8266"; break;
        case Family::ESP32: target = "esp32"; break;
        case Family::STM32: target = "stm32"; break;
        default: return 1;
    }
    bool wildcard = false;
    for (const auto& a : archs) {
        if (a == target) return 2;
        if (a == "*") wildcard = true;
    }
    return wildcard ? 1 : 0;
}

LibraryResolution resolve_arduino_libraries(const fs::path& sketch_file,
                                            const fs::path& sketch_dir,
                                            const ToolchainLocation& tc) {
    LibraryResolution result;
    const std::vector<fs::path> roots = arduino_library_roots(tc, sketch_dir);

    struct Candidate {
        fs::path root;
        fs::path include_dir;
        int arch_score = 1;
    };
    std::vector<Candidate> candidates;
    for (const auto& r : roots) {
        std::error_code ec;
        for (const auto& entry : fs::directory_iterator(r, ec)) {
            if (ec) break;
            if (!entry.is_directory(ec)) continue;
            fs::path lib_root = entry.path();
            int score = lib_arch_score(read_lib_architectures(lib_root), tc.family);
            if (score == 0) continue; // incompatible architecture
            fs::path inc = lib_root;
            if (dir_exists(lib_root / "src")) inc = lib_root / "src";
            candidates.push_back({lib_root, inc, score});
        }
    }

    std::set<std::string> scanned_headers;
    std::vector<std::string> queue;
    auto enqueue_from = [&](const fs::path& file) {
        std::set<std::string> found;
        collect_library_includes(file, tc.family, found);
        for (const auto& h : found) {
            if (scanned_headers.insert(h).second) queue.push_back(h);
        }
    };

    enqueue_from(sketch_file);
    std::set<std::string> matched_roots;
    std::vector<fs::path> matched_inc_dirs;
    const fs::path core_dir(tc.core_dir);
    const fs::path variant_dir(tc.variant_dir);

    for (size_t qi = 0; qi < queue.size(); ++qi) {
        const std::string& header = queue[qi];
        std::string norm = header;
        std::replace(norm.begin(), norm.end(), '\\', '/');
        // Headers provided by the core, variant or sketch directory are
        // handled by normal compiler includes, not by library lookup.
        if (file_exists(core_dir / fs::path(norm))) continue;
        if (!tc.variant_dir.empty() && file_exists(variant_dir / fs::path(norm)))
            continue;
        fs::path local_hdr = sketch_dir / fs::path(norm);
        if (file_exists(local_hdr)) {
            // Recurse into local sketch headers (e.g. dolphin_hardware_runtime.hpp)
            // so Arduino libraries they include are resolved too.
            enqueue_from(local_hdr);
            continue;
        }

        // Prefer already-matched libraries before searching new ones so e.g.
        // ESP8266WiFi's `#include <WiFiClient.h>` never pulls in WiFi101.
        bool already_provided = false;
        for (const auto& inc : matched_inc_dirs) {
            if (file_exists(inc / fs::path(norm))) {
                already_provided = true;
                break;
            }
        }
        if (already_provided) continue;

        // Also prefer a candidate whose folder or primary header matches the
        // requested header stem, and exact-arch libraries over wildcard ones.
        std::string h_stem = to_lower_ascii(fs::path(norm).stem().string());
        int matched = -1;
        int best_rank = -1;
        for (size_t i = 0; i < candidates.size(); ++i) {
            if (!file_exists(candidates[i].include_dir / fs::path(norm))) continue;
            std::string lib_name = to_lower_ascii(candidates[i].root.filename().string());
            int name_bonus = (lib_name == h_stem) ? 4 : 0;
            int rank = name_bonus + candidates[i].arch_score;
            if (rank > best_rank) {
                best_rank = rank;
                matched = static_cast<int>(i);
            }
        }
        if (matched < 0) continue;

        const Candidate& cand = candidates[static_cast<size_t>(matched)];
        std::string root_key = cand.root.string();
        if (!matched_roots.insert(root_key).second) continue;

        matched_inc_dirs.push_back(cand.include_dir);
        result.include_dirs.push_back(cand.include_dir.string());
        result.names.push_back(cand.root.filename().string());
        std::vector<fs::path> lib_sources;
        collect_library_sources(cand.root, cand.include_dir, lib_sources);
        std::sort(lib_sources.begin(), lib_sources.end());
        for (const auto& s : lib_sources) {
            result.sources.push_back(s);
            enqueue_from(s);
        }
        // Header files may pull in other libraries (e.g. DHT_U.h ->
        // Adafruit_Sensor.h), so scan headers in the include directory too.
        std::error_code ec;
        if (fs::is_directory(cand.include_dir, ec)) {
            for (auto it = fs::recursive_directory_iterator(
                     cand.include_dir,
                     fs::directory_options::skip_permission_denied, ec);
                 !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
                if (!it->is_regular_file(ec)) continue;
                std::string ext = it->path().extension().string();
                if (ext == ".h" || ext == ".hpp") enqueue_from(it->path());
            }
        }
    }
    return result;
}

} // namespace

bool build_avr(const BoardSpec& board, const ToolchainLocation& tc,
               const std::string& sketch_source, const std::string& out_hex,
               std::string& error, bool verbose) {
    if (board.family != Family::AVR) {
        error = "direct build is currently implemented for AVR boards only";
        return false;
    }
    if (!tc.found || tc.root.empty() || tc.core_dir.empty() ||
        tc.compiler_cpp.empty() || tc.compiler_c.empty() || tc.objcopy.empty()) {
        error = tc.error_hint.empty() ? "AVR toolchain is incomplete" : tc.error_hint;
        return false;
    }
    if (!file_exists(sketch_source)) {
        error = "sketch source not found: " + sketch_source;
        return false;
    }

    auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    fs::path build_dir = fs::temp_directory_path() /
                         ("dolphin_avr_" + std::to_string(now) + "_" +
                          std::to_string(std::rand() % 10000));
    std::error_code ec;
    fs::create_directories(build_dir, ec);
    if (ec) {
        error = "cannot create temporary build directory: " + build_dir.string();
        return false;
    }
    TempBuildGuard guard(build_dir);

    const fs::path core_dir(tc.core_dir);
    const fs::path variant_dir(tc.variant_dir);
    const fs::path sketch_dir = fs::path(sketch_source).parent_path();

    LibraryResolution libraries =
        resolve_arduino_libraries(fs::path(sketch_source), sketch_dir, tc);
    if (verbose && !libraries.names.empty()) {
        std::cout << "  libraries:";
        for (const auto& n : libraries.names) std::cout << " " << n;
        std::cout << "\n";
    }

    std::vector<std::string> includes;
    includes.push_back("-I" + core_dir.string());
    if (!tc.variant_dir.empty()) includes.push_back("-I" + tc.variant_dir);
    for (const auto& dir : libraries.include_dirs) includes.push_back("-I" + dir);
    includes.push_back("-I" + sketch_dir.string());

    const std::vector<std::string> defs = {
        "-mmcu=" + board.mcu,
        "-DF_CPU=" + board.f_cpu,
        "-DARDUINO=10819",
        "-DARDUINO_" + board.board_define,
        "-DARDUINO_ARCH_" + board.arch,
    };

    const std::vector<std::string> cpp_flags = {
        "-c", "-g", "-Os", "-w", "-std=gnu++11", "-fpermissive",
        "-fno-exceptions", "-ffunction-sections", "-fdata-sections",
        "-fno-threadsafe-statics", "-Wno-error=narrowing",
    };
    const std::vector<std::string> c_flags = {
        "-c", "-g", "-Os", "-w", "-std=gnu11",
        "-ffunction-sections", "-fdata-sections",
    };
    const std::vector<std::string> s_flags = {
        "-c", "-g", "-x", "assembler-with-cpp",
    };

    // Gather core + variant sources.
    std::vector<fs::path> sources;
    auto collect = [&](const fs::path& dir) {
        std::error_code iter_ec;
        if (!fs::is_directory(dir, iter_ec)) return;
        for (auto it = fs::recursive_directory_iterator(
                 dir, fs::directory_options::skip_permission_denied, iter_ec);
             !iter_ec && it != fs::recursive_directory_iterator(); it.increment(iter_ec)) {
            if (!it->is_regular_file(iter_ec)) continue;
            std::string ext = it->path().extension().string();
            if (ext == ".c" || ext == ".cpp" || ext == ".S")
                sources.push_back(it->path());
        }
    };
    collect(core_dir);
    if (!tc.variant_dir.empty()) collect(variant_dir);
    for (const auto& lib_source : libraries.sources) sources.push_back(lib_source);
    std::sort(sources.begin(), sources.end());
    sources.erase(std::unique(sources.begin(), sources.end()), sources.end());

    std::vector<std::string> objects;
    objects.reserve(sources.size() + 1);

    auto compile_one = [&](const std::vector<std::string>& flags,
                           const std::string& compiler,
                           const fs::path& src,
                           const fs::path& obj,
                           bool force_cpp) -> bool {
        std::vector<std::string> cmd;
        cmd.push_back(compiler);
        if (force_cpp) {
            cmd.push_back("-x");
            cmd.push_back("c++");
        }
        cmd.insert(cmd.end(), flags.begin(), flags.end());
        cmd.insert(cmd.end(), defs.begin(), defs.end());
        cmd.insert(cmd.end(), includes.begin(), includes.end());
        cmd.push_back(src.string());
        cmd.push_back("-o");
        cmd.push_back(obj.string());
        int rc = run_process(cmd, verbose);
        if (rc != 0) {
            error = "failed to compile " + src.filename().string() +
                    " (exit code " + std::to_string(rc) + ")";
            return false;
        }
        return true;
    };

    for (size_t i = 0; i < sources.size(); ++i) {
        const fs::path& src = sources[i];
        std::string stem = src.stem().string();
        fs::path obj = build_dir / (stem + "_" + std::to_string(i) + ".o");
        std::string ext = src.extension().string();
        bool ok = false;
        if (ext == ".cpp") {
            ok = compile_one(cpp_flags, tc.compiler_cpp, src, obj, false);
        } else if (ext == ".c") {
            ok = compile_one(c_flags, tc.compiler_c, src, obj, false);
        } else {
            ok = compile_one(s_flags, tc.compiler_c, src, obj, false);
        }
        if (!ok) return false;
        objects.push_back(obj.string());
    }

    fs::path sketch_obj = build_dir / "sketch.o";
    if (!compile_one(cpp_flags, tc.compiler_cpp, fs::path(sketch_source),
                     sketch_obj, true)) {
        return false;
    }
    objects.push_back(sketch_obj.string());

    fs::path elf = build_dir / "sketch.elf";
    std::vector<std::string> link_cmd = {
        tc.compiler_c, "-w", "-Os", "-g", "-flto", "-fuse-linker-plugin",
        "-Wl,--gc-sections", "-mmcu=" + board.mcu, "-o", elf.string(),
    };
    link_cmd.insert(link_cmd.end(), objects.begin(), objects.end());
    link_cmd.push_back("-lm");
    int rc = run_process(link_cmd, verbose);
    if (rc != 0) {
        error = "link failed (exit code " + std::to_string(rc) + ")";
        return false;
    }

    fs::path out_path(out_hex);
    if (out_path.has_parent_path()) {
        fs::create_directories(out_path.parent_path(), ec);
    }
    std::vector<std::string> objcopy_cmd = {
        tc.objcopy, "-O", "ihex", "-R", ".eeprom", elf.string(), out_path.string(),
    };
    rc = run_process(objcopy_cmd, verbose);
    if (rc != 0) {
        error = "objcopy failed (exit code " + std::to_string(rc) + ")";
        return false;
    }
    if (!file_exists(out_path)) {
        error = "toolchain reported success but did not create " + out_path.string();
        return false;
    }
    return true;
}

int upload_avr(const BoardSpec& board, const ToolchainLocation& tc,
               const std::string& hex_path, const std::string& port,
               bool verbose) {
    if (tc.uploader.empty()) {
        std::cerr << "error: avrdude not found. Run 'dolphin toolchain install avr' "
                     "or install avrdude.\n";
        return 127;
    }
    if (!file_exists(fs::path(hex_path))) {
        std::cerr << "error: firmware hex not found: " << hex_path << "\n";
        return 1;
    }
    std::vector<std::string> cmd = {tc.uploader};
    if (!tc.uploader_config.empty()) {
        cmd.push_back("-C");
        cmd.push_back(tc.uploader_config);
    }
    if (verbose) cmd.push_back("-v");
    else { cmd.push_back("-q"); cmd.push_back("-q"); }
    cmd.push_back("-p" + board.mcu);
    cmd.push_back("-c" + board.upload_protocol);
    cmd.push_back("-P" + port);
    cmd.push_back("-b" + board.upload_speed);
    cmd.push_back("-D");
    cmd.push_back("-Uflash:w:" + hex_path + ":i");
    return run_process(cmd, verbose);
}

namespace {

std::string fwd_slashes(std::string p) {
    std::replace(p.begin(), p.end(), '\\', '/');
    return p;
}

std::string rsp_quote(const std::string& p) {
    std::string s = fwd_slashes(p);
    if (s.find(' ') == std::string::npos && s.find('\t') == std::string::npos)
        return s;
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else out += c;
    }
    out += "\"";
    return out;
}

bool write_rsp_file(const fs::path& rsp_path, const std::vector<std::string>& items,
                    std::string& error) {
    std::ofstream out(rsp_path);
    if (!out) {
        error = "cannot write response file: " + rsp_path.string();
        return false;
    }
    for (const auto& item : items) out << rsp_quote(item) << "\n";
    return static_cast<bool>(out);
}

bool archive_objects(const ToolchainLocation& tc, const fs::path& ar_path,
                     const std::vector<std::string>& objects,
                     const std::string& ar_flags, std::string& error,
                     bool verbose) {
    if (objects.empty()) return true;
    if (tc.compiler_ar.empty()) {
        error = "archiver (ar/gcc-ar) not found in toolchain";
        return false;
    }
    std::error_code ec;
    fs::remove(ar_path, ec);
    // Chunk calls to stay well under Windows command-line length limits.
    const size_t chunk = 40;
    for (size_t i = 0; i < objects.size(); i += chunk) {
        std::vector<std::string> cmd = {tc.compiler_ar, ar_flags, ar_path.string()};
        size_t end = std::min(objects.size(), i + chunk);
        for (size_t j = i; j < end; ++j) cmd.push_back(objects[j]);
        int rc = run_process(cmd, verbose);
        if (rc != 0) {
            error = "archiving " + ar_path.filename().string() +
                    " failed (exit code " + std::to_string(rc) + ")";
            return false;
        }
    }
    return true;
}

struct CompileJob {
    std::vector<std::string> cmd;
    std::string label;
};

bool run_compile_jobs(const std::vector<CompileJob>& jobs, std::string& error,
                      bool verbose) {
    if (jobs.empty()) return true;
    unsigned hw = std::thread::hardware_concurrency();
    size_t workers = hw ? std::min<size_t>(hw, 8) : 2;
    workers = std::min(workers, jobs.size());
    if (verbose || workers <= 1) {
        for (const auto& j : jobs) {
            int rc = run_process(j.cmd, verbose);
            if (rc != 0) {
                error = "failed to compile " + j.label +
                        " (exit code " + std::to_string(rc) + ")";
                return false;
            }
        }
        return true;
    }
    std::atomic<size_t> next{0};
    std::atomic<bool> failed{false};
    std::mutex err_mu;
    std::string first_err;
    std::vector<std::thread> threads;
    threads.reserve(workers);
    for (size_t t = 0; t < workers; ++t) {
        threads.emplace_back([&]() {
            while (!failed.load()) {
                size_t idx = next.fetch_add(1);
                if (idx >= jobs.size()) break;
                int rc = run_process(jobs[idx].cmd, false);
                if (rc != 0) {
                    failed.store(true);
                    std::lock_guard<std::mutex> lock(err_mu);
                    if (first_err.empty()) {
                        first_err = "failed to compile " + jobs[idx].label +
                                    " (exit code " + std::to_string(rc) + ")";
                    }
                    break;
                }
            }
        });
    }
    for (auto& th : threads) th.join();
    if (failed.load()) {
        error = first_err.empty() ? "compilation failed" : first_err;
        return false;
    }
    return true;
}

void collect_sources_recursive(const fs::path& dir, std::vector<fs::path>& out) {
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return;
    for (auto it = fs::recursive_directory_iterator(
             dir, fs::directory_options::skip_permission_denied, ec);
         !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        std::string ext = it->path().extension().string();
        if (ext == ".c" || ext == ".cpp" || ext == ".S") out.push_back(it->path());
    }
}

void unique_sorted_paths(std::vector<fs::path>& paths) {
    std::sort(paths.begin(), paths.end());
    paths.erase(std::unique(paths.begin(), paths.end()), paths.end());
}

} // namespace

bool build_esp8266(const BoardSpec& board, const ToolchainLocation& tc,
                   const std::string& sketch_source, const std::string& out_bin,
                   std::string& error, bool verbose) {
    if (board.family != Family::ESP8266) {
        error = "build_esp8266 called with non-ESP8266 board";
        return false;
    }
    if (!tc.found || tc.root.empty() || tc.core_dir.empty() ||
        tc.compiler_cpp.empty() || tc.compiler_c.empty()) {
        error = tc.error_hint.empty() ? "ESP8266 toolchain is incomplete" : tc.error_hint;
        return false;
    }
    if (tc.sdk_dir.empty() || !dir_exists(fs::path(tc.sdk_dir))) {
        error = "ESP8266 SDK directory (tools/sdk) not found under " + tc.root;
        return false;
    }
    if (tc.python_bin.empty()) {
        error = "python3 not found for ESP8266 elf2bin.py image generation";
        return false;
    }
    if (!file_exists(sketch_source)) {
        error = "sketch source not found: " + sketch_source;
        return false;
    }

    const fs::path root(tc.root);
    const fs::path sdk_dir(tc.sdk_dir);
    const fs::path core_dir(tc.core_dir);
    const fs::path sketch_dir = fs::path(sketch_source).parent_path();
    const fs::path elf2bin = root / "tools" / "elf2bin.py";
    const fs::path eboot = root / "bootloaders" / "eboot" / "eboot.elf";
    if (!file_exists(elf2bin) || !file_exists(eboot)) {
        error = "ESP8266 elf2bin.py or eboot.elf missing under " + tc.root;
        return false;
    }

    auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    fs::path build_dir = fs::temp_directory_path() /
                         ("dolphin_esp8266_" + std::to_string(now) + "_" +
                          std::to_string(std::rand() % 10000));
    std::error_code ec;
    fs::create_directories(build_dir / "core", ec);
    fs::create_directories(build_dir / "ld_h", ec);
    if (ec) {
        error = "cannot create temporary build directory: " + build_dir.string();
        return false;
    }
    TempBuildGuard guard(build_dir);

    // Prepare prebuild headers expected by ESP8266 core.
    fs::path opt_file = build_dir / "core" / "build.opt";
    { std::ofstream f(opt_file); }
    {
        std::ofstream f(build_dir / "core" / "Updater_Signing.h");
        f << "#pragma once\n#define ARDUINO_SIGNING 0\n";
    }

    // Choose default SDK layout matching nodemcuv2 in boards.txt.
    const std::string sdk_name = dir_exists(sdk_dir / "lib" / "NONOSDK22x_190703")
        ? "NONOSDK22x_190703"
        : latest_subdir(sdk_dir / "lib").filename().string();
    const std::string lwip_include = dir_exists(sdk_dir / "lwip2" / "include")
        ? "lwip2/include" : "lwip/include";
    const std::string lwip_lib = dir_exists(sdk_dir / "lwip2" / "include")
        ? "-llwip2-536-feat" : "-llwip_gcc";
    const std::string lwip_flags = dir_exists(sdk_dir / "lwip2" / "include")
        ? "-DLWIP_FEATURES=1" : "";

    // Preprocess linker scripts (mirrors recipe.hooks.linking.prelink).
    const fs::path ld_src = sdk_dir / "ld" / "eagle.flash.4m2m.ld";
    const fs::path ld_common_src = sdk_dir / "ld" / "eagle.app.v6.common.ld.h";
    if (!file_exists(ld_src) || !file_exists(ld_common_src)) {
        error = "ESP8266 linker scripts missing under " + (sdk_dir / "ld").string();
        return false;
    }
    const fs::path ld_flash_h = build_dir / "ld_h" / "local.eagle.flash.ld.h";
    fs::copy_file(ld_src, ld_flash_h, fs::copy_options::overwrite_existing, ec);
    const fs::path ld_flash_out = build_dir / "local.eagle.flash.ld";
    const fs::path ld_common_out = build_dir / "local.eagle.app.v6.common.ld";
    const std::vector<std::string> ld_pp_flags = {
        "-CC", "-E", "-P", "-DVTABLES_IN_FLASH",
        "-DMMU_IRAM_SIZE=0x8000", "-DMMU_ICACHE_SIZE=0x8000",
    };
    {
        std::vector<std::string> cmd = {tc.compiler_c};
        cmd.insert(cmd.end(), ld_pp_flags.begin(), ld_pp_flags.end());
        cmd.push_back(ld_flash_h.string());
        cmd.push_back("-o");
        cmd.push_back(ld_flash_out.string());
        if (run_process(cmd, verbose) != 0) {
            error = "failed to preprocess ESP8266 flash linker script";
            return false;
        }
    }
    {
        std::vector<std::string> cmd = {tc.compiler_c};
        cmd.insert(cmd.end(), ld_pp_flags.begin(), ld_pp_flags.end());
        cmd.push_back(ld_common_src.string());
        cmd.push_back("-o");
        cmd.push_back(ld_common_out.string());
        if (run_process(cmd, verbose) != 0) {
            error = "failed to preprocess ESP8266 common linker script";
            return false;
        }
    }

    LibraryResolution libraries =
        resolve_arduino_libraries(fs::path(sketch_source), sketch_dir, tc);
    if (verbose && !libraries.names.empty()) {
        std::cout << "  libraries:";
        for (const auto& n : libraries.names) std::cout << " " << n;
        std::cout << "\n";
    }

    std::vector<std::string> includes = {
        "-I" + (sdk_dir / "include").string(),
        "-I" + (sdk_dir / lwip_include).string(),
        "-I" + (sdk_dir / "libc" / "xtensa-lx106-elf" / "include").string(),
        "-I" + (build_dir / "core").string(),
        "-I" + core_dir.string(),
    };
    if (!tc.variant_dir.empty()) includes.push_back("-I" + tc.variant_dir);
    for (const auto& d : libraries.include_dirs) includes.push_back("-I" + d);
    includes.push_back("-I" + sketch_dir.string());

    std::vector<std::string> common_defs = {
        "-D__ets__", "-DICACHE_FLASH", "-U__STRICT_ANSI__", "-D_GNU_SOURCE",
        "-DESP8266", "-D" + sdk_name + "=1",
        "-DF_CPU=" + board.f_cpu,
        "-DLWIP_OPEN_SRC", "-DTCP_MSS=536", "-DLWIP_IPV6=0",
        "-DVTABLES_IN_FLASH",
        "-DMMU_IRAM_SIZE=0x8000", "-DMMU_ICACHE_SIZE=0x8000",
        "-DARDUINO=10819",
        "-DARDUINO_" + board.board_define,
        "-DARDUINO_ARCH_" + board.arch,
        "-DLED_BUILTIN=2",
        "-DFLASHMODE_DIO",
    };
    if (!lwip_flags.empty()) common_defs.push_back(lwip_flags);
    // String-valued macros go in a GCC response file so embedded quotes are
    // preserved identically on Windows (_spawnv does not escape quotes) and POSIX.
    fs::path defs_rsp = build_dir / "defs.rsp";
    {
        std::ofstream out(defs_rsp);
        if (!out) {
            error = "cannot write response file: " + defs_rsp.string();
            return false;
        }
        out << "-DARDUINO_BOARD=\\\"" << board.board_define << "\\\"\n";
        out << "-DARDUINO_BOARD_ID=\\\"nodemcuv2\\\"\n";
    }
    common_defs.push_back("@" + fwd_slashes(defs_rsp.string()));

    std::vector<std::string> c_flags = {
        "-c", "-w", "-std=gnu17", "-Os", "-g", "-free", "-fipa-pta",
        "-Werror=return-type", "-Wpointer-arith",
        "-Wno-implicit-function-declaration", "-fno-inline-functions",
        "-nostdlib", "-mlongcalls", "-mtext-section-literals",
        "-falign-functions=4", "-ffunction-sections", "-fdata-sections",
        "-fno-exceptions",
    };
    std::vector<std::string> cpp_flags = {
        "-c", "-w", "-Os", "-g", "-free", "-fipa-pta",
        "-Werror=return-type", "-mlongcalls", "-mtext-section-literals",
        "-fno-rtti", "-falign-functions=4", "-std=gnu++17",
        "-ffunction-sections", "-fdata-sections", "-fno-exceptions",
    };
    std::vector<std::string> s_flags = {
        "-c", "-g", "-x", "assembler-with-cpp", "-mlongcalls",
    };
    fs::path gcc_inc = fs::path(tc.bin_dir).parent_path() / "include";
    if (dir_exists(gcc_inc)) s_flags.push_back("-I" + gcc_inc.string());

    std::vector<fs::path> core_sources;
    collect_sources_recursive(core_dir, core_sources);
    if (!tc.variant_dir.empty()) collect_sources_recursive(fs::path(tc.variant_dir), core_sources);
    unique_sorted_paths(core_sources);

    std::vector<fs::path> lib_sources = libraries.sources;
    unique_sorted_paths(lib_sources);

    std::vector<CompileJob> jobs;
    std::vector<std::string> core_objects;
    std::vector<std::string> sketch_and_lib_objects;

    auto queue_source = [&](const fs::path& src, const std::string& tag,
                            size_t idx, std::vector<std::string>& out_objs,
                            bool force_cpp) {
        // Preserve original source filename + extension (e.g. Foo.cpp.o, Bar.c.o)
        // because ESP8266's eagle.app.v6.common.ld matches *.cpp.o / *.c.o to
        // place code into Flash (.irom0.text) instead of 32KB IRAM.
        fs::path obj_dir = build_dir / "obj" / (tag + "_" + std::to_string(idx));
        std::error_code mk_ec;
        fs::create_directories(obj_dir, mk_ec);
        std::string obj_name = force_cpp
            ? (src.stem().string() + ".cpp.o")
            : (src.filename().string() + ".o");
        fs::path obj = obj_dir / obj_name;
        std::string ext = src.extension().string();
        std::vector<std::string> cmd;
        if (force_cpp || ext == ".cpp") {
            cmd.push_back(tc.compiler_cpp);
            if (force_cpp) { cmd.push_back("-x"); cmd.push_back("c++"); }
            cmd.insert(cmd.end(), cpp_flags.begin(), cpp_flags.end());
        } else if (ext == ".c") {
            cmd.push_back(tc.compiler_c);
            cmd.insert(cmd.end(), c_flags.begin(), c_flags.end());
        } else {
            cmd.push_back(tc.compiler_c);
            cmd.insert(cmd.end(), s_flags.begin(), s_flags.end());
        }
        cmd.insert(cmd.end(), common_defs.begin(), common_defs.end());
        cmd.insert(cmd.end(), includes.begin(), includes.end());
        cmd.push_back(src.string());
        cmd.push_back("-o");
        cmd.push_back(obj.string());
        jobs.push_back({std::move(cmd), src.filename().string()});
        out_objs.push_back(obj.string());
    };

    for (size_t i = 0; i < core_sources.size(); ++i)
        queue_source(core_sources[i], "core", i, core_objects, false);
    for (size_t i = 0; i < lib_sources.size(); ++i)
        queue_source(lib_sources[i], "lib", i, sketch_and_lib_objects, false);
    queue_source(fs::path(sketch_source), "sketch", 0, sketch_and_lib_objects, true);

    if (!run_compile_jobs(jobs, error, verbose)) return false;

    fs::path core_archive = build_dir / "core.a";
    if (!archive_objects(tc, core_archive, core_objects, "cru", error, verbose))
        return false;

    fs::path elf = build_dir / "sketch.elf";
    std::vector<std::string> link_cmd = {
        tc.compiler_c, "-fno-exceptions", "-g", "-w", "-Os", "-nostdlib",
        "-Wl,--no-check-sections", "-u", "app_entry",
        "-u", "_printf_float", "-u", "_scanf_float",
        "-Wl,-static",
        "-L" + (sdk_dir / "lib").string(),
        "-L" + (sdk_dir / "lib" / sdk_name).string(),
        "-L" + build_dir.string(),
        "-L" + (sdk_dir / "libc" / "xtensa-lx106-elf" / "lib").string(),
        "-Tlocal.eagle.flash.ld",
        "-Wl,--gc-sections",
        "-Wl,-wrap,system_restart_local",
        "-Wl,-wrap,spi_flash_read",
        "-Wl,-Map=" + (build_dir / "sketch.map").string(),
        "-o", elf.string(),
        "-Wl,--start-group",
    };
    for (const auto& o : sketch_and_lib_objects) link_cmd.push_back(o);
    link_cmd.push_back(core_archive.string());
    const std::vector<std::string> sdk_libs = {
        "-lhal", "-lphy", "-lpp", "-lnet80211", lwip_lib, "-lwpa", "-lcrypto",
        "-lmain", "-lwps", "-lbearssl", "-lespnow", "-lsmartconfig", "-lairkiss",
        "-lwpa2", "-lstdc++", "-lm", "-lc", "-lgcc",
    };
    link_cmd.insert(link_cmd.end(), sdk_libs.begin(), sdk_libs.end());
    link_cmd.push_back("-Wl,--end-group");
    link_cmd.push_back("-L" + build_dir.string());

    int rc = run_process(link_cmd, verbose);
    if (rc != 0) {
        error = "ESP8266 link failed (exit code " + std::to_string(rc) + ")";
        return false;
    }

    fs::path out_path(out_bin);
    if (out_path.has_parent_path()) fs::create_directories(out_path.parent_path(), ec);
    std::vector<std::string> bin_cmd = {
        tc.python_bin, "-I", elf2bin.string(),
        "--eboot", eboot.string(),
        "--app", elf.string(),
        "--flash_mode", "dio",
        "--flash_freq", "40",
        "--flash_size", "4M",
        "--path", tc.bin_dir,
        "--out", out_path.string(),
    };
    rc = run_process(bin_cmd, verbose);
    if (rc != 0) {
        error = "ESP8266 elf2bin failed (exit code " + std::to_string(rc) + ")";
        return false;
    }
    if (!file_exists(out_path)) {
        error = "ESP8266 build did not create " + out_path.string();
        return false;
    }
    return true;
}

int upload_esp8266(const BoardSpec& board, const ToolchainLocation& tc,
                   const std::string& bin_path, const std::string& port,
                   bool verbose) {
    if (tc.python_bin.empty() || tc.uploader.empty()) {
        std::cerr << "error: ESP8266 uploader (python3 / tools/upload.py) not found.\n";
        return 127;
    }
    if (!file_exists(fs::path(bin_path))) {
        std::cerr << "error: firmware bin not found: " << bin_path << "\n";
        return 1;
    }
    std::vector<std::string> cmd = {
        tc.python_bin, "-I", tc.uploader,
        "--chip", "esp8266",
        "--port", port,
        "--baud", board.upload_speed,
        "--before", "default_reset",
        "--after", "hard_reset",
        "write_flash", "0x0", bin_path,
    };
    return run_process(cmd, verbose);
}

bool build_esp32(const BoardSpec& board, const ToolchainLocation& tc,
                 const std::string& sketch_source, const std::string& out_bin,
                 std::string& error, bool verbose) {
    if (board.family != Family::ESP32) {
        error = "build_esp32 called with non-ESP32 board";
        return false;
    }
    if (!tc.found || tc.root.empty() || tc.core_dir.empty() ||
        tc.compiler_cpp.empty() || tc.compiler_c.empty()) {
        error = tc.error_hint.empty() ? "ESP32 toolchain is incomplete" : tc.error_hint;
        return false;
    }
    if (tc.sdk_dir.empty() || !dir_exists(fs::path(tc.sdk_dir))) {
        error = "ESP32 SDK directory (esp32-libs / esp32-arduino-libs) not found";
        return false;
    }
    if (tc.uploader.empty()) {
        error = "esptool not found; required for ESP32 firmware image generation";
        return false;
    }
    if (!file_exists(sketch_source)) {
        error = "sketch source not found: " + sketch_source;
        return false;
    }

    const fs::path root(tc.root);
    const fs::path sdk_dir(tc.sdk_dir);
    const fs::path core_dir(tc.core_dir);
    const fs::path sketch_dir = fs::path(sketch_source).parent_path();
    const fs::path out_path(out_bin);
    const fs::path out_dir = out_path.has_parent_path() ? out_path.parent_path() : fs::path(".");
    const std::string base = out_path.stem().string();
    std::error_code ec;
    fs::create_directories(out_dir, ec);

    const std::string flash_mode = "dio";
    const std::string flash_freq = "40m";
    const std::string flash_size = "4MB";
    const std::string mem_type = dir_exists(sdk_dir / "dio_qspi") ? "dio_qspi" : "qio_qspi";

    // Generate partitions.bin, bootloader.bin, and copy boot_app0.bin next to out_bin.
    fs::path partitions_csv = root / "tools" / "partitions" / "default.csv";
    fs::path partitions_bin = out_dir / (base + ".partitions.bin");
    fs::path gen_part = root / "tools" / exe_name("gen_esp32part");
    if (file_exists(partitions_csv) && file_exists(gen_part)) {
        std::vector<std::string> cmd = {
            gen_part.string(), "-q", partitions_csv.string(), partitions_bin.string()};
        if (run_process(cmd, verbose) != 0) {
            error = "ESP32 partition table generation failed";
            return false;
        }
    } else if (file_exists(partitions_csv)) {
        std::string py = find_on_path("python3");
        if (py.empty()) py = find_on_path("python");
        fs::path gen_part_py = root / "tools" / "gen_esp32part.py";
        if (!py.empty() && file_exists(gen_part_py)) {
            std::vector<std::string> cmd = {
                py, gen_part_py.string(), "-q", partitions_csv.string(), partitions_bin.string()};
            if (run_process(cmd, verbose) != 0) {
                error = "ESP32 partition table generation failed";
                return false;
            }
        }
    }

    fs::path boot_app0_src = root / "tools" / "partitions" / "boot_app0.bin";
    if (file_exists(boot_app0_src)) {
        fs::copy_file(boot_app0_src, out_dir / "boot_app0.bin",
                      fs::copy_options::overwrite_existing, ec);
    }

    fs::path bootloader_elf = sdk_dir / "bin" / ("bootloader_" + flash_mode + "_" + flash_freq + ".elf");
    if (!file_exists(bootloader_elf)) {
        bootloader_elf = sdk_dir / "bin" / "bootloader_qio_80m.elf";
    }
    fs::path bootloader_bin = out_dir / (base + ".bootloader.bin");
    if (file_exists(bootloader_elf)) {
        std::vector<std::string> cmd = {
            tc.uploader, "--chip", board.mcu, "elf2image",
            "--flash-mode", flash_mode, "--flash-freq", flash_freq,
            "--flash-size", flash_size,
            "-o", bootloader_bin.string(), bootloader_elf.string(),
        };
        if (run_process(cmd, verbose) != 0) {
            error = "ESP32 bootloader image generation failed";
            return false;
        }
    }

    auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    fs::path build_dir = fs::temp_directory_path() /
                         ("dolphin_esp32_" + std::to_string(now) + "_" +
                          std::to_string(std::rand() % 10000));
    fs::create_directories(build_dir, ec);
    if (ec) {
        error = "cannot create temporary build directory: " + build_dir.string();
        return false;
    }
    TempBuildGuard guard(build_dir);

    LibraryResolution libraries =
        resolve_arduino_libraries(fs::path(sketch_source), sketch_dir, tc);
    if (verbose && !libraries.names.empty()) {
        std::cout << "  libraries:";
        for (const auto& n : libraries.names) std::cout << " " << n;
        std::cout << "\n";
    }

    const fs::path flags_dir = sdk_dir / "flags";
    std::vector<std::string> base_includes = {
        "@" + fwd_slashes((flags_dir / "defines").string()),
        "-I" + sketch_dir.string(),
        "-iprefix", fwd_slashes((sdk_dir / "include").string()) + "/",
        "@" + fwd_slashes((flags_dir / "includes").string()),
        "-I" + (sdk_dir / mem_type / "include").string(),
        "-I" + core_dir.string(),
    };
    if (!tc.variant_dir.empty()) base_includes.push_back("-I" + tc.variant_dir);
    for (const auto& d : libraries.include_dirs) base_includes.push_back("-I" + d);

    std::vector<std::string> defs = {
        "-DF_CPU=" + board.f_cpu,
        "-DARDUINO=10819",
        "-DARDUINO_" + board.board_define,
        "-DARDUINO_ARCH_" + board.arch,
        "-DARDUINO_PARTITION_default",
        "-DESP32=ESP32",
        "-DCORE_DEBUG_LEVEL=0",
        "-DARDUINO_USB_MODE=1",
        "-DARDUINO_USB_CDC_ON_BOOT=0",
    };
    // String-valued macros go in a GCC response file so embedded quotes are
    // preserved identically on Windows (_spawnv does not escape quotes) and POSIX.
    fs::path defs_rsp = build_dir / "defs.rsp";
    {
        std::ofstream out(defs_rsp);
        if (!out) {
            error = "cannot write response file: " + defs_rsp.string();
            return false;
        }
        out << "-DARDUINO_BOARD=\\\"" << board.board_define << "\\\"\n";
        out << "-DARDUINO_VARIANT=\\\"" << board.variant << "\\\"\n";
#ifdef _WIN32
        out << "-DARDUINO_HOST_OS=\\\"windows\\\"\n";
#elif defined(__APPLE__)
        out << "-DARDUINO_HOST_OS=\\\"macosx\\\"\n";
#else
        out << "-DARDUINO_HOST_OS=\\\"linux\\\"\n";
#endif
        out << "-DARDUINO_FQBN=\\\"" << board.fqbn << "\\\"\n";
    }
    defs.push_back("@" + fwd_slashes(defs_rsp.string()));

    const std::string c_rsp = "@" + fwd_slashes((flags_dir / "c_flags").string());
    const std::string cpp_rsp = "@" + fwd_slashes((flags_dir / "cpp_flags").string());
    const std::string s_rsp = "@" + fwd_slashes((flags_dir / "S_flags").string());

    std::vector<fs::path> core_sources;
    collect_sources_recursive(core_dir, core_sources);
    if (!tc.variant_dir.empty()) collect_sources_recursive(fs::path(tc.variant_dir), core_sources);
    unique_sorted_paths(core_sources);

    std::vector<fs::path> lib_sources = libraries.sources;
    unique_sorted_paths(lib_sources);

    std::vector<CompileJob> jobs;
    std::vector<std::string> core_objects;
    std::vector<std::string> sketch_and_lib_objects;

    auto queue_source = [&](const fs::path& src, const std::string& tag,
                            size_t idx, std::vector<std::string>& out_objs,
                            bool force_cpp) {
        // Preserve original source filename + extension (e.g. Foo.cpp.o, Bar.c.o)
        // because ESP8266's eagle.app.v6.common.ld matches *.cpp.o / *.c.o to
        // place code into Flash (.irom0.text) instead of 32KB IRAM.
        fs::path obj_dir = build_dir / "obj" / (tag + "_" + std::to_string(idx));
        std::error_code mk_ec;
        fs::create_directories(obj_dir, mk_ec);
        std::string obj_name = force_cpp
            ? (src.stem().string() + ".cpp.o")
            : (src.filename().string() + ".o");
        fs::path obj = obj_dir / obj_name;
        std::string ext = src.extension().string();
        std::vector<std::string> cmd;
        if (force_cpp || ext == ".cpp") {
            cmd.push_back(tc.compiler_cpp);
            if (force_cpp) { cmd.push_back("-x"); cmd.push_back("c++"); }
            cmd.push_back("-c");
            cmd.push_back(cpp_rsp);
            cmd.push_back("-w");
            cmd.push_back("-Os");
            cmd.push_back("-Werror=return-type");
        } else if (ext == ".c") {
            cmd.push_back(tc.compiler_c);
            cmd.push_back("-c");
            cmd.push_back(c_rsp);
            cmd.push_back("-w");
            cmd.push_back("-Os");
            cmd.push_back("-Werror=return-type");
        } else {
            cmd.push_back(tc.compiler_c);
            cmd.push_back("-c");
            cmd.push_back("-x");
            cmd.push_back("assembler-with-cpp");
            cmd.push_back(s_rsp);
            cmd.push_back("-w");
            cmd.push_back("-Os");
        }
        cmd.insert(cmd.end(), defs.begin(), defs.end());
        cmd.insert(cmd.end(), base_includes.begin(), base_includes.end());
        cmd.push_back(src.string());
        cmd.push_back("-o");
        cmd.push_back(obj.string());
        jobs.push_back({std::move(cmd), src.filename().string()});
        out_objs.push_back(obj.string());
    };

    for (size_t i = 0; i < core_sources.size(); ++i)
        queue_source(core_sources[i], "core", i, core_objects, false);
    for (size_t i = 0; i < lib_sources.size(); ++i)
        queue_source(lib_sources[i], "lib", i, sketch_and_lib_objects, false);
    queue_source(fs::path(sketch_source), "sketch", 0, sketch_and_lib_objects, true);

    if (!run_compile_jobs(jobs, error, verbose)) return false;

    fs::path core_archive = build_dir / "core.a";
    if (!archive_objects(tc, core_archive, core_objects, "cr", error, verbose))
        return false;

    fs::path objs_rsp = build_dir / "objs.rsp";
    std::vector<std::string> link_objs = sketch_and_lib_objects;
    link_objs.push_back(core_archive.string());
    if (!write_rsp_file(objs_rsp, link_objs, error)) return false;

    fs::path elf = build_dir / "sketch.elf";
    std::vector<std::string> link_cmd = {
        tc.compiler_cpp,
        "-Wl,--Map=" + (build_dir / "sketch.map").string(),
        "-L" + (sdk_dir / "lib").string(),
        "-L" + (sdk_dir / "ld").string(),
        "-L" + (sdk_dir / mem_type).string(),
        "-Wl,--wrap=esp_panic_handler",
        "-Wl,--wrap=esp_bt_mem_release",
        "-Wl,--wrap=esp_bt_controller_mem_release",
        "@" + fwd_slashes((flags_dir / "ld_flags").string()),
        "@" + fwd_slashes((flags_dir / "ld_scripts").string()),
        "-Wl,--start-group",
        "@" + fwd_slashes(objs_rsp.string()),
        "@" + fwd_slashes((flags_dir / "ld_libs").string()),
        "-Wl,--end-group",
        "-o", elf.string(),
    };
    int rc = run_process(link_cmd, verbose);
    if (rc != 0) {
        error = "ESP32 link failed (exit code " + std::to_string(rc) + ")";
        return false;
    }

    std::vector<std::string> bin_cmd = {
        tc.uploader, "--chip", board.mcu, "elf2image",
        "--flash-mode", flash_mode, "--flash-freq", flash_freq,
        "--flash-size", flash_size, "--elf-sha256-offset", "0xb0",
        "-o", out_path.string(), elf.string(),
    };
    rc = run_process(bin_cmd, verbose);
    if (rc != 0) {
        error = "ESP32 elf2image failed (exit code " + std::to_string(rc) + ")";
        return false;
    }
    if (!file_exists(out_path)) {
        error = "ESP32 build did not create " + out_path.string();
        return false;
    }
    return true;
}

int upload_esp32(const BoardSpec& board, const ToolchainLocation& tc,
                 const std::string& bin_path, const std::string& port,
                 bool verbose) {
    if (tc.uploader.empty()) {
        std::cerr << "error: esptool not found for ESP32 upload.\n";
        return 127;
    }
    fs::path app_bin(bin_path);
    if (!file_exists(app_bin)) {
        std::cerr << "error: firmware bin not found: " << bin_path << "\n";
        return 1;
    }
    fs::path dir = app_bin.has_parent_path() ? app_bin.parent_path() : fs::path(".");
    std::string base = app_bin.stem().string();
    fs::path bootloader = dir / (base + ".bootloader.bin");
    fs::path partitions = dir / (base + ".partitions.bin");
    fs::path boot_app0 = dir / "boot_app0.bin";
    if (!file_exists(boot_app0) && !tc.root.empty()) {
        boot_app0 = fs::path(tc.root) / "tools" / "partitions" / "boot_app0.bin";
    }

    std::vector<std::string> cmd = {
        tc.uploader, "--chip", board.mcu,
        "--port", port,
        "--baud", board.upload_speed,
        "--before", "default-reset",
        "--after", "hard-reset",
        "write-flash", "-z",
        "--flash-mode", "keep",
        "--flash-freq", "keep",
        "--flash-size", "keep",
    };
    if (file_exists(bootloader)) {
        cmd.push_back("0x1000");
        cmd.push_back(bootloader.string());
    }
    if (file_exists(partitions)) {
        cmd.push_back("0x8000");
        cmd.push_back(partitions.string());
    }
    if (file_exists(boot_app0)) {
        cmd.push_back("0xe000");
        cmd.push_back(boot_app0.string());
    }
    cmd.push_back("0x10000");
    cmd.push_back(app_bin.string());
    return run_process(cmd, verbose);
}

namespace {

uint32_t rotr32(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32 - n));
}

std::string sha256_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return "";
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)),
                              std::istreambuf_iterator<char>());
    static const uint32_t K[64] = {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
        0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
        0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
        0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
        0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
        0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
        0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
        0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
        0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
        0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
        0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
        0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
        0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
        0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
    };
    uint32_t h[8] = {
        0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
        0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u
    };
    uint64_t bitlen = static_cast<uint64_t>(data.size()) * 8;
    data.push_back(0x80);
    while (data.size() % 64 != 56) data.push_back(0);
    for (int i = 7; i >= 0; --i)
        data.push_back(static_cast<uint8_t>((bitlen >> (i * 8)) & 0xff));
    for (size_t off = 0; off < data.size(); off += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(data[off + i * 4]) << 24) |
                   (static_cast<uint32_t>(data[off + i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(data[off + i * 4 + 2]) << 8) |
                   static_cast<uint32_t>(data[off + i * 4 + 3]);
        }
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
            uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
        uint32_t e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
            uint32_t ch = (e & f) ^ ((~e) & g);
            uint32_t temp1 = hh + S1 + ch + K[i] + w[i];
            uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t temp2 = S0 + maj;
            hh = g; g = f; f = e; e = d + temp1;
            d = c; c = b; b = a; a = temp1 + temp2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d;
        h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
    static const char* hex = "0123456789abcdef";
    std::string out;
    out.reserve(64);
    for (int i = 0; i < 8; ++i) {
        for (int shift = 28; shift >= 0; shift -= 4)
            out.push_back(hex[(h[i] >> shift) & 0xf]);
    }
    return out;
}

struct InstallAsset {
    std::string url;
    std::string sha256;
    std::string filename;
};

bool download_file(const InstallAsset& asset, const fs::path& dest,
                   std::string& error, bool verbose) {
    std::string curl = find_on_path("curl");
    if (curl.empty()) {
        error = "curl not found on PATH; cannot download " + asset.filename;
        return false;
    }
    std::vector<std::string> cmd = {
        curl, "-fsSL", "--retry", "2", "--connect-timeout", "30",
        "-o", dest.string(), asset.url,
    };
    if (run_process(cmd, verbose) != 0) {
        error = "download failed: " + asset.url;
        return false;
    }
    if (!asset.sha256.empty()) {
        std::string actual = sha256_file(dest.string());
        if (actual != asset.sha256) {
            error = "SHA-256 mismatch for " + asset.filename +
                    " (expected " + asset.sha256 + ", got " + actual + ")";
            return false;
        }
    }
    return true;
}

bool extract_archive(const fs::path& archive, const fs::path& dest,
                     std::string& error, bool verbose) {
    std::error_code ec;
    fs::create_directories(dest, ec);
    if (ec) {
        error = "cannot create directory " + dest.string();
        return false;
    }
    std::string ext = archive.extension().string();
    std::string unzip = find_on_path("unzip");
    std::vector<std::string> cmd;
    if (ext == ".zip" && !unzip.empty()) {
        cmd = {unzip, "-q", "-o", archive.string(), "-d", dest.string()};
    } else {
        std::string tar = find_on_path("tar");
        if (tar.empty()) {
            error = "tar not found on PATH; cannot extract " + archive.filename().string();
            return false;
        }
        cmd = {tar, "-xf", archive.string(), "-C", dest.string()};
    }
    if (run_process(cmd, verbose) != 0) {
        error = "failed to extract " + archive.filename().string();
        return false;
    }
    return true;
}

bool avr_install_assets(InstallAsset& core, InstallAsset& gcc,
                        InstallAsset& avrdude) {
    core = {
        "https://downloads.arduino.cc/cores/staging/avr-1.8.8.tar.bz2",
        "a234c2a43dcd01ce54be665806f183b8e6ec4e966d2e3e0c3358b63023d6390c",
        "avr-core-1.8.8.tar.bz2",
    };
#ifdef _WIN32
    gcc = {
        "https://downloads.arduino.cc/tools/avr-gcc-7.3.0-atmel3.6.1-arduino7-i686-w64-mingw32.zip",
        "a54f64755fff4cb792a1495e5defdd789902a2a3503982e81b898299cf39800e",
        "avr-gcc-7.3.0.zip",
    };
    avrdude = {
        "https://downloads.arduino.cc/tools/avrdude_8.0-arduino.1_Windows_32bit.tar.gz",
        "833aa1a66a8e70cd597fcfdbd7e559a91a00eca1d7aa3be2ce9bcadf7ccb987c",
        "avrdude.tar.gz",
    };
#elif defined(__APPLE__)
    gcc = {
        "https://downloads.arduino.cc/tools/avr-gcc-7.3.0-atmel3.6.1-arduino7-x86_64-apple-darwin14.tar.bz2",
        "f6ed2346953fcf88df223469088633eb86de997fa27ece117fd1ef170d69c1f8",
        "avr-gcc-7.3.0.tar.bz2",
    };
    avrdude = {
        "https://downloads.arduino.cc/tools/avrdude_8.0-arduino.1_macOS_64bit.tar.gz",
        "8a36cf441a3ce21622eb30b40f0b71d27864b30ea851cb795ae654ee10e2c132",
        "avrdude.tar.gz",
    };
#else
    gcc = {
        "https://downloads.arduino.cc/tools/avr-gcc-7.3.0-atmel3.6.1-arduino7-x86_64-pc-linux-gnu.tar.bz2",
        "bd8c37f6952a2130ac9ee32c53f6a660feb79bee8353c8e289eb60fdcefed91e",
        "avr-gcc-7.3.0.tar.bz2",
    };
    avrdude = {
        "https://downloads.arduino.cc/tools/avrdude_8.0-arduino.1_Linux_64bit.tar.gz",
        "1d2edadb07e070fcd016e8c802e961e30bfa606c2db63625c930526e7044aaa6",
        "avrdude.tar.gz",
    };
#endif
    return true;
}

bool esp8266_install_assets(InstallAsset& core, InstallAsset& gcc,
                            InstallAsset& python3_asset) {
    core = {
        "https://github.com/esp8266/Arduino/releases/download/3.1.2/esp8266-3.1.2.zip",
        "b3f47686d7783c120c2f10bf82788f921c53db8642cc87012599abb6e335b182",
        "esp8266-3.1.2.zip",
    };
#ifdef _WIN32
    gcc = {
        "https://github.com/earlephilhower/esp-quick-toolchain/releases/download/3.1.0-gcc10.3/x86_64-w64-mingw32.xtensa-lx106-elf-e5f9fec.220621.zip",
        "1456aa7509a68330517563eaf3f5806988b2076d992c42ecba06fcef5918903c",
        "xtensa-lx106-elf-3.1.0.zip",
    };
    python3_asset = {
        "https://github.com/earlephilhower/esp-quick-toolchain/releases/download/2.5.0-4/python3-3.7.2.post1-embed-win32v2a.zip",
        "f57cb2daf86176d2929e7c58990c2ac32554e3219d454dcac10e464ddda35bf2",
        "python3-3.7.2-embed-win32.zip",
    };
#elif defined(__APPLE__)
    gcc = {
        "https://github.com/earlephilhower/esp-quick-toolchain/releases/download/3.1.0-gcc10.3/x86_64-apple-darwin14.xtensa-lx106-elf-e5f9fec.220621.tar.gz",
        "e58d166d4c9925585bea67b69dd82b295d86faaac2fe7c74b26ca61e87249e1d",
        "xtensa-lx106-elf-3.1.0.tar.gz",
    };
    python3_asset = {
        "https://github.com/earlephilhower/esp-quick-toolchain/releases/download/2.5.0-4/python3-macosx-portable.tar.gz",
        "01a5bf1fa264c6f04cfaadf4c6e9f6caaacb6833ef40104dfbe953fcdb9bca1c",
        "python3-macosx-portable.tar.gz",
    };
#else
    gcc = {
        "https://github.com/earlephilhower/esp-quick-toolchain/releases/download/3.1.0-gcc10.3/x86_64-linux-gnu.xtensa-lx106-elf-e5f9fec.220621.tar.gz",
        "89d21f38a516e34e0bb44df7e30ef6b1bc2f7f125aae3b7986e5cae545a3ed83",
        "xtensa-lx106-elf-3.1.0.tar.gz",
    };
    python3_asset = {
        "https://github.com/earlephilhower/esp-quick-toolchain/releases/download/2.5.0-4/python3-via-env.tar.gz",
        "c9237bfe0f62842d7187a39495baa4a7e3ab8b87c0b433614294b023cf0bc0f3",
        "python3-via-env.tar.gz",
    };
#endif
    return true;
}

bool esp32_install_assets(InstallAsset& core, InstallAsset& gcc,
                          InstallAsset& sdk, InstallAsset& esptool) {
    core = {
        "https://github.com/espressif/arduino-esp32/releases/download/3.3.10/esp32-core-3.3.10.zip",
        "05cbb2cac185265b8b64f1dfa6982e4ae6d57db67f690a291f119a0b2b6aaab2",
        "esp32-core-3.3.10.zip",
    };
    sdk = {
        "https://github.com/espressif/arduino-esp32/releases/download/3.3.10/esp32-libs-3.3.10.zip",
        "2fbdcf06cef1bff7fb24ca368886ec1678ef67f4a9615f3967d5ce1287557212",
        "esp32-libs-3.3.10.zip",
    };
#ifdef _WIN32
    gcc = {
        "https://github.com/espressif/crosstool-NG/releases/download/esp-14.2.0_20260121/xtensa-esp-elf-14.2.0_20260121-x86_64-w64-mingw32.zip",
        "82cbe0353c2e7c96acc8755c854aaa2d93d346c6a378fc692e60b3912c560108",
        "xtensa-esp-elf-14.2.0.zip",
    };
    esptool = {
        "https://github.com/espressif/esptool/releases/download/v5.3.0/esptool-v5.3.0-windows-amd64.zip",
        "c86e30586e559f0ae5b41a828f21b4c69a7fc11a194e09391f5a2e31952b2471",
        "esptool-v5.3.0.zip",
    };
#elif defined(__APPLE__) && (defined(__aarch64__) || defined(__arm64__))
    gcc = {
        "https://github.com/espressif/crosstool-NG/releases/download/esp-14.2.0_20260121/xtensa-esp-elf-14.2.0_20260121-aarch64-apple-darwin.tar.gz",
        "763755178c15299f8d6f3c88b121f9f43d06be499f11be4a5de51bf3e75b3022",
        "xtensa-esp-elf-14.2.0.tar.gz",
    };
    esptool = {
        "https://github.com/espressif/esptool/releases/download/v5.3.0/esptool-v5.3.0-macos-arm64.tar.gz",
        "78369f963f1454ecc1b5516119e43aa5aa5cc1afeaca467458cbbeef02675dd4",
        "esptool-v5.3.0.tar.gz",
    };
#elif defined(__APPLE__)
    gcc = {
        "https://github.com/espressif/crosstool-NG/releases/download/esp-14.2.0_20260121/xtensa-esp-elf-14.2.0_20260121-x86_64-apple-darwin.tar.gz",
        "fc72efcb10f7b1ada2d1437d70968694ad06556e597a199339af1df0413aea7d",
        "xtensa-esp-elf-14.2.0.tar.gz",
    };
    esptool = {
        "https://github.com/espressif/esptool/releases/download/v5.3.0/esptool-v5.3.0-macos-amd64.tar.gz",
        "ea33d15db3cc1f7aec1e6af0ed327ec13c82f139f442a100eca76d5b29094be9",
        "esptool-v5.3.0.tar.gz",
    };
#else
    gcc = {
        "https://github.com/espressif/crosstool-NG/releases/download/esp-14.2.0_20260121/xtensa-esp-elf-14.2.0_20260121-x86_64-linux-gnu.tar.gz",
        "4e090a6cbf1ff7769684d9a248c9b8bdbe4c0ada098adda54b4c67a91449afa7",
        "xtensa-esp-elf-14.2.0.tar.gz",
    };
    esptool = {
        "https://github.com/espressif/esptool/releases/download/v5.3.0/esptool-v5.3.0-linux-amd64.tar.gz",
        "46ca7b52c309790bc4d140990680f6088e8cad40b230fda6999661efc24845b6",
        "esptool-v5.3.0.tar.gz",
    };
#endif
    return true;
}

bool install_asset_step(const std::string& label, const InstallAsset& asset,
                        const fs::path& temp_dir, const fs::path& dest_dir,
                        std::string& error, bool verbose) {
    std::cout << "  Downloading " << label << "...\n";
    fs::path archive = temp_dir / asset.filename;
    if (!download_file(asset, archive, error, verbose)) return false;
    std::error_code ec;
    fs::remove_all(dest_dir, ec);
    return extract_archive(archive, dest_dir, error, verbose);
}

} // namespace

bool http_download(const std::string& url, const std::string& dest,
                   const std::string& expected_sha256, std::string& error,
                   bool verbose) {
    InstallAsset asset;
    asset.url = url;
    asset.sha256 = expected_sha256;
    asset.filename = fs::path(dest).filename().string();
    return download_file(asset, fs::path(dest), error, verbose);
}

bool extract_archive_to(const std::string& archive_path,
                        const std::string& dest_dir, std::string& error,
                        bool verbose) {
    return extract_archive(fs::path(archive_path), fs::path(dest_dir), error, verbose);
}

std::string file_sha256(const std::string& path) {
    return sha256_file(path);
}

std::string toolchain_root_dir() {
    return dolphin_toolchains_root().string();
}

bool install_toolchain(const std::string& target_in, std::string& error,
                       bool verbose) {
    std::string target = target_in;
    std::transform(target.begin(), target.end(), target.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const BoardSpec* board = find_board(target);
    std::string family = board ? board->family_name : target;
    const auto families = family_names();
    if (std::find(families.begin(), families.end(), family) == families.end()) {
        error = "Unknown toolchain target '" + target_in + "'";
        return false;
    }

    if (family == "sdcc") {
        std::string sdcc = find_on_path("sdcc");
        if (!sdcc.empty()) {
            std::cout << "  SDCC is already available: " << sdcc << "\n";
            return true;
        }
        error = "SDCC is not installed. Install SDCC from https://sdcc.sourceforge.net/ "
                "and make sure 'sdcc' is on PATH.";
        return false;
    }

    if (family != "avr" && family != "esp8266" && family != "esp32") {
        error = "Direct toolchain installer currently supports avr, esp8266, and esp32; "
                "'" + family + "' support is pending a local core for verification.";
        return false;
    }

    const std::string probe_id = (family == "avr") ? "uno" : family;
    if (const BoardSpec* probe = find_board(probe_id)) {
        ToolchainLocation existing = discover_toolchain(*probe);
        if (existing.found) {
            std::cout << "  " << family << " toolchain already available at "
                      << existing.root << " (" << existing.source << ")\n";
            return true;
        }
    }

    fs::path family_dir = dolphin_toolchains_root() / family;
    std::error_code ec;
    fs::create_directories(family_dir, ec);
    if (ec) {
        error = "cannot create " + family_dir.string() + ": " + ec.message();
        return false;
    }

    auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    fs::path temp = fs::temp_directory_path() /
                    ("dolphin_install_" + std::to_string(now) + "_" +
                     std::to_string(std::rand() % 10000));
    fs::create_directories(temp, ec);
    if (ec) {
        error = "cannot create temporary directory";
        return false;
    }
    TempBuildGuard temp_guard(temp);

    if (family == "avr") {
        InstallAsset core_asset, gcc_asset, avrdude_asset;
        avr_install_assets(core_asset, gcc_asset, avrdude_asset);
        if (!install_asset_step("Arduino AVR core 1.8.8", core_asset, temp,
                                family_dir / "platform", error, verbose)) return false;
        if (!install_asset_step("avr-gcc 7.3.0 toolchain", gcc_asset, temp,
                                family_dir / "compiler", error, verbose)) return false;
        if (!install_asset_step("avrdude 8.0 uploader", avrdude_asset, temp,
                                family_dir / "avrdude", error, verbose)) return false;
    } else if (family == "esp8266") {
        InstallAsset core_asset, gcc_asset, py_asset;
        esp8266_install_assets(core_asset, gcc_asset, py_asset);
        if (!install_asset_step("ESP8266 core 3.1.2", core_asset, temp,
                                family_dir / "platform", error, verbose)) return false;
        if (!install_asset_step("xtensa-lx106-elf-gcc 10.3 toolchain", gcc_asset, temp,
                                family_dir / "compiler", error, verbose)) return false;
        if (find_on_path("python3").empty()) {
            if (!install_asset_step("python3 runtime for ESP8266", py_asset, temp,
                                    family_dir / "python3", error, verbose)) return false;
        }
    } else if (family == "esp32") {
        InstallAsset core_asset, gcc_asset, sdk_asset, esptool_asset;
        esp32_install_assets(core_asset, gcc_asset, sdk_asset, esptool_asset);
        if (!install_asset_step("ESP32 core 3.3.10", core_asset, temp,
                                family_dir / "platform", error, verbose)) return false;
        if (!install_asset_step("xtensa-esp-elf 14.2.0 toolchain", gcc_asset, temp,
                                family_dir / "compiler", error, verbose)) return false;
        if (!install_asset_step("esp32-libs 3.3.10 SDK", sdk_asset, temp,
                                family_dir / "sdk", error, verbose)) return false;
        if (!install_asset_step("esptool v5.3.0", esptool_asset, temp,
                                family_dir / "esptool", error, verbose)) return false;
    }

    if (const BoardSpec* probe = find_board(probe_id)) {
        ToolchainLocation installed = discover_toolchain(*probe);
        if (!installed.found || installed.source != "dolphin") {
            error = "installation completed but toolchain verification failed: " +
                    (installed.error_hint.empty() ? std::string("incomplete layout") : installed.error_hint);
            return false;
        }
        std::cout << "  Installed " << family << " toolchain at " << installed.root << "\n";
    }
    return true;
}

bool remove_toolchain(const std::string& target_in, std::string& error) {
    std::string target = target_in;
    std::transform(target.begin(), target.end(), target.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const BoardSpec* board = find_board(target);
    std::string family = board ? board->family_name : target;
    const auto families = family_names();
    if (std::find(families.begin(), families.end(), family) == families.end()) {
        error = "Unknown toolchain target '" + target_in + "'";
        return false;
    }
    if (family == "sdcc") {
        std::cout << "  SDCC is managed by your system package manager; nothing to remove in Dolphin.\n";
        return true;
    }
    fs::path dir = dolphin_toolchains_root() / family;
    std::error_code ec;
    if (!fs::exists(dir, ec)) {
        std::cout << "  No Dolphin-managed toolchain found for '" << family << "'.\n";
        return true;
    }
    fs::remove_all(dir, ec);
    if (ec) {
        error = "cannot remove " + dir.string() + ": " + ec.message();
        return false;
    }
    std::cout << "  Removed Dolphin toolchain: " << dir.string() << "\n";
    return true;
}

} // namespace dolphin_mcu

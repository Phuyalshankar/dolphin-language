#include "library_manager.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "mcu_toolchain.hpp"

namespace fs = std::filesystem;

namespace dolphin_lib {

namespace {

std::string getenv_str(const char* name) {
    const char* v = std::getenv(name);
    return v ? std::string(v) : std::string();
}

std::string lower_ascii(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string trim_copy(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

bool file_exists(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}

bool dir_exists(const fs::path& p) {
    std::error_code ec;
    return fs::is_directory(p, ec);
}

fs::path home_dir() {
    std::string h = getenv_str("HOME");
    if (h.empty()) h = getenv_str("USERPROFILE");
    if (h.empty()) h = ".";
    return fs::path(h);
}

fs::path dolphin_home_dir() {
    std::string h = getenv_str("DOLPHIN_HOME");
    if (!h.empty()) return fs::path(h);
    return home_dir() / ".dolphin";
}

bool version_greater(const std::string& a, const std::string& b) {
    auto parts = [](const std::string& v) {
        std::vector<long long> out;
        long long cur = 0;
        bool in_num = false;
        for (char c : v) {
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
    auto va = parts(a);
    auto vb = parts(b);
    size_t n = std::max(va.size(), vb.size());
    for (size_t i = 0; i < n; ++i) {
        long long x = i < va.size() ? va[i] : 0;
        long long y = i < vb.size() ? vb[i] : 0;
        if (x != y) return x > y;
    }
    return false;
}

void skip_ws(const std::string& s, size_t& p) {
    while (p < s.size() && (s[p] == ' ' || s[p] == '\t' ||
                            s[p] == '\n' || s[p] == '\r')) {
        ++p;
    }
}

bool parse_json_string(const std::string& s, size_t& p, std::string& out) {
    skip_ws(s, p);
    if (p >= s.size() || s[p] != '"') return false;
    ++p;
    out.clear();
    while (p < s.size()) {
        char c = s[p++];
        if (c == '"') return true;
        if (c != '\\') {
            out.push_back(c);
            continue;
        }
        if (p >= s.size()) return false;
        char esc = s[p++];
        switch (esc) {
            case '"': out.push_back('"'); break;
            case '\\': out.push_back('\\'); break;
            case '/': out.push_back('/'); break;
            case 'b': out.push_back('\b'); break;
            case 'f': out.push_back('\f'); break;
            case 'n': out.push_back('\n'); break;
            case 'r': out.push_back('\r'); break;
            case 't': out.push_back('\t'); break;
            case 'u': {
                if (p + 4 > s.size()) return false;
                unsigned code = 0;
                for (int i = 0; i < 4; ++i) {
                    char h = s[p++];
                    code <<= 4;
                    if (h >= '0' && h <= '9') code |= static_cast<unsigned>(h - '0');
                    else if (h >= 'a' && h <= 'f') code |= static_cast<unsigned>(h - 'a' + 10);
                    else if (h >= 'A' && h <= 'F') code |= static_cast<unsigned>(h - 'A' + 10);
                    else return false;
                }
                if (code < 0x80) {
                    out.push_back(static_cast<char>(code));
                } else if (code < 0x800) {
                    out.push_back(static_cast<char>(0xC0 | (code >> 6)));
                    out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
                } else {
                    out.push_back(static_cast<char>(0xE0 | (code >> 12)));
                    out.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                    out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
                }
                break;
            }
            default: out.push_back(esc); break;
        }
    }
    return false;
}

void skip_json_value(const std::string& s, size_t& p) {
    skip_ws(s, p);
    if (p >= s.size()) return;
    if (s[p] == '"') {
        std::string tmp;
        parse_json_string(s, p, tmp);
        return;
    }
    if (s[p] == '{' || s[p] == '[') {
        char open = s[p];
        char close = (open == '{') ? '}' : ']';
        int depth = 0;
        bool in_string = false;
        while (p < s.size()) {
            char c = s[p++];
            if (in_string) {
                if (c == '\\' && p < s.size()) ++p;
                else if (c == '"') in_string = false;
                continue;
            }
            if (c == '"') {
                in_string = true;
            } else if (c == open) {
                ++depth;
            } else if (c == close) {
                --depth;
                if (depth == 0) break;
            }
        }
        return;
    }
    while (p < s.size() && s[p] != ',' && s[p] != '}' && s[p] != ']') ++p;
}

bool parse_string_array(const std::string& s, size_t& p,
                        std::vector<std::string>& out) {
    skip_ws(s, p);
    if (p >= s.size() || s[p] != '[') return false;
    ++p;
    out.clear();
    while (p < s.size()) {
        skip_ws(s, p);
        if (p < s.size() && s[p] == ']') {
            ++p;
            return true;
        }
        if (p >= s.size() || s[p] != '"') return false;
        std::string item;
        if (!parse_json_string(s, p, item)) return false;
        out.push_back(item);
        skip_ws(s, p);
        if (p < s.size() && s[p] == ',') ++p;
    }
    return false;
}

bool parse_dependency_array(const std::string& s, size_t& p,
                            std::vector<std::string>& out) {
    skip_ws(s, p);
    if (p >= s.size() || s[p] != '[') return false;
    ++p;
    out.clear();
    while (p < s.size()) {
        skip_ws(s, p);
        if (p < s.size() && s[p] == ']') {
            ++p;
            return true;
        }
        if (p >= s.size()) return false;
        if (s[p] == '"') {
            std::string dep;
            if (!parse_json_string(s, p, dep)) return false;
            if (!dep.empty()) out.push_back(dep);
        } else if (s[p] == '{') {
            ++p;
            std::string dep_name;
            while (p < s.size()) {
                skip_ws(s, p);
                if (p < s.size() && s[p] == '}') {
                    ++p;
                    break;
                }
                std::string key;
                if (!parse_json_string(s, p, key)) return false;
                skip_ws(s, p);
                if (p >= s.size() || s[p] != ':') return false;
                ++p;
                skip_ws(s, p);
                if (key == "name") {
                    if (!parse_json_string(s, p, dep_name)) return false;
                } else {
                    skip_json_value(s, p);
                }
                skip_ws(s, p);
                if (p < s.size() && s[p] == ',') {
                    ++p;
                    continue;
                }
                if (p < s.size() && s[p] == '}') {
                    ++p;
                    break;
                }
                return false;
            }
            if (!dep_name.empty()) out.push_back(dep_name);
        } else {
            return false;
        }
        skip_ws(s, p);
        if (p < s.size() && s[p] == ',') ++p;
    }
    return false;
}

bool parse_index_entry(const std::string& s, size_t& p, LibraryInfo& info) {
    skip_ws(s, p);
    if (p >= s.size() || s[p] != '{') return false;
    ++p;
    skip_ws(s, p);
    if (p < s.size() && s[p] == '}') {
        ++p;
        return true;
    }
    while (p < s.size()) {
        std::string key;
        if (!parse_json_string(s, p, key)) return false;
        skip_ws(s, p);
        if (p >= s.size() || s[p] != ':') return false;
        ++p;
        skip_ws(s, p);
        if (key == "name") {
            if (!parse_json_string(s, p, info.name)) return false;
        } else if (key == "version") {
            if (!parse_json_string(s, p, info.version)) return false;
        } else if (key == "author") {
            if (!parse_json_string(s, p, info.author)) return false;
        } else if (key == "sentence") {
            if (!parse_json_string(s, p, info.sentence)) return false;
        } else if (key == "paragraph") {
            if (!parse_json_string(s, p, info.paragraph)) return false;
        } else if (key == "website") {
            if (!parse_json_string(s, p, info.website)) return false;
        } else if (key == "category") {
            if (!parse_json_string(s, p, info.category)) return false;
        } else if (key == "url") {
            if (!parse_json_string(s, p, info.url)) return false;
        } else if (key == "archiveFileName") {
            if (!parse_json_string(s, p, info.archive_file_name)) return false;
        } else if (key == "checksum") {
            if (!parse_json_string(s, p, info.checksum)) return false;
        } else if (key == "architectures") {
            if (!parse_string_array(s, p, info.architectures)) return false;
        } else if (key == "dependencies") {
            if (!parse_dependency_array(s, p, info.dependencies)) return false;
        } else if (key == "size") {
            size_t start = p;
            while (p < s.size() && std::isdigit(static_cast<unsigned char>(s[p]))) ++p;
            info.size = static_cast<uint64_t>(
                std::strtoull(s.substr(start, p - start).c_str(), nullptr, 10));
        } else {
            skip_json_value(s, p);
        }
        skip_ws(s, p);
        if (p < s.size() && s[p] == ',') {
            ++p;
            continue;
        }
        if (p < s.size() && s[p] == '}') {
            ++p;
            return true;
        }
        return false;
    }
    return false;
}

std::map<std::string, LibraryInfo> latest_entries(
    const std::vector<LibraryInfo>& entries) {
    std::map<std::string, LibraryInfo> latest;
    for (const auto& info : entries) {
        if (info.name.empty()) continue;
        std::string key = lower_ascii(info.name);
        auto it = latest.find(key);
        if (it == latest.end() ||
            (it->second.version != info.version &&
             version_greater(info.version, it->second.version))) {
            latest[key] = info;
        }
    }
    return latest;
}

std::string sanitize_folder_name(const std::string& name) {
    std::string out;
    for (char c : name) {
        unsigned char uc = static_cast<unsigned char>(c);
        if (std::isalnum(uc) || c == '_' || c == '-' || c == '.') {
            out.push_back(c);
        } else if (c == ' ' || c == '/') {
            out.push_back('_');
        }
    }
    while (!out.empty() && (out.front() == '.' || out.front() == ' ')) out.erase(out.begin());
    while (!out.empty() && (out.back() == '.' || out.back() == ' ')) out.pop_back();
    if (out.empty()) out = "arduino_library";
    return out;
}

bool read_library_properties(const fs::path& dir,
                             std::string& name, std::string& version,
                             std::string& author) {
    std::ifstream f(dir / "library.properties");
    if (!f) return false;
    std::string line;
    while (std::getline(f, line)) {
        line = trim_copy(line);
        if (line.empty() || line[0] == '#') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = trim_copy(line.substr(0, eq));
        std::string val = trim_copy(line.substr(eq + 1));
        if (key == "name") name = val;
        else if (key == "version") version = val;
        else if (key == "author") author = val;
    }
    return !name.empty();
}

struct TempGuard {
    fs::path path;
    explicit TempGuard(fs::path p) : path(std::move(p)) {}
    ~TempGuard() {
        if (!path.empty()) {
            std::error_code ec;
            fs::remove_all(path, ec);
        }
    }
};

fs::path make_temp_dir(const char* prefix) {
    auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    fs::path dir = fs::temp_directory_path() /
                   (std::string(prefix) + std::to_string(now) + "_" +
                    std::to_string(std::rand() % 10000));
    std::error_code ec;
    fs::create_directories(dir, ec);
    return ec ? fs::path() : dir;
}

fs::path find_file_recursive(const fs::path& root, const std::string& filename) {
    std::error_code ec;
    if (!fs::is_directory(root, ec)) return {};
    fs::path direct = root / filename;
    if (file_exists(direct)) return direct;
    fs::path best;
    for (auto it = fs::recursive_directory_iterator(
             root, fs::directory_options::skip_permission_denied, ec);
         !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        if (it->path().filename() == filename) {
            if (best.empty() || it->path().string().size() < best.string().size())
                best = it->path();
        }
    }
    return best;
}

bool ensure_index_loaded(std::vector<LibraryInfo>& entries,
                         std::string& error, bool verbose) {
    std::string cache = library_index_cache_path();
    if (!file_exists(fs::path(cache))) {
        if (!getenv_str("DOLPHIN_LIBRARY_INDEX").empty()) {
            error = "Library index not found at " + cache +
                    " (DOLPHIN_LIBRARY_INDEX is set)";
            return false;
        }
        if (!update_library_index(error, verbose)) return false;
    }
    return parse_library_index_file(cache, entries, error);
}

std::string strip_sha256_prefix(const std::string& checksum) {
    std::string c = trim_copy(checksum);
    std::string low = lower_ascii(c);
    const std::string prefix = "sha-256:";
    if (low.rfind(prefix, 0) == 0) c = c.substr(prefix.size());
    return lower_ascii(trim_copy(c));
}


bool resolve_library_in_entries(const std::vector<LibraryInfo>& entries,
                                const std::string& query, LibraryInfo& out,
                                std::vector<std::string>& ambiguous,
                                std::string& error) {
    ambiguous.clear();
    std::string q = trim_copy(query);
    if (q.empty()) {
        error = "Library name cannot be empty";
        return false;
    }

    std::string name_part = q;
    std::string version_part;
    size_t at = q.rfind('@');
    if (at != std::string::npos && at > 0) {
        name_part = trim_copy(q.substr(0, at));
        version_part = trim_copy(q.substr(at + 1));
    }

    // Friendly aliases for common short names (also used by Dolphin's
    // Arduino library bridge / project install command).
    static const std::map<std::string, std::string> aliases = {
        {"dht", "DHT sensor library"},
        {"dht11", "DHT sensor library"},
        {"dht22", "DHT sensor library"},
        {"lcd", "LiquidCrystal"},
        {"lcd16x2", "LiquidCrystal"},
        {"i2c-lcd", "LiquidCrystal I2C"},
        {"bmp280", "Adafruit BMP280 Library"},
        {"bmp180", "Adafruit BMP085 Unified"},
        {"servo", "Servo"},
        {"stepper", "Stepper"},
        {"ultrasonic", "NewPing"},
        {"rfid", "MFRC522"},
        {"oled", "Adafruit SSD1306"},
        {"neopixel", "Adafruit NeoPixel"},
        {"wire", "Wire"},
        {"spi", "SPI"},
        {"irremote", "IRremote"},
        {"keypad", "Keypad"},
        {"ds18b20", "DallasTemperature"},
        {"mpu6050", "MPU6050"},
        {"gps", "TinyGPSPlus"},
        {"gsm", "MKRGSM"},
        {"bluetooth", "SoftwareSerial"},
        {"mqtt", "PubSubClient"},
        {"7segment", "SevSeg"},
        {"tm1637", "TM1637Display"},
        {"max7219", "LedControl"},
        {"hx711", "HX711"},
        {"ads1115", "Adafruit ADS1X15"},
        {"pca9685", "Adafruit PWM Servo Driver Library"},
    };
    std::string wanted = lower_ascii(name_part);
    auto alias_it = aliases.find(wanted);
    if (alias_it != aliases.end()) {
        name_part = alias_it->second;
        wanted = lower_ascii(name_part);
    }

    if (!version_part.empty()) {
        for (const auto& info : entries) {
            if (lower_ascii(info.name) == wanted && info.version == version_part) {
                out = info;
                return true;
            }
        }
        error = "Library '" + name_part + "' version '" + version_part +
                "' not found in the Arduino Library Index";
        return false;
    }

    auto latest = latest_entries(entries);
    auto exact = latest.find(wanted);
    if (exact != latest.end()) {
        out = exact->second;
        return true;
    }

    std::vector<std::string> partial;
    for (const auto& kv : latest) {
        if (kv.first.find(wanted) != std::string::npos)
            partial.push_back(kv.second.name);
    }
    std::sort(partial.begin(), partial.end(),
              [](const std::string& a, const std::string& b) {
                  return lower_ascii(a) < lower_ascii(b);
              });
    if (partial.size() == 1) {
        out = latest[lower_ascii(partial[0])];
        return true;
    }
    if (partial.size() > 1) {
        ambiguous = partial;
        error = "Library name '" + query + "' is ambiguous; use a full name";
        return false;
    }
    error = "Library '" + query + "' not found in the Arduino Library Index";
    return false;
}

} // namespace

std::string library_install_dir() {
    std::string override_dir = getenv_str("DOLPHIN_LIBRARY_DIR");
    if (!override_dir.empty()) return override_dir;
#if defined(_WIN32) || defined(__APPLE__)
    std::string user = getenv_str("USERPROFILE");
    if (user.empty()) user = getenv_str("HOME");
    if (user.empty()) user = ".";
    return (fs::path(user) / "Documents" / "Arduino" / "libraries").string();
#else
    return (home_dir() / "Arduino" / "libraries").string();
#endif
}

std::string library_index_cache_path() {
    std::string override_index = getenv_str("DOLPHIN_LIBRARY_INDEX");
    if (!override_index.empty()) return override_index;
    return (dolphin_home_dir() / "library_index.json").string();
}

std::string library_index_url() {
    std::string override_url = getenv_str("DOLPHIN_LIBRARY_INDEX_URL");
    if (!override_url.empty()) return override_url;
    return "https://downloads.arduino.cc/libraries/library_index.tar.bz2";
}

bool parse_library_index_file(const std::string& path,
                              std::vector<LibraryInfo>& out,
                              std::string& error) {
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        error = "Cannot read library index: " + path;
        return false;
    }
    std::string s((std::istreambuf_iterator<char>(f)),
                  std::istreambuf_iterator<char>());
    size_t pos = s.find("\"libraries\"");
    if (pos == std::string::npos) {
        error = "Invalid library index (missing \"libraries\"): " + path;
        return false;
    }
    pos = s.find('[', pos);
    if (pos == std::string::npos) {
        error = "Invalid library index (missing array): " + path;
        return false;
    }
    out.clear();
    size_t p = pos + 1;
    while (p < s.size()) {
        skip_ws(s, p);
        if (p >= s.size()) break;
        if (s[p] == ']') break;
        if (s[p] == ',') {
            ++p;
            continue;
        }
        if (s[p] != '{') {
            error = "Invalid library index entry near offset " + std::to_string(p);
            return false;
        }
        LibraryInfo info;
        if (!parse_index_entry(s, p, info)) {
            error = "Malformed library index entry near offset " + std::to_string(p);
            return false;
        }
        out.push_back(std::move(info));
    }
    return true;
}

bool update_library_index(std::string& error, bool verbose) {
    fs::path temp = make_temp_dir("dolphin_lib_index_");
    if (temp.empty()) {
        error = "Cannot create temporary directory for library index";
        return false;
    }
    TempGuard guard(temp);
    std::string url = library_index_url();
    fs::path archive = temp / "library_index.archive";
    if (verbose) std::cout << "  Downloading library index from " << url << "...\n";
    if (!dolphin_mcu::http_download(url, archive.string(), "", error, verbose))
        return false;
    fs::path extracted = temp / "extracted";
    if (!dolphin_mcu::extract_archive_to(archive.string(), extracted.string(),
                                         error, verbose))
        return false;
    fs::path index_file = find_file_recursive(extracted, "library_index.json");
    if (index_file.empty()) {
        error = "Downloaded library index archive did not contain library_index.json";
        return false;
    }
    fs::path cache = library_index_cache_path();
    std::error_code ec;
    if (cache.has_parent_path()) fs::create_directories(cache.parent_path(), ec);
    fs::path tmp_target = cache;
    tmp_target += ".tmp";
    fs::remove(tmp_target, ec);
    fs::copy_file(index_file, tmp_target,
                  fs::copy_options::overwrite_existing, ec);
    if (ec) {
        error = "Cannot write library index cache: " + ec.message();
        return false;
    }
    fs::remove(cache, ec);
    ec.clear();
    fs::rename(tmp_target, cache, ec);
    if (ec) {
        error = "Cannot finalize library index cache: " + ec.message();
        return false;
    }
    if (verbose) std::cout << "  Library index updated: " << cache.string() << "\n";
    return true;
}

bool ensure_library_index(std::string& error, bool verbose) {
    fs::path cache(library_index_cache_path());
    if (file_exists(cache)) return true;
    if (!getenv_str("DOLPHIN_LIBRARY_INDEX").empty()) {
        error = "Library index not found at " + cache.string() +
                " (DOLPHIN_LIBRARY_INDEX is set)";
        return false;
    }
    return update_library_index(error, verbose);
}

bool search_library_index_file(const std::string& path,
                               const std::string& query,
                               std::vector<LibraryInfo>& results,
                               size_t limit, std::string& error) {
    std::vector<LibraryInfo> entries;
    if (!parse_library_index_file(path, entries, error)) return false;
    auto latest = latest_entries(entries);
    std::string q = lower_ascii(trim_copy(query));
    struct Scored {
        int score;
        LibraryInfo info;
    };
    std::vector<Scored> scored;
    for (const auto& kv : latest) {
        const LibraryInfo& info = kv.second;
        if (q.empty()) {
            scored.push_back({3, info});
            continue;
        }
        std::string lname = kv.first;
        std::string lhay = lname + " " + lower_ascii(info.sentence) + " " +
                           lower_ascii(info.author) + " " +
                           lower_ascii(info.paragraph);
        if (lhay.find(q) == std::string::npos) continue;
        int score = 3;
        if (lname == q) score = 0;
        else if (lname.rfind(q, 0) == 0) score = 1;
        else if (lname.find(q) != std::string::npos) score = 2;
        scored.push_back({score, info});
    }
    std::sort(scored.begin(), scored.end(), [](const Scored& a, const Scored& b) {
        if (a.score != b.score) return a.score < b.score;
        return lower_ascii(a.info.name) < lower_ascii(b.info.name);
    });
    results.clear();
    for (size_t i = 0; i < scored.size() && i < limit; ++i)
        results.push_back(scored[i].info);
    return true;
}

bool search_libraries(const std::string& query,
                      std::vector<LibraryInfo>& results,
                      size_t limit, std::string& error, bool verbose) {
    if (!ensure_library_index(error, verbose)) return false;
    return search_library_index_file(library_index_cache_path(), query,
                                     results, limit, error);
}

bool resolve_library(const std::string& query, LibraryInfo& out,
                     std::vector<std::string>& ambiguous,
                     std::string& error, bool verbose) {
    std::vector<LibraryInfo> entries;
    if (!ensure_index_loaded(entries, error, verbose)) return false;
    return resolve_library_in_entries(entries, query, out, ambiguous, error);
}

bool install_library(const std::string& query, LibraryInfo& installed,
                     std::string& error, bool verbose) {
    std::vector<LibraryInfo> entries;
    if (!ensure_index_loaded(entries, error, verbose)) return false;

    std::vector<std::string> ambiguous;
    LibraryInfo info;
    if (!resolve_library_in_entries(entries, query, info, ambiguous, error)) {
        if (!ambiguous.empty()) {
            error += " (matches:";
            for (size_t i = 0; i < ambiguous.size() && i < 8; ++i)
                error += " " + ambiguous[i];
            if (ambiguous.size() > 8) error += " ...";
            error += ")";
        }
        return false;
    }

    std::set<std::string> installing;
    std::function<bool(const LibraryInfo&)> install_one =
        [&](const LibraryInfo& item) -> bool {
            std::string key = lower_ascii(item.name);
            if (!installing.insert(key).second) return true;

            // Install dependencies from the library index first, recursively.
            for (const auto& dep_name : item.dependencies) {
                LibraryInfo dep_info;
                std::vector<std::string> dep_ambiguous;
                std::string dep_error;
                if (!resolve_library_in_entries(entries, dep_name, dep_info,
                                                dep_ambiguous, dep_error)) {
                    error = "Dependency '" + dep_name + "' of '" + item.name +
                            "' cannot be resolved: " + dep_error;
                    return false;
                }
                if (!install_one(dep_info)) return false;
            }

            if (item.url.empty()) {
                error = "Library '" + item.name +
                        "' has no download URL in the index";
                return false;
            }

            fs::path temp = make_temp_dir("dolphin_lib_install_");
            if (temp.empty()) {
                error = "Cannot create temporary directory for library install";
                return false;
            }
            TempGuard guard(temp);

            std::string suffix = ".zip";
            size_t dot = item.archive_file_name.rfind('.');
            if (dot != std::string::npos)
                suffix = item.archive_file_name.substr(dot);
            fs::path archive = temp / (sanitize_folder_name(item.name) + "-" +
                                       sanitize_folder_name(item.version) + suffix);
            if (verbose) {
                std::cout << "  Downloading " << item.name << " "
                          << item.version << " from " << item.url << "...\n";
            }
            if (!dolphin_mcu::http_download(item.url, archive.string(),
                                            strip_sha256_prefix(item.checksum),
                                            error, verbose))
                return false;

            fs::path extracted = temp / "extracted";
            if (!dolphin_mcu::extract_archive_to(archive.string(),
                                                 extracted.string(),
                                                 error, verbose))
                return false;
            fs::path props = find_file_recursive(extracted, "library.properties");
            if (props.empty()) {
                error = "Downloaded library archive for '" + item.name +
                        "' does not contain library.properties";
                return false;
            }
            fs::path source_root = props.parent_path();

            fs::path libs_dir(library_install_dir());
            std::error_code ec;
            fs::create_directories(libs_dir, ec);
            if (ec) {
                error = "Cannot create library directory " + libs_dir.string() +
                        ": " + ec.message();
                return false;
            }

            // Remove a previously installed copy with the same library name.
            if (dir_exists(libs_dir)) {
                for (const auto& entry : fs::directory_iterator(libs_dir, ec)) {
                    if (ec) break;
                    if (!entry.is_directory(ec)) continue;
                    std::string n, v, a;
                    if (read_library_properties(entry.path(), n, v, a) &&
                        lower_ascii(n) == lower_ascii(item.name)) {
                        std::error_code rec;
                        fs::remove_all(entry.path(), rec);
                    }
                }
            }

            fs::path dest = libs_dir / sanitize_folder_name(item.name);
            fs::remove_all(dest, ec);
            ec.clear();
            fs::copy(source_root, dest,
                     fs::copy_options::recursive |
                         fs::copy_options::overwrite_existing,
                     ec);
            if (ec) {
                error = "Cannot install library to " + dest.string() +
                        ": " + ec.message();
                return false;
            }
            if (!file_exists(dest / "library.properties")) {
                error = "Library installation failed: missing library.properties in " +
                        dest.string();
                return false;
            }
            return true;
        };

    if (!install_one(info)) return false;
    installed = info;
    return true;
}

std::vector<InstalledLibrary> list_installed_libraries() {
    std::vector<InstalledLibrary> result;
    std::set<std::string> seen_dirs;
    std::vector<fs::path> roots = {fs::path(library_install_dir())};
    fs::path managed = dolphin_home_dir() / "libraries";
    if (managed != roots[0] && dir_exists(managed)) roots.push_back(managed);

    for (const auto& root : roots) {
        std::error_code ec;
        if (!dir_exists(root)) continue;
        for (const auto& entry : fs::directory_iterator(root, ec)) {
            if (ec) break;
            if (!entry.is_directory(ec)) continue;
            std::error_code canon_ec;
            std::string canonical = fs::weakly_canonical(entry.path(), canon_ec).string();
            if (canon_ec) canonical = entry.path().string();
            if (!seen_dirs.insert(lower_ascii(canonical)).second) continue;
            std::string name, version, author;
            if (!read_library_properties(entry.path(), name, version, author)) {
                // Legacy library without library.properties: include it if it
                // has at least one header, using the folder name.
                bool has_header = false;
                for (auto it = fs::recursive_directory_iterator(
                         entry.path(),
                         fs::directory_options::skip_permission_denied, ec);
                     !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
                    if (!it->is_regular_file(ec)) continue;
                    std::string ext = it->path().extension().string();
                    if (ext == ".h" || ext == ".hpp") { has_header = true; break; }
                }
                if (!has_header) continue;
                name = entry.path().filename().string();
                version = "unknown";
            }
            result.push_back({name, version, author, entry.path().string()});
        }
    }
    std::sort(result.begin(), result.end(),
              [](const InstalledLibrary& a, const InstalledLibrary& b) {
                  return lower_ascii(a.name) < lower_ascii(b.name);
              });
    return result;
}

bool remove_library(const std::string& name, std::string& error) {
    std::string wanted = lower_ascii(trim_copy(name));
    if (wanted.empty()) {
        error = "Library name cannot be empty";
        return false;
    }
    bool removed = false;
    for (const auto& lib : list_installed_libraries()) {
        std::string folder = fs::path(lib.path).filename().string();
        if (lower_ascii(lib.name) == wanted || lower_ascii(folder) == wanted) {
            std::error_code ec;
            fs::remove_all(fs::path(lib.path), ec);
            if (ec) {
                error = "Cannot remove " + lib.path + ": " + ec.message();
                return false;
            }
            removed = true;
        }
    }
    if (!removed) {
        error = "Library '" + name + "' is not installed";
        return false;
    }
    return true;
}

} // namespace dolphin_lib

/**
 * lib_parser.cpp — Arduino Library Header Parser & Dolphin Wrapper Generator
 *
 * Flow:
 *   dolphin install LiquidCrystal
 *       → arduino-cli lib install "LiquidCrystal"
 *       → find LiquidCrystal.h in arduino-cli library path
 *       → parse classes / methods / constructors from header
 *       → generate ~/.dolphin/wrappers/<name>.dlib  (Dolphin lib descriptor)
 *
 * The .dlib file is a simple JSON-like descriptor:
 *   { "lib": "LiquidCrystal", "include": "LiquidCrystal.h",
 *     "classes": [{ "name": "LiquidCrystal", "alias": "LCD",
 *                   "ctors": [[int,int,int,int,int,int]],
 *                   "methods": [{"name":"begin","args":2},{"name":"print","args":1},...] }] }
 *
 * When the user writes:
 *   import LCD from "lcd"
 *   var display = LCD(12, 11, 5, 4, 3, 2)
 *   display.begin(16, 2)
 *   display.print("Hello!")
 *
 * The generator resolves the .dlib and emits:
 *   #include <LiquidCrystal.h>
 *   LiquidCrystal display(12, 11, 5, 4, 3, 2);
 *   display.begin(16, 2);
 *   display.print("Hello!");
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <filesystem>
#include <regex>
#include <cstdlib>

namespace fs = std::filesystem;

// ─── Structures ───────────────────────────────────────────────────────────────

struct MethodInfo {
    std::string name;
    std::string return_type;
    std::vector<std::string> param_types;
    bool is_constructor = false;
};

struct ClassInfo {
    std::string name;
    std::string alias;          // Dolphin-friendly alias (e.g. LCD, DHT, BMP)
    std::string header_file;    // e.g. LiquidCrystal.h
    std::string arduino_name;   // Arduino class name (may differ from alias)
    std::vector<MethodInfo> methods;
    std::vector<MethodInfo> constructors;
};

struct LibDescriptor {
    std::string lib_name;       // e.g. "LiquidCrystal"
    std::string include_file;   // e.g. "LiquidCrystal.h"
    std::vector<ClassInfo> classes;
};

// ─── Known library alias map ──────────────────────────────────────────────────
// Maps dolphin import alias → { arduino lib name, header, class name }
static const std::map<std::string, std::tuple<std::string,std::string,std::string>> KNOWN_LIBS = {
    // alias              arduino lib name        header               arduino class
    {"lcd",              {"LiquidCrystal",       "LiquidCrystal.h",   "LiquidCrystal"}},
    {"lcd16x2",          {"LiquidCrystal",       "LiquidCrystal.h",   "LiquidCrystal"}},
    {"i2c-lcd",          {"LiquidCrystal I2C",   "LiquidCrystal_I2C.h","LiquidCrystal_I2C"}},
    {"dht11",            {"DHT sensor library",  "DHT.h",             "DHT"}},
    {"dht",              {"DHT sensor library",  "DHT.h",             "DHT"}},
    {"bmp280",           {"Adafruit BMP280 Library","Adafruit_BMP280.h","Adafruit_BMP280"}},
    {"bmp180",           {"Adafruit BMP085 Unified","Adafruit_BMP085.h","Adafruit_BMP085"}},
    {"servo",            {"Servo",               "Servo.h",           "Servo"}},
    {"stepper",          {"Stepper",             "Stepper.h",         "Stepper"}},
    {"ultrasonic",       {"NewPing",             "NewPing.h",         "NewPing"}},
    {"rfid",             {"MFRC522",             "MFRC522.h",         "MFRC522"}},
    {"oled",             {"Adafruit SSD1306",    "Adafruit_SSD1306.h","Adafruit_SSD1306"}},
    {"neopixel",         {"Adafruit NeoPixel",   "Adafruit_NeoPixel.h","Adafruit_NeoPixel"}},
    {"wire",             {"Wire",                "Wire.h",            "TwoWire"}},
    {"spi",              {"SPI",                 "SPI.h",             "SPIClass"}},
    {"irremote",         {"IRremote",            "IRremote.h",        "IRrecv"}},
    {"keypad",           {"Keypad",              "Keypad.h",          "Keypad"}},
    {"ds18b20",          {"DallasTemperature",   "DallasTemperature.h","DallasTemperature"}},
    {"mpu6050",          {"MPU6050",             "MPU6050.h",         "MPU6050"}},
    {"gps",              {"TinyGPSPlus",         "TinyGPSPlus.h",     "TinyGPSPlus"}},
    {"gsm",              {"MKRGSM",              "MKRGSM.h",          "GSM"}},
    {"bluetooth",        {"SoftwareSerial",      "SoftwareSerial.h",  "SoftwareSerial"}},
    {"mqtt",             {"PubSubClient",        "PubSubClient.h",    "PubSubClient"}},
    {"7segment",         {"SevSeg",              "SevSeg.h",          "SevSeg"}},
    {"tm1637",           {"TM1637Display",       "TM1637Display.h",   "TM1637Display"}},
    {"max7219",          {"LedControl",          "LedControl.h",      "LedControl"}},
    {"hx711",            {"HX711",               "HX711.h",           "HX711"}},
    {"ads1115",          {"Adafruit ADS1X15",    "Adafruit_ADS1X15.h","Adafruit_ADS1115"}},
    {"pca9685",          {"Adafruit PWM Servo Driver Library","Adafruit_PWMServoDriver.h","Adafruit_PWMServoDriver"}},
};

// ─── Path helpers ─────────────────────────────────────────────────────────────

static std::string get_dolphin_dir() {
    const char* home = std::getenv("USERPROFILE");
    if (!home) home = std::getenv("HOME");
    std::string dir = std::string(home ? home : ".") + "/.dolphin";
    fs::create_directories(dir + "/wrappers");
    return dir;
}

// Find where arduino-cli keeps libraries
static std::string get_arduino_lib_dir() {
    // Try to get from arduino-cli config
#ifdef _WIN32
    FILE* pipe = _popen("arduino-cli config get directories.data 2>nul", "r");
#else
    FILE* pipe = popen("arduino-cli config get directories.data 2>/dev/null", "r");
#endif
    std::string data_dir;
    if (pipe) {
        char buf[512];
        while (fgets(buf, sizeof(buf), pipe)) data_dir += buf;
#ifdef _WIN32
        _pclose(pipe);
#else
        pclose(pipe);
#endif
        // trim
        while (!data_dir.empty() && (data_dir.back() == '\n' || data_dir.back() == '\r' || data_dir.back() == ' '))
            data_dir.pop_back();
    }

    // Common paths to check
    std::vector<std::string> candidates;
    if (!data_dir.empty()) {
        candidates.push_back(data_dir + "/libraries");
    }
    const char* home = std::getenv("USERPROFILE");
    if (!home) home = std::getenv("HOME");
    if (home) {
        candidates.push_back(std::string(home) + "/Documents/Arduino/libraries");
        candidates.push_back(std::string(home) + "/AppData/Local/Arduino15/libraries");
        candidates.push_back(std::string(home) + "/.arduino15/libraries");
    }
    candidates.push_back("C:/Users/USER/AppData/Local/Arduino15/libraries");
    candidates.push_back("C:/Users/USER/Documents/Arduino/libraries");

    for (const auto& p : candidates) {
        if (fs::exists(p)) return p;
    }
    return "";
}

// ─── Simple C++ Header Parser ─────────────────────────────────────────────────

struct ParsedMethod {
    std::string name;
    std::string return_type;
    int param_count;
    std::vector<std::string> param_names;
    std::vector<std::string> param_types;
};

struct ParsedClass {
    std::string name;
    std::vector<ParsedMethod> constructors;
    std::vector<ParsedMethod> methods;
};

// Extract methods from a C++ header file (simplified regex-based parser)
static std::vector<ParsedClass> parse_header(const std::string& header_path,
                                              const std::string& class_name) {
    std::ifstream f(header_path);
    if (!f.is_open()) return {};

    std::string content((std::istreambuf_iterator<char>(f)),
                         std::istreambuf_iterator<char>());
    f.close();

    std::vector<ParsedClass> result;
    ParsedClass cls;
    cls.name = class_name;

    // Find class body
    std::regex class_re("class\\s+" + class_name + R"(\s*[:{])");
    std::smatch cm;
    if (!std::regex_search(content, cm, class_re)) {
        // Class not found in header — still return empty class (use known methods)
        result.push_back(cls);
        return result;
    }

    // Extract public section
    size_t class_pos = cm.position();
    size_t scan = class_pos;
    size_t body_start = content.find('{', scan);
    if (body_start == std::string::npos) {
        result.push_back(cls);
        return result;
    }

    // Scan for public methods (simple line-by-line)
    std::istringstream iss(content.substr(body_start));
    std::string line;
    bool is_public = false;

    // Regex for method signatures
    std::regex method_re(
        R"(^\s*([\w:*&<>]+\s+)?(~?)" + class_name +
        R"(\s*\(([^)]*)\)|[\w:*&<>]+\s+(\w+)\s*\(([^)]*)\))\s*;)"
    );

    std::regex pub_re(R"(^\s*public\s*:)");
    std::regex prv_re(R"(^\s*(private|protected)\s*:)");

    while (std::getline(iss, line)) {
        if (std::regex_search(line, pub_re)) { is_public = true; continue; }
        if (std::regex_search(line, prv_re)) { is_public = false; continue; }
        if (!is_public) continue;

        std::smatch m;
        if (!std::regex_search(line, m, method_re)) continue;

        ParsedMethod pm;

        // Is it a constructor?
        bool is_ctor = (line.find(class_name + "(") != std::string::npos &&
                        line.find("~") == std::string::npos);

        if (is_ctor) {
            pm.name = class_name;
            std::string params_str;
            size_t lp = line.find('(');
            size_t rp = line.find(')', lp);
            if (lp != std::string::npos && rp != std::string::npos) {
                params_str = line.substr(lp+1, rp-lp-1);
                while (!params_str.empty() && params_str.front() == ' ') params_str.erase(0,1);
            }
            if (params_str.empty() || params_str == "void") {
                pm.param_count = 0;
            } else {
                pm.param_count = 1;
                for (char c : params_str) if (c == ',') pm.param_count++;
            }
            cls.constructors.push_back(pm);
        } else {
            size_t lp = line.find('(');
            if (lp == std::string::npos) continue;

            std::string before = line.substr(0, lp);
            size_t last_space = before.rfind(' ');
            std::string method_name = (last_space != std::string::npos)
                ? before.substr(last_space + 1) : before;
            while (!method_name.empty() && method_name.back() == ' ') method_name.pop_back();
            if (method_name.empty() || method_name == class_name) continue;

            if (!method_name.empty() && method_name[0] == '~') continue;

            pm.name = method_name;

            size_t rp = line.find(')', lp);
            std::string params_str;
            if (rp != std::string::npos)
                params_str = line.substr(lp+1, rp-lp-1);
            if (params_str.empty() || params_str.find_first_not_of(" \t") == std::string::npos
                || params_str == "void") {
                pm.param_count = 0;
            } else {
                pm.param_count = 1;
                for (char c : params_str) if (c == ',') pm.param_count++;
            }

            cls.methods.push_back(pm);
        }
    }

    result.push_back(cls);
    return result;
}

// ─── Descriptor Writer ────────────────────────────────────────────────────────

static void write_dlib(const std::string& alias,
                        const std::string& lib_name,
                        const std::string& include_file,
                        const std::string& class_name,
                        const std::vector<ParsedClass>& classes,
                        const std::string& dlib_path) {
    std::ofstream out(dlib_path);
    out << "{\n";
    out << "  \"alias\": \"" << alias << "\",\n";
    out << "  \"lib\": \"" << lib_name << "\",\n";
    out << "  \"include\": \"" << include_file << "\",\n";
    out << "  \"class\": \"" << class_name << "\",\n";
    out << "  \"constructors\": [";
    if (!classes.empty()) {
        bool first_ctor = true;
        for (const auto& ctor : classes[0].constructors) {
            if (!first_ctor) out << ", ";
            out << ctor.param_count;
            first_ctor = false;
        }
    }
    out << "],\n";
    out << "  \"methods\": [\n";
    if (!classes.empty()) {
        bool first = true;
        for (const auto& m : classes[0].methods) {
            if (!first) out << ",\n";
            out << "    {\"name\": \"" << m.name << "\", \"params\": " << m.param_count << "}";
            first = false;
        }
    }
    out << "\n  ]\n";
    out << "}\n";
    out.close();
}

// ─── Known fallback methods (if header parse fails) ──────────────────────────

static std::vector<ParsedMethod> get_fallback_methods(const std::string& alias) {
    std::vector<ParsedMethod> methods;
    auto add = [&](const std::string& name, int params) {
        ParsedMethod m; m.name = name; m.param_count = params;
        methods.push_back(m);
    };

    if (alias == "lcd" || alias == "lcd16x2" || alias == "i2c-lcd") {
        add("begin", 2);
        add("print", 1);
        add("clear", 0);
        add("setCursor", 2);
        add("home", 0);
        add("noDisplay", 0);
        add("display", 0);
        add("noBlink", 0);
        add("blink", 0);
        add("noCursor", 0);
        add("cursor", 0);
        add("scrollDisplayLeft", 0);
        add("scrollDisplayRight", 0);
        add("createChar", 2);
        add("write", 1);
        add("backlight", 0);
        add("noBacklight", 0);
    } else if (alias == "dht" || alias == "dht11") {
        add("begin", 0);
        add("readTemperature", 0);
        add("readHumidity", 0);
        add("readTemperatureF", 0);
        add("computeHeatIndex", 3);
        add("isnan", 1);
    } else if (alias == "bmp280") {
        add("begin", 0);
        add("readTemperature", 0);
        add("readPressure", 0);
        add("readAltitude", 1);
        add("readSeaLevel", 1);
        add("setSampling", 5);
        add("takeForcedMeasurement", 0);
    } else if (alias == "servo") {
        add("attach", 1);
        add("write", 1);
        add("writeMicroseconds", 1);
        add("read", 0);
        add("attached", 0);
        add("detach", 0);
    } else if (alias == "oled") {
        add("begin", 2);
        add("clearDisplay", 0);
        add("display", 0);
        add("setTextSize", 1);
        add("setTextColor", 1);
        add("setCursor", 2);
        add("print", 1);
        add("println", 1);
        add("drawPixel", 3);
        add("drawLine", 5);
        add("drawRect", 5);
        add("fillRect", 5);
        add("drawCircle", 4);
        add("fillCircle", 4);
        add("drawBitmap", 6);
        add("invertDisplay", 1);
        add("dim", 1);
    } else if (alias == "neopixel") {
        add("begin", 0);
        add("show", 0);
        add("setPixelColor", 4);
        add("clear", 0);
        add("fill", 3);
        add("setBrightness", 1);
        add("numPixels", 0);
        add("getPixelColor", 1);
        add("Color", 3);
    } else if (alias == "ultrasonic") {
        add("ping_cm", 0);
        add("ping_in", 0);
        add("ping", 0);
        add("ping_median", 1);
    } else if (alias == "rfid") {
        add("PCD_Init", 0);
        add("PICC_IsNewCardPresent", 0);
        add("PICC_ReadCardSerial", 0);
        add("PICC_HaltA", 0);
        add("PCD_StopCrypto1", 0);
    } else if (alias == "stepper") {
        add("setSpeed", 1);
        add("step", 1);
    } else if (alias == "mpu6050") {
        add("begin", 0);
        add("getMotion6", 6);
        add("getAcceleration", 3);
        add("getRotation", 3);
        add("getTemperature", 0);
        add("setFullScaleAccelRange", 1);
        add("setFullScaleGyroRange", 1);
    } else if (alias == "gps") {
        add("encode", 1);
        add("location", 0);
        add("date", 0);
        add("time", 0);
        add("speed", 0);
        add("altitude", 0);
        add("satellites", 0);
        add("distanceBetween", 4);
    } else if (alias == "hx711") {
        add("begin", 2);
        add("set_scale", 1);
        add("tare", 0);
        add("get_units", 1);
        add("get_value", 1);
        add("is_ready", 0);
    } else if (alias == "tm1637") {
        add("begin", 0);
        add("setBrightness", 2);
        add("showNumberDec", 2);
        add("showNumberDecEx", 4);
        add("setSegments", 2);
        add("clear", 0);
    }
    return methods;
}

// ─── Public API ───────────────────────────────────────────────────────────────

bool generate_lib_wrapper(const std::string& alias_lower) {
    auto it = KNOWN_LIBS.find(alias_lower);
    if (it == KNOWN_LIBS.end()) {
        std::cerr << "  [warn] Unknown library alias '" << alias_lower
                  << "' — no wrapper generated.\n"
                  << "         Supported: lcd, i2c-lcd, dht, dht11, bmp280,\n"
                  << "                    servo, stepper, oled, neopixel,\n"
                  << "                    ultrasonic, rfid, mpu6050, gps,\n"
                  << "                    hx711, tm1637, keypad ...\n";
        return false;
    }

    const auto& [lib_name, include_file, class_name] = it->second;

    std::string dolphin_dir = get_dolphin_dir();
    std::string dlib_path = dolphin_dir + "/wrappers/" + alias_lower + ".dlib";

    std::vector<ParsedClass> parsed;
    std::string lib_dir = get_arduino_lib_dir();
    if (!lib_dir.empty()) {
        try {
            for (const auto& entry : fs::recursive_directory_iterator(lib_dir)) {
                if (entry.path().filename().string() == include_file) {
                    std::cout << "  Parsing header: " << entry.path().string() << "\n";
                    parsed = parse_header(entry.path().string(), class_name);
                    break;
                }
            }
        } catch (...) {}
    }

    if (parsed.empty() || parsed[0].methods.empty()) {
        std::cout << "  Using built-in method signatures for '" << alias_lower << "'\n";
        ParsedClass cls;
        cls.name = class_name;
        cls.methods = get_fallback_methods(alias_lower);
        ParsedMethod ctor;
        ctor.name = class_name;
        ctor.param_count = 0;
        cls.constructors.push_back(ctor);
        ctor.param_count = 2; cls.constructors.push_back(ctor);
        ctor.param_count = 3; cls.constructors.push_back(ctor);
        ctor.param_count = 4; cls.constructors.push_back(ctor);
        ctor.param_count = 5; cls.constructors.push_back(ctor);
        ctor.param_count = 6; cls.constructors.push_back(ctor);
        parsed.push_back(cls);
    }

    write_dlib(alias_lower, lib_name, include_file, class_name, parsed, dlib_path);
    std::cout << "  Wrapper generated: " << dlib_path << "\n";
    return true;
}

std::pair<std::string, std::string> load_lib_descriptor(const std::string& alias_lower) {
    std::string dolphin_dir = get_dolphin_dir();
    std::string dlib_path = dolphin_dir + "/wrappers/" + alias_lower + ".dlib";

    auto it = KNOWN_LIBS.find(alias_lower);

    if (!fs::exists(dlib_path)) {
        if (it != KNOWN_LIBS.end()) {
            const auto& [lib_name, include_file, class_name] = it->second;
            return {include_file, class_name};
        }
        return {"", ""};
    }

    std::ifstream f(dlib_path);
    std::string content((std::istreambuf_iterator<char>(f)),
                         std::istreambuf_iterator<char>());
    f.close();

    auto extract = [&](const std::string& key) -> std::string {
        std::string pat = "\"" + key + "\": \"";
        size_t pos = content.find(pat);
        if (pos == std::string::npos) return "";
        pos += pat.size();
        size_t end = content.find("\"", pos);
        if (end == std::string::npos) return "";
        return content.substr(pos, end - pos);
    };

    std::string include_file = extract("include");
    std::string class_name   = extract("class");

    if (include_file.empty() && it != KNOWN_LIBS.end()) {
        const auto& [lib_name, inc, cls] = it->second;
        include_file = inc;
        class_name   = cls;
    }
    return {include_file, class_name};
}

std::string get_arduino_class_name(const std::string& alias_lower) {
    auto [inc, cls] = load_lib_descriptor(alias_lower);
    return cls;
}

std::string get_arduino_include(const std::string& alias_lower) {
    auto [inc, cls] = load_lib_descriptor(alias_lower);
    return inc;
}

#include "utils.hpp"

static void add_library_to_manifest(const std::string& alias, const std::string& lib_name) {
    std::vector<std::string> manifests = {"package.json", "dolphin.json"};
    for (const auto& m : manifests) {
        if (fs::exists(m)) {
            if (inject_into_json_manifest(m, "dependencies", alias, "latest")) {
                std::cout << "  \033[32m[updated]\033[0m " << m << " (added dependency: " << alias << ")\n";
            }
        }
    }
}

int dolphin_lib_install(const std::string& alias) {
    std::string alias_lower = alias;
    std::transform(alias_lower.begin(), alias_lower.end(), alias_lower.begin(), ::tolower);

    auto it = KNOWN_LIBS.find(alias_lower);
    std::string lib_name = alias;
    if (it != KNOWN_LIBS.end()) {
        lib_name = std::get<0>(it->second);
    }

    std::string install_cmd = "arduino-cli lib install \"" + lib_name + "\"";
    std::cout << "  Installing: " << lib_name << " ...\n";
    int rc = std::system(install_cmd.c_str());
    if (rc != 0) {
        std::cerr << "  [error] arduino-cli install failed for '" << lib_name << "'\n";
        return rc;
    }

    generate_lib_wrapper(alias_lower);
    add_library_to_manifest(alias_lower, lib_name);
    return 0;
}

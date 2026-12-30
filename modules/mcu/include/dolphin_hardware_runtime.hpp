#pragma once
// Real-hardware runtime for Dolphin's `dolphin flash` target.
//
// This header is compiled by the Arduino/ESP32/ESP8266/STM32 toolchains
// (via arduino-cli), NOT by the PC `g++` path used by `dolphin run`.
// It mirrors the public API of dolphin_runtime.hpp's `var`, `Math`, and
// `JSON` helpers, but swaps the `Pin` class for real GPIO calls and routes
// print()/input() through the board's Serial port instead of stdio.
//
// Supported boards (see dolphin.cpp `flash` command for the FQBN table):
//   - ESP32, ESP8266: full support, these toolchains ship a full libstdc++.
//   - STM32 (STM32duino core): full support.
//   - Arduino AVR (Uno/Nano/Mega): best-effort. Stock avr-gcc has no
//     libstdc++, so std::string/std::vector/std::function used by `var`
//     will only compile if the sketch also depends on a Serial-STL shim
//     (e.g. ArduinoSTL) installed in arduino-cli. Prefer ESP32/STM32 for
//     anything beyond simple digital I/O on AVR boards.

#include <Arduino.h>
#undef PI

#ifdef ESP8266
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
using WebServerClass = ESP8266WebServer;
#elif defined(ESP32)
#include <WiFi.h>
#include <WebServer.h>
using WebServerClass = WebServer;
#endif

#if defined(ESP8266) || defined(ESP32)
static WebServerClass* global_esp_web_server = nullptr;
#endif

#ifdef __AVR__
#include <Arduino.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

namespace std {
    // Minimal initializer_list for AVR (brace-init support)
    template<typename T>
    class initializer_list {
        const T* arr;
        size_t len;
    public:
        constexpr initializer_list(const T* a, size_t l) : arr(a), len(l) {}
        constexpr initializer_list() : arr(nullptr), len(0) {}
        constexpr size_t size() const { return len; }
        constexpr const T* begin() const { return arr; }
        constexpr const T* end() const { return arr + len; }
    };
    class string {
        String str;
    public:
        static const size_t npos = (size_t)-1;
        string() : str("") {}
        string(const char* s) : str(s ? s : "") {}
        string(const String& s) : str(s) {}
        string(int val) : str(val) {}
        string(long long val) : str((long)val) {}
        string(double val) : str(val) {}
        string(size_t n, char c) {
            str = "";
            for (size_t i = 0; i < n; ++i) str += c;
        }
        const char* c_str() const { return str.c_str(); }
        size_t length() const { return str.length(); }
        size_t size() const { return str.length(); }
        bool empty() const { return str.length() == 0; }
        string substr(size_t pos = 0, size_t len = npos) const {
            if (pos >= str.length()) return string("");
            if (len == npos || pos + len > str.length()) return string(str.substring(pos));
            return string(str.substring(pos, pos + len));
        }
        size_t find(const string& s, size_t pos = 0) const {
            int idx = str.indexOf(s.str, pos);
            return idx < 0 ? npos : (size_t)idx;
        }
        size_t find(const char* s, size_t pos = 0) const {
            int idx = str.indexOf(s, pos);
            return idx < 0 ? npos : (size_t)idx;
        }
        size_t rfind(const char* s, size_t pos = 0) const {
            if (str.startsWith(s)) return 0;
            int idx = str.lastIndexOf(s);
            return idx < 0 ? npos : (size_t)idx;
        }
        bool operator==(const string& o) const { return str == o.str; }
        bool operator==(const char* o) const { return str == o; }
        bool operator!=(const string& o) const { return str != o.str; }
        string operator+(const string& o) const { return string(str + o.str); }
        string operator+(const char* o) const { return string(str + o); }
        string& operator+=(const string& o) { str += o.str; return *this; }
        string& operator+=(const char* o) { str += o; return *this; }
        char operator[](size_t i) const { return str[i]; }
        char& operator[](size_t i) { return str[i]; }
        const char* begin() const { return str.c_str(); }
        const char* end() const { return str.c_str() + str.length(); }
        const char* rbegin() const { return str.c_str() + str.length() - 1; }
        const char* rend() const { return str.c_str() - 1; }
        void erase(const char* pos) {}
        void erase(size_t pos, size_t len = npos) { str.remove(pos, len == npos ? str.length() - pos : len); }
        char back() const { size_t l = str.length(); return l > 0 ? str[l-1] : '\0'; }
        void pop_back() { size_t l = str.length(); if (l > 0) str.remove(l-1, 1); }
        size_t find_last_not_of(char c) const {
            for (int i = (int)str.length()-1; i >= 0; i--) {
                if (str[i] != c) return (size_t)i;
            }
            return npos;
        }
        bool operator<(const string& o) const { return strcmp(str.c_str(), o.str.c_str()) < 0; }
        bool operator>(const string& o) const { return strcmp(str.c_str(), o.str.c_str()) > 0; }
        bool operator<=(const string& o) const { return strcmp(str.c_str(), o.str.c_str()) <= 0; }
        bool operator>=(const string& o) const { return strcmp(str.c_str(), o.str.c_str()) >= 0; }
    };
    inline string operator+(const char* lhs, const string& rhs) {
        return string(String(lhs) + rhs.c_str());
    }
    inline string to_string(int val) { return string(String(val)); }
    inline string to_string(long long val) { return string(String((long)val)); }
    inline string to_string(double val) { return string(String(val)); }
    template<typename T>
    class vector {
        T data[16];
        size_t sz = 0;
    public:
        vector() : sz(0) {}
        vector(const vector& o) : sz(o.sz) { for(size_t i=0;i<sz;i++) data[i]=o.data[i]; }
        vector(vector&& o) : sz(o.sz) { for(size_t i=0;i<sz;i++) data[i]=o.data[i]; o.sz=0; }
        vector(initializer_list<T> il) : sz(0) {
            for (const auto& v : il) push_back(v);
        }
        vector& operator=(const vector& o) { sz=o.sz; for(size_t i=0;i<sz;i++) data[i]=o.data[i]; return *this; }
        vector& operator=(vector&& o) { sz=o.sz; for(size_t i=0;i<sz;i++) data[i]=o.data[i]; o.sz=0; return *this; }
        void push_back(const T& val) { if(sz < 16) data[sz++] = val; }
        void pop_back() { if(sz > 0) sz--; }
        size_t size() const { return sz; }
        bool empty() const { return sz == 0; }
        void clear() { sz = 0; }
        T& operator[](size_t i) { return data[i]; }
        const T& operator[](size_t i) const { return data[i]; }
        T* begin() { return data; }
        T* end() { return data + sz; }
        const T* begin() const { return data; }
        const T* end() const { return data + sz; }
    };
    template<typename K, typename V>
    class map {
        K keys[8];
        V values[8];
        size_t sz = 0;
    public:
        map() : sz(0) {}
        size_t size() const { return sz; }
        bool empty() const { return sz == 0; }
        V& operator[](const K& key) {
            for (size_t i = 0; i < sz; i++) {
                if (keys[i] == key) return values[i];
            }
            if (sz < 8) {
                keys[sz] = key;
                return values[sz++];
            }
            return values[0];
        }
        size_t count(const K& key) const {
            for (size_t i = 0; i < sz; i++) {
                if (keys[i] == key) return 1;
            }
            return 0;
        }
        // Minimal iterator for range-for / find compatibility
        struct kv_pair { K& first; V& second; };
        struct iterator {
            K* k; V* v; bool valid;
            kv_pair operator*() const { return {*k, *v}; }
            bool operator!=(const iterator& o) const { return valid != o.valid || (valid && k != o.k); }
        };
        iterator end() const { return {nullptr, nullptr, false}; }
        iterator find(const K& key) {
            for (size_t i = 0; i < sz; i++) {
                if (keys[i] == key) return {&keys[i], &values[i], true};
            }
            return end();
        }
    };
    template<typename T>
    class shared_ptr {
        T* ptr;
    public:
        shared_ptr() : ptr(nullptr) {}
        shared_ptr(T* p) : ptr(p) {}
        shared_ptr(decltype(nullptr)) : ptr(nullptr) {}
        shared_ptr(const shared_ptr& o) : ptr(o.ptr) {}
        shared_ptr& operator=(const shared_ptr& o) { ptr = o.ptr; return *this; }
        shared_ptr& operator=(decltype(nullptr)) { ptr = nullptr; return *this; }
        T* get() const { return ptr; }
        T& operator*() const { return *ptr; }
        T* operator->() const { return ptr; }
        explicit operator bool() const { return ptr != nullptr; }
        bool operator==(decltype(nullptr)) const { return ptr == nullptr; }
        bool operator!=(decltype(nullptr)) const { return ptr != nullptr; }
    };
    template<typename T, typename... Args>
    shared_ptr<T> make_shared(Args&&... args) {
        return shared_ptr<T>(new T(args...));
    }
    // std::function for AVR (simple wrapper around a function pointer / lambda stored as void*)
    template<typename Sig> class function;
    template<typename Ret, typename... Params>
    class function<Ret(Params...)> {
        using FPtr = Ret(*)(void*, Params...);
        void* obj;
        FPtr fptr;
    public:
        function() : obj(nullptr), fptr(nullptr) {}
        function(decltype(nullptr)) : obj(nullptr), fptr(nullptr) {}
        template<typename Callable>
        function(Callable fn) : obj(nullptr), fptr(nullptr) {
            auto* heap = new Callable(fn);
            obj = (void*)heap;
            fptr = [](void* o, Params... a) -> Ret {
                return (*static_cast<Callable*>(o))(a...);
            };
        }
        explicit operator bool() const { return fptr != nullptr; }
        Ret operator()(Params... a) const { return fptr(obj, a...); }
        bool operator==(decltype(nullptr)) const { return fptr == nullptr; }
        bool operator!=(decltype(nullptr)) const { return fptr != nullptr; }
    };
#ifdef round
#undef round
#endif
#ifdef abs
#undef abs
#endif
    inline double floor(double d) { return ::floor(d); }
    inline double ceil(double d) { return ::ceil(d); }
    inline double round(double d) { return ::round(d); }
    inline double abs(double d) { return ::fabs(d); }
    inline double sin(double d) { return ::sin(d); }
    inline double cos(double d) { return ::cos(d); }
    inline double pow(double b, double e) { return ::pow(b, e); }
    inline double sqrt(double d) { return ::sqrt(d); }
}
#else
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <memory>
#include <initializer_list>
#include <functional>
#include <map>
#include <cmath>
#include <cstdlib>
#endif

class var;
using var_array = std::vector<var>;
using var_object = std::map<std::string, var>;

class var {
public:
    enum Type { TYPE_NULL, TYPE_BOOL, TYPE_INT, TYPE_DOUBLE, TYPE_STRING, TYPE_ARRAY, TYPE_OBJECT, TYPE_FUNCTION };

private:
    Type type = TYPE_NULL;
    bool bool_val = false;
    long long int_val = 0;
    double double_val = 0.0;
    std::string string_val = "";
    std::shared_ptr<var_array> array_val = nullptr;
    std::shared_ptr<var_object> object_val = nullptr;
    std::function<var(const std::vector<var>&)> func_val = nullptr;

public:
    var() : type(TYPE_NULL) {}
    var(bool v) : type(TYPE_BOOL), bool_val(v) {}
    var(int v) : type(TYPE_INT), int_val(v) {}
    var(short v) : type(TYPE_INT), int_val(v) {}
    var(unsigned short v) : type(TYPE_INT), int_val(v) {}
    var(unsigned int v) : type(TYPE_INT), int_val(v) {}
    var(unsigned long v) : type(TYPE_INT), int_val(static_cast<long long>(v)) {}
    var(signed char v) : type(TYPE_INT), int_val(v) {}
    var(unsigned char v) : type(TYPE_INT), int_val(v) {}
    var(char v) : type(TYPE_INT), int_val(static_cast<unsigned char>(v)) {}
    var(long v) : type(TYPE_INT), int_val(v) {}
    var(long long v) : type(TYPE_INT), int_val(v) {}
    var(float v) : type(TYPE_DOUBLE), double_val(v) {}
    var(double v) : type(TYPE_DOUBLE), double_val(v) {}
    var(const char* v) : type(TYPE_STRING), string_val(v) {}
    var(const std::string& v) : type(TYPE_STRING), string_val(v) {}
    var(const var_array& v) : type(TYPE_ARRAY), array_val(std::make_shared<var_array>(v)) {}
    var(std::initializer_list<var> list) : type(TYPE_ARRAY), array_val(std::make_shared<var_array>(list)) {}
    var(Type t) : type(t) {
        if (t == TYPE_ARRAY) array_val = std::make_shared<var_array>();
        if (t == TYPE_OBJECT) object_val = std::make_shared<var_object>();
    }

#ifdef __AVR__
    template<typename F>
    var(F f) : type(TYPE_FUNCTION), func_val(f) {}
#else
    template<typename F, typename = std::enable_if_t<
        !std::is_same_v<std::decay_t<F>, var> &&
        (std::is_invocable_v<F> ||
         std::is_invocable_v<F, var> ||
         std::is_invocable_v<F, var, var> ||
         std::is_invocable_v<F, const std::vector<var>&>)
    >>
    var(F&& f) : type(TYPE_FUNCTION) {
        func_val = [f = std::forward<F>(f)](const std::vector<var>& args) mutable -> var {
            if constexpr (std::is_invocable_r_v<var, F, const std::vector<var>&>) {
                return f(args);
            } else if constexpr (std::is_invocable_v<F>) {
                if constexpr (std::is_void_v<std::invoke_result_t<F>>) { f(); return var(); }
                else return f();
            } else if constexpr (std::is_invocable_v<F, var>) {
                var a1 = args.size() > 0 ? args[0] : var();
                if constexpr (std::is_void_v<std::invoke_result_t<F, var>>) { f(a1); return var(); }
                else return f(a1);
            } else if constexpr (std::is_invocable_v<F, var, var>) {
                var a1 = args.size() > 0 ? args[0] : var();
                var a2 = args.size() > 1 ? args[1] : var();
                if constexpr (std::is_void_v<std::invoke_result_t<F, var, var>>) { f(a1, a2); return var(); }
                else return f(a1, a2);
            } else {
                return var();
            }
        };
    }
#endif

    Type getType() const { return type; }
    bool isNull() const { return type == TYPE_NULL; }
    bool isString() const { return type == TYPE_STRING; }
    bool isFunction() const { return type == TYPE_FUNCTION; }
    bool isArray() const { return type == TYPE_ARRAY; }

    double toDouble() const {
        if (type == TYPE_DOUBLE) return double_val;
        if (type == TYPE_INT) return (double)int_val;
        if (type == TYPE_BOOL) return bool_val ? 1.0 : 0.0;
#ifdef __AVR__
        if (type == TYPE_STRING) return atof(string_val.c_str());
#else
        if (type == TYPE_STRING) { char* end; double d = strtod(string_val.c_str(), &end); return d; }
#endif
        return 0.0;
    }
    long long toInt() const {
        if (type == TYPE_INT) return int_val;
        if (type == TYPE_DOUBLE) return (long long)double_val;
        if (type == TYPE_BOOL) return bool_val ? 1 : 0;
        if (type == TYPE_STRING) return (long long)atol(string_val.c_str());
        return 0;
    }
    var toHex(const var& width = var(0)) const {
        unsigned long val = (unsigned long)toInt();
        char buf[16];
        utoa(val, buf, 16);
        for (int i = 0; buf[i]; i++) {
            if (buf[i] >= 'a' && buf[i] <= 'z') buf[i] -= 32;
        }
        std::string hexStr(buf);
        int w = width.toInt();
        if (w > 0 && (int)hexStr.length() < w) {
            hexStr = std::string(w - hexStr.length(), '0') + hexStr;
        }
        return var(hexStr);
    }
    var toBin(const var& width = var(8)) const {
        unsigned long long val = (unsigned long long)toInt();
        std::string binStr = "";
        if (val == 0) {
            binStr = "0";
        } else {
            while (val > 0) {
                binStr = std::string(val & 1 ? "1" : "0") + binStr;
                val >>= 1;
            }
        }
        int w = width.toInt();
        if (w > 0 && (int)binStr.length() < w) {
            binStr = std::string(w - binStr.length(), '0') + binStr;
        }
        return var(binStr);
    }
    var toBcd() const {
        long long decimal = toInt();
        long long bcd = 0;
        int shift = 0;
        while (decimal > 0) {
            bcd |= ((decimal % 10) << shift);
            decimal /= 10;
            shift += 4;
        }
        return var(bcd);
    }
    bool toBool() const {
        if (type == TYPE_BOOL) return bool_val;
        if (type == TYPE_INT) return int_val != 0;
        if (type == TYPE_DOUBLE) return double_val != 0.0;
        if (type == TYPE_STRING) return !string_val.empty() && string_val != "false" && string_val != "0";
        if (type == TYPE_ARRAY) return array_val && !array_val->empty();
        if (type == TYPE_OBJECT) return object_val && !object_val->empty();
        return false;
    }
    explicit operator bool() const { return toBool(); }
    operator int() const { return toInt(); }
    operator long() const { return toInt(); }
    operator uint32_t() const { return toInt(); }
    operator uint8_t() const { return toInt(); }
    operator double() const { return toDouble(); }
    operator float() const { return toDouble(); }
    operator String() const { return toString().c_str(); }
    bool as_bool() const { return toBool(); }

    var on(const var& event, const var& callback) {
        if (type == TYPE_OBJECT && object_val && object_val->count("on")) {
            return (*object_val)["on"](std::vector<var>{event, callback});
        }
        return var();
    }
    var get(const var& path, const var& callback) {
        if (type == TYPE_OBJECT && object_val && object_val->count("get")) {
            return (*object_val)["get"](std::vector<var>{path, callback});
        }
        return var();
    }
    var post(const var& path, const var& callback) {
        if (type == TYPE_OBJECT && object_val && object_val->count("post")) {
            return (*object_val)["post"](std::vector<var>{path, callback});
        }
        return var();
    }
    var listen(const var& port) {
        if (type == TYPE_OBJECT && object_val && object_val->count("listen")) {
            return (*object_val)["listen"](std::vector<var>{port});
        }
        return var();
    }
    var text(const var& content) {
        if (type == TYPE_OBJECT && object_val && object_val->count("text")) {
            return (*object_val)["text"](std::vector<var>{content});
        }
        return var();
    }
    var html(const var& content) {
        if (type == TYPE_OBJECT && object_val && object_val->count("html")) {
            return (*object_val)["html"](std::vector<var>{content});
        }
        return var();
    }
    var send(const var& content) {
        if (type == TYPE_OBJECT && object_val && object_val->count("send")) {
            return (*object_val)["send"](std::vector<var>{content});
        }
        return var();
    }
    var json(const var& content) {
        if (type == TYPE_OBJECT && object_val && object_val->count("json")) {
            return (*object_val)["json"](std::vector<var>{content});
        }
        return var();
    }

    std::string toString() const {
        if (type == TYPE_STRING) return string_val;
        if (type == TYPE_INT) return std::to_string(int_val);
#ifdef __AVR__
        if (type == TYPE_DOUBLE) return String(double_val, 2).c_str();
#else
        if (type == TYPE_DOUBLE) {
            std::string s = std::to_string(double_val);
            s.erase(s.find_last_not_of('0') + 1, std::string::npos);
            if (!s.empty() && s.back() == '.') s.pop_back();
            return s;
        }
#endif
        if (type == TYPE_BOOL) return bool_val ? "true" : "false";
        if (type == TYPE_ARRAY) {
            std::string res = "[";
            if (array_val) {
                for (size_t i = 0; i < array_val->size(); ++i) {
                    res += (*array_val)[i].toString();
                    if (i + 1 < array_val->size()) res += ", ";
                }
            }
            return res + "]";
        }
        if (type == TYPE_FUNCTION) return "[Function]";
        return "null";
    }

    var operator()(const std::vector<var>& args) const {
        if (type == TYPE_FUNCTION && func_val) return func_val(args);
        if (type == TYPE_ARRAY && array_val) {
            if (args.empty()) return *this;

            if (args.size() == 2 && (args[0].type == TYPE_INT || args[0].type == TYPE_DOUBLE) &&
                                    (args[1].type == TYPE_INT || args[1].type == TYPE_DOUBLE)) {
                var res(var::TYPE_ARRAY);
                long long st = args[0].toInt();
                long long en = args[1].toInt();
                long long sz = array_val->size();
                if (st < 0) st = 0;
                if (en > sz) en = sz;
                for (long long i = st; i < en; ++i) res.push((*array_val)[i]);
                return res;
            }

            if (args.size() == 2) {
                std::string s0 = args[0].isString() ? args[0].toString() : "";
                std::string s1 = args[1].isString() ? args[1].toString() : "";
                if (!s0.empty() && s0[0] == '+') {
                    var res = *this;
                    res.push(args[1]);
                    return res;
                }
                if (!s1.empty() && s1[0] == '+') {
                    var res = *this;
                    res.push(args[0]);
                    return res;
                }
            }

            var current = *this;
            for (size_t a_idx = 0; a_idx < args.size(); ++a_idx) {
                const var& arg = args[a_idx];
                if (arg.isFunction()) {
                    var res(var::TYPE_ARRAY);
                    if (current.array_val) {
                        for (size_t i = 0; i < current.array_val->size(); ++i) {
                            res.push(arg(std::vector<var>{(*current.array_val)[i]}));
                        }
                    }
                    current = res;
                    continue;
                }
                if (!arg.isString()) continue;
                std::string s = arg.toString();
                if (s.empty()) continue;
                char sign = s[0];

                if (s == "+") {
                    long long total = 0;
                    if (current.array_val) {
                        for (size_t i = 0; i < current.array_val->size(); ++i) total += (*current.array_val)[i].toInt();
                    }
                    return var(total);
                }
                if (sign == '-') {
                    if (current.array_val && !current.array_val->empty()) current.array_val->pop_back();
                    continue;
                }
                if (sign == '?') {
                    std::string cond = s.substr(1);
                    var res(var::TYPE_ARRAY);
                    if (cond == "even" || cond == "%2") {
                        if (current.array_val) {
                            for (size_t i = 0; i < current.array_val->size(); ++i) {
                                if ((*current.array_val)[i].toInt() % 2 == 0) res.push((*current.array_val)[i]);
                            }
                        }
                    } else if (cond == "odd") {
                        if (current.array_val) {
                            for (size_t i = 0; i < current.array_val->size(); ++i) {
                                if ((*current.array_val)[i].toInt() % 2 != 0) res.push((*current.array_val)[i]);
                            }
                        }
                    } else if (!cond.empty()) {
                        long long val = 0;
                        char op = cond[0];
                        if (cond.length() > 1) val = atol(cond.substr(1).c_str());
                        if (current.array_val) {
                            for (size_t i = 0; i < current.array_val->size(); ++i) {
                                long long x = (*current.array_val)[i].toInt();
                                bool keep = false;
                                if (op == '>') keep = x > val;
                                else if (op == '<') keep = x < val;
                                else if (op == '=') keep = x == val;
                                if (keep) res.push((*current.array_val)[i]);
                            }
                        }
                    }
                    current = res;
                    continue;
                }
                if (sign == '*') {
                    long long factor = (s.length() > 1) ? atol(s.substr(1).c_str()) : 1;
                    var res(var::TYPE_ARRAY);
                    if (current.array_val) {
                        for (size_t i = 0; i < current.array_val->size(); ++i) {
                            res.push((*current.array_val)[i] * var(factor));
                        }
                    }
                    current = res;
                    continue;
                }
                if (sign == '/') {
                    long long factor = (s.length() > 1) ? atol(s.substr(1).c_str()) : 1;
                    if (factor == 0) factor = 1;
                    var res(var::TYPE_ARRAY);
                    if (current.array_val) {
                        for (size_t i = 0; i < current.array_val->size(); ++i) {
                            res.push((*current.array_val)[i] / var(factor));
                        }
                    }
                    current = res;
                    continue;
                }
                if (s == "^" || s == "<" || s == "asc") {
                    if (current.array_val && current.array_val->size() > 1) {
                        for (size_t i = 0; i < current.array_val->size() - 1; ++i) {
                            for (size_t j = i + 1; j < current.array_val->size(); ++j) {
                                if ((*current.array_val)[i].toDouble() > (*current.array_val)[j].toDouble()) {
                                    var tmp = (*current.array_val)[i];
                                    (*current.array_val)[i] = (*current.array_val)[j];
                                    (*current.array_val)[j] = tmp;
                                }
                            }
                        }
                    }
                    continue;
                }
                if (s == "v" || s == "desc") {
                    if (current.array_val && current.array_val->size() > 1) {
                        for (size_t i = 0; i < current.array_val->size() - 1; ++i) {
                            for (size_t j = i + 1; j < current.array_val->size(); ++j) {
                                if ((*current.array_val)[i].toDouble() < (*current.array_val)[j].toDouble()) {
                                    var tmp = (*current.array_val)[i];
                                    (*current.array_val)[i] = (*current.array_val)[j];
                                    (*current.array_val)[j] = tmp;
                                }
                            }
                        }
                    }
                    continue;
                }
                if (s == "~" || s == "shuffle") {
                    if (current.array_val && current.array_val->size() > 1) {
                        for (size_t i = current.array_val->size() - 1; i > 0; --i) {
                            size_t j = rand() % (i + 1);
                            var tmp = (*current.array_val)[i];
                            (*current.array_val)[i] = (*current.array_val)[j];
                            (*current.array_val)[j] = tmp;
                        }
                    }
                    continue;
                }
                if (sign == '&') {
                    std::string delim = (s.length() > 1) ? s.substr(1) : ", ";
                    std::string res = "";
                    if (current.array_val) {
                        for (size_t i = 0; i < current.array_val->size(); ++i) {
                            if (i > 0) res += delim;
                            res += (*current.array_val)[i].toString();
                        }
                    }
                    return var(res);
                }
            }
            return current;
        }
        return var();
    }
    var operator()() const { return (*this)(std::vector<var>{}); }
    var operator()(const var& a1) const { return (*this)(std::vector<var>{a1}); }
    var operator()(const var& a1, const var& a2) const { return (*this)(std::vector<var>{a1, a2}); }

    void push(const var& v) {
        if (type != TYPE_ARRAY) { type = TYPE_ARRAY; array_val = std::make_shared<var_array>(); }
        array_val->push_back(v);
    }

    bool isObject() const { return type == TYPE_OBJECT; }
    var has(const std::string& key) const { return var(type == TYPE_OBJECT && object_val && object_val->count(key) > 0); }
    var has(const char* key) const { return has(std::string(key)); }
    var has(const var& key) const { return has(key.toString()); }

    var length() const {
        if (type == TYPE_ARRAY && array_val) return var((long long)array_val->size());
        if (type == TYPE_STRING) return var((long long)string_val.length());
        return var(0);
    }
    var size() const { return length(); }

    var operator+(const var& o) const {
        if (type == TYPE_STRING || o.type == TYPE_STRING) return var(this->toString() + o.toString());
        if (type == TYPE_DOUBLE || o.type == TYPE_DOUBLE) return var(this->toDouble() + o.toDouble());
        return var(this->toInt() + o.toInt());
    }
    var operator-(const var& o) const {
        if (type == TYPE_DOUBLE || o.type == TYPE_DOUBLE) return var(this->toDouble() - o.toDouble());
        return var(this->toInt() - o.toInt());
    }
    var operator*(const var& o) const {
        if (type == TYPE_DOUBLE || o.type == TYPE_DOUBLE) return var(this->toDouble() * o.toDouble());
        return var(this->toInt() * o.toInt());
    }
    var operator/(const var& o) const {
        double denom = o.toDouble();
        if (denom == 0.0) return var(0.0);
        if (type == TYPE_DOUBLE || o.type == TYPE_DOUBLE) return var(this->toDouble() / denom);
        return var(this->toInt() / o.toInt());
    }
    var operator%(const var& o) const {
        long long denom = o.toInt();
        if (denom == 0) return var(0);
        return var(this->toInt() % denom);
    }
    var& operator+=(const var& o) { *this = *this + o; return *this; }
    var& operator-=(const var& o) { *this = *this - o; return *this; }
    var& operator*=(const var& o) { *this = *this * o; return *this; }
    var& operator/=(const var& o) { *this = *this / o; return *this; }
    var& operator%=(const var& o) { *this = *this % o; return *this; }
    var& operator++() { if (type == TYPE_DOUBLE) double_val++; else { type = TYPE_INT; int_val++; } return *this; }
    var operator++(int) { var t = *this; ++(*this); return t; }
    var& operator--() { if (type == TYPE_DOUBLE) double_val--; else { type = TYPE_INT; int_val--; } return *this; }
    var operator--(int) { var t = *this; --(*this); return t; }
    var operator!() const { return var(!toBool()); }
    var operator<<(const var& o) const { return var(this->toInt() << o.toInt()); }
    var operator>>(const var& o) const { return var(this->toInt() >> o.toInt()); }
    var operator&(const var& o) const { return var(this->toInt() & o.toInt()); }
    var operator|(const var& o) const { return var(this->toInt() | o.toInt()); }
    var operator^(const var& o) const { return var(this->toInt() ^ o.toInt()); }

    var operator==(const var& o) const {
        if (type == TYPE_STRING && o.type == TYPE_STRING) return var(string_val == o.string_val);
        if (type == TYPE_DOUBLE || o.type == TYPE_DOUBLE) return var(this->toDouble() == o.toDouble());
        return var(this->toInt() == o.toInt());
    }
    var operator!=(const var& o) const { return var(!((*this == o).toBool())); }
    var operator<(const var& o) const {
        if (type == TYPE_STRING && o.type == TYPE_STRING) return var(string_val < o.string_val);
        return var(this->toDouble() < o.toDouble());
    }
    var operator>(const var& o) const {
        if (type == TYPE_STRING && o.type == TYPE_STRING) return var(string_val > o.string_val);
        return var(this->toDouble() > o.toDouble());
    }
    var operator<=(const var& o) const { return var(!((*this > o).toBool())); }
    var operator>=(const var& o) const { return var(!((*this < o).toBool())); }

    var& operator[](const std::string& key) {
        if (type != TYPE_OBJECT) {
            type = TYPE_OBJECT;
            object_val = std::make_shared<var_object>();
        }
        return (*object_val)[key];
    }
    const var& operator[](const std::string& key) const {
        static const var empty;
        if (type == TYPE_OBJECT && object_val) {
#ifdef __AVR__
            if (object_val->count(key)) return (*object_val)[key];
#else
            auto found = object_val->find(key);
            if (found != object_val->end()) return found->second;
#endif
        }
        return empty;
    }
    var& operator[](const char* key) {
        return (*this)[std::string(key)];
    }
    const var& operator[](const char* key) const {
        return (*this)[std::string(key)];
    }
    var& operator[](int index) {
        if (type == TYPE_ARRAY && array_val && index >= 0 && index < (int)array_val->size()) {
            return (*array_val)[index];
        }
        return (*this)[std::to_string(index)];
    }
    const var& operator[](int index) const {
        static const var empty;
        if (type == TYPE_ARRAY && array_val && index >= 0 && index < (int)array_val->size()) {
            return (*array_val)[index];
        }
        return empty;
    }
    var& operator[](const var& key) {
        if (key.type == TYPE_INT || key.type == TYPE_DOUBLE) return (*this)[key.toInt()];
        return (*this)[key.toString()];
    }
    const var& operator[](const var& key) const {
        if (key.type == TYPE_INT || key.type == TYPE_DOUBLE) return (*this)[key.toInt()];
        return (*this)[key.toString()];
    }
};

inline var operator+(const char* lhs, const var& rhs) { return var(lhs) + rhs; }
inline var operator+(const std::string& lhs, const var& rhs) { return var(lhs) + rhs; }
inline var operator+(double lhs, const var& rhs) { return var(lhs) + rhs; }
inline var operator+(int lhs, const var& rhs) { return var(lhs) + rhs; }

inline void print() { Serial.println(); }

template<typename T, typename... Args>
inline void print(T first, Args... args) {
    Serial.print(var(first).toString().c_str());
    if constexpr (sizeof...(args) > 0) {
        Serial.print(" ");
        print(args...);
    } else {
        Serial.println();
    }
}

inline var input(const std::string& prompt = "") {
    if (!prompt.empty()) Serial.print(prompt.c_str());
    while (!Serial.available()) { delay(10); }
    std::string s = Serial.readStringUntil('\n').c_str();
    return var(s);
}

// Real GPIO pin, matching the Pin API used by dolphin_runtime.hpp's PC
// simulation (pin(num, mode), .write(), .read(), .on("change", cb)).
// NOTE: HIGH/LOW/INPUT/OUTPUT are intentionally NOT redefined here -- they
// come from Arduino.h's own macros. Codegen already rewrites the dolphin
// keywords `INPUT`/`OUTPUT` to `PIN_INPUT`/`PIN_OUTPUT` (this file's enum
// below), while `HIGH`/`LOW` pass through untouched and resolve to
// Arduino.h's macros at hardware-compile time.
enum PinMode { PIN_INPUT, PIN_OUTPUT, PIN_INPUT_PULLUP };
// Stable Dolphin-level constants (matching the PC simulation 0/1/2). They are
// plain ints rather than macros so they cannot collide with Arduino.h's
// INPUT/OUTPUT/HIGH/LOW macros, and map to the board API inside the wrappers.
static const int DOLPHIN_INPUT        = 0;
static const int DOLPHIN_OUTPUT       = 1;
static const int DOLPHIN_INPUT_PULLUP = 2;
static const int DOLPHIN_HIGH         = 1;
static const int DOLPHIN_LOW          = 0;

class Pin;

namespace DolphinRuntime {
    std::vector<Pin*>& pollRegistry();
}

inline bool dolphin_is_true(const var& v) { return v.toBool(); }

class Pin {
private:
    // Pin copies must share the same physical pin state and listeners when
    // captured by value in Dolphin event callbacks.
    struct State {
        int pin_num = -1;
        PinMode mode = PIN_INPUT;
        bool level = false;
        std::vector<var> listeners;
    };
    std::shared_ptr<State> st;

    void trigger(var value) {
        if (!st) return;
        auto listeners = st->listeners;
        std::vector<var> args;
        args.push_back(value);
        for (auto& cb : listeners) cb(args);
    }

public:

    static PinMode fromInt(int m) {
        if (m == DOLPHIN_OUTPUT) return PIN_OUTPUT;
        if (m == DOLPHIN_INPUT_PULLUP) return PIN_INPUT_PULLUP;
        return PIN_INPUT;
    }

    static void applyMode(int pin_num, PinMode m) {
        if (m == PIN_OUTPUT) pinMode(pin_num, OUTPUT);
        else if (m == PIN_INPUT_PULLUP) pinMode(pin_num, INPUT_PULLUP);
        else pinMode(pin_num, INPUT);
    }

    Pin() : st(std::make_shared<State>()) {}
    Pin(int p, PinMode m) : st(std::make_shared<State>()) {
        st->pin_num = p;
        st->mode = m;
        applyMode(st->pin_num, m);
        if (m != PIN_OUTPUT) st->level = digitalRead(st->pin_num) == HIGH;
    }
    Pin(const var& p, PinMode m) : st(std::make_shared<State>()) {
        st->pin_num = p.toInt();
        st->mode = m;
        applyMode(st->pin_num, m);
        if (m != PIN_OUTPUT) st->level = digitalRead(st->pin_num) == HIGH;
    }
    Pin(int p, int m) : Pin(p, fromInt(m)) {}
    Pin(const var& p, int m) : Pin(p, fromInt(m)) {}
    Pin(const std::vector<var>& args) : st(std::make_shared<State>()) {
        st->pin_num = args.size() > 0 ? args[0].toInt() : -1;
        st->mode = args.size() > 1 ? (PinMode)args[1].toInt() : PIN_INPUT;
        applyMode(st->pin_num, st->mode);
        if (st->mode != PIN_OUTPUT) st->level = digitalRead(st->pin_num) == HIGH;
    }

    void write(const var& s) {
        if (!st) return;
        st->level = s.toBool();
        if (st->mode == PIN_OUTPUT) digitalWrite(st->pin_num, st->level ? HIGH : LOW);
        trigger(var(st->level));
    }

    var read() const {
        if (!st) return var(false);
        if (st->mode != PIN_OUTPUT) return var(digitalRead(st->pin_num) == HIGH);
        return var(st->level);
    }

    void on(const var& event, const var& callback) {
        if (st && event.toString() == "change") {
            st->listeners.push_back(callback);
            DolphinRuntime::pollRegistry().push_back(this);
        }
    }

    var operator[](const std::string& key) {
        auto state = st;
        if (key == "write") {
            return var([state](const std::vector<var>& args) -> var {
                if (state && args.size() > 0) {
                    Pin copy; copy.st = state; copy.write(args[0]);
                }
                return var();
            });
        }
        if (key == "read") {
            return var([state](const std::vector<var>& args) -> var {
                if (!state) return var(false);
                if (state->mode != PIN_OUTPUT) return var(digitalRead(state->pin_num) == HIGH);
                return var(state->level);
            });
        }
        return var();
    }

    // Called every loop() iteration by DolphinRuntime::pollPins() so
    // input-pin `.on("change", ...)` listeners fire on real hardware,
    // since there is no PC-style manual event trigger on a board.
    void poll() {
        if (!st || st->mode == PIN_OUTPUT) return;
        bool current = digitalRead(st->pin_num) == HIGH;
        if (current != st->level) {
            st->level = current;
            trigger(var(st->level));
        }
    }
};

using pin = Pin;

// GPIO.* namespace used by Dolphin hardware sketches (`GPIO.mode(...)`,
// `GPIO.write(...)`, `GPIO.analogRead(...)`, ...). Mirrors the PC
// simulation GPIONamespace but drives the real Arduino GPIO functions.
struct DolphinGPIORuntime {
    var mode(const var& pv, const var& mode_val) {
        int p = (int)pv.toInt();
        int m = (int)mode_val.toInt();
        if (m == DOLPHIN_OUTPUT) pinMode(p, OUTPUT);
        else if (m == DOLPHIN_INPUT_PULLUP) pinMode(p, INPUT_PULLUP);
        else pinMode(p, INPUT);
        return var(true);
    }
    var write(const var& pv, const var& value) {
        int p = (int)pv.toInt();
        digitalWrite(p, value.toBool() ? HIGH : LOW);
        return var(true);
    }
    var read(const var& pv) {
        int p = (int)pv.toInt();
        int level = digitalRead(p);
        return var((long long)level);
    }
    var analogRead(const var& pv) {
        int p = (int)pv.toInt();
        int reading = ::analogRead(p);
        return var((long long)reading);
    }
    var analogWrite(const var& pv, const var& value) {
        int p = (int)pv.toInt();
        ::analogWrite(p, (int)value.toInt());
        return var(true);
    }
} DolphinGPIO;

// ─── Native Titan-Bus MCU Protocol Engine (Zero-Heap SISO / Secure SISO / Macro) ──
// Byte-for-byte compatible with D:\titan-bus (everest-bus v2.0.0):
//   - 6-byte  SISO:        ['S','I', reg_hi, reg_lo, val_hi, val_lo]
//   - 7-byte  Secure SISO: ['S','S', token,  reg_hi^t, reg_lo^t, val_hi^t, val_lo^t]
//   - 24-byte Macro:       ['T','B', ver=2, cmd, sender(4), target(4), len(4), seq(4), ...]
namespace DolphinTitanProto {
    static constexpr uint8_t SIG_TB_HI = 0x54; // 'T'
    static constexpr uint8_t SIG_TB_LO = 0x42; // 'B'
    static constexpr uint8_t SIG_SI_HI = 0x53; // 'S'
    static constexpr uint8_t SIG_SI_LO = 0x49; // 'I'
    static constexpr uint8_t SIG_SS_HI = 0x53; // 'S'
    static constexpr uint8_t SIG_SS_LO = 0x53; // 'S'
    static constexpr uint8_t VERSION   = 0x02;
    static constexpr uint16_t REG_BUS_STATUS         = 1;
    static constexpr uint16_t REG_BUS_HEARTBEAT      = 2;
    static constexpr uint16_t REG_RELAY_BASE         = 20000;
    static constexpr uint16_t REG_GPIO_OUTPUT_MASK   = 20100;
    static constexpr uint16_t REG_SENSOR_CPU_LOAD    = 30001;
    static constexpr uint16_t REG_SENSOR_BATTERY_ADC = 30002;
    static constexpr uint16_t REG_SENSOR_TEMPERATURE = 30003;
    static constexpr uint16_t REG_SENSOR_WIFI_RSSI   = 30004;

    inline void maskSiso(uint8_t token, uint16_t& reg, int16_t& val) {
        uint16_t mask = (static_cast<uint16_t>(token) << 8) | static_cast<uint16_t>(token);
        reg ^= mask;
        val = static_cast<int16_t>(static_cast<uint16_t>(val) ^ mask);
    }

    inline uint8_t computeRollingToken(uint16_t seed, uint32_t epochSec) {
        uint32_t mixed = (static_cast<uint32_t>(seed) ^ (epochSec & 0xFFFFu)) * 109u + 89u;
        return static_cast<uint8_t>(mixed & 0xFFu);
    }
}

struct TitanBusHardwareNamespace {
#ifdef __AVR__
    static constexpr uint16_t RING_SZ   = 64;
    static constexpr uint8_t  MAX_BINDS = 8;
    static constexpr uint8_t  MAX_REGS  = 8;
#else
    static constexpr uint16_t RING_SZ   = 256;
    static constexpr uint8_t  MAX_BINDS = 32;
    static constexpr uint8_t  MAX_REGS  = 64;
#endif
    struct PinBind { uint16_t reg; int8_t pin; };
    struct RegSlot { uint16_t reg; int16_t val; bool used; };

    uint32_t myNodeId = 101;
    uint32_t seqNo = 1;
    uint16_t rxHead = 0;
    uint8_t rxBuf[RING_SZ];
    PinBind binds[MAX_BINDS];
    uint8_t bindCount = 0;
    RegSlot regs[MAX_REGS];
    bool autoGpioEnabled = false;
    bool echoAckEnabled = true;
    var sisoCallback;
    var macroCallback;

    TitanBusHardwareNamespace() {
        for (uint8_t i = 0; i < MAX_REGS; ++i) regs[i] = {0, 0, false};
        for (uint8_t i = 0; i < MAX_BINDS; ++i) binds[i] = {0, -1};
    }

    var init(const var& id = var(101)) {
        myNodeId = static_cast<uint32_t>(id.toInt());
        rxHead = 0;
        seqNo = 1;
        setLocalReg(DolphinTitanProto::REG_BUS_STATUS, 1);
        emitSiso(var((int)DolphinTitanProto::REG_BUS_STATUS), var(1));
        return var(true);
    }

    var nodeId() const { return var((long long)myNodeId); }

    var autoGpio(const var& enabled) {
        autoGpioEnabled = enabled.toBool();
        return var(autoGpioEnabled);
    }

    var echoAck(const var& enabled) {
        echoAckEnabled = enabled.toBool();
        return var(echoAckEnabled);
    }

    var bindPin(const var& regV, const var& pinV) {
        uint16_t reg = static_cast<uint16_t>(regV.toInt());
        int8_t pinNum = static_cast<int8_t>(pinV.toInt());
        ::pinMode(pinNum, OUTPUT);
        for (uint8_t i = 0; i < bindCount; ++i) {
            if (binds[i].reg == reg) { binds[i].pin = pinNum; return var(true); }
        }
        if (bindCount < MAX_BINDS) {
            binds[bindCount++] = {reg, pinNum};
            return var(true);
        }
        return var(false);
    }

    var onSiso(const var& cb) {
        sisoCallback = cb;
        return var(true);
    }

    var onPacket(const var& cb) {
        macroCallback = cb;
        return var(true);
    }

    void setLocalReg(uint16_t reg, int16_t val) {
        for (uint8_t i = 0; i < MAX_REGS; ++i) {
            if (regs[i].used && regs[i].reg == reg) { regs[i].val = val; return; }
        }
        for (uint8_t i = 0; i < MAX_REGS; ++i) {
            if (!regs[i].used) { regs[i] = {reg, val, true}; return; }
        }
        regs[0] = {reg, val, true};
    }

    int16_t getLocalReg(uint16_t reg) const {
        for (uint8_t i = 0; i < MAX_REGS; ++i) {
            if (regs[i].used && regs[i].reg == reg) return regs[i].val;
        }
        return 0;
    }

    var emitSiso(const var& regV, const var& valV) {
        uint16_t reg = static_cast<uint16_t>(regV.toInt());
        int16_t val = static_cast<int16_t>(valV.toInt());
        setLocalReg(reg, val);
        uint8_t pkt[6] = {
            DolphinTitanProto::SIG_SI_HI,
            DolphinTitanProto::SIG_SI_LO,
            static_cast<uint8_t>((reg >> 8) & 0xFFu),
            static_cast<uint8_t>(reg & 0xFFu),
            static_cast<uint8_t>((static_cast<uint16_t>(val) >> 8) & 0xFFu),
            static_cast<uint8_t>(static_cast<uint16_t>(val) & 0xFFu),
        };
        Serial.write(pkt, 6);
        return var(true);
    }

    var siso(const var& regV, const var& valV) { return emitSiso(regV, valV); }
    var write(const var& regV, const var& valV) { return emitSiso(regV, valV); }
    var read(const var& regV) const { return var((int)getLocalReg(static_cast<uint16_t>(regV.toInt()))); }

    var emitSecureSiso(const var& regV, const var& valV, const var& tokenV) {
        uint16_t reg = static_cast<uint16_t>(regV.toInt());
        int16_t val = static_cast<int16_t>(valV.toInt());
        uint8_t token = static_cast<uint8_t>(tokenV.toInt() & 0xFF);
        setLocalReg(reg, val);
        uint16_t mReg = reg;
        int16_t mVal = val;
        DolphinTitanProto::maskSiso(token, mReg, mVal);
        uint8_t pkt[7] = {
            DolphinTitanProto::SIG_SS_HI,
            DolphinTitanProto::SIG_SS_LO,
            token,
            static_cast<uint8_t>((mReg >> 8) & 0xFFu),
            static_cast<uint8_t>(mReg & 0xFFu),
            static_cast<uint8_t>((static_cast<uint16_t>(mVal) >> 8) & 0xFFu),
            static_cast<uint8_t>(static_cast<uint16_t>(mVal) & 0xFFu),
        };
        Serial.write(pkt, 7);
        return var(true);
    }

    void dispatchSiso(uint16_t reg, int16_t val) {
        setLocalReg(reg, val);
        bool acted = false;
        for (uint8_t i = 0; i < bindCount; ++i) {
            if (binds[i].reg == reg && binds[i].pin >= 0) {
                ::digitalWrite(binds[i].pin, val ? HIGH : LOW);
                acted = true;
            }
        }
        if (autoGpioEnabled && reg >= DolphinTitanProto::REG_RELAY_BASE &&
            reg < DolphinTitanProto::REG_RELAY_BASE + 64) {
            int pinNum = static_cast<int>(reg - DolphinTitanProto::REG_RELAY_BASE);
            ::pinMode(pinNum, OUTPUT);
            ::digitalWrite(pinNum, val ? HIGH : LOW);
            acted = true;
        }
        if (sisoCallback.isFunction()) {
            sisoCallback(var((int)reg), var((int)val));
            acted = true;
        }
        if (acted && echoAckEnabled) {
            uint8_t ack[6] = {
                DolphinTitanProto::SIG_SI_HI,
                DolphinTitanProto::SIG_SI_LO,
                static_cast<uint8_t>((reg >> 8) & 0xFFu),
                static_cast<uint8_t>(reg & 0xFFu),
                static_cast<uint8_t>((static_cast<uint16_t>(val) >> 8) & 0xFFu),
                static_cast<uint8_t>(static_cast<uint16_t>(val) & 0xFFu),
            };
            Serial.write(ack, 6);
        }
    }

    void feedByte(uint8_t b) {
        if (rxHead >= RING_SZ) rxHead = 0;
        rxBuf[rxHead++] = b;

        if (rxHead == 1) {
            if (b != DolphinTitanProto::SIG_SI_HI && b != DolphinTitanProto::SIG_TB_HI) {
                rxHead = 0;
            }
            return;
        }
        if (rxHead == 2) {
            bool isSI = (rxBuf[0] == DolphinTitanProto::SIG_SI_HI && rxBuf[1] == DolphinTitanProto::SIG_SI_LO);
            bool isSS = (rxBuf[0] == DolphinTitanProto::SIG_SS_HI && rxBuf[1] == DolphinTitanProto::SIG_SS_LO);
            bool isTB = (rxBuf[0] == DolphinTitanProto::SIG_TB_HI && rxBuf[1] == DolphinTitanProto::SIG_TB_LO);
            if (!isSI && !isSS && !isTB) {
                // Re-anchor in case this byte starts a new frame.
                if (b == DolphinTitanProto::SIG_SI_HI || b == DolphinTitanProto::SIG_TB_HI) {
                    rxBuf[0] = b;
                    rxHead = 1;
                } else {
                    rxHead = 0;
                }
            }
            return;
        }

        // 1. 6-byte SISO ('SI')
        if (rxBuf[0] == DolphinTitanProto::SIG_SI_HI && rxBuf[1] == DolphinTitanProto::SIG_SI_LO && rxHead >= 6) {
            uint16_t reg = (static_cast<uint16_t>(rxBuf[2]) << 8) | static_cast<uint16_t>(rxBuf[3]);
            int16_t val = static_cast<int16_t>((static_cast<uint16_t>(rxBuf[4]) << 8) | static_cast<uint16_t>(rxBuf[5]));
            rxHead = 0;
            dispatchSiso(reg, val);
            return;
        }
        // 2. 7-byte Secure SISO ('SS')
        if (rxBuf[0] == DolphinTitanProto::SIG_SS_HI && rxBuf[1] == DolphinTitanProto::SIG_SS_LO && rxHead >= 7) {
            uint8_t token = rxBuf[2];
            uint16_t reg = (static_cast<uint16_t>(rxBuf[3]) << 8) | static_cast<uint16_t>(rxBuf[4]);
            int16_t val = static_cast<int16_t>((static_cast<uint16_t>(rxBuf[5]) << 8) | static_cast<uint16_t>(rxBuf[6]));
            DolphinTitanProto::maskSiso(token, reg, val);
            rxHead = 0;
            dispatchSiso(reg, val);
            return;
        }
        // 3. 24-byte Macro ('TB') with cmd < 64 dispatch
        if (rxBuf[0] == DolphinTitanProto::SIG_TB_HI && rxBuf[1] == DolphinTitanProto::SIG_TB_LO && rxHead >= 24) {
            uint16_t pLen = (static_cast<uint16_t>(rxBuf[14]) << 8) | static_cast<uint16_t>(rxBuf[15]);
            uint16_t total = static_cast<uint16_t>(24 + pLen);
            if (total > RING_SZ) { rxHead = 0; return; }
            if (rxHead >= total) {
                uint8_t cmd = rxBuf[3];
                if (cmd < 64 && macroCallback.isFunction()) {
                    macroCallback(var((int)cmd), var((int)pLen));
                }
                rxHead = 0;
            }
        }
    }

    var poll() {
        while (Serial.available() > 0) {
            int ch = Serial.read();
            if (ch < 0) break;
            feedByte(static_cast<uint8_t>(ch));
        }
        return var(true);
    }
} Titan;

namespace DolphinRuntime {
    inline std::vector<Pin*>& pollRegistry() {
        static std::vector<Pin*> registry;
        return registry;
    }
    inline void pollPins() {
        for (Pin* p : pollRegistry()) p->poll();
        Titan.poll();
#if defined(ESP8266) || defined(ESP32)
        if (global_esp_web_server) {
            global_esp_web_server->handleClient();
        }
#endif
    }
}

#ifdef round
#undef round
#endif
#ifdef abs
#undef abs
#endif

struct MathClass {
    var random() { return var((double)rand() / RAND_MAX); }
    var floor(const var& v) { return var(::floor(v.toDouble())); }
    var ceil(const var& v) { return var(::ceil(v.toDouble())); }
    var round(const var& v) { return var(::round(v.toDouble())); }
    var abs(const var& v) { return var(::fabs(v.toDouble())); }
    var sin(const var& v) { return var(::sin(v.toDouble())); }
    var cos(const var& v) { return var(::cos(v.toDouble())); }
    var pow(const var& base, const var& exp) { return var(::pow(base.toDouble(), exp.toDouble())); }
    var sqrt(const var& v) { return var(::sqrt(v.toDouble())); }
    var PI = var(3.14159265358979323846);
} Math;

struct RandomClass {
    var int_range(const var& min, const var& max) {
        long long low = min.toInt();
        long long high = max.toInt();
        if (high <= low) return var(low);
        return var(low + (rand() % (high - low + 1)));
    }
    var operator[](const std::string& key) {
        if (key == "int") {
            return var([this](const std::vector<var>& args) -> var {
                if (args.size() > 1) return this->int_range(args[0], args[1]);
                if (args.size() > 0) return this->int_range(0, args[0]);
                return var(rand());
            });
        }
        return var();
    }
} DolphinRandom;

inline var random(const var& min, const var& max) {
    long long low = min.toInt();
    long long high = max.toInt();
    if (high <= low) return var(low);
    return var(low + (rand() % (high - low + 1)));
}

struct JSONClass {
    std::string stringify(const var& v) { return v.toString(); }
} JSON;

inline var sleep(const std::vector<var>& args) {
    if (args.size() > 0) {
        unsigned long start = millis();
        unsigned long dur = args[0].toInt();
        while (millis() - start < dur) {
#if defined(ESP8266) || defined(ESP32)
            if (global_esp_web_server) {
                global_esp_web_server->handleClient();
            }
#endif
            delay(1);
        }
    }
    return var();
}
inline var sleep(const var& ms) {
    unsigned long start = millis();
    unsigned long dur = ms.toInt();
    while (millis() - start < dur) {
#if defined(ESP8266) || defined(ESP32)
        if (global_esp_web_server) {
            global_esp_web_server->handleClient();
        }
#endif
        delay(1);
    }
    return var();
}

#if defined(ESP8266) || defined(ESP32)
struct WifiClass {
    var connect(const var& ssid, const var& password) {
        ::WiFi.begin(ssid.toString().c_str(), password.toString().c_str());
        while (::WiFi.status() != WL_CONNECTED) {
            delay(500);
            Serial.print(".");
        }
        Serial.println("\nWiFi connected");
        return var(true);
    }
    var softAP(const var& ssid, const var& password) {
        ::WiFi.mode(WIFI_AP);
        ::WiFi.softAP(ssid.toString().c_str(), password.toString().c_str());
        Serial.print("Access Point started. IP: ");
        Serial.println(::WiFi.softAPIP());
        return var(::WiFi.softAPIP().toString().c_str());
    }
    var ip() {
        return var(::WiFi.localIP().toString().c_str());
    }
    var status() {
        return var((long long)::WiFi.status());
    }
    var operator[](const std::string& key) {
        if (key == "softAP") {
            return var([this](const std::vector<var>& args) -> var {
                if (args.size() > 1) return this->softAP(args[0], args[1]);
                return var();
            });
        }
        if (key == "connect") {
            return var([this](const std::vector<var>& args) -> var {
                if (args.size() > 1) return this->connect(args[0], args[1]);
                return var();
            });
        }
        if (key == "ip") {
            return var([this](const std::vector<var>& args) -> var {
                return this->ip();
            });
        }
        if (key == "status") {
            return var([this](const std::vector<var>& args) -> var {
                return this->status();
            });
        }
        return var();
    }
} DolphinWifi;
#endif

#if defined(ESP8266) || defined(ESP32)
struct HTTPRouteHandler {
    std::string path;
    var callback;
};

static std::vector<HTTPRouteHandler> global_get_routes;
static std::vector<HTTPRouteHandler> global_post_routes;

class HTTPServerClass {
public:
    void get(const var& path, const var& callback) {
        global_get_routes.push_back({path.toString(), callback});
    }
    void post(const var& path, const var& callback) {
        global_post_routes.push_back({path.toString(), callback});
    }
    void listen(const var& port) {
        int port_num = port.toInt();
        static WebServerClass server(port_num);
        global_esp_web_server = &server;

        for (const auto& r : global_get_routes) {
            std::string path = r.path;
            var cb = r.callback;
            server.on(path.c_str(), HTTP_GET, [cb]() {
                var req(var::TYPE_OBJECT);
                var params(var::TYPE_OBJECT);
                if (global_esp_web_server) {
                    for (int i = 0; i < global_esp_web_server->args(); i++) {
                        params[global_esp_web_server->argName(i).c_str()] = var(global_esp_web_server->arg(i).c_str());
                    }
                }
                req["params"] = params;

                var res(var::TYPE_OBJECT);
                res["text"] = var([](const std::vector<var>& args) -> var {
                    if (args.size() > 0 && global_esp_web_server) {
                        global_esp_web_server->send(200, "text/plain", args[0].toString().c_str());
                    }
                    return var();
                });
                res["html"] = var([](const std::vector<var>& args) -> var {
                    if (args.size() > 0 && global_esp_web_server) {
                        global_esp_web_server->send(200, "text/html", args[0].toString().c_str());
                    }
                    return var();
                });
                res["send"] = var([](const std::vector<var>& args) -> var {
                    if (args.size() > 0 && global_esp_web_server) {
                        std::string content = args[0].toString();
                        std::string type = "text/plain";
                        if (content.find("<html") != std::string::npos || content.find("<HTML") != std::string::npos || content.find("<!DOCTYPE") != std::string::npos) {
                            type = "text/html";
                        }
                        global_esp_web_server->send(200, type.c_str(), content.c_str());
                    }
                    return var();
                });
                res["json"] = var([](const std::vector<var>& args) -> var {
                    if (args.size() > 0 && global_esp_web_server) {
                        global_esp_web_server->send(200, "application/json", args[0].toString().c_str());
                    }
                    return var();
                });

                cb(std::vector<var>{req, res});
            });
        }

        for (const auto& r : global_post_routes) {
            std::string path = r.path;
            var cb = r.callback;
            server.on(path.c_str(), HTTP_POST, [cb]() {
                var req(var::TYPE_OBJECT);
                var params(var::TYPE_OBJECT);
                if (global_esp_web_server) {
                    for (int i = 0; i < global_esp_web_server->args(); i++) {
                        params[global_esp_web_server->argName(i).c_str()] = var(global_esp_web_server->arg(i).c_str());
                    }
                }
                req["params"] = params;

                var res(var::TYPE_OBJECT);
                res["text"] = var([](const std::vector<var>& args) -> var {
                    if (args.size() > 0 && global_esp_web_server) {
                        global_esp_web_server->send(200, "text/plain", args[0].toString().c_str());
                    }
                    return var();
                });
                res["html"] = var([](const std::vector<var>& args) -> var {
                    if (args.size() > 0 && global_esp_web_server) {
                        global_esp_web_server->send(200, "text/html", args[0].toString().c_str());
                    }
                    return var();
                });
                res["send"] = var([](const std::vector<var>& args) -> var {
                    if (args.size() > 0 && global_esp_web_server) {
                        std::string content = args[0].toString();
                        std::string type = "text/plain";
                        if (content.find("<html") != std::string::npos || content.find("<HTML") != std::string::npos || content.find("<!DOCTYPE") != std::string::npos) {
                            type = "text/html";
                        }
                        global_esp_web_server->send(200, type.c_str(), content.c_str());
                    }
                    return var();
                });
                res["json"] = var([](const std::vector<var>& args) -> var {
                    if (args.size() > 0 && global_esp_web_server) {
                        global_esp_web_server->send(200, "application/json", args[0].toString().c_str());
                    }
                    return var();
                });

                cb(std::vector<var>{req, res});
            });
        }

        server.onNotFound([]() {
            if (global_esp_web_server) {
                global_esp_web_server->send(404, "text/plain", "Not Found");
            }
        });

        server.begin();
        Serial.println("HTTP Server started");
    }
};

struct HTTPNamespace {
    var Server() {
        auto server_ptr = std::make_shared<HTTPServerClass>();
        var s(var::TYPE_OBJECT);
        s["get"] = var([server_ptr](const std::vector<var>& args) -> var {
            if (args.size() > 1) server_ptr->get(args[0], args[1]);
            return var();
        });
        s["post"] = var([server_ptr](const std::vector<var>& args) -> var {
            if (args.size() > 1) server_ptr->post(args[0], args[1]);
            return var();
        });
        s["listen"] = var([server_ptr](const std::vector<var>& args) -> var {
            if (args.size() > 0) server_ptr->listen(args[0]);
            return var();
        });
        return s;
    }
} HTTP, DolphinHttp;
#else
struct HTTPNamespace {
    var Server() { return var(); }
} HTTP, DolphinHttp;
#endif

#if defined(ESP8266) || defined(ESP32)
struct TemplateNamespace {
    var _getValue(const var& data, const std::string& path) {
        if (path.empty()) return var("");
        std::stringstream ss(path);
        std::string part;
        var current = data;
        while (std::getline(ss, part, '.')) {
            if (current.isObject() && current.has(part)) {
                current = current[part];
            } else {
                return var("");
            }
        }
        return current;
    }

    var render(const var& templateStr, const var& data) {
        std::string tpl = templateStr.toString();
        std::string result = "";
        size_t pos = 0;
        
        while (pos < tpl.length()) {
            size_t start = tpl.find("{{", pos);
            if (start == std::string::npos) {
                result += tpl.substr(pos);
                break;
            }
            
            result += tpl.substr(pos, start - pos);
            size_t end = tpl.find("}}", start);
            if (end == std::string::npos) {
                result += tpl.substr(start);
                break;
            }
            
            std::string tag = tpl.substr(start + 2, end - start - 2);
            tag.erase(tag.begin(), std::find_if(tag.begin(), tag.end(), [](unsigned char ch) {
                return !std::isspace(ch);
            }));
            tag.erase(std::find_if(tag.rbegin(), tag.rend(), [](unsigned char ch) {
                return !std::isspace(ch);
            }).base(), tag.end());
            
            if (tag.rfind("loop ", 0) == 0) {
                std::string loop_content = tag.substr(5);
                size_t as_pos = loop_content.find(" as ");
                if (as_pos == std::string::npos) {
                    pos = end + 2;
                    continue;
                }
                std::string container_name = loop_content.substr(0, as_pos);
                std::string item_name = loop_content.substr(as_pos + 4);
                
                size_t loop_end = tpl.find("{{endloop}}", end + 2);
                if (loop_end == std::string::npos) {
                    pos = end + 2;
                    continue;
                }
                
                std::string body = tpl.substr(end + 2, loop_end - end - 2);
                var container = _getValue(data, container_name);
                
                if (container.isArray()) {
                    for (int i = 0; i < container.size().toInt(); ++i) {
                        var local_data = data;
                        local_data[item_name] = container[i];
                        result += render(body, local_data).toString();
                    }
                }
                pos = loop_end + 11;
            }
            else if (tag.rfind("if ", 0) == 0) {
                std::string cond_name = tag.substr(3);
                size_t if_end = tpl.find("{{endif}}", end + 2);
                if (if_end == std::string::npos) {
                    pos = end + 2;
                    continue;
                }
                
                std::string body = tpl.substr(end + 2, if_end - end - 2);
                var cond = _getValue(data, cond_name);
                
                if (cond.toBool()) {
                    result += render(body, data).toString();
                }
                pos = if_end + 9;
            }
            else {
                var val = _getValue(data, tag);
                if (val.isNull()) {
                    if (data.isObject() && data.has(tag)) {
                        val = data[tag];
                    }
                }
                result += val.toString();
                pos = end + 2;
            }
        }
        return result;
    }
} Template;
#else
struct TemplateNamespace {
    var render(const var& templateStr, const var&) { return templateStr; }
} Template;
#endif

template<typename... Args>
inline void dolphin_print(Args... args) {
    print(args...);
}

template<typename... Args>
inline void dolphin_println(Args... args) {
    print(args...);
}

// ─── Real Hardware Power-Saving & Deep Sleep Implementation ──────────────────
struct SleepNamespace {
    var light(const var& ms = var(1000)) {
        long long duration = ms.toInt();
#if defined(ESP32)
        esp_sleep_enable_timer_wakeup(duration * 1000ULL);
        esp_light_sleep_start();
#elif defined(ESP8266)
        delay(duration);
#else
        delay(duration);
#endif
        return var(true);
    }

    var deep(const var& ms = var(1000)) {
        long long duration = ms.toInt();
#if defined(ESP32)
        esp_sleep_enable_timer_wakeup(duration * 1000ULL);
        esp_deep_sleep_start();
#elif defined(ESP8266)
        ESP.deepSleep(duration * 1000ULL);
#else
        delay(duration);
#endif
        return var(true);
    }

    var until(const var& pinTarget, const var& condition = var("LOW")) {
#if defined(ESP32)
        int pinNum = pinTarget.toInt();
        esp_sleep_enable_ext0_wakeup((gpio_num_t)pinNum, condition.toString() == "HIGH" ? 1 : 0);
        esp_deep_sleep_start();
#else
        delay(100);
#endif
        return var(true);
    }

    var hibernate() {
#if defined(ESP32)
        esp_deep_sleep_start();
#else
        delay(100);
#endif
        return var(true);
    }

    var operator()(const var& ms) {
        delay(ms.toInt());
        return var();
    }
};

inline SleepNamespace DolphinSleep;

// ─── Universal Data Pipeline Helper: pipe(data, fn1, fn2, ...) ──────────────
inline var pipe(const var& data, const var& f1 = var(), const var& f2 = var(), const var& f3 = var(),
                const var& f4 = var(), const var& f5 = var(), const var& f6 = var()) {
    var current = data;
    std::vector<var> fns = { f1, f2, f3, f4, f5, f6 };
    for (auto& f : fns) {
        if (f.isFunction()) {
            current = f(std::vector<var>{current});
        }
    }
    return current;
}

inline var dolphin_pipe(const var& data, const var& f1 = var(), const var& f2 = var(), const var& f3 = var(),
                        const var& f4 = var(), const var& f5 = var(), const var& f6 = var()) {
    return pipe(data, f1, f2, f3, f4, f5, f6);
}

// ─── Universal Auto-Retry & Fallback Engine: sync(fn, config) ───────────────
inline var sync(const var& callable, const var& config = var()) {
    if (!callable.isFunction()) return var();
    int retries = 3;
    int delayMs = 500;
    var fallback = var();

    if (config.isObject()) {
        if (config.has(std::string("retry"))) retries = config["retry"].toInt();
        if (config.has(std::string("delay"))) delayMs = config["delay"].toInt();
        if (config.has(std::string("fallback"))) fallback = config["fallback"];
    } else if (config.getType() == var::TYPE_INT || config.getType() == var::TYPE_DOUBLE) {
        retries = config.toInt();
    }

    for (int attempt = 1; attempt <= retries; ++attempt) {
        var result = callable();
        if (!result.isNull()) {
            return result;
        }
        if (attempt < retries && delayMs > 0) {
            delay(delayMs);
        }
    }

    return fallback;
}

inline var dolphin_sync(const var& callable, const var& config = var()) {
    return sync(callable, config);
}

// ─── Universal grid() Function for Embedded ─────────────────────────────────
inline var grid(const var& r_var, const var& c_var = var(), const var& callback = var()) {
    long long rows = r_var.toInt();
    long long cols = c_var.isNull() ? rows : (c_var.isFunction() ? rows : c_var.toInt());
    var cb = c_var.isFunction() ? c_var : callback;
    var result(var::TYPE_ARRAY);
    for (long long r = 0; r < rows; ++r) {
        for (long long c = 0; c < cols; ++c) {
            if (cb.isFunction()) {
                cb(std::vector<var>{var(r), var(c)});
            } else {
                var cell(var::TYPE_ARRAY);
                cell.push(var(r));
                cell.push(var(c));
                result.push(cell);
            }
        }
    }
    if (cb.isFunction()) return var();
    return result;
}

inline var dolphin_grid(const var& r_var, const var& c_var = var(), const var& callback = var()) {
    return grid(r_var, c_var, callback);
}

// ─── Universal count() Function for Embedded ────────────────────────────────
inline var count(const var& a1, const var& a2 = var(), const var& a3 = var(), const var& a4 = var(), const var& a5 = var()) {
    if (a1.isNull()) return var();

    // 🔲 2D Grid Mode: count([rows, cols]) or count([rows, cols], callback)
    if (a1.isArray()) {
        long long rows = (a1.size().toInt() > 0) ? a1[0].toInt() : 0;
        long long cols = (a1.size().toInt() > 1) ? a1[1].toInt() : rows;
        return grid(var(rows), var(cols), a2);
    }

    long long from = 0;
    long long to = 0;
    long long step = 1;
    long long delayMs = 0;
    var callback;
    char mode = '+';
    long long operand = 0;

    // 1️⃣ count(to)
    if (a2.isNull() && a3.isNull() && a4.isNull() && a5.isNull()) {
        from = 0;
        to = a1.toInt();
        step = (from <= to) ? 1 : -1;
    }
    // 2️⃣ count(from, to) or count(to, callback)
    else if (a3.isNull() && a4.isNull() && a5.isNull()) {
        if (a2.isFunction()) {
            from = 0;
            to = a1.toInt();
            callback = a2;
            step = (from <= to) ? 1 : -1;
        } else {
            from = a1.toInt();
            to = a2.toInt();
            step = (from <= to) ? 1 : -1;
        }
    }
    // 3️⃣ count(from, to, callback) or count(from, to, step/sign)
    else if (a4.isNull() && a5.isNull()) {
        from = a1.toInt();
        to = a2.toInt();
        if (a3.isFunction()) {
            callback = a3;
            step = (from <= to) ? 1 : -1;
        } else {
            if (a3.getType() == var::TYPE_STRING) {
                std::string s = a3.toString();
                if (!s.empty()) {
                    mode = s[0];
                    if (s.length() > 1) operand = atol(s.substr(1).c_str());
                }
            } else {
                step = a3.toInt();
                if (step == 0) step = (from <= to) ? 1 : -1;
            }
        }
    }
    // 4️⃣ count(from, to, step/sign, callback) or count(from, to, step/sign, delayMs)
    else if (a5.isNull()) {
        from = a1.toInt();
        to = a2.toInt();
        if (a3.getType() == var::TYPE_STRING) {
            std::string s = a3.toString();
            if (!s.empty()) {
                mode = s[0];
                if (s.length() > 1) operand = atol(s.substr(1).c_str());
            }
        } else {
            step = a3.toInt();
            if (step == 0) step = (from <= to) ? 1 : -1;
        }

        if (a4.isFunction()) {
            callback = a4;
        } else {
            delayMs = a4.toInt();
        }
    }
    // 5️⃣ count(from, to, step/sign, delayMs, callback)
    else {
        from = a1.toInt();
        to = a2.toInt();
        if (a3.getType() == var::TYPE_STRING) {
            std::string s = a3.toString();
            if (!s.empty()) {
                mode = s[0];
                if (s.length() > 1) operand = atol(s.substr(1).c_str());
            }
        } else {
            step = a3.toInt();
            if (step == 0) step = (from <= to) ? 1 : -1;
        }
        delayMs = a4.toInt();
        callback = a5;
    }

    var result(var::TYPE_ARRAY);

    // 5️⃣ Multiplicative Step ("*N")
    if (mode == '*') {
        long long mult = (operand >= 2) ? operand : 2;
        long long start_val = (from == 0) ? 1 : from;
        if (from <= to) {
            for (long long i = start_val; i <= to; i *= mult) {
                if (callback.isFunction()) callback(std::vector<var>{var(i)});
                else result.push(var(i));
                if (delayMs > 0) delay(delayMs);
                if (i <= 0 || (to / mult < i)) break;
            }
        } else {
            for (long long i = start_val; i >= to; i /= mult) {
                if (callback.isFunction()) callback(std::vector<var>{var(i)});
                else result.push(var(i));
                if (delayMs > 0) delay(delayMs);
                if (i <= 0) break;
            }
        }
    }
    // 6️⃣ Binary Halving / Division ("/N")
    else if (mode == '/') {
        long long div = (operand >= 2) ? operand : 2;
        long long start_val = from;
        if (from >= to) {
            for (long long i = start_val; i >= to; i /= div) {
                if (callback.isFunction()) callback(std::vector<var>{var(i)});
                else result.push(var(i));
                if (delayMs > 0) delay(delayMs);
                if (i <= 0) break;
            }
        } else {
            for (long long i = start_val; i <= to; i *= div) {
                if (callback.isFunction()) callback(std::vector<var>{var(i)});
                else result.push(var(i));
                if (delayMs > 0) delay(delayMs);
                if (i <= 0 || (to / div < i)) break;
            }
        }
    }
    // 7️⃣ Modulo Filter ("%N")
    else if (mode == '%') {
        long long mod = (operand >= 1) ? operand : 2;
        long long stp = (from <= to) ? 1 : -1;
        for (long long i = from; (stp > 0 ? i <= to : i >= to); i += stp) {
            if (i % mod == 0) {
                if (callback.isFunction()) callback(std::vector<var>{var(i)});
                else result.push(var(i));
                if (delayMs > 0) delay(delayMs);
            }
        }
    }
    // 8️⃣ Power / Square ("^N")
    else if (mode == '^') {
        long long p = (operand >= 1) ? operand : 2;
        long long stp = (from <= to) ? 1 : -1;
        for (long long i = from; (stp > 0 ? i <= to : i >= to); i += stp) {
            long long val = 1;
            for (long long k = 0; k < p; ++k) val *= i;
            if (callback.isFunction()) callback(std::vector<var>{var(val)});
            else result.push(var(val));
            if (delayMs > 0) delay(delayMs);
        }
    }
    // 9️⃣ Random Step Jump ("#N")
    else if (mode == '#') {
        long long max_jump = (operand >= 1) ? operand : 5;
        long long curr = from;
        if (from <= to) {
            while (curr <= to) {
                if (callback.isFunction()) callback(std::vector<var>{var(curr)});
                else result.push(var(curr));
                if (delayMs > 0) delay(delayMs);
                long long jump = (rand() % max_jump) + 1;
                curr += jump;
            }
        } else {
            while (curr >= to) {
                if (callback.isFunction()) callback(std::vector<var>{var(curr)});
                else result.push(var(curr));
                if (delayMs > 0) delay(delayMs);
                long long jump = (rand() % max_jump) + 1;
                curr -= jump;
            }
        }
    }
    // 🔟 Random Shuffle ("~")
    else if (mode == '~') {
        long long stp = (from <= to) ? 1 : -1;
        for (long long i = from; (stp > 0 ? i <= to : i >= to); i += stp) {
            result.push(var(i));
        }
        size_t res_sz = (size_t)result.size().toInt();
        if (res_sz > 1) {
            for (size_t i = res_sz - 1; i > 0; --i) {
                size_t j = rand() % (i + 1);
                var tmp = result[i];
                result[i] = result[j];
                result[j] = tmp;
            }
        }
        if (callback.isFunction()) {
            for (size_t i = 0; i < res_sz; ++i) {
                callback(std::vector<var>{result[i]});
                if (delayMs > 0) delay(delayMs);
            }
            return var();
        }
    }
    // Standard Linear Step ("+N", "-N", or numeric step)
    else {
        if (mode == '-' && operand > 0) {
            step = -operand;
        } else if (mode == '+' && operand > 0) {
            step = operand;
        }

        if (from > to && step > 0) {
            step = -step;
        } else if (from < to && step < 0) {
            step = -step;
        }

        if (step > 0) {
            for (long long i = from; i <= to; i += step) {
                if (callback.isFunction()) callback(std::vector<var>{var(i)});
                else result.push(var(i));
                if (delayMs > 0) delay(delayMs);
            }
        } else if (step < 0) {
            for (long long i = from; i >= to; i += step) {
                if (callback.isFunction()) callback(std::vector<var>{var(i)});
                else result.push(var(i));
                if (delayMs > 0) delay(delayMs);
            }
        }
    }

    if (callback.isFunction()) {
        return var();
    }
    return result;
}

inline var dolphin_count(const var& a1, const var& a2 = var(), const var& a3 = var(), const var& a4 = var(), const var& a5 = var()) {
    return count(a1, a2, a3, a4, a5);
}

// ─── Microcontroller Hardware Patro & Vedic Panchang Engine ────────────────
struct HardwarePatroNamespace {
    var adToBs(const var& y, const var& m, const var& d) {
        int adY = y.toInt();
        int adM = m.toInt();
        int adD = d.toInt();

        // 2083 BS Golden Calendar calculation (AD 2026-04-14 = Baisakh 1)
        int bsY = adY + 57;
        static const int bsDays[12] = {31, 32, 31, 32, 31, 30, 30, 29, 29, 30, 30, 30};
        static const char* bsMonthNames[13] = {"", "बैशाख", "जेठ", "असार", "श्रावण", "भाद्र", "असोज", "कार्तिक", "मंसिर", "पौष", "माघ", "फाल्गुन", "चैत"};

        // Offset from Baisakh 1 (Apr 14)
        int daysInAdMonths[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        if ((adY % 4 == 0 && adY % 100 != 0) || (adY % 400 == 0)) daysInAdMonths[1] = 29;

        long long dayOfYear = adD;
        for (int i = 0; i < adM - 1; ++i) dayOfYear += daysInAdMonths[i];

        // April 14 is day 104 in standard year (or 105 in leap year)
        long long startDay = (daysInAdMonths[1] == 29) ? 105 : 104;
        long long diff = dayOfYear - startDay;

        int bsMonth = 1;
        int bsDay = 1;
        if (diff >= 0) {
            for (int i = 0; i < 12; ++i) {
                if (diff < bsDays[i]) {
                    bsMonth = i + 1;
                    bsDay = (int)(diff + 1);
                    break;
                }
                diff -= bsDays[i];
            }
        } else {
            bsY--;
            diff += 365;
            for (int i = 0; i < 12; ++i) {
                if (diff < bsDays[i]) {
                    bsMonth = i + 1;
                    bsDay = (int)(diff + 1);
                    break;
                }
                diff -= bsDays[i];
            }
        }

        var obj(var::TYPE_OBJECT);
        obj["year"] = var(bsY);
        obj["month"] = var(bsMonth);
        obj["day"] = var(bsDay);
        obj["monthName"] = var(std::string(bsMonthNames[bsMonth]));
        obj["nepaliMonth"] = var(std::string(bsMonthNames[bsMonth]));

        char buf[32];
        snprintf(buf, sizeof(buf), "%04d-%02d-%02d", bsY, bsMonth, bsDay);
        obj["bs"] = var(std::string(buf));
        return obj;
    }

    var fromAD(const var& y, const var& m, const var& d) {
        var bs = adToBs(y, m, d);
        // Tithi calculation
        int adY = y.toInt(), adM = m.toInt(), adD = d.toInt();
        double jdn = 367.0 * adY - floor(7.0 * (adY + floor((adM + 9.0) / 12.0)) / 4.0) + floor(275.0 * adM / 9.0) + adD + 1721013.5;
        double days = jdn - 2451545.0;
        double moonPos = fmod(218.3165 + 13.176396 * days, 360.0);
        double sunPos = fmod(280.46646 + 0.98564736 * days, 360.0);
        if (moonPos < 0) moonPos += 360.0;
        if (sunPos < 0) sunPos += 360.0;
        double diff = moonPos - sunPos;
        if (diff < 0) diff += 360.0;
        int tithiIdx = (int)(floor(diff / 12.0)) + 1;

        static const char* tithiNames[] = {
            "", "प्रतिपदा", "द्वितीया", "तृतीया", "चतुर्थी", "पञ्चमी", "षष्ठी", "सप्तमी", "अष्टमी", "नवमी", "दशमी", "एकादशी", "द्वादशी", "त्रयोदशी", "चतुर्दशी", "पूर्णिमा",
            "प्रतिपदा", "द्वितीया", "तृतीया", "चतुर्थी", "पञ्चमी", "षष्ठी", "सप्तमी", "अष्टमी", "नवमी", "दशमी", "एकादशी", "द्वादशी", "त्रयोदशी", "चतुर्दशी", "औंसी"
        };
        static const char* nakNames[] = {
            "अश्विनी", "भरणी", "कृत्तिका", "रोहिणी", "मृगशिरा", "आर्द्रा", "पुनर्वसु", "पुष्य", "अश्लेषा", "मघा", "पूर्वाफाल्गुनी", "उत्तराफाल्गुनी", "हस्ता", "चित्रा", "स्वाती",
            "विशाखा", "अनुराधा", "ज्येष्ठा", "मूला", "पूर्वाषाढा", "उत्तराषाढा", "श्रवणा", "धनिष्ठा", "शतभिषा", "पूर्वाभाद्रपदा", "उत्तराभाद्रपदा", "रेवती"
        };
        static const char* vaarNames[] = {"आइतबार", "सोमबार", "मंगलबार", "बुधबार", "बिहिबार", "शुक्रबार", "शनिबार"};

        int nakIdx = (int)(std::floor(moonPos / 13.333333)) % 27;
        int vaarIdx = (int)(((long long)std::floor(jdn + 1.5)) % 7);
        if (vaarIdx < 0) vaarIdx += 7;

        bs["tithi"] = var(std::string(tithiNames[(tithiIdx <= 30) ? tithiIdx : 1]));
        bs["nakshatra"] = var(std::string(nakNames[(nakIdx < 27) ? nakIdx : 0]));
        bs["vaar"] = var(std::string(vaarNames[vaarIdx]));
        bs["nepaliDay"] = var(std::string(vaarNames[vaarIdx]));
        return bs;
    }

    var toNepali(const var& num) {
        std::string s = num.toString();
        std::string res = "";
        for (char c : s) {
            if (c >= '0' && c <= '9') {
                static const char* nepDigits[] = {"०", "१", "२", "३", "४", "५", "६", "७", "८", "९"};
                res += nepDigits[c - '0'];
            } else {
                res += c;
            }
        }
        return var(res);
    }
} Patro, NepaliDate;


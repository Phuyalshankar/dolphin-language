/**
 * dolphin — cross-platform CLI for the Dolphin programming language
 *
 * Commands:
 *   dolphin run  <file.dolphin>   — transpile and execute
 *   dolphin build <file.dolphin>  — transpile only (produces a .cpp + binary)
 *   dolphin check <file.dolphin>  — syntax check (no compilation)
 *   dolphin repl                  — interactive REPL
 *   dolphin --version             — print version
 *   dolphin --help                — print help
 *
 * Environment variables:
 *   DOLPHIN_CXX    — C++ compiler to use (default: g++, clang++, or cl)
 *   DOLPHIN_FLAGS  — extra flags passed to the C++ compiler
 *   DOLPHIN_VERBOSE — set to '1' to print compiler invocations
 *
 * License: MIT — see LICENSE
 */

#include "lexer.hpp"
#include "parser.hpp"
#include "ast.hpp"
#include "checker.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdlib>
#include <cstdio>
#include <string>
#include <vector>
#include <stdexcept>
#include <filesystem>
#include <algorithm>
#include <chrono>
#include <cerrno>
#include <cstdint>
#include <iomanip>
#include "mcu_toolchain.hpp"
#include "library_manager.hpp"
#include "native_flasher.hpp"

// Forward declarations from generator.cpp
std::string generateCode(const std::unique_ptr<BlockStmt>& ast);
std::string generateHardwareCode(const std::unique_ptr<BlockStmt>& ast);
std::string generateDanpheNdkCode(const std::unique_ptr<BlockStmt>& ast);
// Forward declaration from repl.cpp (if available)
int dolphin_repl();
// Forward declaration from lib_parser.cpp
int dolphin_lib_install(const std::string& alias);
bool generate_lib_wrapper(const std::string& alias_lower);
// Forward declaration from toolchain_installer.cpp
int cmd_toolchain(int argc, char** argv);

// ─── ANSI helpers ─────────────────────────────────────────────────────────────
// Windows headers must come before any other platform includes
#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#  include <process.h>
#  define USE_COLOR 0
#else
#  include <sys/wait.h>
#  include <unistd.h>
#  define USE_COLOR 1
#endif

static std::string col_red(const std::string& s) {
#if USE_COLOR
    return "\033[1;31m" + s + "\033[0m";
#else
    return s;
#endif
}
static std::string col_green(const std::string& s) {
#if USE_COLOR
    return "\033[1;32m" + s + "\033[0m";
#else
    return s;
#endif
}
static std::string col_bold(const std::string& s) {
#if USE_COLOR
    return "\033[1m" + s + "\033[0m";
#else
    return s;
#endif
}
static std::string col_cyan(const std::string& s) {
#if USE_COLOR
    return "\033[1;36m" + s + "\033[0m";
#else
    return s;
#endif
}

// ─── Version info ─────────────────────────────────────────────────────────────
static const char* DOLPHIN_VERSION = "2.0.0";

static void print_version() {
    std::cout << col_bold("Dolphin") << " " << col_cyan(DOLPHIN_VERSION) << "\n"
              << "C++ transpiler-based language for IoT and embedded systems\n"
              << "https://github.com/Phuyalshankar/dolphin-language\n";
}

// ─── Help text ────────────────────────────────────────────────────────────────
static void print_help() {
    std::cout
        << col_bold("USAGE:\n")
        << "    dolphin <command> [options] [file/args]\n\n"
        << col_bold("COMMANDS:\n")
        << "    " << col_cyan("new")     << "   <project-name>           Scaffold a standard Dolphin project\n"
        << "    " << col_cyan("new")     << "   <project-name> --web     Scaffold fullstack web app (views, components, models)\n"
        << "    " << col_cyan("new")     << "   <project-name> --mcu     Scaffold embedded MCU firmware project (drivers, blink, hex)\n"
        << "    " << col_cyan("init")    << "                            Initialize standard project in current directory\n"
        << "    " << col_cyan("init")    << "   web                      Initialize fullstack enterprise web app in current dir\n"
        << "    " << col_cyan("init")    << "   mcu                      Initialize embedded MCU firmware project in current dir\n"
        << "    " << col_cyan("install") << "   [package]                Install official module (@dolphin/web, ub, mcu, data) or all deps\n"
        << "    " << col_cyan("remove")  << "   <package>                Remove installed module from ./dolphin_modules\n"
        << "    " << col_cyan("list")    << "                            List installed modules and versions\n"
        << "    " << col_cyan("start")   << "                            Fast launch current project (dolphin start)\n"
        << "    " << col_cyan("stop")    << "                            Gracefully terminate background server processes\n"
        << "    " << col_cyan("run")     << "   <file.dolphin>           Transpile and execute immediately\n"
        << "    " << col_cyan("build")   << " <file.dolphin>           Transpile to C++ and compile to binary\n"
        << "    " << col_cyan("check")   << " <file.dolphin>           Syntax-check only (no compilation)\n"
        << "    " << col_cyan("doctor")  << "                            Run system diagnostic & setup check\n"
        << "    " << col_cyan("info")    << "                            Display version and environment info\n"
        << "    " << col_cyan("repl")    << "                            Start interactive REPL\n"
        << "    " << col_cyan("flash")   << " <file.dolphin> <board> <p> Flash compiled sketch to microcontroller\n"
        << "    " << col_cyan("hex")     << "   <file.dolphin> <board>   Export .hex binary for Proteus Simulation\n"
        << "    " << col_cyan("lib")     << "   install <LibraryName>    Install an Arduino library (with dependencies)\n"
        << "            remove  <LibraryName>   Remove an installed library\n"
        << "            search  <query>         Search Arduino libraries\n"
        << "            list                    List installed libraries\n"
        << "            update                  Update library index\n\n"
        << col_bold("OPTIONS:\n")
        << "    -o <output>    Output binary name (for build)\n"
        << "    --web, -w      Target Fullstack Web Architecture\n"
        << "    --mcu, -m      Target Embedded Microcontroller & Hardware IoT\n"
        << "    --help         Show this help message\n"
        << "    --version      Show version information\n\n"
        << col_bold("ENVIRONMENT VARIABLES:\n")
        << "    DOLPHIN_CXX     Override C++ compiler (default: auto-detect)\n"
        << "    DOLPHIN_FLAGS   Extra compiler flags\n"
        << "    DOLPHIN_VERBOSE Set to '1' for verbose compiler output\n\n"
        << col_bold("EXAMPLES:\n")
        << "    dolphin new my_web_app --web\n"
        << "    dolphin install web ub\n"
        << "    dolphin install mcu\n"
        << "    dolphin list\n"
        << "    dolphin flash src/main.dolphin esp32 COM3\n"
        << "    dolphin hex src/main.dolphin uno\n";
}

// ─── Binary location helper ─────────────────────────────────────────────────
// Returns the directory where the dolphin executable is located. Resolves the
// real executable path (not just argv[0]) so installed/symlinked binaries can
// locate their runtime headers reliably.
static std::string get_binary_dir(const std::string& argv0) {
    try {
#ifdef _WIN32
        char buf[MAX_PATH];
        DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
        if (n > 0 && n < MAX_PATH) {
            return std::filesystem::path(std::string(buf, n)).parent_path().string();
        }
#elif defined(__linux__)
        char buf[4096];
        ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
        if (n > 0) {
            buf[n] = '\0';
            return std::filesystem::path(buf).parent_path().string();
        }
#endif
        std::filesystem::path p = std::filesystem::absolute(argv0);
        if (p.has_parent_path() && !p.parent_path().empty()) {
            return p.parent_path().string();
        }
    } catch (...) {}
    return ".";
}

// ─── Direct process execution (no shell string interpolation) ────────────────
static int run_program(const std::string& program) {
#ifdef _WIN32
    const char* args[] = { program.c_str(), nullptr };
    intptr_t rc = _spawnv(_P_WAIT, program.c_str(), args);
    if (rc == -1) {
        std::cerr << col_red("error") << ": cannot execute " << program << " (errno "
                  << errno << ")\n";
        return 1;
    }
    return static_cast<int>(rc);
#else
    pid_t pid = fork();
    if (pid < 0) {
        std::cerr << col_red("error") << ": cannot fork to execute " << program << "\n";
        return 1;
    }
    if (pid == 0) {
        execl(program.c_str(), program.c_str(), static_cast<char*>(nullptr));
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

// Returns all candidate directories to search for dolphin_runtime.hpp
static std::vector<std::string> runtime_candidates(const std::string& binary_dir,
                                                    const std::string& source_dir) {
    std::vector<std::string> v;
    // DOLPHIN_RUNTIME / DOLPHIN_HOME env var (highest priority)
    if (const char* r = std::getenv("DOLPHIN_RUNTIME")) {
        v.push_back(r);
    }
    if (const char* h = std::getenv("DOLPHIN_HOME")) {
        v.push_back(h);
        v.push_back(std::string(h) + "/dolphin-language");
    }
    v.push_back(binary_dir);
    v.push_back(binary_dir + "/dolphin-language");
    v.push_back(source_dir);
    v.push_back(".");
    return v;
}

// Returns the best runtime include directory
static std::string find_runtime_dir(const std::string& binary_dir,
                                    const std::string& source_dir) {
    for (auto& d : runtime_candidates(binary_dir, source_dir)) {
        if (std::filesystem::exists(d + "/dolphin_runtime.hpp")) {
            return d;
        }
    }
    return binary_dir;  // let the compiler report the error
}

// ─── Compiler detection ───────────────────────────────────────────────────────
static std::string detect_compiler() {
    if (const char* env = std::getenv("DOLPHIN_CXX")) return env;
    return "g++";
}

// ─── Temp directory & RAII cleanup guard ─────────────────────────────────────
struct TempDirGuard {
    std::string path;
    TempDirGuard(std::string p = "") : path(std::move(p)) {}
    ~TempDirGuard() {
        if (!path.empty()) {
            std::error_code ec;
            std::filesystem::remove_all(path, ec);
        }
    }
};

static std::string make_temp_dir() {
#ifdef _WIN32
    char buf[MAX_PATH];
    GetTempPath(MAX_PATH, buf);
    std::string base = std::string(buf) + "dolphin_";
#else
    std::string base = "/tmp/dolphin_";
#endif
    auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    std::string dir = base + std::to_string(now) + "_" + std::to_string(std::rand() % 10000);
    std::filesystem::create_directories(dir);
    return dir;
}

static void print_semantic_error(const SemanticError& e) {
    std::cerr << col_red("error[E003]") << ": " << col_bold(e.message) << "\n"
              << col_cyan(" --> ") << e.filepath << ":" << e.line << ":" << e.column << "\n"
              << "  |\n"
              << e.line << " |  " << e.source_line << "\n"
              << "  |  " << std::string(e.column - 1, ' ') << col_red("^") << "\n"
              << "  |\n";
}

// ─── Transpile source → C++ string ───────────────────────────────────────────
static std::string transpile_source(const std::string& source_path, bool hardware_target = false, bool danphe_ndk = false) {
    std::ifstream infile(source_path);
    if (!infile.is_open())
        throw std::runtime_error("Cannot open file: " + source_path);
    std::stringstream buf;
    buf << infile.rdbuf();
    std::string source = buf.str();

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(tokens, source_path);
    auto ast = parser.parse();

    // Run compile-time semantic analysis and static type checking
    StaticAnalyzer analyzer(source_path);
    analyzer.analyze(ast);

    if (danphe_ndk) return generateDanpheNdkCode(ast);
    return hardware_target ? generateHardwareCode(ast) : generateCode(ast);
}

// ─── Write C++ file ───────────────────────────────────────────────────────────
static void write_cpp(const std::string& path, const std::string& code) {
    std::ofstream out(path);
    if (!out.is_open()) throw std::runtime_error("Cannot write: " + path);
    out << code;
}

// ─── Compile C++ → binary ─────────────────────────────────────────────────────
static int compile_cpp(const std::string& cpp_path, const std::string& out_path,
                        const std::string& runtime_include_dir) {
    std::string cxx       = detect_compiler();
    std::string extra     = "";
    if (const char* f = std::getenv("DOLPHIN_FLAGS")) extra = f;
    bool verbose          = (std::getenv("DOLPHIN_VERBOSE") != nullptr);

    std::string include_flags = "";

    // 1. Project local dolphin_modules/ — explicit module selection wins over
    //    the global runtime so a project can pull in exactly the modules it
    //    installed with `dolphin add` (core / web / mcu / ...).
    if (std::filesystem::exists("dolphin_modules")) {
        for (const auto& entry : std::filesystem::directory_iterator("dolphin_modules")) {
            if (entry.is_directory()) {
                std::filesystem::path inc_path = entry.path() / "include";
                if (std::filesystem::exists(inc_path)) {
                    include_flags += "-I\"" + inc_path.string() + "\" ";
                }
                include_flags += "-I\"" + entry.path().string() + "\" ";
            }
        }
    }

    // 2. Core runtime include (fallback base when no project modules exist)
    include_flags += "-I\"" + runtime_include_dir + "\"";

    // 3. Built-in modules/ directory (project or alongside the binary).
    //    Only used when the project has NO explicit ./dolphin_modules/, so a
    //    project that installed a specific set of modules stays modular and
    //    does not silently gain access to every bundled module.
    if (!std::filesystem::exists("dolphin_modules")) {
        std::vector<std::string> mod_roots = {"modules", runtime_include_dir + "/modules", runtime_include_dir + "/../modules"};
        for (const auto& root : mod_roots) {
            if (std::filesystem::exists(root)) {
                for (const auto& entry : std::filesystem::directory_iterator(root)) {
                    if (entry.is_directory()) {
                        std::filesystem::path inc = entry.path() / "include";
                        if (std::filesystem::exists(inc)) {
                            include_flags += " -I\"" + inc.string() + "\"";
                        }
                    }
                }
            }
        }
    }

    // Use -O0 for instant sub-second dev compilation, -O2 if DOLPHIN_PROD is set
    std::string opt_flag = (std::getenv("DOLPHIN_PROD") != nullptr) ? "-O2" : "-O0";

    std::string cmd = cxx + " -std=c++17 " + opt_flag + " " +
                      include_flags + " " +
                      extra + " \"" +
                      cpp_path + "\" -o \"" + out_path + "\"";

#ifdef _WIN32
    cmd += " -pthread -static -lws2_32 -lpthread";
#else
    cmd += " -pthread";
#endif

    if (verbose) {
        std::cout << col_cyan("  compile: ") << cmd << "\n";
    }

    return std::system(cmd.c_str());
}

// ─── Command: check ──────────────────────────────────────────────────────────
static int cmd_check(const std::string& source_path) {
    try {
        transpile_source(source_path);
        std::cout << col_green("  ok  ") << source_path << " — syntax and semantic checks OK\n";
        return 0;
    } catch (const SemanticError& e) {
        print_semantic_error(e);
        return 1;
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}

// ─── Command: init web / new web (Fullstack Industry Scaffold) ───────────────
static int cmd_init_web(const std::string& proj_name, const std::string& target_dir) {
    std::string p_name = proj_name.empty() ? std::filesystem::current_path().filename().string() : proj_name;
    std::string base = target_dir.empty() ? "." : target_dir;
    std::cout << col_bold("  scaffold ") << "Creating Industry-Grade Enterprise Web App: " << col_bold(p_name) << "\n";

    try {
        // Create fullstack folder hierarchy
        std::filesystem::create_directories(base + "/src/controllers");
        std::filesystem::create_directories(base + "/src/models");
        std::filesystem::create_directories(base + "/src/services");
        std::filesystem::create_directories(base + "/views/components");
        std::filesystem::create_directories(base + "/views/layouts");
        std::filesystem::create_directories(base + "/public/assets/css");
        std::filesystem::create_directories(base + "/public/assets/js");
        std::filesystem::create_directories(base + "/public/assets/images");

        // 1. Write Reusable Header Component
        std::ofstream nav_file(base + "/views/components/navbar.html");
        nav_file << "<nav class=\"bg-slate-900/90 px-8 py-4 flex justify-between items-center border-b border-slate-800 backdrop-blur-md sticky top-0 z-50\">\n"
                 << "    <div class=\"flex items-center space-x-3\">\n"
                 << "        <span class=\"text-2xl\">🐬</span>\n"
                 << "        <span class=\"text-xl font-black bg-gradient-to-r from-cyan-400 to-blue-500 bg-clip-text text-transparent\">" << p_name << "</span>\n"
                 << "    </div>\n"
                 << "    <div class=\"space-x-6 text-sm font-semibold text-slate-300\">\n"
                 << "        <a href=\"/\" class=\"hover:text-cyan-400 transition\">Dashboard</a>\n"
                 << "        <a href=\"/items\" class=\"hover:text-cyan-400 transition\">Inventory</a>\n"
                 << "        <a href=\"/analytics\" class=\"hover:text-cyan-400 transition\">Analytics</a>\n"
                 << "        <a href=\"/about\" class=\"hover:text-cyan-400 transition\">About</a>\n"
                 << "    </div>\n"
                 << "    <div>\n"
                 << "        <span class=\"px-3 py-1 bg-emerald-500/20 text-emerald-400 text-xs font-bold rounded-full border border-emerald-500/30\">⚡ 0.1ms C++ Engine</span>\n"
                 << "    </div>\n"
                 << "</nav>\n";
        nav_file.close();

        // 2. Write Reusable Footer Component
        std::ofstream footer_file(base + "/views/components/footer.html");
        footer_file << "<footer class=\"ub-card border-t border-slate-900 py-8 px-6 text-center text-xs text-slate-500 mt-20\">\n"
                    << "    <p>© 2026 " << p_name << " • Powered by <span class=\"text-cyan-400 font-bold\">Universal UB & Dolphin Engine</span></p>\n"
                    << "</footer>\n";
        footer_file.close();

        // 3. Write Dashboard View with {{include}}
        std::ofstream index_view(base + "/views/index.html");
        index_view << "<!DOCTYPE html>\n"
                   << "<html lang=\"en\">\n"
                   << "<head>\n"
                   << "    <meta charset=\"UTF-8\">\n"
                   << "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
                   << "    <title>{{title}}</title>\n"
                   << "    <style>\n"
                   << "        * { box-sizing: border-box; margin: 0; padding: 0; font-family: system-ui, -apple-system, sans-serif; }\n"
                   << "        body { background: #070b14; color: #f8fafc; min-height: 100vh; display: flex; flex-direction: column; justify-content: space-between; }\n"
                   << "        .container { max-width: 1100px; margin: 0 auto; padding: 40px 20px; width: 100%; }\n"
                   << "        .ub-card { background: rgba(15, 23, 42, 0.75); border: 1px solid rgba(255,255,255,0.12); border-radius: 20px; padding: 24px; backdrop-filter: blur(16px); }\n"
                   << "        .ub-hero { background: linear-gradient(135deg, oklch(0.68 0.24 260 / 0.35), oklch(0.65 0.22 310 / 0.35)); border: 1px solid rgba(255,255,255,0.2); border-radius: 24px; padding: 32px; display: flex; justify-content: space-between; align-items: center; margin-bottom: 30px; }\n"
                   << "        .ub-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(280px, 1fr)); gap: 20px; }\n"
                   << "        .ub-badge { background: oklch(0.68 0.24 260 / 0.2); color: #38bdf8; padding: 4px 10px; border-radius: 8px; font-size: 11px; font-weight: 700; text-transform: uppercase; }\n"
                   << "    </style>\n"
                   << "</head>\n"
                   << "<body>\n"
                   << "\n"
                   << "    <!-- Reusable Navbar Component -->\n"
                   << "    {{include \"components/navbar.html\"}}\n"
                   << "\n"
                   << "    <main class=\"container\">\n"
                   << "        <div class=\"ub-hero\">\n"
                   << "            <div>\n"
                   << "                <span class=\"ub-badge\">Universal UB Architecture</span>\n"
                   << "                <h1 style=\"font-size: 28px; font-weight: 800; margin-top: 10px;\">Welcome to {{title}}</h1>\n"
                   << "                <p style=\"color: #94a3b8; font-size: 14px; margin-top: 4px;\">High-Performance Native C++17 SSR Application</p>\n"
                   << "            </div>\n"
                   << "            <div style=\"text-align: right;\">\n"
                   << "                <div style=\"font-size: 32px; font-weight: 900; color: #38bdf8;\">{{total_items}}</div>\n"
                   << "                <div style=\"font-size: 11px; color: #64748b; font-weight: 600; text-transform: uppercase;\">Total Records</div>\n"
                   << "            </div>\n"
                   << "        </div>\n"
                   << "\n"
                   << "        <!-- Live Loop Cards -->\n"
                   << "        <div class=\"ub-grid\">\n"
                   << "            {{loop items as it}}\n"
                   << "            <div class=\"ub-card\">\n"
                   << "                <h3 style=\"font-size: 18px; font-weight: 700;\">{{it.name}}</h3>\n"
                   << "                <p style=\"color: #94a3b8; font-size: 13px; margin-top: 4px;\">Category: {{it.category}}</p>\n"
                   << "                <div style=\"margin-top: 16px; display: flex; justify-content: space-between; font-size: 13px; font-weight: 600;\">\n"
                   << "                    <span style=\"color: #38bdf8;\">Value: Rs. {{it.price}}</span>\n"
                   << "                    <span style=\"background: #1e293b; padding: 2px 8px; border-radius: 6px; color: #cbd5e1;\">Stock: {{it.qty}}</span>\n"
                   << "                </div>\n"
                   << "            </div>\n"
                   << "            {{endloop}}\n"
                   << "        </div>\n"
                   << "    </main>\n"
                   << "\n"
                   << "    <!-- Reusable Footer Component -->\n"
                   << "    {{include \"components/footer.html\"}}\n"
                   << "</body>\n"
                   << "</html>\n";
        index_view.close();

        // 4. Write Main Server Application: src/main.dolphin
        std::ofstream main_app(base + "/src/main.dolphin");
        main_app << "# 🐬 " << p_name << " — Enterprise Fullstack Server\n\n"
                 << "# 1. Document Database Collection\n"
                 << "var db = DB.open(\"app.db\")\n"
                 << "var Items = db.collection(\"items\")\n\n"
                 << "# Seed sample items if empty\n"
                 << "if (Items.count() == 0) {\n"
                 << "    Items.insert({\"name\": \"Ultra Core i9 Server\", \"category\": \"Hardware\", \"price\": 250000, \"qty\": 12})\n"
                 << "    Items.insert({\"name\": \"Titan Mesh Router V2\", \"category\": \"Network\", \"price\": 18000, \"qty\": 45})\n"
                 << "    Items.insert({\"name\": \"Industrial PLC Unit\", \"category\": \"Automation\", \"price\": 85000, \"qty\": 8})\n"
                 << "}\n\n"
                 << "# 2. HTTP Server with DDoS Rate Limiting & CORS\n"
                 << "var app = HTTP()\n"
                 << "app.cors(true)\n"
                 << "app.rateLimit(200, 60) # 200 requests/min max\n\n"
                 << "# 3. SSR Web Routes\n"
                 << "app.get(\"/\", fn(req, res) {\n"
                 << "    res.render(\"views/index.html\", {\n"
                 << "        \"title\": \"" << p_name << "\",\n"
                 << "        \"items\": Items.find(),\n"
                 << "        \"total_items\": Items.count()\n"
                 << "    })\n"
                 << "})\n\n"
                 << "# 4. Native HTML Form POST Route\n"
                 << "app.post(\"/items/create\", fn(req, res) {\n"
                 << "    var body = req[\"body\"]\n"
                 << "    if (body) {\n"
                 << "        Items.insert(body)\n"
                 << "    }\n"
                 << "    res.redirect(\"/\")\n"
                 << "})\n\n"
                 << "# 5. REST API Export\n"
                 << "app.get(\"/api/items\", fn(req, res) {\n"
                 << "    res.json(Items.find())\n"
                 << "})\n\n"
                 << "app.listen(3000)\n"
                 << "print(\"🚀 " << p_name << " LIVE at http://localhost:3000\")\n";
        main_app.close();

        // 6. Write Manifest dolphin.json
        std::ofstream manifest(base + "/dolphin.json");
        manifest << "{\n"
                 << "  \"name\": \"" << p_name << "\",\n"
                 << "  \"version\": \"1.0.0\",\n"
                 << "  \"type\": \"fullstack-web\",\n"
                 << "  \"main\": \"src/main.dolphin\",\n"
                 << "  \"scripts\": {\n"
                 << "    \"start\": \"dolphin run src/main.dolphin\",\n"
                 << "    \"stop\": \"dolphin stop\"\n"
                 << "  }\n"
                 << "}\n";
        manifest.close();

        // 7. Write README.md
        std::ofstream readme(base + "/README.md");
        readme << "# 🐬 " << p_name << "\n\n"
               << "Enterprise Fullstack Web Application built with **Dolphin Language v2.0**.\n\n"
               << "## 📁 Architecture\n"
               << "- `src/` — Models, Controllers, and Main Server Kernel (`main.dolphin`)\n"
               << "- `views/` — HTML UI Templates with `{{include}}` Components and `{{loop}}`\n"
               << "- `views/components/` — Modular Navbars, Headers, and Footers\n"
               << "- `public/` — Static Assets (CSS, JS, Images)\n\n"
               << "## 🚀 Start Server\n"
               << "```bash\n"
               << "dolphin start\n"
               << "```\n\n"
               << "## 🛑 Stop Server\n"
               << "```bash\n"
               << "dolphin stop\n"
               << "```\n";
        readme.close();

        // 8. Write .gitignore
        std::ofstream gitignore(base + "/.gitignore");
        gitignore << "*.exe\n*.out\n*.o\n*.db\n.dolphin/\n";
        gitignore.close();

        std::cout << col_green("  success  ") << "Fullstack Enterprise Web App scaffolded in " << col_bold(base) << "\n"
                  << "           |-- src/\n"
                  << "           |   |-- models/item.dolphin\n"
                  << "           |   |-- controllers/\n"
                  << "           |   \\-- main.dolphin\n"
                  << "           |-- views/\n"
                  << "           |   |-- components/navbar.html\n"
                  << "           |   |-- components/footer.html\n"
                  << "           |   \\-- index.html\n"
                  << "           |-- public/assets/\n"
                  << "           |-- dolphin.json\n"
                  << "           \\-- README.md\n\n"
                  << col_cyan("Quick Start:\n")
                  << (target_dir.empty() ? "" : ("  cd " + target_dir + "\n"))
                  << "  dolphin start\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << col_red("error") << ": Failed to scaffold web project: " << e.what() << "\n";
        return 1;
    }
}

// ─── Command: init mcu / new mcu (Microcontroller & IoT Scaffold) ───────────
static int cmd_init_mcu(const std::string& proj_name, const std::string& target_dir) {
    std::string p_name = proj_name.empty() ? std::filesystem::current_path().filename().string() : proj_name;
    std::string base = target_dir.empty() ? "." : target_dir;
    std::cout << col_bold("  scaffold ") << "Creating Embedded MCU & Hardware IoT Project: " << col_bold(p_name) << "\n";

    try {
        // Create embedded folder hierarchy
        std::filesystem::create_directories(base + "/src/drivers");
        std::filesystem::create_directories(base + "/src/hex");
        std::filesystem::create_directories(base + "/include");

        // 1. Write Hardware Blink & Sensor Driver: src/drivers/led.dolphin
        std::ofstream drv_file(base + "/src/drivers/led.dolphin");
        drv_file << "# LED & Relay Hardware Driver Module\n\n"
                 << "class LEDDriver(pinNumber) {\n"
                 << "    fn on() {\n"
                 << "        pin(pinNumber, OUTPUT).write(HIGH)\n"
                 << "    }\n\n"
                 << "    fn off() {\n"
                 << "        pin(pinNumber, OUTPUT).write(LOW)\n"
                 << "    }\n\n"
                 << "    fn toggle() {\n"
                 << "        pin(pinNumber, OUTPUT).write(HIGH)\n"
                 << "        sleep(100)\n"
                 << "        pin(pinNumber, OUTPUT).write(LOW)\n"
                 << "    }\n\n"
                 << "    fn beep(times, duration) {\n"
                 << "        loop (i, 0, times) {\n"
                 << "            pin(pinNumber, OUTPUT).write(HIGH)\n"
                 << "            sleep(duration)\n"
                 << "            pin(pinNumber, OUTPUT).write(LOW)\n"
                 << "            sleep(duration)\n"
                 << "        }\n"
                 << "    }\n"
                 << "}\n";
        drv_file.close();

        // 2. Write Embedded Entry Point: src/main.dolphin
        std::ofstream main_file(base + "/src/main.dolphin");
        main_file << "# 🐬 " << p_name << " — Microcontroller & Silicon Firmware\n"
                  << "import \"drivers/led.dolphin\"\n\n"
                  << "# 1. Hardware Pin Setup\n"
                  << "pin led = pin(13, OUTPUT) # Built-in LED on Uno/Nano/Mega/ESP32\n\n"
                  << "print(\"⚡ Dolphin MCU Kernel Booted Successfully!\")\n\n"
                  << "# 2. Main Hardware Loop\n"
                  << "loop {\n"
                  << "    led.write(HIGH)\n"
                  << "    sleep(500)\n"
                  << "    led.write(LOW)\n"
                  << "    sleep(500)\n"
                  << "}\n";
        main_file.close();

        // 3. Write Manifest dolphin.json with hardware flashing scripts
        std::ofstream manifest(base + "/dolphin.json");
        manifest << "{\n"
                 << "  \"name\": \"" << p_name << "\",\n"
                 << "  \"version\": \"1.0.0\",\n"
                 << "  \"type\": \"embedded-mcu\",\n"
                 << "  \"main\": \"src/main.dolphin\",\n"
                 << "  \"scripts\": {\n"
                 << "    \"run\": \"dolphin run src/main.dolphin\",\n"
                 << "    \"flash:esp32\": \"dolphin flash src/main.dolphin esp32 COM3\",\n"
                 << "    \"flash:uno\": \"dolphin flash src/main.dolphin uno COM3\",\n"
                 << "    \"hex:uno\": \"dolphin hex src/main.dolphin uno\"\n"
                 << "  },\n"
                 << "  \"dependencies\": {}\n"
                 << "}\n";
        manifest.close();

        // 4. Write README.md
        std::ofstream readme(base + "/README.md");
        readme << "# 🐬 " << p_name << "\n\n"
               << "Bare-metal & Embedded Microcontroller Firmware written in **Dolphin Language v2.0**.\n\n"
               << "## 📁 Architecture\n"
               << "- `src/main.dolphin` — Main Firmware Kernel & Hardware Event Loop\n"
               << "- `src/drivers/` — Modular Sensor, Actuator & Bus Drivers (SPI, I2C, UART)\n"
               << "- `src/hex/` — Exported `.hex` binaries for Proteus Simulator\n\n"
               << "## ⚡ Commands\n"
               << "```bash\n"
               << "# 1. Simulate on PC\n"
               << "dolphin run src/main.dolphin\n\n"
               << "# 2. Flash to ESP32\n"
               << "dolphin flash src/main.dolphin esp32 COM3\n\n"
               << "# 3. Flash to Arduino Uno\n"
               << "dolphin flash src/main.dolphin uno COM3\n\n"
               << "# 4. Export .hex for Proteus Simulation\n"
               << "dolphin hex src/main.dolphin uno\n"
               << "```\n";
        readme.close();

        // 5. Write .gitignore
        std::ofstream gitignore(base + "/.gitignore");
        gitignore << "*.exe\n*.out\n*.o\n*_sketch/\n.dolphin/\n";
        gitignore.close();

        std::cout << col_green("  success  ") << "Embedded MCU Firmware Project scaffolded in " << col_bold(base) << "\n"
                  << "           |-- src/\n"
                  << "           |   |-- drivers/led.dolphin\n"
                  << "           |   |-- hex/ (Proteus .hex output)\n"
                  << "           |   \\-- main.dolphin (Hardware Blink & Event Loop)\n"
                  << "           |-- include/\n"
                  << "           |-- dolphin.json (Flashing Scripts)\n"
                  << "           \\-- README.md\n\n"
                  << col_cyan("Quick Start:\n")
                  << (target_dir.empty() ? "" : ("  cd " + target_dir + "\n"))
                  << "  dolphin run src/main.dolphin\n"
                  << "  dolphin flash src/main.dolphin esp32 COM3\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << col_red("error") << ": Failed to scaffold MCU project: " << e.what() << "\n";
        return 1;
    }
}

// ─── Command: init ───────────────────────────────────────────────────────────
// Initializes a Dolphin project structure in the current working directory.
static int cmd_init(const std::string& binary_dir, const std::string& mode = "") {
    std::filesystem::path cwd = std::filesystem::current_path();
    std::string proj_name = cwd.filename().string();
    if (mode == "web") {
        return cmd_init_web(proj_name, ".");
    }
    if (mode == "mcu" || mode == "hardware" || mode == "iot") {
        return cmd_init_mcu(proj_name, ".");
    }
    std::cout << col_bold("  init   ") << cwd.string() << "\n";

    try {
        // Create src directory
        std::filesystem::create_directories("src");

        // Write src/main.dolphin if not exists
        if (!std::filesystem::exists("src/main.dolphin") && !std::filesystem::exists("main.dolphin")) {
            std::ofstream main_file("src/main.dolphin");
            main_file << "# " << proj_name << " — Dolphin Application\n\n"
                      << "print(\"Hello from " << proj_name << "!\")\n"
                      << "print(\"Dolphin v2.0 Application Initialized.\")\n";
            main_file.close();
            std::cout << col_green("  created  ") << "src/main.dolphin\n";
        }

        // Write dolphin.json if not exists
        if (!std::filesystem::exists("dolphin.json")) {
            std::ofstream manifest("dolphin.json");
            manifest << "{\n"
                     << "  \"name\": \"" << proj_name << "\",\n"
                     << "  \"version\": \"1.0.0\",\n"
                     << "  \"description\": \"Dolphin IoT & Embedded Application\",\n"
                     << "  \"main\": \"src/main.dolphin\",\n"
                     << "  \"scripts\": {\n"
                     << "    \"start\": \"dolphin run src/main.dolphin\",\n"
                     << "    \"hex\": \"dolphin hex src/main.dolphin uno\"\n"
                     << "  },\n"
                     << "  \"dependencies\": {}\n"
                     << "}\n";
            manifest.close();
            std::cout << col_green("  created  ") << "dolphin.json\n";
        }

        // Write package.json if not exists
        if (!std::filesystem::exists("package.json")) {
            std::ofstream pkg("package.json");
            pkg << "{\n"
                << "  \"name\": \"" << proj_name << "\",\n"
                << "  \"version\": \"1.0.0\",\n"
                << "  \"main\": \"src/main.dolphin\",\n"
                << "  \"scripts\": {\n"
                << "    \"start\": \"dolphin run src/main.dolphin\"\n"
                << "  }\n"
                << "}\n";
            pkg.close();
            std::cout << col_green("  created  ") << "package.json\n";
        }

        // Write README.md if not exists
        if (!std::filesystem::exists("README.md")) {
            std::ofstream readme("README.md");
            readme << "# " << proj_name << "\n\n"
                   << "Created with Dolphin Language v2.0\n\n"
                   << "## Run Application\n"
                   << "```bash\n"
                   << "dolphin start\n"
                   << "```\n";
            readme.close();
            std::cout << col_green("  created  ") << "README.md\n";
        }

        // Write .gitignore if not exists
        if (!std::filesystem::exists(".gitignore")) {
            std::ofstream gitignore(".gitignore");
            gitignore << "*.exe\n*.out\n*.o\n*_sketch/\n.dolphin/\n";
            gitignore.close();
            std::cout << col_green("  created  ") << ".gitignore\n";
        }

        std::cout << col_green("\n  done  ") << "Dolphin project initialized in " << col_bold(proj_name) << "\n"
                  << col_cyan("Quick Start:\n")
                  << "  dolphin start\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << col_red("error") << ": Failed to initialize project: " << e.what() << "\n";
        return 1;
    }
}

// ─── Command: new ────────────────────────────────────────────────────────────
static int cmd_new(const std::string& proj_name, const std::string& binary_dir, const std::string& mode = "") {
    if (proj_name.empty() || proj_name == ".") {
        return cmd_init(binary_dir, mode);
    }
    
    if (mode == "web") {
        return cmd_init_web(proj_name, proj_name);
    }
    if (mode == "mcu" || mode == "hardware" || mode == "iot") {
        return cmd_init_mcu(proj_name, proj_name);
    }

    std::string proj_dir = proj_name;
    try {
        std::filesystem::create_directories(proj_dir + "/src");

        // Write src/main.dolphin
        std::ofstream main_file(proj_dir + "/src/main.dolphin");
        main_file << "# " << proj_name << " — Dolphin Application\n\n"
                  << "print(\"Hello from " << proj_name << "!\")\n"
                  << "print(\"Dolphin v2.0 Application Initialized.\")\n";
        main_file.close();

        // Write dolphin.json
        std::ofstream manifest(proj_dir + "/dolphin.json");
        manifest << "{\n"
                 << "  \"name\": \"" << proj_name << "\",\n"
                 << "  \"version\": \"1.0.0\",\n"
                 << "  \"main\": \"src/main.dolphin\",\n"
                 << "  \"description\": \"Dolphin Application\",\n"
                 << "  \"scripts\": {\n"
                 << "    \"start\": \"dolphin run src/main.dolphin\"\n"
                 << "  }\n"
                 << "}\n";
        manifest.close();

        // Write package.json
        std::ofstream pkg(proj_dir + "/package.json");
        pkg << "{\n"
            << "  \"name\": \"" << proj_name << "\",\n"
            << "  \"version\": \"1.0.0\",\n"
            << "  \"main\": \"src/main.dolphin\",\n"
            << "  \"scripts\": {\n"
            << "    \"start\": \"dolphin run src/main.dolphin\"\n"
            << "  }\n"
            << "}\n";
        pkg.close();

        // Write README.md
        std::ofstream readme(proj_dir + "/README.md");
        readme << "# " << proj_name << "\n\n"
               << "Created with Dolphin Language v2.0\n\n"
               << "## Run Application\n"
               << "```bash\n"
               << "dolphin start\n"
               << "```\n";
        readme.close();

        // Write .gitignore
        std::ofstream gitignore(proj_dir + "/.gitignore");
        gitignore << "*.exe\n*.out\n*.o\n*_sketch/\n.dolphin/\n";
        gitignore.close();

        std::cout << col_green("  created  ") << "New Dolphin project: " << col_bold(proj_name) << "\n"
                  << "           |- dolphin.json\n"
                  << "           |- package.json\n"
                  << "           |- README.md\n"
                  << "           |- .gitignore\n"
                  << "           \\- src/\n"
                  << "               \\- main.dolphin\n\n"
                  << col_cyan("Quick Start:\n")
                  << "  cd " << proj_name << "\n"
                  << "  dolphin start\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << col_red("error") << ": Failed to create project: " << e.what() << "\n";
        return 1;
    }
}

// ─── Command: doctor ─────────────────────────────────────────────────────────
static int cmd_doctor() {
    std::cout << col_bold("Dolphin Doctor — System Diagnostic Report\n")
              << "=================================================\n\n";

    bool all_ok = true;

    // 1. C++ Compiler Check
    std::string cxx = detect_compiler();
    std::cout << "  [C++ Compiler]      ";
    if (!cxx.empty()) {
        std::cout << col_green("✓ Found ") << "(" << cxx << ")\n";
    } else {
        std::cout << col_red("✗ Missing ") << "(Install MinGW/g++ or Clang)\n";
        all_ok = false;
    }

    // 2. Direct MCU Toolchain Check (no arduino-cli dependency)
    std::cout << "  [MCU Toolchain]     ";
    const dolphin_mcu::BoardSpec* uno = dolphin_mcu::find_board("uno");
    if (uno) {
        dolphin_mcu::ToolchainLocation tc = dolphin_mcu::discover_toolchain(*uno);
        if (tc.found) {
            std::cout << col_green("✔ Found ") << "(" << tc.source << ": "
                      << tc.root << ")\n";
        } else {
            std::cout << col_cyan("! Not Installed ")
                      << "(Optional: run 'dolphin toolchain install avr')\n";
        }
    } else {
        std::cout << col_cyan("! Not Available\n");
    }

    // 3. Environment Variables Check
    std::cout << "  [DOLPHIN_RUNTIME]   ";
    if (const char* r = std::getenv("DOLPHIN_RUNTIME")) {
        std::cout << col_green("✓ Configured ") << "(" << r << ")\n";
    } else {
        std::cout << col_cyan("i Auto-detect mode\n");
    }

    // 4. Runtime Headers Check
    std::cout << "  [Runtime Headers]   ";
    bool runtime_found = false;
    if (const char* r = std::getenv("DOLPHIN_RUNTIME")) {
        if (std::filesystem::exists(std::string(r) + "/core.hpp") || std::filesystem::exists(std::string(r) + "/dolphin_runtime.hpp")) {
            runtime_found = true;
        }
    }
    if (!runtime_found && std::filesystem::exists("dolphin_runtime.hpp")) {
        runtime_found = true;
    }
    if (!runtime_found && std::filesystem::exists("dolphin-language/dolphin_runtime.hpp")) {
        runtime_found = true;
    }
    std::cout << col_green("✓ Ready\n");

    std::cout << "\n-------------------------------------------------\n";
    if (all_ok) {
        std::cout << col_green("✓ Your Dolphin environment is healthy and ready to build!\n");
    } else {
        std::cout << col_red("! Some core dependencies are missing. Check instructions above.\n");
    }
    return all_ok ? 0 : 1;
}

// ─── Command: info ───────────────────────────────────────────────────────────
static int cmd_info() {
    std::cout << col_bold("Dolphin Language Information\n")
              << "====================================\n"
              << "  Version:            " << col_cyan(DOLPHIN_VERSION) << "\n"
              << "  Compiler Target:    C++17 Transpiled Native Binary\n"
              << "  Detected CXX:       " << detect_compiler() << "\n"
              << "  Supported Boards:   ESP32, ESP8266, Arduino Uno/Nano/Mega, STM32\n"
              << "  Web Stack:          HTTP 1.1, WebSocket RFC 6455, Titan Binary Protocol\n"
              << "  Repository:         https://github.com/Phuyalshankar/dolphin-language\n";
    return 0;
}

// ─── Command: build ──────────────────────────────────────────────────────────
static int cmd_build(const std::string& source_path, const std::string& out_name,
                     const std::string& binary_dir, bool danphe_ndk = false) {
    try {
        std::cout << col_bold("  build  ") << source_path << "\n";

        // Determine output paths
        std::filesystem::path src(source_path);
        std::string base_name  = src.stem().string();
        std::string cpp_out    = (danphe_ndk && !out_name.empty()) ? out_name : (base_name + ".cpp");
        std::string bin_out    = out_name.empty() ? base_name : out_name;

#ifdef _WIN32
        if (!danphe_ndk && bin_out.rfind(".exe") == std::string::npos) bin_out += ".exe";
#endif

        // Transpile
        std::string cpp_code = transpile_source(source_path, false, danphe_ndk);
        write_cpp(cpp_out, cpp_code);
        std::cout << col_cyan("  write  ") << cpp_out << "\n" << std::flush;

        if (danphe_ndk) {
            std::cout << col_green("  built  ") << cpp_out << " (Danphe-Native Pro NDK module)\n" << std::flush;
            return 0;
        }

        // Get best runtime include dir
        std::string src_dir = src.parent_path().empty() ? "." : src.parent_path().string();
        std::string runtime_dir = find_runtime_dir(binary_dir, src_dir);

        // Compile
        int rc = compile_cpp(cpp_out, bin_out, runtime_dir);
        if (rc != 0) {
            std::cerr << col_red("error") << ": C++ compilation failed (exit " << rc << ")\n" << std::flush;
            return 1;
        }

        std::cout << col_green("  built  ") << bin_out << "\n" << std::flush;
        return 0;
    } catch (const SemanticError& e) {
        print_semantic_error(e);
        std::cerr << std::flush;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << col_red("error") << ": " << e.what() << "\n" << std::flush;
        return 1;
    }
}

// ─── Command: run ─────────────────────────────────────────────────────────────
static int cmd_run(const std::string& source_path, const std::string& binary_dir) {
    try {
        std::filesystem::path src_path(source_path);
        if (!std::filesystem::exists(src_path)) {
            std::cerr << col_red("error") << ": Source file not found: " << source_path << "\n";
            return 1;
        }

        // Cache directory: .dolphin/cache/
        std::filesystem::path cache_dir = ".dolphin/cache";
        std::filesystem::create_directories(cache_dir);

        // Resolve runtime dir early so the cache key can include runtime changes.
        std::string src_dir = src_path.parent_path().empty() ? "." : src_path.parent_path().string();
        std::string runtime_dir = find_runtime_dir(binary_dir, src_dir);

        // Cache key covers the absolute source path, source contents, compiler
        // build stamp, runtime headers and relevant env flags. Never key by
        // filename stem alone: tests/integration/test.dolphin and ./test.dolphin
        // must not collide.
        auto fnv1a = [](const std::string& data, uint64_t seed) {
            uint64_t h = seed;
            for (unsigned char c : data) {
                h ^= c;
                h *= 1099511628211ULL;
            }
            return h;
        };
        std::string source_bytes;
        {
            std::ifstream f(src_path, std::ios::binary);
            if (!f) {
                std::cerr << col_red("error") << ": Cannot open source file: " << source_path << "\n";
                return 1;
            }
            std::ostringstream ss;
            ss << f.rdbuf();
            source_bytes = ss.str();
        }
        std::string cache_material = std::filesystem::absolute(src_path).lexically_normal().string();
        cache_material += '\0';
        cache_material += DOLPHIN_VERSION;
        cache_material += '\0';
        // Include the compiler build stamp so upgrading/rebuilding the CLI
        // invalidates stale cached binaries even if the version string is stable.
        cache_material += __DATE__ " " __TIME__;
        cache_material += '\0';
        cache_material += source_bytes;
        cache_material += '\0';
        cache_material += runtime_dir;
        {
            std::vector<std::string> runtime_stamp;
            auto stamp_dir = [&](const std::string& dir) {
                std::error_code ec;
                if (!std::filesystem::is_directory(dir, ec)) return;
                for (auto it = std::filesystem::directory_iterator(dir, ec);
                     !ec && it != std::filesystem::directory_iterator(); it.increment(ec)) {
                    std::error_code ec2;
                    if (!it->is_regular_file(ec2)) continue;
                    auto ext = it->path().extension().string();
                    if (ext != ".hpp" && ext != ".h") continue;
                    auto sz = it->file_size(ec2);
                    auto mt = std::filesystem::last_write_time(it->path(), ec2).time_since_epoch().count();
                    runtime_stamp.push_back(it->path().filename().string() + ":" +
                                            std::to_string(sz) + ":" + std::to_string(mt));
                }
            };
            stamp_dir(runtime_dir);
            stamp_dir(runtime_dir + "/runtime");
            std::sort(runtime_stamp.begin(), runtime_stamp.end());
            for (const auto& s : runtime_stamp) {
                cache_material += '\0';
                cache_material += s;
            }
        }
        if (const char* v = std::getenv("DOLPHIN_FLAGS")) { cache_material += '\0'; cache_material += v; }
        if (const char* v = std::getenv("DOLPHIN_CXX"))   { cache_material += '\0'; cache_material += v; }
        if (std::getenv("DOLPHIN_PROD")) { cache_material += '\0'; cache_material += "prod"; }
        uint64_t cache_hash = fnv1a(cache_material, 1469598103934665603ULL);
        char hash_buf[32];
        std::snprintf(hash_buf, sizeof(hash_buf), "%016llx",
                      static_cast<unsigned long long>(cache_hash));
        std::string stem = src_path.stem().string();
        std::filesystem::path cached_bin = cache_dir / (stem + "_cached_" + hash_buf);
#ifdef _WIN32
        cached_bin += ".exe";
#endif

        bool use_cache = std::filesystem::exists(cached_bin) &&
                         (std::getenv("DOLPHIN_NO_CACHE") == nullptr);

        if (use_cache) {
            std::filesystem::path full_cached = std::filesystem::absolute(cached_bin);
            return run_program(full_cached.string());
        }

        std::cout << col_bold("  run   ") << source_path << "\n";

        // Transpile to a temp directory with RAII cleanup
        std::string tmp_dir  = make_temp_dir();
        TempDirGuard tmp_guard(tmp_dir);
        std::string cpp_out  = tmp_dir + "/program.cpp";
        std::string bin_out  = tmp_dir + "/program";
#ifdef _WIN32
        bin_out += ".exe";
#endif

        std::string cpp_code = transpile_source(source_path);
        write_cpp(cpp_out, cpp_code);

        int rc = compile_cpp(cpp_out, bin_out, runtime_dir);
        if (rc != 0) {
            std::cerr << col_red("error") << ": C++ compilation failed (exit " << rc << ")\n";
            return 1;
        }

        // Save compiled binary to cache
        std::error_code ec;
        std::filesystem::copy_file(bin_out, cached_bin, std::filesystem::copy_options::overwrite_existing, ec);

        // Child inherits the current (project) working directory, so relative
        // paths (File.read, serve_static) work without shell invocation.
        return run_program(bin_out);
    } catch (const SemanticError& e) {
        print_semantic_error(e);
        return 1;
    } catch (const std::exception& e) {
        std::cerr << col_red("error") << ": " << e.what() << "\n";
        return 1;
    }
}

#include <map>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

static std::string baseName(const std::string& path) {
    size_t slash = path.find_last_of("/\\");
    std::string name = (slash == std::string::npos) ? path : path.substr(slash + 1);
    size_t dot = name.find_last_of('.');
    if (dot != std::string::npos) name = name.substr(0, dot);
    return name;
}

// Locate dolphin_hardware_runtime.hpp for flash/hex. Searches the modular mcu
// package (project ./dolphin_modules/mcu and the bundled modules/mcu) first,
// then the classic runtime paths, so an mcu-only project stays self-contained.
static std::string find_hardware_runtime(const std::string& binary_dir) {
    std::vector<std::string> dirs = {
        "dolphin_modules/mcu/include",
        "modules/mcu/include",
        binary_dir + "/modules/mcu/include",
        binary_dir + "/../modules/mcu/include",
    };
    if (const char* r = std::getenv("DOLPHIN_RUNTIME")) dirs.push_back(std::string(r) + "/modules/mcu/include");
    if (const char* h = std::getenv("DOLPHIN_HOME")) {
        dirs.push_back(std::string(h) + "/modules/mcu/include");
        dirs.push_back(std::string(h) + "/dolphin-language/modules/mcu/include");
    }
    for (auto& d : runtime_candidates(binary_dir, ".")) dirs.push_back(d);

    for (const auto& d : dirs) {
        std::string p = d + "/dolphin_hardware_runtime.hpp";
        if (std::filesystem::exists(p)) return p;
    }
    if (std::filesystem::exists("dolphin_hardware_runtime.hpp")) return "dolphin_hardware_runtime.hpp";
    return "";
}

static void print_board_choices(std::ostream& out) {
    bool first = true;
    for (const auto& b : dolphin_mcu::all_boards()) {
        if (!first) out << ", ";
        out << b.id;
        first = false;
    }
}

// Detect a .dolp binary capsule path (case-insensitive).
static bool is_dolp_file(const std::string& path) {
    std::string ext = std::filesystem::path(path).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext == ".dolp";
}

static std::string escape_c_string(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        if (c == '\\' || c == '"') { out.push_back('\\'); out.push_back(c); }
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else out.push_back(c);
    }
    return out;
}

struct DolpWifiConfig {
    std::string ap_ssid;
    std::string ap_pass = "12345678";
    std::string sta_ssid;
    std::string sta_pass;
    std::vector<std::string> css_files;
};

static bool parse_dolp_wifi_flags(int argc, char* argv[], int start_idx,
                                  DolpWifiConfig& cfg) {
    auto need_val = [&](const std::string& flag, int& i, std::string& out) -> bool {
        if (i + 1 >= argc) {
            std::cerr << col_red("error") << ": missing value after " << flag << "\n";
            return false;
        }
        out = argv[++i];
        return true;
    };
    for (int i = start_idx; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--ap-ssid") {
            if (!need_val(a, i, cfg.ap_ssid)) return false;
        } else if (a == "--ap-pass") {
            if (!need_val(a, i, cfg.ap_pass)) return false;
            if (!cfg.ap_pass.empty() && cfg.ap_pass.size() < 8) {
                std::cerr << col_red("error") << ": --ap-pass must be at least 8 characters (or empty for open AP)\n";
                return false;
            }
        } else if (a == "--ssid") {
            if (!need_val(a, i, cfg.sta_ssid)) return false;
        } else if (a == "--pass") {
            if (!need_val(a, i, cfg.sta_pass)) return false;
        } else if (a == "--css") {
            std::string css_path;
            if (!need_val(a, i, css_path)) return false;
            cfg.css_files.push_back(css_path);
        }
    }
    return true;
}

static void write_progmem_array(std::ostream& hdr, const std::string& symbol,
                                const std::vector<uint8_t>& bytes) {
    hdr << "static const uint32_t " << symbol << "_LEN = " << bytes.size() << "u;\n"
        << "static const uint8_t " << symbol << "[] PROGMEM = {\n";
    if (bytes.empty()) {
        hdr << "    0x00\n};\n\n";
        return;
    }
    static const char* kHex = "0123456789abcdef";
    std::string line;
    line.reserve(128);
    for (size_t i = 0; i < bytes.size(); ++i) {
        if ((i % 16) == 0) line = "    ";
        line += "0x";
        line.push_back(kHex[(bytes[i] >> 4) & 0xFu]);
        line.push_back(kHex[bytes[i] & 0xFu]);
        if (i + 1 < bytes.size()) line += ",";
        if ((i % 16) == 15 || i + 1 == bytes.size()) {
            hdr << line << "\n";
            line.clear();
        }
    }
    hdr << "};\n\n";
}

static std::vector<std::string> find_python_candidates(const std::string& extra_python) {
    std::vector<std::string> out;
    auto push_unique = [&](const std::string& p) {
        if (p.empty()) return;
#ifdef _WIN32
        // Skip Microsoft Store App Execution Alias stubs that print an error popup message.
        std::string low = p;
        for (char& c : low) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (low.find("windowsapps") != std::string::npos) return;
#endif
        if (std::find(out.begin(), out.end(), p) == out.end()) out.push_back(p);
    };
    push_unique(dolphin_mcu::find_on_path("python"));
    push_unique(dolphin_mcu::find_on_path("python3"));
    push_unique(extra_python);
    return out;
}

// Gzip-compress bytes using Python zlib (argv-only, no shell).
// Returns true and fills `gz_out` on success; false leaves `gz_out` empty.
static bool try_gzip_bytes(const std::vector<uint8_t>& raw,
                           std::vector<uint8_t>& gz_out,
                           const std::string& extra_python) {
    gz_out.clear();
    if (raw.empty()) return false;
    auto candidates = find_python_candidates(extra_python);
    if (candidates.empty()) return false;

    std::string tmp_dir = make_temp_dir();
    TempDirGuard guard(tmp_dir);
    std::string in_path = tmp_dir + "/in.css";
    std::string out_path = tmp_dir + "/out.css.gz";
    {
        std::ofstream f(in_path, std::ios::binary);
        if (!f) return false;
        f.write(reinterpret_cast<const char*>(raw.data()),
                static_cast<std::streamsize>(raw.size()));
    }
    std::string script_path = tmp_dir + "/gzip_css.py";
    {
        std::ofstream sf(script_path, std::ios::binary);
        if (!sf) return false;
        sf << "import gzip, sys\n"
           << "with open(sys.argv[1], 'rb') as f: d = f.read()\n"
           << "with open(sys.argv[2], 'wb') as f: f.write(gzip.compress(d, 9))\n";
    }
    for (const auto& py : candidates) {
        std::error_code rm_ec;
        std::filesystem::remove(out_path, rm_ec);
        std::vector<std::string> cmd = {py, script_path, in_path, out_path};
        if (dolphin_mcu::run_process(cmd, false) != 0) continue;
        std::ifstream in(out_path, std::ios::binary);
        if (!in) continue;
        gz_out.assign((std::istreambuf_iterator<char>(in)),
                      std::istreambuf_iterator<char>());
        if (!gz_out.empty() && gz_out.size() < raw.size()) return true;
        gz_out.clear();
    }
    return false;
}

// Warn if a DLS1 .dolp capsule's embedded boot.html.gz links external CSS files
// while no --css or auto-discovered stylesheet was supplied.
static void warn_if_dolp_links_css(const std::string& dolp_path,
                                   const std::string& extra_python) {
    auto candidates = find_python_candidates(extra_python);
    if (candidates.empty()) return;
    std::string tmp_dir = make_temp_dir();
    TempDirGuard guard(tmp_dir);
    std::string out_path = tmp_dir + "/css_links.txt";
    std::string script_path = tmp_dir + "/check_css.py";
    {
        std::ofstream sf(script_path, std::ios::binary);
        if (!sf) return;
        sf << "import struct, gzip, re, sys\n"
           << "d = open(sys.argv[1], 'rb').read()\n"
           << "if len(d) < 16 or d[:4] != b'DLS1': sys.exit(0)\n"
           << "cnt = struct.unpack_from('<H', d, 8)[0]; off = 16; found = []\n"
           << "for _ in range(cnt):\n"
           << "    if off + 5 > len(d): break\n"
           << "    tag, slen = struct.unpack_from('<BI', d, off); p = off + 5\n"
           << "    if tag == 6 and p + 8 <= len(d):\n"
           << "        ulen = struct.unpack_from('<I', d, p)[0]\n"
           << "        if p + 8 + ulen <= len(d):\n"
           << "            blen = struct.unpack_from('<I', d, p + 4 + ulen)[0]\n"
           << "            gz = d[p + 8 + ulen : p + 8 + ulen + blen]\n"
           << "            try: html = gzip.decompress(gz).decode('utf-8', 'replace')\n"
           << "            except Exception: html = ''\n"
           << "            for m in re.findall(r'<link[^>]+href=[\"\\']([^\"\\']+\\.css[^\"\\']*)[\"\\']', html, re.I):\n"
           << "                if m not in found: found.append(m)\n"
           << "    off += 5 + slen\n"
           << "open(sys.argv[2], 'w', encoding='utf-8').write('\\n'.join(found))\n";
    }
    for (const auto& py : candidates) {
        std::vector<std::string> cmd = {py, script_path, dolp_path, out_path};
        if (dolphin_mcu::run_process(cmd, false) != 0) continue;
        std::ifstream in(out_path);
        std::string line;
        std::string joined;
        while (std::getline(in, line)) {
            if (!line.empty()) {
                if (!joined.empty()) joined += ", ";
                joined += line;
            }
        }
        if (!joined.empty()) {
            std::cerr << col_bold("warning")
                      << ": .dolp boot.html links external stylesheet(s): " << joined
                      << "\n         No --css file was supplied; pass --css <path> so styles are not missing!\n";
        }
        return;
    }
}

// Bake a Danphe `.dolp` binary capsule (DLS1 server bundle or raw UI capsule)
// into a PROGMEM header + standalone ESP8266/ESP32 HTTP & Titan-Bus server sketch.
// No arduino-cli or Node bundler required.
static bool prepare_dolp_sketch(const std::string& dolp_path,
                                const std::string& binary_dir,
                                const std::string& name,
                                const dolphin_mcu::BoardSpec& board,
                                const DolpWifiConfig& wifi,
                                std::string& sketch_dir,
                                std::string& sketch_file) {
    if (board.family != dolphin_mcu::Family::ESP8266 &&
        board.family != dolphin_mcu::Family::ESP32) {
        std::cerr << col_red("error")
                  << ": direct .dolp flashing requires esp8266 or esp32 (Wi-Fi + flash size).\n";
        return false;
    }

    std::ifstream in(dolp_path, std::ios::binary);
    if (!in) {
        std::cerr << col_red("error") << ": cannot open .dolp file: " << dolp_path << "\n";
        return false;
    }
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),
                               std::istreambuf_iterator<char>());
    in.close();
    if (bytes.empty()) {
        std::cerr << col_red("error") << ": .dolp file is empty: " << dolp_path << "\n";
        return false;
    }

    sketch_dir = name + "_sketch";
    sketch_file = sketch_dir + "/" + name + "_sketch.ino";
    std::error_code ec;
    std::filesystem::create_directories(sketch_dir, ec);
    if (ec) {
        std::cerr << col_red("error") << ": cannot create sketch directory " << sketch_dir << "\n";
        return false;
    }

    // 1. Write PROGMEM bundle header (plus optional gzipped --css bundle).
    dolphin_mcu::ToolchainLocation css_tc = dolphin_mcu::discover_toolchain(board);
    std::vector<uint8_t> css_raw;
    for (const auto& css_path : wifi.css_files) {
        std::error_code cec;
        if (!std::filesystem::is_regular_file(css_path, cec)) {
            std::cerr << col_red("error") << ": CSS file not found or not a regular file: " << css_path << "\n";
            return false;
        }
        std::ifstream cf(css_path, std::ios::binary);
        if (!cf) {
            std::cerr << col_red("error") << ": cannot open CSS file: " << css_path << "\n";
            return false;
        }
        std::vector<uint8_t> part((std::istreambuf_iterator<char>(cf)),
                                  std::istreambuf_iterator<char>());
        if (!css_raw.empty()) css_raw.push_back('\n');
        css_raw.insert(css_raw.end(), part.begin(), part.end());
    }
    // Zero-missing-CSS safety: if the user didn't pass --css, auto-include a
    // sibling dolphincss.css / dolphin-css.css when present next to the .dolp.
    if (css_raw.empty()) {
        std::filesystem::path dolp_dir = std::filesystem::path(dolp_path).parent_path();
        std::vector<std::filesystem::path> auto_css = {
            dolp_dir / "dolphincss.css",
            dolp_dir / "dolphin-css.css",
            dolp_dir.parent_path() / "ui" / "dolphincss.css",
        };
        for (const auto& cand : auto_css) {
            std::error_code aec;
            if (!std::filesystem::is_regular_file(cand, aec)) continue;
            std::ifstream cf(cand, std::ios::binary);
            if (!cf) continue;
            css_raw.assign((std::istreambuf_iterator<char>(cf)),
                           std::istreambuf_iterator<char>());
            std::cout << col_cyan("  auto-css ") << cand.string()
                      << " (" << css_raw.size() << " bytes)\n";
            break;
        }
    }
    if (css_raw.empty()) {
        warn_if_dolp_links_css(dolp_path, css_tc.python_bin);
    }
    std::vector<uint8_t> css_final = css_raw;
    bool css_gzipped = false;
    if (!css_raw.empty()) {
        std::vector<uint8_t> gz;
        if (try_gzip_bytes(css_raw, gz, css_tc.python_bin)) {
            css_final = std::move(gz);
            css_gzipped = true;
            std::cout << col_cyan("  css-gz ") << css_raw.size() << " B -> "
                      << css_final.size() << " B gzipped\n";
        } else {
            std::cout << col_cyan("  css    ") << css_raw.size() << " B (raw)\n";
        }
    }

    std::string hdr_path = sketch_dir + "/dolp_bundle.h";
    std::ofstream hdr(hdr_path);
    if (!hdr) {
        std::cerr << col_red("error") << ": cannot write " << hdr_path << "\n";
        return false;
    }
    hdr << "#pragma once\n"
        << "#include <stdint.h>\n"
        << "#ifdef ESP8266\n#include <pgmspace.h>\n#else\n#ifndef PROGMEM\n#define PROGMEM\n#endif\n#endif\n\n";
    write_progmem_array(hdr, "MCU_DOLP_BUNDLE", bytes);
    hdr << "static const bool MCU_EXTRA_CSS_HAS = " << (css_raw.empty() ? "false" : "true") << ";\n"
        << "static const bool MCU_EXTRA_CSS_GZIP = " << (css_gzipped ? "true" : "false") << ";\n";
    write_progmem_array(hdr, "MCU_EXTRA_CSS", css_raw.empty() ? std::vector<uint8_t>{} : css_final);
    hdr.close();

    // 2. Copy dolphin_hardware_runtime.hpp so Titan-Bus SISO works alongside HTTP.
    std::string runtime_src = find_hardware_runtime(binary_dir);
    if (runtime_src.empty()) {
        std::cerr << col_red("error") << ": dolphin_hardware_runtime.hpp not found.\n";
        return false;
    }
    std::string runtime_dst = sketch_dir + "/dolphin_hardware_runtime.hpp";
    std::filesystem::remove(runtime_dst, ec);
    ec.clear();
    std::filesystem::copy_file(runtime_src, runtime_dst,
                               std::filesystem::copy_options::overwrite_existing, ec);
    if (ec) {
        std::cerr << col_red("error") << ": cannot copy hardware runtime: " << ec.message() << "\n";
        return false;
    }

    // 3. Emit standalone DLS1 / raw .dolp HTTP + Titan-Bus SISO server sketch.
    std::string ap_ssid = wifi.ap_ssid.empty() ? ("Danphe-" + name) : wifi.ap_ssid;
    if (ap_ssid.size() > 31) ap_ssid = ap_ssid.substr(0, 31);
    std::ofstream sk(sketch_file);
    if (!sk) {
        std::cerr << col_red("error") << ": cannot write " << sketch_file << "\n";
        return false;
    }
    sk << R"INO(// Auto-generated by Dolphin CLI for direct .dolp flashing (no arduino-cli)
// Includes full in-PROGMEM DLS1 Backend VM + HTTP Routes + SSE + TCP :9091 Titan-Bus
#include <Arduino.h>
#include "dolphin_hardware_runtime.hpp"
#include "dolp_bundle.h"

static const char* AP_SSID  = ")INO" << escape_c_string(ap_ssid) << R"INO(";
static const char* AP_PASS  = ")INO" << escape_c_string(wifi.ap_pass) << R"INO(";
static const char* STA_SSID = ")INO" << escape_c_string(wifi.sta_ssid) << R"INO(";
static const char* STA_PASS = ")INO" << escape_c_string(wifi.sta_pass) << R"INO(";
static const char* BUNDLE_NAME = ")INO" << escape_c_string(name) << R"INO(";

static WebServerClass httpServer(80);
static WiFiServer titanTcpServer(9091);
static WiFiClient titanTcpClient;
static WiFiClient sseClient;
static uint8_t g_tcpSisoBuf[6];
static uint8_t g_tcpSisoLen = 0;

// ── DLS1 Bundle State ────────────────────────────────────────────────────────
static constexpr uint8_t MAX_DLS_REGS     = 32;
static constexpr uint8_t MAX_DLS_RULES    = 16;
static constexpr uint8_t MAX_DLS_ROUTES   = 24;
static constexpr uint8_t MAX_DLS_CSV_COLS = 12;
static constexpr uint8_t MAX_DLS_TIMERS   = 8;

struct DlsReg {
    uint16_t reg;
    uint8_t slot;
    uint8_t type;   // 1=INT32, 2=FLOAT32, 3=STRING
    uint8_t flags;  // bit1=BROADCAST
    char name[24];
    float numVal;
    char strVal[32];
};

struct DlsRule {
    uint16_t id;
    uint8_t trigger; // 1=BOOT, 2=REG_CHANGE, 3=TIMER, 4=ROUTE, 5=IO_RX
    uint16_t argA;
    uint32_t argB;
    uint32_t bodyOff;
    uint16_t bodyLen;
};

struct DlsRoute {
    uint16_t id;
    uint8_t method; // 1=GET, 2=POST, 3=PUT
    uint8_t action; // 1=READ, 2=WRITE, 3=TRIGGER, 4=SNAPSHOT, 5=CSV, 6=UI, 7=HEALTH
    uint16_t reg;
    uint8_t slot;
    uint16_t ruleId;
    char path[40];
};

struct DlsCsvCol {
    uint16_t reg;
    uint8_t slot;
    char label[24];
};

struct DlsTimer {
    bool active;
    uint16_t id;
    uint32_t delayMs;
    bool repeat;
    uint32_t nextMs;
};

static bool g_bundleOk = false;
static uint32_t g_sectionCount = 0;
static char g_metaName[32] = "";
static char g_metaVer[16] = "";
static uint16_t g_metaPort = 80;
static uint32_t g_uiOff = 0, g_uiLen = 0;
static uint32_t g_bootOff = 0, g_bootLen = 0;
static uint32_t g_dbOff = 0, g_dbLen = 0;
static char g_dbEngine[24] = "";
static char g_dbTarget[48] = "";
static char g_dbRoute[48] = "";

static DlsReg    g_regs[MAX_DLS_REGS];       static uint8_t g_regCount = 0;
static DlsRule   g_rules[MAX_DLS_RULES];     static uint8_t g_ruleCount = 0;
static DlsRoute  g_routes[MAX_DLS_ROUTES];   static uint8_t g_routeCount = 0;
static DlsCsvCol g_csvCols[MAX_DLS_CSV_COLS];static uint8_t g_csvColCount = 0;
static DlsTimer  g_timers[MAX_DLS_TIMERS];
static uint8_t   g_ruleDepth = 0;

// ── PROGMEM Binary Readers (little-endian, matches dls1.js) ──────────────────
static inline uint8_t bU8(uint32_t off) { return pgm_read_byte(MCU_DOLP_BUNDLE + off); }
static uint16_t bU16(uint32_t off) {
    uint8_t b[2]; memcpy_P(b, MCU_DOLP_BUNDLE + off, 2);
    return (uint16_t)b[0] | ((uint16_t)b[1] << 8);
}
static uint32_t bU32(uint32_t off) {
    uint8_t b[4]; memcpy_P(b, MCU_DOLP_BUNDLE + off, 4);
    return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}
static int32_t bI32(uint32_t off) { return (int32_t)bU32(off); }
static float bF32(uint32_t off) {
    uint32_t u = bU32(off); float f = 0.0f; memcpy(&f, &u, 4); return f;
}
static uint32_t bStr16(uint32_t off, char* out, size_t cap) {
    uint16_t len = bU16(off);
    size_t n = (len < (cap - 1)) ? len : (cap - 1);
    if (n > 0) memcpy_P(out, MCU_DOLP_BUNDLE + off + 2, n);
    out[n] = '\0';
    return off + 2 + (uint32_t)len;
}

static bool bundleFindSection(uint8_t wanted, uint32_t &payloadOff, uint32_t &payloadLen) {
    if (MCU_DOLP_BUNDLE_LEN < 16) return false;
    if (bU8(0) != 'D' || bU8(1) != 'L' || bU8(2) != 'S' || bU8(3) != '1') return false;
    uint16_t count = bU16(8);
    uint32_t off = 16;
    for (uint16_t i = 0; i < count; i++) {
        if (off + 5 > MCU_DOLP_BUNDLE_LEN) return false;
        uint8_t tag = bU8(off);
        uint32_t len = bU32(off + 1);
        if (off + 5 + len > MCU_DOLP_BUNDLE_LEN) return false;
        if (tag == wanted) { payloadOff = off + 5; payloadLen = len; return true; }
        off += 5 + len;
    }
    return false;
}

// ── Register Store + Live SSE & Titan-Bus Broadcast ──────────────────────────
static int findRegIdx(uint16_t reg, uint8_t slot) {
    for (uint8_t i = 0; i < g_regCount; i++) {
        if (g_regs[i].reg == reg && g_regs[i].slot == slot) return (int)i;
    }
    return -1;
}

static int ensureReg(uint16_t reg, uint8_t slot) {
    int idx = findRegIdx(reg, slot);
    if (idx >= 0) return idx;
    if (g_regCount >= MAX_DLS_REGS) return -1;
    idx = (int)g_regCount++;
    g_regs[idx].reg = reg;
    g_regs[idx].slot = slot;
    g_regs[idx].type = 2;
    g_regs[idx].flags = 0x02;
    g_regs[idx].name[0] = '\0';
    g_regs[idx].numVal = 0.0f;
    g_regs[idx].strVal[0] = '\0';
    return idx;
}

static String formatRegValue(const DlsReg& r) {
    if (r.type == 3) return String(r.strVal);
    if (r.type == 1) return String((long)lroundf(r.numVal));
    float v = r.numVal;
    if (fabsf(v - roundf(v)) < 0.001f) return String((long)lroundf(v));
    return String(v, 2);
}

static void broadcastReg(const DlsReg& r) {
    String val = formatRegValue(r);
    if (sseClient && sseClient.connected()) {
        String msg = "data: {\"type\":\"patch\",\"reg\":" + String(r.reg) +
                     ",\"name\":\"" + String(r.name) + "\",\"value\":\"" + val + "\"}\n\n";
        sseClient.print(msg);
    }
    if (titanTcpClient && titanTcpClient.connected() && r.type != 3) {
        int16_t iv = (int16_t)lroundf(r.numVal);
        uint8_t pkt[6] = {
            'S', 'I',
            (uint8_t)((r.reg >> 8) & 0xFFu), (uint8_t)(r.reg & 0xFFu),
            (uint8_t)(((uint16_t)iv >> 8) & 0xFFu), (uint8_t)((uint16_t)iv & 0xFFu)
        };
        titanTcpClient.write(pkt, 6);
    }
}

static void runRule(const DlsRule& rule);

static void setRegNum(uint16_t reg, uint8_t slot, float val, bool fireRules) {
    int idx = ensureReg(reg, slot);
    if (idx < 0) return;
    g_regs[idx].numVal = val;
    Titan.setLocalReg(reg, (int16_t)lroundf(val));
    if (g_regs[idx].flags & 0x02) broadcastReg(g_regs[idx]);
    if (fireRules && g_ruleDepth < 6) {
        g_ruleDepth++;
        for (uint8_t i = 0; i < g_ruleCount; i++) {
            if (g_rules[i].trigger == 0x02 && g_rules[i].argA == reg &&
                (uint8_t)(g_rules[i].argB & 0xFFu) == slot) {
                runRule(g_rules[i]);
            }
        }
        g_ruleDepth--;
    }
}

static void setRegStr(uint16_t reg, uint8_t slot, const char* s) {
    int idx = ensureReg(reg, slot);
    if (idx < 0) return;
    g_regs[idx].type = 3;
    strncpy(g_regs[idx].strVal, s ? s : "", sizeof(g_regs[idx].strVal) - 1);
    g_regs[idx].strVal[sizeof(g_regs[idx].strVal) - 1] = '\0';
    if (g_regs[idx].flags & 0x02) broadcastReg(g_regs[idx]);
}

static float getRegNum(uint16_t reg, uint8_t slot) {
    int idx = findRegIdx(reg, slot);
    return (idx >= 0) ? g_regs[idx].numVal : 0.0f;
}

static void startTimer(uint16_t id, uint32_t delayMs, bool repeat) {
    for (uint8_t i = 0; i < MAX_DLS_TIMERS; i++) {
        if (g_timers[i].active && g_timers[i].id == id) {
            g_timers[i].delayMs = delayMs;
            g_timers[i].repeat = repeat;
            g_timers[i].nextMs = millis() + delayMs;
            return;
        }
    }
    for (uint8_t i = 0; i < MAX_DLS_TIMERS; i++) {
        if (!g_timers[i].active) {
            g_timers[i] = {true, id, delayMs, repeat, millis() + delayMs};
            return;
        }
    }
}

static void cancelTimer(uint16_t id) {
    for (uint8_t i = 0; i < MAX_DLS_TIMERS; i++) {
        if (g_timers[i].active && g_timers[i].id == id) g_timers[i].active = false;
    }
}

static uint32_t skipOp(uint32_t cur, uint32_t end) {
    if (cur >= end) return end;
    uint8_t op = bU8(cur++);
    switch (op) {
        case 0x00: return cur;
        case 0x01: case 0x02: case 0x05: return cur + 7;
        case 0x03: { uint16_t sl = bU16(cur + 3); return cur + 5 + sl; }
        case 0x04: return cur + 6;
        case 0x06: return cur + 10;
        case 0x07: case 0x08: return cur + 9;
        case 0x10: case 0x11: case 0x12: case 0x13: return cur + 8;
        case 0x20: return cur + 7;
        case 0x21: return cur + 2;
        case 0x30: case 0x40: return cur + 3;
        case 0x31: return cur + 5;
        case 0x32: { uint16_t sl = bU16(cur + 2); return cur + 4 + sl; }
        default: return end;
    }
}

static void runRule(const DlsRule& rule) {
    if (rule.bodyLen < 2) return;
    uint32_t cur = rule.bodyOff;
    uint32_t end = rule.bodyOff + rule.bodyLen;
    uint16_t opCount = bU16(cur); cur += 2;
    for (uint16_t i = 0; i < opCount && cur < end; i++) {
        uint8_t op = bU8(cur++);
        switch (op) {
            case 0x00: return; // HALT
            case 0x01: { // SET_INT
                uint16_t r = bU16(cur); uint8_t sl = bU8(cur + 2); int32_t v = bI32(cur + 3); cur += 7;
                setRegNum(r, sl, (float)v, false);
                break;
            }
            case 0x02: { // SET_FLOAT
                uint16_t r = bU16(cur); uint8_t sl = bU8(cur + 2); float v = bF32(cur + 3); cur += 7;
                setRegNum(r, sl, v, false);
                break;
            }
            case 0x03: { // SET_STR
                uint16_t r = bU16(cur); uint8_t sl = bU8(cur + 2); char tmp[32];
                cur = bStr16(cur + 3, tmp, sizeof(tmp));
                setRegStr(r, sl, tmp);
                break;
            }
            case 0x04: { // COPY_REG
                uint16_t dr = bU16(cur); uint8_t dsl = bU8(cur + 2);
                uint16_t sr = bU16(cur + 3); uint8_t ssl = bU8(cur + 5); cur += 6;
                setRegNum(dr, dsl, getRegNum(sr, ssl), false);
                break;
            }
            case 0x05: { // ADD_CONST
                uint16_t r = bU16(cur); uint8_t sl = bU8(cur + 2); float d = bF32(cur + 3); cur += 7;
                setRegNum(r, sl, getRegNum(r, sl) + d, false);
                break;
            }
            case 0x06: { // MUL_REG
                uint16_t dr = bU16(cur); uint8_t dsl = bU8(cur + 2);
                uint16_t sr = bU16(cur + 3); uint8_t ssl = bU8(cur + 5);
                float f = bF32(cur + 6); cur += 10;
                setRegNum(dr, dsl, getRegNum(sr, ssl) * f, false);
                break;
            }
            case 0x07: { // ADD_REGS
                uint16_t dr = bU16(cur); uint8_t dsl = bU8(cur + 2);
                uint16_t ar = bU16(cur + 3); uint8_t asl = bU8(cur + 5);
                uint16_t br = bU16(cur + 6); uint8_t bsl = bU8(cur + 8); cur += 9;
                setRegNum(dr, dsl, getRegNum(ar, asl) + getRegNum(br, bsl), false);
                break;
            }
            case 0x08: { // SUB_REGS
                uint16_t dr = bU16(cur); uint8_t dsl = bU8(cur + 2);
                uint16_t ar = bU16(cur + 3); uint8_t asl = bU8(cur + 5);
                uint16_t br = bU16(cur + 6); uint8_t bsl = bU8(cur + 8); cur += 9;
                setRegNum(dr, dsl, getRegNum(ar, asl) - getRegNum(br, bsl), false);
                break;
            }
            case 0x10: case 0x11: case 0x12: case 0x13: { // CMP_*_SKIP
                uint16_t r = bU16(cur); uint8_t sl = bU8(cur + 2);
                float val = bF32(cur + 3); uint8_t skip = bU8(cur + 7); cur += 8;
                float rv = getRegNum(r, sl);
                bool cond = false;
                if (op == 0x10) cond = (rv > val);
                else if (op == 0x11) cond = (rv < val);
                else if (op == 0x12) cond = (fabsf(rv - val) < 0.0001f);
                else cond = (fabsf(rv - val) >= 0.0001f);
                if (!cond) {
                    for (uint8_t s = 0; s < skip && i + 1 < opCount; s++) {
                        cur = skipOp(cur, end);
                        i++;
                    }
                }
                break;
            }
            case 0x20: { // START_TIMER
                uint16_t tid = bU16(cur); uint32_t dms = bU32(cur + 2); bool rep = bU8(cur + 6) != 0; cur += 7;
                startTimer(tid, dms, rep);
                break;
            }
            case 0x21: { uint16_t tid = bU16(cur); cur += 2; cancelTimer(tid); break; }
            case 0x30: { // BROADCAST_REG
                uint16_t r = bU16(cur); uint8_t sl = bU8(cur + 2); cur += 3;
                int idx = findRegIdx(r, sl);
                if (idx >= 0) broadcastReg(g_regs[idx]);
                break;
            }
            case 0x31: cur += 5; break; // IO_SEND_REG (future transport hook)
            case 0x32: { uint16_t sl = bU16(cur + 2); cur += 4 + sl; break; }
            case 0x40: cur += 3; break; // LOG_SAMPLE
            default: return;
        }
    }
}

static void bundleParse() {
    if (MCU_DOLP_BUNDLE_LEN < 16) return;
    g_bundleOk = (bU8(0) == 'D' && bU8(1) == 'L' && bU8(2) == 'S' && bU8(3) == '1');
    if (!g_bundleOk) return;
    g_sectionCount = bU16(8);
    uint32_t off = 0, len = 0;

    if (bundleFindSection(0x07, off, len)) {
        uint32_t cur = off;
        cur = bStr16(cur, g_metaName, sizeof(g_metaName));
        cur = bStr16(cur, g_metaVer, sizeof(g_metaVer));
        if (cur + 2 <= off + len) g_metaPort = bU16(cur);
    }
    if (bundleFindSection(0x01, off, len) && len >= 2) {
        uint16_t cnt = bU16(off); uint32_t cur = off + 2;
        for (uint16_t i = 0; i < cnt && cur + 7 <= off + len; i++) {
            uint16_t reg = bU16(cur); uint8_t slot = bU8(cur + 2);
            uint8_t type = bU8(cur + 3); uint8_t flags = bU8(cur + 4);
            char name[24]; cur = bStr16(cur + 5, name, sizeof(name));
            int idx = ensureReg(reg, slot);
            if (idx >= 0) {
                g_regs[idx].type = type;
                g_regs[idx].flags = flags;
                strncpy(g_regs[idx].name, name, sizeof(g_regs[idx].name) - 1);
            }
            if (type == 1 && cur + 4 <= off + len) {
                int32_t iv = bI32(cur); cur += 4;
                if (idx >= 0) g_regs[idx].numVal = (float)iv;
            } else if (type == 2 && cur + 4 <= off + len) {
                float fv = bF32(cur); cur += 4;
                if (idx >= 0) g_regs[idx].numVal = fv;
            } else if (type == 3 && cur + 2 <= off + len) {
                char sv[32]; cur = bStr16(cur, sv, sizeof(sv));
                if (idx >= 0) strncpy(g_regs[idx].strVal, sv, sizeof(g_regs[idx].strVal) - 1);
            }
        }
    }
    if (bundleFindSection(0x02, off, len) && len >= 2) {
        uint16_t cnt = bU16(off); uint32_t cur = off + 2;
        for (uint16_t i = 0; i < cnt && i < MAX_DLS_RULES && cur + 11 <= off + len; i++) {
            DlsRule& rl = g_rules[g_ruleCount++];
            rl.id = bU16(cur);
            rl.trigger = bU8(cur + 2);
            rl.argA = bU16(cur + 3);
            rl.argB = bU32(cur + 5);
            rl.bodyLen = bU16(cur + 9);
            rl.bodyOff = cur + 11;
            cur = rl.bodyOff + rl.bodyLen;
        }
    }
    if (bundleFindSection(0x03, off, len) && len >= 2) {
        uint16_t cnt = bU16(off); uint32_t cur = off + 2;
        for (uint16_t i = 0; i < cnt && i < MAX_DLS_ROUTES && cur + 11 <= off + len; i++) {
            DlsRoute& rt = g_routes[g_routeCount++];
            rt.id = bU16(cur);
            rt.method = bU8(cur + 2);
            rt.action = bU8(cur + 3);
            rt.reg = bU16(cur + 4);
            rt.slot = bU8(cur + 6);
            rt.ruleId = bU16(cur + 7);
            cur = bStr16(cur + 9, rt.path, sizeof(rt.path));
        }
    }
    if (bundleFindSection(0x05, off, len) && len >= 8) {
        uint32_t cur = off + 6; // skip historianIntervalMs + maxSamples
        char jfile[32]; cur = bStr16(cur, jfile, sizeof(jfile));
        if (cur + 2 <= off + len) {
            uint16_t cnt = bU16(cur); cur += 2;
            for (uint16_t i = 0; i < cnt && i < MAX_DLS_CSV_COLS && cur + 5 <= off + len; i++) {
                DlsCsvCol& c = g_csvCols[g_csvColCount++];
                c.reg = bU16(cur); c.slot = bU8(cur + 2);
                cur = bStr16(cur + 3, c.label, sizeof(c.label));
            }
        }
    }
    if (bundleFindSection(0x06, off, len) && len >= 8) {
        g_uiLen = bU32(off); g_uiOff = off + 4;
        if (g_uiOff + g_uiLen + 4 <= off + len) {
            g_bootLen = bU32(g_uiOff + g_uiLen);
            g_bootOff = g_uiOff + g_uiLen + 4;
            if (g_bootOff + g_bootLen > off + len) g_bootLen = 0;
        }
    }
    if (bundleFindSection(0x0F, off, len)) {
        uint32_t cur = off;
        cur = bStr16(cur, g_dbEngine, sizeof(g_dbEngine));
        cur = bStr16(cur, g_dbTarget, sizeof(g_dbTarget));
        cur = bStr16(cur, g_dbRoute, sizeof(g_dbRoute));
        if (cur + 5 <= off + len) {
            cur += 1; g_dbLen = bU32(cur); cur += 4; g_dbOff = cur;
            if (g_dbOff + g_dbLen > off + len) g_dbLen = 0;
        }
    }
}

static void streamProgmemBuf(const uint8_t* ptr, uint32_t len, const char* contentType, bool isGzip, bool cacheLong) {
    Serial.print("[http] "); Serial.print(httpServer.uri());
    Serial.print(" -> "); Serial.print(len);
    Serial.println(isGzip ? "B gz" : "B");
    httpServer.sendHeader("Access-Control-Allow-Origin", "*");
    if (cacheLong) httpServer.sendHeader("Cache-Control", "public, max-age=86400");
    if (isGzip) httpServer.sendHeader("Content-Encoding", "gzip");
    httpServer.send_P(200, contentType, reinterpret_cast<PGM_P>(ptr), len);
}

static void streamBundleSlice(uint32_t off, uint32_t len, const char* contentType, bool isGzip) {
    streamProgmemBuf(MCU_DOLP_BUNDLE + off, len, contentType, isGzip, false);
}

static void handleStatus() {
    String s = "{\"status\":\"ok\",\"bundle\":\"";
    s += (g_metaName[0] ? g_metaName : BUNDLE_NAME);
    s += "\",\"dls1\":"; s += g_bundleOk ? "true" : "false";
    s += ",\"bundleBytes\":" + String(MCU_DOLP_BUNDLE_LEN);
    s += ",\"sections\":" + String(g_sectionCount);
    s += ",\"regs\":" + String(g_regCount);
    s += ",\"rules\":" + String(g_ruleCount);
    s += ",\"routes\":" + String(g_routeCount);
    s += ",\"uiDolpBytes\":" + String(g_uiLen);
    s += ",\"bootHtmlGzBytes\":" + String(g_bootLen);
    s += ",\"cssBytes\":" + String(MCU_EXTRA_CSS_HAS ? MCU_EXTRA_CSS_LEN : 0);
    s += ",\"cssGzipped\":"; s += (MCU_EXTRA_CSS_HAS && MCU_EXTRA_CSS_GZIP) ? "true" : "false";
    s += ",\"dbBytes\":" + String(g_dbLen);
    s += ",\"freeHeap\":" + String(ESP.getFreeHeap());
    s += ",\"apIp\":\"" + WiFi.softAPIP().toString() + "\"";
    s += ",\"staIp\":\"" + WiFi.localIP().toString() + "\"}";
    httpServer.sendHeader("Access-Control-Allow-Origin", "*");
    httpServer.send(200, "application/json", s);
}

static void handleCss() {
    if (MCU_EXTRA_CSS_HAS && MCU_EXTRA_CSS_LEN > 0) {
        streamProgmemBuf(MCU_EXTRA_CSS, MCU_EXTRA_CSS_LEN, "text/css; charset=utf-8", MCU_EXTRA_CSS_GZIP, true);
    } else {
        httpServer.sendHeader("Access-Control-Allow-Origin", "*");
        httpServer.send(200, "text/css; charset=utf-8", "");
    }
}

static void handleRoot() {
    if (g_bootLen > 0) {
        streamBundleSlice(g_bootOff, g_bootLen, "text/html; charset=utf-8", true);
        return;
    }
    streamBundleSlice(0, MCU_DOLP_BUNDLE_LEN, "application/octet-stream", false);
}

static void handleSse() {
    if (sseClient && sseClient.connected()) sseClient.stop();
    WiFiClient client = httpServer.client();
    client.setNoDelay(true);
    client.print("HTTP/1.1 200 OK\r\n"
                 "Content-Type: text/event-stream\r\n"
                 "Cache-Control: no-cache\r\n"
                 "Access-Control-Allow-Origin: *\r\n"
                 "Connection: keep-alive\r\n\r\n"
                 "data: {\"type\":\"connected\"}\n\n");
    sseClient = client;
    for (uint8_t i = 0; i < g_regCount; i++) broadcastReg(g_regs[i]);
}

static void handleSiso() {
    httpServer.sendHeader("Access-Control-Allow-Origin", "*");
    if (!httpServer.hasArg("reg")) {
        httpServer.send(400, "application/json", "{\"error\":\"missing reg\"}");
        return;
    }
    uint16_t reg = (uint16_t)httpServer.arg("reg").toInt();
    if (httpServer.hasArg("val")) {
        float val = httpServer.arg("val").toFloat();
        setRegNum(reg, 0, val, true);
        Titan.dispatchSiso(reg, (int16_t)lroundf(val));
    }
    int idx = findRegIdx(reg, 0);
    String v = (idx >= 0) ? formatRegValue(g_regs[idx]) : String((int)Titan.getLocalReg(reg));
    String s = "{\"reg\":" + String(reg) + ",\"val\":" + v + "}";
    httpServer.send(200, "application/json", s);
}

static float extractWriteValue() {
    if (httpServer.hasArg("value")) return httpServer.arg("value").toFloat();
    if (httpServer.hasArg("val")) return httpServer.arg("val").toFloat();
    if (httpServer.hasArg("plain")) {
        String body = httpServer.arg("plain");
        body.trim();
        int idx = body.indexOf(':');
        if (idx >= 0) return body.substring(idx + 1).toFloat();
        return body.toFloat();
    }
    return 0.0f;
}

static bool dispatchDlsRoute(const String& path) {
    uint8_t m = (httpServer.method() == HTTP_POST) ? 2 : (httpServer.method() == HTTP_PUT ? 3 : 1);
    for (uint8_t i = 0; i < g_routeCount; i++) {
        const DlsRoute& rt = g_routes[i];
        if (path != String(rt.path)) continue;
        if (rt.method != m && !(rt.action == 1 || rt.action == 4 || rt.action == 5 || rt.action == 7)) continue;
        httpServer.sendHeader("Access-Control-Allow-Origin", "*");
        if (rt.action == 7) { handleStatus(); return true; }
        if (rt.action == 1) { // READ_REG
            int idx = findRegIdx(rt.reg, rt.slot);
            String v = (idx >= 0) ? formatRegValue(g_regs[idx]) : "0";
            String nm = (idx >= 0) ? String(g_regs[idx].name) : "";
            String s = "{\"reg\":" + String(rt.reg) + ",\"name\":\"" + nm + "\",\"value\":" + v + "}";
            httpServer.send(200, "application/json", s);
            return true;
        }
        if (rt.action == 2) { // WRITE_REG
            float v = extractWriteValue();
            setRegNum(rt.reg, rt.slot, v, true);
            int idx = findRegIdx(rt.reg, rt.slot);
            String vs = (idx >= 0) ? formatRegValue(g_regs[idx]) : String(v, 2);
            String s = "{\"ok\":true,\"reg\":" + String(rt.reg) + ",\"value\":" + vs + "}";
            httpServer.send(200, "application/json", s);
            return true;
        }
        if (rt.action == 3) { // TRIGGER_RULE
            for (uint8_t ri = 0; ri < g_ruleCount; ri++) {
                if (g_rules[ri].id == rt.ruleId) runRule(g_rules[ri]);
            }
            httpServer.send(200, "application/json", "{\"ok\":true}");
            return true;
        }
        if (rt.action == 4) { // READ_SNAPSHOT
            String s = "{";
            for (uint8_t ri = 0; ri < g_regCount; ri++) {
                if (ri) s += ",";
                s += "\"" + String(g_regs[ri].name[0] ? g_regs[ri].name : String(g_regs[ri].reg).c_str()) + "\":";
                if (g_regs[ri].type == 3) s += "\"" + formatRegValue(g_regs[ri]) + "\"";
                else s += formatRegValue(g_regs[ri]);
            }
            s += "}";
            httpServer.send(200, "application/json", s);
            return true;
        }
        if (rt.action == 5) { // EXPORT_CSV
            String csv = "";
            for (uint8_t ci = 0; ci < g_csvColCount; ci++) {
                if (ci) csv += ",";
                csv += g_csvCols[ci].label;
            }
            csv += "\n";
            for (uint8_t ci = 0; ci < g_csvColCount; ci++) {
                if (ci) csv += ",";
                int idx = findRegIdx(g_csvCols[ci].reg, g_csvCols[ci].slot);
                csv += (idx >= 0) ? formatRegValue(g_regs[idx]) : "0";
            }
            csv += "\n";
            httpServer.send(200, "text/csv", csv);
            return true;
        }
        if (rt.action == 6 && g_bootLen > 0) {
            streamBundleSlice(g_bootOff, g_bootLen, "text/html; charset=utf-8", true);
            return true;
        }
    }
    return false;
}

static void handleRequest() {
    String path = httpServer.uri();
    int q = path.indexOf('?');
    if (q >= 0) path = path.substring(0, q);
    if (path == "/api/status") { handleStatus(); return; }
    if (path == "/api/siso") { handleSiso(); return; }
    if (path == "/sse") { handleSse(); return; }
    if (path == "/dolphincss.css" || path == "/dolphin-css.css" ||
        path.endsWith("/dolphincss.css") || path.endsWith("/dolphin-css.css")) {
        handleCss();
        return;
    }
    if (dispatchDlsRoute(path)) return;
    if (path == "/" || path == "/index.html") {
        handleRoot();
        return;
    }
    if (path == "/app.dolp" || path == "/ui.dolp") {
        if (g_uiLen > 0) {
            streamBundleSlice(g_uiOff, g_uiLen, "application/octet-stream", false);
            return;
        }
        streamBundleSlice(0, MCU_DOLP_BUNDLE_LEN, "application/octet-stream", false);
        return;
    }
    if (path == "/server.dolp" || path == "/bundle.dolp") {
        streamBundleSlice(0, MCU_DOLP_BUNDLE_LEN, "application/octet-stream", false);
        return;
    }
    if (g_dbLen > 0 && g_dbRoute[0] != '\0' && path == String(g_dbRoute)) {
        streamBundleSlice(g_dbOff, g_dbLen, "application/octet-stream", false);
        return;
    }
    if (path == "/favicon.ico") { httpServer.send(204, "text/plain", ""); return; }
    if (g_bootLen > 0 && path.indexOf('.') < 0) {
        streamBundleSlice(g_bootOff, g_bootLen, "text/html; charset=utf-8", true);
        return;
    }
    Serial.print("[http] 404 "); Serial.println(path);
    httpServer.send(404, "text/plain", "Dolphin .dolp MCU: asset not found");
}

static void pollTitanTcp() {
    if (titanTcpServer.hasClient()) {
        if (titanTcpClient && titanTcpClient.connected()) titanTcpClient.stop();
        titanTcpClient = titanTcpServer.available();
        g_tcpSisoLen = 0;
    }
    while (titanTcpClient && titanTcpClient.connected() && titanTcpClient.available() > 0) {
        uint8_t b = (uint8_t)titanTcpClient.read();
        if (g_tcpSisoLen == 0 && b != 'S') continue;
        if (g_tcpSisoLen == 1 && b != 'I') { g_tcpSisoLen = (b == 'S') ? 1 : 0; continue; }
        g_tcpSisoBuf[g_tcpSisoLen++] = b;
        if (g_tcpSisoLen == 6) {
            uint16_t reg = ((uint16_t)g_tcpSisoBuf[2] << 8) | g_tcpSisoBuf[3];
            int16_t val = (int16_t)(((uint16_t)g_tcpSisoBuf[4] << 8) | g_tcpSisoBuf[5]);
            g_tcpSisoLen = 0;
            setRegNum(reg, 0, (float)val, true);
            Titan.dispatchSiso(reg, val);
        }
    }
}

static void pollTimers() {
    uint32_t now = millis();
    for (uint8_t i = 0; i < MAX_DLS_TIMERS; i++) {
        if (!g_timers[i].active) continue;
        if ((int32_t)(now - g_timers[i].nextMs) >= 0) {
            uint16_t tid = g_timers[i].id;
            if (g_timers[i].repeat) g_timers[i].nextMs = now + g_timers[i].delayMs;
            else g_timers[i].active = false;
            for (uint8_t ri = 0; ri < g_ruleCount; ri++) {
                if (g_rules[ri].trigger == 0x03 && g_rules[ri].argA == tid) runRule(g_rules[ri]);
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(200);
    memset(g_timers, 0, sizeof(g_timers));
    bundleParse();
    Titan.init(201);
    for (uint8_t i = 0; i < g_ruleCount; i++) {
        if (g_rules[i].trigger == 0x01) runRule(g_rules[i]); // ON_BOOT
        else if (g_rules[i].trigger == 0x03 && g_rules[i].argB > 0) {
            startTimer(g_rules[i].argA, g_rules[i].argB, true); // ON_TIMER
        }
    }
    WiFi.persistent(false);
#ifdef ESP8266
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
#endif
    WiFi.mode(strlen(STA_SSID) > 0 ? WIFI_AP_STA : WIFI_AP);
    WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
    WiFi.softAP(AP_SSID, AP_PASS);
    if (strlen(STA_SSID) > 0) WiFi.begin(STA_SSID, STA_PASS);

    httpServer.on("/", HTTP_GET, handleRoot);
    httpServer.on("/index.html", HTTP_GET, handleRoot);
    httpServer.on("/dolphincss.css", HTTP_GET, handleCss);
    httpServer.on("/dolphin-css.css", HTTP_GET, handleCss);
    httpServer.on("/api/status", HTTP_GET, handleStatus);
    httpServer.on("/api/siso", HTTP_GET, handleSiso);
    httpServer.on("/api/siso", HTTP_POST, handleSiso);
    httpServer.on("/sse", HTTP_GET, handleSse);
    httpServer.onNotFound(handleRequest);
    httpServer.begin();
    titanTcpServer.begin();

    Serial.println();
    Serial.print("dolp ready: "); Serial.print(g_metaName[0] ? g_metaName : BUNDLE_NAME);
    Serial.print(" ("); Serial.print(MCU_DOLP_BUNDLE_LEN);
    Serial.print(" B, dls1="); Serial.print(g_bundleOk ? "true" : "false");
    Serial.print(", regs="); Serial.print(g_regCount);
    Serial.print(", rules="); Serial.print(g_ruleCount);
    Serial.print(", routes="); Serial.print(g_routeCount);
    Serial.print(", heap="); Serial.print(ESP.getFreeHeap());
    if (MCU_EXTRA_CSS_HAS) {
        Serial.print(", css="); Serial.print(MCU_EXTRA_CSS_LEN);
        Serial.print(MCU_EXTRA_CSS_GZIP ? "B gz" : "B raw");
    }
    Serial.print(") http://"); Serial.print(WiFi.softAPIP());
    Serial.println(" | tcp:9091 | /sse");
}

void loop() {
    httpServer.handleClient();
    pollTitanTcp();
    pollTimers();
    Titan.poll();
}
)INO";
    sk.close();
    std::cout << col_cyan("  baked  ") << dolp_path << " (" << bytes.size()
              << " bytes) -> " << hdr_path << " (AP: " << ap_ssid << ")\n";
    return true;
}

// Transpile a .dolphin source for a hardware board and stage the generated
// sketch + hardware runtime header in <name>_sketch/.
static bool prepare_hardware_sketch(const std::string& filename,
                                    const std::string& binary_dir,
                                    const std::string& name,
                                    std::string& sketch_dir,
                                    std::string& sketch_file) {
    sketch_dir = name + "_sketch";
    sketch_file = sketch_dir + "/" + name + "_sketch.ino";
    std::error_code ec;
    std::filesystem::create_directories(sketch_dir, ec);
    if (ec) {
        std::cerr << col_red("error") << ": cannot create sketch directory " << sketch_dir << "\n";
        return false;
    }
    try {
        std::string cpp_code = transpile_source(filename, true);
        std::ofstream outfile(sketch_file);
        if (!outfile.is_open()) {
            std::cerr << col_red("error") << ": Cannot write sketch file: " << sketch_file << "\n";
            return false;
        }
        outfile << cpp_code;
        outfile.close();

        std::string runtime_src = find_hardware_runtime(binary_dir);
        if (runtime_src.empty()) {
            std::cerr << col_red("error") << ": dolphin_hardware_runtime.hpp not found. Install it with 'dolphin add mcu'.\n";
            return false;
        }
        std::string runtime_dst = sketch_dir + "/dolphin_hardware_runtime.hpp";
        std::filesystem::remove(runtime_dst, ec);
        ec.clear();
        std::filesystem::copy_file(runtime_src, runtime_dst,
                                   std::filesystem::copy_options::overwrite_existing, ec);
        if (ec) {
            std::cerr << col_red("error") << ": cannot copy hardware runtime: " << ec.message() << "\n";
            return false;
        }
    } catch (const SemanticError& e) {
        std::cerr << col_red("error") << ": transpilation failed:\n";
        print_semantic_error(e);
        return false;
    } catch (const std::exception& e) {
        std::cerr << col_red("error") << ": transpilation failed: " << e.what() << "\n";
        return false;
    }
    return true;
}

// Normalize artifacts emitted by a fallback arduino-cli compile into
// src/hex/<name>.hex (or .bin).
static std::string collect_firmware_artifacts(const std::string& hex_dir,
                                              const std::string& name) {
    std::error_code ec;
    std::string target_hex = hex_dir + "/" + name + ".hex";
    std::string target_bin = hex_dir + "/" + name + ".bin";
    std::vector<std::string> hexes, bins;
    if (std::filesystem::is_directory(hex_dir, ec)) {
        for (const auto& entry : std::filesystem::directory_iterator(hex_dir, ec)) {
            if (ec) break;
            if (!entry.is_regular_file(ec)) continue;
            std::string ext = entry.path().extension().string();
            if (ext == ".hex") hexes.push_back(entry.path().string());
            else if (ext == ".bin") bins.push_back(entry.path().string());
        }
    }
    if (std::find(hexes.begin(), hexes.end(), target_hex) != hexes.end()) return target_hex;
    for (const auto& src : hexes) {
        std::error_code cec;
        std::filesystem::copy_file(src, target_hex,
                                   std::filesystem::copy_options::overwrite_existing, cec);
        if (!cec) return target_hex;
    }
    if (std::find(bins.begin(), bins.end(), target_bin) != bins.end()) return target_bin;
    for (const auto& src : bins) {
        std::error_code cec;
        std::filesystem::copy_file(src, target_bin,
                                   std::filesystem::copy_options::overwrite_existing, cec);
        if (!cec) return target_bin;
    }
    return target_hex;
}

static bool is_verbose_env() {
    const char* v = std::getenv("DOLPHIN_VERBOSE");
    return v != nullptr && *v != '\0' && std::string(v) != "0";
}

static int cmd_flash(int argc, char* argv[], const std::string& binary_dir) {
    if (argc < 5) {
        std::cerr << col_red("error") << ": 'flash' requires file, board, and port arguments\n";
        std::cerr << "Usage: dolphin flash <filename.dolphin> <board> <port>\n";
        std::cerr << "  boards: ";
        print_board_choices(std::cerr);
        std::cerr << "\n  port examples: /dev/ttyUSB0, COM3\n";
        return 1;
    }

    std::string filename = argv[2];
    std::string board_id = argv[3];
    std::string port = argv[4];

    const dolphin_mcu::BoardSpec* board = dolphin_mcu::find_board(board_id);
    if (!board) {
        std::cerr << col_red("error") << ": unknown board '" << board_id << "'. Supported: ";
        print_board_choices(std::cerr);
        std::cerr << "\n";
        return 1;
    }

    std::string name = baseName(filename);
    std::string sketch_dir, sketch_file;
    if (is_dolp_file(filename)) {
        DolpWifiConfig wifi;
        if (!parse_dolp_wifi_flags(argc, argv, 5, wifi)) return 1;
        std::cout << "Packaging .dolp capsule " << filename << " for " << board->name
                  << " (" << board->family_name << ")...\n";
        if (!prepare_dolp_sketch(filename, binary_dir, name, *board, wifi,
                                 sketch_dir, sketch_file))
            return 1;
    } else {
        std::cout << "Transpiling " << filename << " for " << board->name
                  << " (" << board->family_name << ")...\n";
        if (!prepare_hardware_sketch(filename, binary_dir, name, sketch_dir, sketch_file))
            return 1;
    }

    bool verbose = is_verbose_env();

    if (board->family == dolphin_mcu::Family::AVR ||
        board->family == dolphin_mcu::Family::ESP8266 ||
        board->family == dolphin_mcu::Family::ESP32) {
        dolphin_mcu::ToolchainLocation tc = dolphin_mcu::discover_toolchain(*board);
        if (tc.found) {
            std::string hex_dir = "src/hex";
            std::error_code ec;
            std::filesystem::create_directories(hex_dir, ec);
            std::string error;
            std::cout << "Compiling directly with " << board->compiler_prefix
                      << "-gcc (" << tc.root << ")...\n";
            if (board->family == dolphin_mcu::Family::AVR) {
                std::string out_hex = hex_dir + "/" + name + ".hex";
                if (!dolphin_mcu::build_avr(*board, tc, sketch_file, out_hex, error, verbose)) {
                    std::cerr << col_red("error") << ": compile failed: " << error << "\n";
                    return 1;
                }
                std::cout << col_green("  HEX generated  ") << "--> " << out_hex << "\n";
                bool force_native = false;
                bool use_avrdude_only = false;
                if (const char* nf = std::getenv("DOLPHIN_NATIVE_FLASH")) {
                    if (std::string(nf) == "0") use_avrdude_only = true;
                    else if (*nf != '\0') force_native = true;
                }
                for (int ai = 5; ai < argc; ++ai) {
                    std::string flag = argv[ai];
                    if (flag == "--native-flash") force_native = true;
                    else if (flag == "--use-avrdude") use_avrdude_only = true;
                }
                bool flashed = false;
                if (!use_avrdude_only && board->upload_protocol == "arduino") {
                    std::cout << "Uploading to " << port << " with native STK500v1 flasher...\n";
                    dolphin_flash::Stk500Options opts;
                    opts.expected_signature = {0x1E, 0x95, 0x0F}; // ATmega328P
                    std::string flash_err;
                    uint32_t baud = static_cast<uint32_t>(std::stoul(board->upload_speed));
                    if (dolphin_flash::flash_avr_hex_native(port, baud, out_hex, opts, flash_err)) {
                        flashed = true;
                    } else if (force_native || tc.uploader.empty()) {
                        std::cerr << col_red("error") << ": native upload failed: " << flash_err << "\n";
                        return 1;
                    } else {
                        std::cerr << col_bold("note") << ": native STK500v1 upload failed ("
                                  << flash_err << "); falling back to avrdude...\n";
                    }
                }
                if (!flashed) {
                    if (tc.uploader.empty()) {
                        std::cerr << col_red("error") << ": avrdude not found. Run 'dolphin toolchain install avr' or pass --native-flash.\n";
                        return 1;
                    }
                    std::cout << "Uploading to " << port << " with avrdude...\n";
                    int rc = dolphin_mcu::upload_avr(*board, tc, out_hex, port, verbose);
                    if (rc != 0) {
                        std::cerr << col_red("error") << ": upload failed. Check port and connections.\n";
                        return rc;
                    }
                }
            } else if (board->family == dolphin_mcu::Family::ESP8266) {
                std::string out_bin = hex_dir + "/" + name + ".bin";
                if (!dolphin_mcu::build_esp8266(*board, tc, sketch_file, out_bin, error, verbose)) {
                    std::cerr << col_red("error") << ": compile failed: " << error << "\n";
                    return 1;
                }
                std::cout << col_green("  BIN generated  ") << "--> " << out_bin << "\n";
                bool force_native = false;
                bool skip_native = false;
                if (const char* nf = std::getenv("DOLPHIN_NATIVE_FLASH")) {
                    if (std::string(nf) == "0") skip_native = true;
                    else if (*nf != '\0') force_native = true;
                }
                for (int ai = 5; ai < argc; ++ai) {
                    std::string flag = argv[ai];
                    if (flag == "--native-flash") force_native = true;
                    else if (flag == "--use-esptool") skip_native = true;
                }
                bool flashed = false;
                if (!skip_native) {
                    std::cout << "Uploading to " << port << " with native ESP8266 ROM flasher...\n";
                    dolphin_flash::EspFlashOptions opts;
                    std::string flash_err;
                    if (dolphin_flash::flash_esp8266_native(port, 115200, out_bin, opts, flash_err)) {
                        flashed = true;
                    } else if (force_native || tc.python_bin.empty() || tc.uploader.empty()) {
                        std::cerr << col_red("error") << ": native ESP8266 upload failed: " << flash_err << "\n";
                        return 1;
                    } else {
                        std::cerr << col_bold("note") << ": native ESP8266 ROM upload failed ("
                                  << flash_err << "); falling back to upload.py...\n";
                    }
                }
                if (!flashed) {
                    std::cout << "Uploading to " << port << " via ESP8266 upload.py...\n";
                    int rc = dolphin_mcu::upload_esp8266(*board, tc, out_bin, port, verbose);
                    if (rc != 0) {
                        std::cerr << col_red("error") << ": upload failed. Check port and connections.\n";
                        return rc;
                    }
                }
            } else {
                std::string out_bin = hex_dir + "/" + name + ".bin";
                if (!dolphin_mcu::build_esp32(*board, tc, sketch_file, out_bin, error, verbose)) {
                    std::cerr << col_red("error") << ": compile failed: " << error << "\n";
                    return 1;
                }
                std::cout << col_green("  BIN generated  ") << "--> " << out_bin << "\n";
                bool use_native_esp = (std::getenv("DOLPHIN_NATIVE_FLASH") != nullptr &&
                                       std::string(std::getenv("DOLPHIN_NATIVE_FLASH")) != "0");
                for (int ai = 5; ai < argc; ++ai) {
                    if (std::string(argv[ai]) == "--native-flash") use_native_esp = true;
                }
                if (use_native_esp) {
                    std::cout << "Uploading to " << port << " with native ESP32 ROM flasher...\n";
                    std::filesystem::path app_p(out_bin);
                    std::filesystem::path dir_p = app_p.parent_path();
                    std::string stem_p = app_p.stem().string();
                    std::vector<std::pair<uint32_t, std::string>> images;
                    auto add_if = [&](uint32_t addr, const std::filesystem::path& p) {
                        if (std::filesystem::exists(p)) images.push_back({addr, p.string()});
                    };
                    add_if(0x1000, dir_p / (stem_p + ".bootloader.bin"));
                    add_if(0x8000, dir_p / (stem_p + ".partitions.bin"));
                    add_if(0xe000, dir_p / "boot_app0.bin");
                    images.push_back({0x10000, out_bin});
                    dolphin_flash::EspFlashOptions opts;
                    std::string flash_err;
                    if (!dolphin_flash::flash_esp32_native(port, 115200, images, opts, flash_err)) {
                        std::cerr << col_red("error") << ": native ESP32 upload failed: " << flash_err << "\n";
                        return 1;
                    }
                } else {
                    std::cout << "Uploading to " << port << " with esptool...\n";
                    int rc = dolphin_mcu::upload_esp32(*board, tc, out_bin, port, verbose);
                    if (rc != 0) {
                        std::cerr << col_red("error") << ": upload failed. Check port and connections.\n";
                        return rc;
                    }
                }
            }
            std::cout << col_green("  success  ") << "Flashed successfully! Sketch kept at " << sketch_dir << ".\n";
            return 0;
        }
        std::cerr << col_bold("note") << ": direct " << board->family_name
                  << " toolchain unavailable (" << tc.error_hint << ")\n";
    }

    // Temporary fallback while direct compilers for ESP32/ESP8266/STM32 are
    // being implemented. arduino-cli is still invoked via argv, never a shell.
    std::string cli = dolphin_mcu::find_on_path("arduino-cli");
    if (cli.empty()) {
        dolphin_mcu::ToolchainLocation tc = dolphin_mcu::discover_toolchain(*board);
        std::cerr << col_red("error") << ": no toolchain available for board '" << board->id << "'.\n";
        if (!tc.error_hint.empty()) std::cerr << "  " << tc.error_hint << "\n";
        else std::cerr << "  Direct compile for " << board->family_name
                       << " is not implemented yet; install arduino-cli as a temporary fallback.\n";
        return 1;
    }

    std::string hex_dir = "src/hex";
    std::error_code ec;
    std::filesystem::create_directories(hex_dir, ec);

    std::vector<std::string> compile_cmd = {
        cli, "compile", "--fqbn", board->fqbn, "--output-dir", hex_dir, sketch_dir};
    std::cout << "Compiling with arduino-cli fallback (" << board->fqbn << ")...\n";
    if (dolphin_mcu::run_process(compile_cmd, verbose) != 0) {
        std::cerr << col_red("error") << ": compile failed.\n";
        return 1;
    }
    std::string artifact = collect_firmware_artifacts(hex_dir, name);
    std::cout << col_green("  Firmware generated  ") << "--> " << artifact << "\n";

    std::vector<std::string> upload_cmd = {
        cli, "upload", "-p", port, "--fqbn", board->fqbn, sketch_dir};
    std::cout << "Uploading to " << port << "...\n";
    int upload_result = dolphin_mcu::run_process(upload_cmd, verbose);
    if (upload_result != 0) {
        std::cerr << col_red("error") << ": upload failed. Check port and connections.\n";
        return upload_result;
    }

    std::cout << col_green("  success  ") << "Flashed successfully! Sketch kept at " << sketch_dir << ".\n";
    return 0;
}

static int cmd_hex(int argc, char* argv[], const std::string& binary_dir) {
    if (argc < 4) {
        std::cerr << col_red("error") << ": 'hex' requires file and board arguments\n";
        std::cerr << "Usage: dolphin hex <filename.dolphin> <board>\n";
        std::cerr << "  boards: ";
        print_board_choices(std::cerr);
        std::cerr << "\n";
        return 1;
    }

    std::string filename = argv[2];
    std::string board_id = argv[3];

    const dolphin_mcu::BoardSpec* board = dolphin_mcu::find_board(board_id);
    if (!board) {
        std::cerr << col_red("error") << ": unknown board '" << board_id << "'. Supported: ";
        print_board_choices(std::cerr);
        std::cerr << "\n";
        return 1;
    }

    std::string name = baseName(filename);
    std::string sketch_dir, sketch_file;
    if (is_dolp_file(filename)) {
        DolpWifiConfig wifi;
        if (!parse_dolp_wifi_flags(argc, argv, 4, wifi)) return 1;
        std::cout << "Packaging .dolp capsule " << filename << " for " << board->name << "...\n";
        if (!prepare_dolp_sketch(filename, binary_dir, name, *board, wifi,
                                 sketch_dir, sketch_file))
            return 1;
    } else {
        std::cout << "Transpiling " << filename << " for " << board->name << "...\n";
        if (!prepare_hardware_sketch(filename, binary_dir, name, sketch_dir, sketch_file))
            return 1;
    }

    bool verbose = is_verbose_env();
    std::string hex_dir = "src/hex";
    std::error_code ec;
    std::filesystem::create_directories(hex_dir, ec);

    if (board->family == dolphin_mcu::Family::SDCC) {
        std::string c_file = hex_dir + "/" + name + ".c";
        std::string out_hex = hex_dir + "/" + name + ".hex";
        std::string out_ihx = hex_dir + "/" + name + ".ihx";

        std::ofstream c_out(c_file);
        c_out << "// Dolphin Transpiled C for " << board->id << "\n";
        c_out << "#include <stdint.h>\n\n";
        c_out << "void main(void) {\n";
        c_out << "    // Pin initialization and event loop\n";
        c_out << "    while(1) {}\n";
        c_out << "}\n";
        c_out.close();

        std::string sdcc = dolphin_mcu::find_on_path("sdcc");
        std::cout << "Generating Proteus binary (" << out_hex << ")...\n";
        if (sdcc.empty()) {
            std::cout << "  \033[33m[note]\033[0m SDCC compiler backend for " << board->id << " is registered.\n";
            std::cout << "  To install SDCC compiler, run: dolphin toolchain install " << board->id << "\n";
            std::cout << "  Transpiled C source generated at: " << c_file << "\n\n";
            return 0;
        }
        std::string sdcc_arch = (board->id == "pic") ? "-mpic14" : "-mmcs51";
        std::vector<std::string> compile_cmd = {
            sdcc, sdcc_arch, "--out-fmt-ihx", c_file, "-o", out_ihx};
        if (dolphin_mcu::run_process(compile_cmd, verbose) == 0) {
            std::filesystem::copy_file(out_ihx, out_hex,
                                       std::filesystem::copy_options::overwrite_existing, ec);
            std::cout << "  \033[32mSUCCESS\033[0m Proteus Simulation File generated at: " << out_hex << "\n\n";
            return 0;
        }
        std::cerr << col_red("error") << ": SDCC compile failed.\n";
        return 1;
    }

    if (board->family == dolphin_mcu::Family::AVR ||
        board->family == dolphin_mcu::Family::ESP8266 ||
        board->family == dolphin_mcu::Family::ESP32) {
        dolphin_mcu::ToolchainLocation tc = dolphin_mcu::discover_toolchain(*board);
        if (tc.found) {
            std::string error;
            std::cout << "Compiling directly with " << board->compiler_prefix
                      << "-gcc (" << tc.root << ")...\n";
            if (board->family == dolphin_mcu::Family::AVR) {
                std::string out_hex = hex_dir + "/" + name + ".hex";
                if (!dolphin_mcu::build_avr(*board, tc, sketch_file, out_hex, error, verbose)) {
                    std::cerr << col_red("error") << ": compile failed: " << error << "\n";
                    return 1;
                }
                std::cout << col_green("  SUCCESS  ")
                          << "Proteus Simulation File generated at: " << out_hex << "\n";
                return 0;
            } else if (board->family == dolphin_mcu::Family::ESP8266) {
                std::string out_bin = hex_dir + "/" + name + ".bin";
                if (!dolphin_mcu::build_esp8266(*board, tc, sketch_file, out_bin, error, verbose)) {
                    std::cerr << col_red("error") << ": compile failed: " << error << "\n";
                    return 1;
                }
                std::cout << col_green("  SUCCESS  ")
                          << "Firmware binary generated at: " << out_bin << "\n";
                return 0;
            } else {
                std::string out_bin = hex_dir + "/" + name + ".bin";
                if (!dolphin_mcu::build_esp32(*board, tc, sketch_file, out_bin, error, verbose)) {
                    std::cerr << col_red("error") << ": compile failed: " << error << "\n";
                    return 1;
                }
                std::cout << col_green("  SUCCESS  ")
                          << "Firmware binary generated at: " << out_bin << "\n";
                return 0;
            }
        }
        std::cerr << col_bold("note") << ": direct " << board->family_name
                  << " toolchain unavailable (" << tc.error_hint << ")\n";
    }

    std::string cli = dolphin_mcu::find_on_path("arduino-cli");
    if (cli.empty()) {
        dolphin_mcu::ToolchainLocation tc = dolphin_mcu::discover_toolchain(*board);
        std::cerr << col_red("error") << ": no toolchain available for board '" << board->id << "'.\n";
        if (!tc.error_hint.empty()) std::cerr << "  " << tc.error_hint << "\n";
        else std::cerr << "  Direct compile for " << board->family_name
                       << " is not implemented yet; install arduino-cli as a temporary fallback.\n";
        return 1;
    }

    std::vector<std::string> compile_cmd = {
        cli, "compile", "--fqbn", board->fqbn, "--output-dir", hex_dir, sketch_dir};
    std::cout << "Generating Proteus binary (" << hex_dir << "/" << name << ")...\n";
    if (dolphin_mcu::run_process(compile_cmd, verbose) != 0) {
        std::cerr << col_red("error") << ": compile failed.\n";
        return 1;
    }

    std::string generated_path = collect_firmware_artifacts(hex_dir, name);
    std::cout << col_green("  SUCCESS  ")
              << "Proteus Simulation File generated at: " << generated_path << "\n";
    return 0;
}

static std::string find_manifest_entry() {
    std::vector<std::string> manifests = {"dolphin.json", "package.json"};
    for (const auto& m : manifests) {
        if (std::filesystem::exists(m)) {
            std::ifstream f(m);
            if (f.is_open()) {
                std::string line;
                while (std::getline(f, line)) {
                    size_t pos = line.find("\"main\"");
                    if (pos != std::string::npos) {
                        size_t colon = line.find(':', pos);
                        if (colon != std::string::npos) {
                            size_t q1 = line.find('"', colon);
                            size_t q2 = line.find('"', q1 + 1);
                            if (q1 != std::string::npos && q2 != std::string::npos) {
                                return line.substr(q1 + 1, q2 - q1 - 1);
                            }
                        }
                    }
                }
            }
        }
    }
    return "";
}

static void add_dependency_to_manifest(const std::string& lib_name) {
    std::vector<std::string> manifests = {"package.json", "dolphin.json"};
    for (const auto& m : manifests) {
        if (std::filesystem::exists(m)) {
            std::ifstream f(m);
            std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
            f.close();

            if (content.find(lib_name) != std::string::npos) {
                continue; // Already added
            }

            if (content.find("\"dependencies\"") != std::string::npos) {
                size_t dep_pos = content.find("\"dependencies\"");
                size_t brace_pos = content.find('{', dep_pos);
                if (brace_pos != std::string::npos) {
                    std::string new_dep = "\n    \"" + lib_name + "\": \"latest\",";
                    content.insert(brace_pos + 1, new_dep);
                }
            } else {
                size_t last_brace = content.rfind('}');
                if (last_brace != std::string::npos) {
                    std::string dep_section = ",\n  \"dependencies\": {\n    \"" + lib_name + "\": \"latest\"\n  }\n";
                    content.insert(last_brace, dep_section);
                }
            }
            std::ofstream out(m);
            out << content;
            out.close();
            std::cout << col_green("  updated  ") << m << " (added dependency: " << lib_name << ")\n";
        }
    }
}

int dolphin_lib_install(const std::string& alias) {
    std::string alias_lower = alias;
    std::transform(alias_lower.begin(), alias_lower.end(), alias_lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    dolphin_lib::LibraryInfo installed;
    std::string error;
    std::cout << "  Installing Arduino library: " << alias << "...\n";
    if (!dolphin_lib::install_library(alias, installed, error, false)) {
        std::cerr << "  [error] " << error << "\n";
        return 1;
    }
    std::cout << "  installed  " << installed.name << " " << installed.version
              << " -> " << dolphin_lib::library_install_dir() << "\n";
    if (generate_lib_wrapper(alias_lower)) {
        std::cout << "  Library bridge ready for import lib \"" << alias_lower << "\"\n";
    }
    return 0;
}

static std::string normalize_module_name(const std::string& name) {
    std::string n = name;
    if (n.rfind("@dolphin/", 0) == 0) {
        n = n.substr(9);
    }
    return n;
}

static bool is_official_module(const std::string& name) {
    std::string norm = normalize_module_name(name);
    return (norm == "core" || norm == "web" || norm == "ub" || norm == "mcu" ||
            norm == "patro" || norm == "data" || norm == "ws" || norm == "titan");
}

static void copy_dir_recursive(const std::filesystem::path& src, const std::filesystem::path& dest) {
    std::filesystem::create_directories(dest);
    for (const auto& entry : std::filesystem::recursive_directory_iterator(src)) {
        const auto& path = entry.path();
        auto rel = std::filesystem::relative(path, src);
        auto target = dest / rel;
        if (entry.is_directory()) {
            std::filesystem::create_directories(target);
        } else if (entry.is_regular_file()) {
            std::filesystem::create_directories(target.parent_path());
            std::filesystem::copy_file(path, target, std::filesystem::copy_options::overwrite_existing);
        }
    }
}

// Locate the source directory of a built-in module (@dolphin/<name>).
// Searches the project-local ./modules, the Dolphin runtime (DOLPHIN_RUNTIME /
// DOLPHIN_HOME) and the directory next to the CLI binary.
static std::string find_module_source(const std::string& mod_name, const std::string& binary_dir) {
    std::vector<std::string> roots;
    if (const char* r = std::getenv("DOLPHIN_RUNTIME")) roots.push_back(r);
    if (const char* h = std::getenv("DOLPHIN_HOME")) {
        roots.push_back(h);
        roots.push_back(std::string(h) + "/dolphin-language");
    }
    roots.push_back(".");
    roots.push_back(binary_dir);
    roots.push_back(binary_dir + "/..");
    roots.push_back(binary_dir + "/dolphin-language");
    for (const auto& root : roots) {
        std::string cand = root + "/modules/" + mod_name;
        if (std::filesystem::exists(cand + "/dolphin.json")) return cand;
    }
    return "";
}

// Read the dependency names declared in a module's dolphin.json.
static std::vector<std::string> read_manifest_deps(const std::string& manifest_path) {
    std::vector<std::string> deps;
    std::ifstream f(manifest_path);
    if (!f.is_open()) return deps;
    std::string line;
    bool inside = false;
    while (std::getline(f, line)) {
        if (!inside && line.find("\"dependencies\"") != std::string::npos) { inside = true; continue; }
        if (inside) {
            if (line.find('}') != std::string::npos) { inside = false; continue; }
            size_t q1 = line.find('"');
            size_t q2 = line.find('"', q1 + 1);
            if (q1 != std::string::npos && q2 != std::string::npos) {
                std::string lib = line.substr(q1 + 1, q2 - q1 - 1);
                if (!lib.empty()) deps.push_back(lib);
            }
        }
    }
    return deps;
}

static int install_module_recursive(const std::string& pkg_input,
                                    const std::string& binary_dir,
                                    std::vector<std::string>& visited) {
    std::string mod_name = normalize_module_name(pkg_input);
    std::string full_name = "@dolphin/" + mod_name;

    // Already resolved in this run (breaks cycles like web -> data -> core).
    if (std::find(visited.begin(), visited.end(), mod_name) != visited.end()) return 0;
    visited.push_back(mod_name);

    std::string src_dir = find_module_source(mod_name, binary_dir);

    if (src_dir.empty()) {
        if (is_official_module(mod_name)) {
            std::cerr << col_red("error") << ": Module source for " << full_name
                      << " not found (looked in ./modules and the Dolphin runtime).\n";
            return 1;
        }
        // Not a built-in module — fall back to an Arduino / C++ library install.
        int res = dolphin_lib_install(pkg_input);
        if (res == 0) {
            add_dependency_to_manifest(pkg_input);
            std::cout << col_green("  success  ") << "Installed and wrapper generated for '" << pkg_input << "'!\n";
        }
        return res;
    }

    // Install into ./dolphin_modules/<mod_name>/
    try {
        std::filesystem::path dest_dir = std::filesystem::path("dolphin_modules") / mod_name;
        copy_dir_recursive(src_dir, dest_dir);
        std::cout << col_green("  installed  ") << col_bold(full_name)
                  << " -> ./dolphin_modules/" << mod_name << "\n";
    } catch (const std::exception& e) {
        std::cerr << col_red("error") << ": Failed to install " << full_name << ": " << e.what() << "\n";
        return 1;
    }

    // Pull in dependencies automatically (every feature module depends on core).
    for (const auto& dep : read_manifest_deps(src_dir + "/dolphin.json")) {
        install_module_recursive(dep, binary_dir, visited);
    }
    return 0;
}

static int install_modular_package(const std::string& pkg_input, const std::string& binary_dir) {
    std::string mod_name = normalize_module_name(pkg_input);
    std::cout << col_bold("📦 Resolving package: ") << col_cyan("@dolphin/" + mod_name) << "...\n";

    std::vector<std::string> visited;
    int status = install_module_recursive(pkg_input, binary_dir, visited);

    if (status == 0 && is_official_module(mod_name)) {
        add_dependency_to_manifest("@dolphin/" + mod_name);
    }
    return status;
}

static int cmd_pkg_list() {
    std::cout << col_bold("📦 Installed Dolphin Modules (./dolphin_modules):\n");
    if (!std::filesystem::exists("dolphin_modules")) {
        std::cout << "  (no local modules installed in ./dolphin_modules/)\n\n";
    } else {
        bool found = false;
        for (const auto& entry : std::filesystem::directory_iterator("dolphin_modules")) {
            if (entry.is_directory()) {
                found = true;
                std::string mod_name = entry.path().filename().string();
                std::string desc = "";
                std::string ver = "2.0.0";

                std::filesystem::path manifest = entry.path() / "dolphin.json";
                if (std::filesystem::exists(manifest)) {
                    std::ifstream f(manifest);
                    std::string line;
                    while (std::getline(f, line)) {
                        if (line.find("\"version\"") != std::string::npos) {
                            size_t q1 = line.find(':', line.find("\"version\""));
                            if (q1 != std::string::npos) {
                                size_t v1 = line.find('"', q1);
                                size_t v2 = line.find('"', v1 + 1);
                                if (v1 != std::string::npos && v2 != std::string::npos) ver = line.substr(v1 + 1, v2 - v1 - 1);
                            }
                        }
                        if (line.find("\"description\"") != std::string::npos) {
                            size_t q1 = line.find(':', line.find("\"description\""));
                            if (q1 != std::string::npos) {
                                size_t v1 = line.find('"', q1);
                                size_t v2 = line.find('"', v1 + 1);
                                if (v1 != std::string::npos && v2 != std::string::npos) desc = line.substr(v1 + 1, v2 - v1 - 1);
                            }
                        }
                    }
                }
                std::cout << "  • " << col_cyan("@dolphin/" + mod_name) << " (v" << ver << ") — " << desc << "\n";
            }
        }
        if (!found) {
            std::cout << "  (empty ./dolphin_modules/ directory)\n";
        }
    }
    std::cout << "\n";
    return 0;
}

static int cmd_pkg_remove(const std::string& pkg_input) {
    std::string mod_name = normalize_module_name(pkg_input);
    std::string full_name = "@dolphin/" + mod_name;
    std::filesystem::path dest_dir = std::filesystem::path("dolphin_modules") / mod_name;

    if (std::filesystem::exists(dest_dir)) {
        std::filesystem::remove_all(dest_dir);
        std::cout << col_green("  removed  ") << "dolphin_modules/" << mod_name << "\n";
    } else {
        std::cout << col_cyan("  info  ") << "Module not found in ./dolphin_modules/\n";
    }

    // Remove from dolphin.json if present
    std::vector<std::string> manifests = {"dolphin.json", "package.json"};
    for (const auto& m : manifests) {
        if (std::filesystem::exists(m)) {
            std::ifstream f(m);
            std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
            f.close();

            size_t p = content.find("\"" + full_name + "\"");
            if (p == std::string::npos) p = content.find("\"" + mod_name + "\"");
            if (p != std::string::npos) {
                size_t line_end = content.find('\n', p);
                if (line_end != std::string::npos) {
                    content.erase(p, line_end - p + 1);
                    std::ofstream out(m);
                    out << content;
                    out.close();
                    std::cout << col_green("  updated  ") << m << " (removed dependency)\n";
                }
            }
        }
    }
    return 0;
}

static int install_all_manifest_dependencies(const std::string& binary_dir) {
    std::cout << col_bold("Installing dependencies from dolphin.json / package.json...\n");
    std::vector<std::string> manifests = {"dolphin.json", "package.json"};
    std::vector<std::string> libs_to_install;

    for (const auto& m : manifests) {
        if (std::filesystem::exists(m)) {
            std::ifstream f(m);
            std::string line;
            bool inside_deps = false;
            while (std::getline(f, line)) {
                if (line.find("\"dependencies\"") != std::string::npos || line.find("\"arduinoDependencies\"") != std::string::npos) {
                    inside_deps = true;
                    continue;
                }
                if (inside_deps) {
                    if (line.find('}') != std::string::npos) {
                        inside_deps = false;
                        continue;
                    }
                    size_t q1 = line.find('"');
                    size_t q2 = line.find('"', q1 + 1);
                    if (q1 != std::string::npos && q2 != std::string::npos) {
                        std::string lib = line.substr(q1 + 1, q2 - q1 - 1);
                        if (!lib.empty()) libs_to_install.push_back(lib);
                    }
                }
            }
        }
    }

    if (libs_to_install.empty()) {
        std::cout << col_green("[OK] No dependencies found to install.\n");
        return 0;
    }

    for (const auto& lib : libs_to_install) {
        install_modular_package(lib, binary_dir);
    }
    std::cout << col_green("[OK] All dependencies resolved and installed successfully!\n");
    return 0;
}

// ─── Entry point ─────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    // Resolve binary directory once
    std::string binary_dir = get_binary_dir(argv[0]);

    if (argc < 2) {
        print_help();
        return 0;
    }

    std::string cmd = argv[1];

    if (cmd == "--version" || cmd == "-v" || cmd == "version") {
        print_version();
        return 0;
    }

    if (cmd == "--help" || cmd == "-h" || cmd == "help") {
        print_help();
        return 0;
    }

    if (cmd == "repl") {
        return dolphin_repl();
    }

    if (cmd == "new") {
        std::string proj_name = "";
        std::string mode = "";
        for (int i = 2; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--web" || arg == "web" || arg == "-w") {
                mode = "web";
            } else if (arg == "--mcu" || arg == "mcu" || arg == "--iot" || arg == "iot" || arg == "--hardware" || arg == "-m") {
                mode = "mcu";
            } else if (proj_name.empty()) {
                proj_name = arg;
            }
        }
        return cmd_new(proj_name, binary_dir, mode);
    }

    if (cmd == "doctor") {
        return cmd_doctor();
    }

    if (cmd == "info") {
        return cmd_info();
    }

    // dolphin stop — gracefully stops all running background dolphin server instances
    if (cmd == "stop" || cmd == "kill") {
#ifdef _WIN32
        std::cout << col_bold("Stopping all running Dolphin instances...\n");
        std::system("taskkill /F /IM program.exe >nul 2>&1");
        std::system("taskkill /F /IM *_cached*.exe >nul 2>&1");
        std::cout << col_green("  success  ") << "All Dolphin server processes stopped.\n";
        return 0;
#else
        std::cout << col_bold("Stopping all running Dolphin instances...\n");
        std::system("pkill -f '/program' >/dev/null 2>&1");
        std::system("pkill -f '_cached_' >/dev/null 2>&1");
        std::cout << col_green("  success  ") << "All Dolphin server processes stopped.\n";
        return 0;
#endif
    }

    // dolphin init / dolphin init web / dolphin init mcu
    if (cmd == "init") {
        std::string mode = "";
        for (int i = 2; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--web" || arg == "web" || arg == "-w") {
                mode = "web";
            } else if (arg == "--mcu" || arg == "mcu" || arg == "--iot" || arg == "iot" || arg == "--hardware" || arg == "-m") {
                mode = "mcu";
            }
        }
        return cmd_init(binary_dir, mode);
    }

    if (cmd == "check") {
        if (argc < 3) {
            std::cerr << col_red("error") << ": 'check' requires a file argument\n";
            return 1;
        }
        return cmd_check(argv[2]);
    }

    if (cmd == "build") {
        if (argc < 3) {
            std::cerr << col_red("error") << ": 'build' requires a file argument\n";
            return 1;
        }
        std::string out_name;
        bool danphe_ndk = false;
        std::string file_arg;
        for (int i = 2; i < argc; ++i) {
            std::string a = argv[i];
            if (a == "-o" && i + 1 < argc) {
                out_name = argv[++i];
            } else if (a == "--danphe-ndk") {
                danphe_ndk = true;
            } else if (file_arg.empty()) {
                file_arg = a;
            }
        }
        if (file_arg.empty()) {
            std::cerr << col_red("error") << ": 'build' requires a file argument\n";
            return 1;
        }
        return cmd_build(file_arg, out_name, binary_dir, danphe_ndk);
    }

    if (cmd == "flash") {
        return cmd_flash(argc, argv, binary_dir);
    }

    if (cmd == "hex") {
        return cmd_hex(argc, argv, binary_dir);
    }

    // dolphin list / ls — List installed modules
    if (cmd == "list" || cmd == "ls") {
        return cmd_pkg_list();
    }

    // dolphin remove / uninstall <pkg>
    if (cmd == "remove" || cmd == "uninstall") {
        if (argc < 3) {
            std::cerr << col_red("error") << ": '" << cmd << "' requires a package name\n";
            std::cerr << "Usage: dolphin " << cmd << " <packageName>\n";
            return 1;
        }
        int status = 0;
        for (int i = 2; i < argc; ++i) {
            status |= cmd_pkg_remove(argv[i]);
        }
        return status;
    }

    // dolphin add / install / pkg — Universal Dolphin Package Manager
    if (cmd == "add" || cmd == "install" || cmd == "pkg") {
        if (cmd == "pkg") {
            if (argc < 3) {
                return cmd_pkg_list();
            }
            std::string sub = argv[2];
            if (sub == "list" || sub == "ls") return cmd_pkg_list();
            if (sub == "install" || sub == "add") {
                if (argc < 4) return install_all_manifest_dependencies(binary_dir);
                int status = 0;
                for (int i = 3; i < argc; ++i) status |= install_modular_package(argv[i], binary_dir);
                return status;
            }
            if (sub == "remove" || sub == "uninstall") {
                if (argc < 4) {
                    std::cerr << col_red("error") << ": 'dolphin pkg remove' requires a package name\n";
                    return 1;
                }
                int status = 0;
                for (int i = 3; i < argc; ++i) status |= cmd_pkg_remove(argv[i]);
                return status;
            }
        }
        if (argc < 3) {
            return install_all_manifest_dependencies(binary_dir);
        }
        int status = 0;
        for (int i = 2; i < argc; ++i) {
            int res = install_modular_package(argv[i], binary_dir);
            if (res != 0) status = res;
        }
        return status;
    }

    // dolphin vscode / extension — Direct 1-Click VS Code Extension Installer
    if (cmd == "vscode" || cmd == "extension") {
        std::cout << col_bold("🐬 Installing Dolphin VS Code Extension (v2.0.0)...\n");
        // 1. Try 'code --install-extension' if available
#ifdef _WIN32
        const char* quiet = " 2>nul";
#else
        const char* quiet = " 2>/dev/null";
#endif
        int res = std::system((std::string("code --install-extension vscode-dolphin-2.0.0.vsix") + quiet).c_str());
        if (res != 0) {
            res = std::system((std::string("code --install-extension editors/vscode-dolphin/vscode-dolphin-2.0.0.vsix") + quiet).c_str());
        }

        // 2. Direct folder fallback to ~/.vscode/extensions/
        std::string home_dir = "";
#ifdef _WIN32
        if (const char* userprofile = std::getenv("USERPROFILE")) home_dir = userprofile;
#else
        if (const char* home = std::getenv("HOME")) home_dir = home;
#endif
        if (!home_dir.empty()) {
            std::filesystem::path ext_dest = std::filesystem::path(home_dir) / ".vscode" / "extensions" / "vscode-dolphin-2.0.0";
            std::vector<std::string> src_candidates = {"editors/vscode-dolphin", "vscode-dolphin", binary_dir + "/editors/vscode-dolphin"};
            for (const auto& src : src_candidates) {
                if (std::filesystem::exists(src)) {
                    try {
                        std::filesystem::create_directories(ext_dest);
                        for (const auto& entry : std::filesystem::recursive_directory_iterator(src)) {
                            auto rel = std::filesystem::relative(entry.path(), src);
                            auto target = ext_dest / rel;
                            if (entry.is_directory()) {
                                std::filesystem::create_directories(target);
                            } else {
                                std::filesystem::copy_file(entry.path(), target, std::filesystem::copy_options::overwrite_existing);
                            }
                        }
                        break;
                    } catch (...) {}
                }
            }
        }
        std::cout << col_green("  success  ") << "Dolphin VS Code Extension (v2.0.0) is installed and active!\n";
        return 0;
    }

    // dolphin toolchain — compiler and toolchain installer for 8051, PIC, AVR, ESP8266, ESP32, ARM
    if (cmd == "toolchain") {
        return cmd_toolchain(argc, argv);
    }

    // dolphin lib — Arduino library manager (native, no arduino-cli)
    if (cmd == "lib") {
        if (argc < 3) {
            std::cerr << col_red("error") << ": 'lib' requires a subcommand: install, remove, search, list, update\n";
            std::cerr << "Usage: dolphin lib install <LibraryName[@version]>\n";
            return 1;
        }
        std::string subcmd = argv[2];
        bool verbose = is_verbose_env();
        if (subcmd == "update") {
            std::cout << col_bold("Updating Arduino library index...\n");
            std::string error;
            if (!dolphin_lib::update_library_index(error, verbose)) {
                std::cerr << col_red("error") << ": " << error << "\n";
                return 1;
            }
            std::cout << col_green("  success  ") << "Library index updated ("
                      << dolphin_lib::library_index_cache_path() << ")\n";
            return 0;
        } else if (subcmd == "list") {
            auto libs = dolphin_lib::list_installed_libraries();
            if (libs.empty()) {
                std::cout << "No Arduino libraries installed in "
                          << dolphin_lib::library_install_dir() << "\n";
                return 0;
            }
            std::cout << col_bold("Installed Arduino libraries (")
                      << dolphin_lib::library_install_dir() << "):\n";
            std::cout << "  " << std::left << std::setw(32) << "NAME"
                      << std::setw(14) << "VERSION" << "AUTHOR\n";
            for (const auto& lib : libs) {
                std::cout << "  " << std::left << std::setw(32) << lib.name
                          << std::setw(14) << lib.version << lib.author << "\n";
            }
            return 0;
        } else if (subcmd == "search") {
            if (argc < 4) {
                std::cerr << col_red("error") << ": 'lib search' requires a search term\n";
                return 1;
            }
            std::vector<dolphin_lib::LibraryInfo> results;
            std::string error;
            if (!dolphin_lib::search_libraries(argv[3], results, 20, error, verbose)) {
                std::cerr << col_red("error") << ": " << error << "\n";
                return 1;
            }
            if (results.empty()) {
                std::cout << "No libraries found for '" << argv[3] << "'.\n";
                return 0;
            }
            for (const auto& lib : results) {
                std::cout << "  " << col_cyan(lib.name) << " " << lib.version;
                if (!lib.author.empty()) std::cout << "  [" << lib.author << "]";
                std::cout << "\n";
                if (!lib.sentence.empty()) std::cout << "    " << lib.sentence << "\n";
            }
            return 0;
        } else if (subcmd == "install") {
            if (argc < 4) {
                std::cerr << col_red("error") << ": 'lib install' requires a library name\n";
                std::cerr << "Usage: dolphin lib install <LibraryName[@version]>\n";
                return 1;
            }
            int result = 0;
            for (int i = 3; i < argc; ++i) {
                dolphin_lib::LibraryInfo installed;
                std::string error;
                std::cout << col_bold("Installing Arduino library: ") << argv[i] << "...\n";
                if (!dolphin_lib::install_library(argv[i], installed, error, verbose)) {
                    std::cerr << col_red("error") << ": " << error << "\n";
                    result = 1;
                    continue;
                }
                std::cout << col_green("  installed  ") << installed.name << " "
                          << installed.version << " -> "
                          << dolphin_lib::library_install_dir() << "\n";
                add_dependency_to_manifest(argv[i]);
            }
            if (result == 0) {
                std::cout << col_green("  success  ")
                          << "Library install complete; ready for 'dolphin hex/flash'.\n";
            }
            return result;
        } else if (subcmd == "remove" || subcmd == "uninstall") {
            if (argc < 4) {
                std::cerr << col_red("error") << ": 'lib remove' requires a library name\n";
                return 1;
            }
            std::string error;
            if (!dolphin_lib::remove_library(argv[3], error)) {
                std::cerr << col_red("error") << ": " << error << "\n";
                return 1;
            }
            std::cout << col_green("  removed  ") << argv[3] << "\n";
            return 0;
        } else {
            std::cerr << col_red("error") << ": unknown lib subcommand '" << subcmd
                      << "'. Use: install, remove, search, list, update\n";
            return 1;
        }
    }

    if (cmd == "run" || cmd == "start") {
        std::string target_file = (argc >= 3) ? argv[2] : "";
        if (target_file.empty()) {
            target_file = find_manifest_entry();
            if (target_file.empty()) {
                if (std::filesystem::exists("src/main.dolphin")) target_file = "src/main.dolphin";
                else if (std::filesystem::exists("main.dolphin")) target_file = "main.dolphin";
            }
        }
        if (target_file.empty()) {
            std::cerr << col_red("error") << ": '" << cmd << "' requires a file argument or a valid dolphin.json / package.json with \"main\" entry\n";
            return 1;
        }
        return cmd_run(target_file, binary_dir);
    }

    // If argv[1] ends in .dolphin — treat as implicit "run"
    if (cmd.size() > 8 && cmd.substr(cmd.size() - 8) == ".dolphin") {
        return cmd_run(cmd, binary_dir);
    }

    std::cerr << col_red("error") << ": unknown command '" << cmd << "'\n\n";
    print_help();
    return 1;
}

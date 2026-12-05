# 🐬 Dolphin Language — AI Agent & Core Developer Architecture Manual

> **Purpose of this Document:**  
> This file is the single source of truth for **AI coding assistants** and **human engine contributors**. It explains the entire compiler pipeline, directory layout, and step-by-step instructions on **how to add new language features, syntax, standard library modules, and hardware targets** with zero regression.

---

## 🏛️ 1. Complete Compiler Pipeline & Architecture

Dolphin is a high-performance **transpiler-based language system** targeting C++17 for local/server runtimes and optimized Bare-Metal C for microcontrollers (AVR, PIC, ESP32, STM32, 8051).

```mermaid
flowchart TD
    A[Source File: *.dolphin] -->|Character Stream| B[Lexer: include/dolphin/lexer.hpp & src/compiler/lexer.cpp]
    B -->|Token Stream| C[Parser: include/dolphin/parser.hpp & src/compiler/parser.cpp]
    C -->|Abstract Syntax Tree| D[AST Nodes: include/dolphin/ast.hpp]
    D -->|AST Validation & Scope| E[Type & Semantic Checker: include/dolphin/checker.hpp & src/compiler/checker.cpp]
    E -->|Verified AST| F[Generator / Emitter: src/compiler/generator.cpp]
    F -->|C++17 Source Code| G[Generated Code: program.cpp]
    G -->|Host Compilation| H[Host C++ Compiler: g++ / clang++ / msvc]
    G -->|MCU Compilation| I[MCU Toolchain: arduino-cli / sdcc / avr-gcc]
    H --> J[Standalone Executable: *.exe / ELF]
    I --> K[Proteus / Hardware Binary: *.hex / *.bin]
```

---

## 📂 2. Project Directory Layout & File Roles

```
dolphin-language/
├── CMakeLists.txt                 # Modern CMake build definition for cross-platform builds
├── Makefile                       # Developer-friendly build, test, and release targets
├── README.md                      # Language showcase and documentation index
├── package.json                   # Package manifest & toolchain dependencies
│
├── include/dolphin/               # 📌 Compiler Public Header Files
│   ├── token.hpp                  # Token types (TOKEN_VAR, TOKEN_FN, TOKEN_MATCH, etc.)
│   ├── lexer.hpp                  # Tokenizer / Scanner class declarations
│   ├── ast.hpp                    # AST Node classes (Expressions, Statements, Declarations)
│   ├── parser.hpp                 # Pratt-parser & recursive descent declarations
│   ├── checker.hpp                # Semantic analyzer, symbol table, scope checker
│   └── utils.hpp                  # Shared string formatting and error reporting utilities
│
├── src/                           # 📌 Implementation Source Files
│   ├── cli/                       # CLI Binary Layer
│   │   ├── dolphin.cpp            # Main CLI entrypoint (`run`, `build`, `check`, `hex`, `flash`)
│   │   ├── repl.cpp               # Interactive REPL session engine
│   │   └── toolchain_installer.cpp# Multi-MCU toolchain installer (`pic`, `avr`, `esp32`, etc.)
│   └── compiler/                  # Core Compiler Engine
│       ├── lexer.cpp              # Lexical scanner implementation
│       ├── parser.cpp             # Recursive descent & Pratt operator precedence parser
│       ├── checker.cpp            # Semantic validation & type analysis
│       ├── generator.cpp          # C++17 & MCU C code generation
│       ├── lib_parser.cpp         # `import` dependency analysis and resolver
│       ├── transpiler.cpp         # Standalone transpiler entrypoint
│       └── utils.cpp              # Utility implementations
│
├── runtime/                       # 📌 Universal Runtime Engine (Target C++ Executables)
│   ├── dolphin_runtime.hpp        # Master runtime include
│   ├── core.hpp                   # Dynamic `var` tagged union, memory management, operators
│   ├── async.hpp                  # Non-blocking event loop (`EventLoop::instance()`)
│   ├── net.hpp                    # Socket networking: HTTP Server, TCPSocketClass, TCPServerClass
│   ├── websocket.hpp              # RFC 6455 WebSocket client/server implementation
│   ├── protocols.hpp              # Titan 24-byte binary protocol (`0x5442`)
│   ├── builtins.hpp               # Standard global functions (`print`, `len`, `range`, `sleep`)
│   ├── data.hpp                   # JSON, Math, Matrix (`MatrixClass`), Date API
│   ├── integrations.hpp           # High-level namespaces (`HTTP`, `WebSocket`, `Titan`, `WiFi`)
│   └── dolphin_hardware_runtime.hpp# Bare-metal MCU runtime (`pin`, `analog`, `pwm`, `sleep`)
│
├── tests/                         # 📌 Automated Test Suite
│   ├── run_tests.py               # Automated test runner with regex line validation
│   └── integration/               # Deterministic test cases (.dolphin) & expected (.expected)
│
├── docs/                          # 📌 Technical Documentation
│   ├── AI.md                      # This developer & AI agent architecture manual
│   ├── TOOLCHAIN.md               # Multi-MCU Toolchain & compilation guide
│   ├── PROTEUS.md                 # Proteus simulation guide
│   └── ...
│
└── scripts/                       # 📌 Maintenance & packaging scripts
    ├── install-windows.ps1        # Windows automated setup
    ├── install.sh                 # Unix/Linux/macOS automated setup
    └── generate_expected.py       # Baseline output generator
```

---

## 🛠️ 3. How to Add a New Feature to Dolphin (Exact Step-by-Step)

Whenever you add a new language feature (e.g. new keyword, operator, syntax, built-in function, or library namespace), follow this exact checklist:

### 🧩 Scenario A: Adding a New Syntax Keyword or Statement
*(Example: Adding a `match / case` pattern matching construct)*

1. **Step 1: Define Tokens (`include/dolphin/token.hpp`)**
   - Add new token enum items: `TOKEN_MATCH`, `TOKEN_CASE`.
   - Update `tokenTypeName()` to return their string representations.

2. **Step 2: Lexical Scanner (`src/compiler/lexer.cpp`)**
   - Add the keyword strings (`"match"`, `"case"`) to the keyword lookup table in `Lexer::identifier()`.

3. **Step 3: Define AST Nodes (`include/dolphin/ast.hpp`)**
   - Create the node struct:
     ```cpp
     struct MatchStmt : public Stmt {
         std::unique_ptr<Expr> condition;
         std::vector<std::pair<std::unique_ptr<Expr>, std::unique_ptr<BlockStmt>>> arms;
         std::string compile(CodegenContext& ctx) const override;
     };
     ```

4. **Step 4: Parser Parsing Logic (`src/compiler/parser.cpp`)**
   - Add a parse handler `Parser::matchStatement()` in `statement()`:
     ```cpp
     if (match(TOKEN_MATCH)) return matchStatement();
     ```

5. **Step 5: Semantic Analyzer (`src/compiler/checker.cpp`)**
   - In `StaticAnalyzer::checkStmt()`, add a handler for `MatchStmt` to validate variable scope and prevent unreachable cases.

6. **Step 6: Code Emitter / Generator (`src/compiler/generator.cpp`)**
   - Implement `MatchStmt::compile(CodegenContext& ctx)` to emit equivalent C++ switch/if-else chains:
     ```cpp
     std::string MatchStmt::compile(CodegenContext& ctx) const {
         // Emit clean C++ code
     }
     ```

7. **Step 7: Automated Integration Test (`tests/integration/`)**
   - Create `tests/integration/test_match.dolphin`.
   - Run `python tests/run_tests.py --generate tests/integration/test_match.dolphin`.
   - Run `python tests/run_tests.py` to verify 100% test pass.

---

### 🧩 Scenario B: Adding a New Built-in Function or Standard Namespace
*(Example: Adding a new `Crypto` module or `math.clamp(val, min, max)`)*

1. **Step 1: Runtime Implementation (`runtime/data.hpp` or `runtime/integrations.hpp`)**
   - Add the C++ struct and method:
     ```cpp
     struct CryptoNamespace {
         var sha256(const var& data) {
             return var(calculate_sha256(data.toString()));
         }
     };
     inline CryptoNamespace Crypto;
     ```

2. **Step 2: Register Built-in Namespace in Compiler (`src/compiler/checker.cpp` & `src/compiler/generator.cpp`)**
   - In `src/compiler/checker.cpp`, add `"Crypto"` to the `isBuiltin()` namespace whitelist so the compiler does not emit undeclared variable errors.
   - In `src/compiler/generator.cpp`, ensure `Crypto` is emitted as a native global symbol.

3. **Step 3: Test & Verify**
   - Add a test in `tests/integration/` and run `python tests/run_tests.py`.

---

## ⚙️ 4. Core Runtime Conventions (`var` Dynamic Type System)

All Dolphin variables at runtime are instances of the `var` class ([runtime/core.hpp](file:///d:/dolphin-cpp/dolphin-language/runtime/core.hpp)).

### Dynamic Types:
- `TYPE_NULL`: Represents `null` / uninitialized.
- `TYPE_BOOL`: `bool` value.
- `TYPE_INT`: `long long` 64-bit integer.
- `TYPE_DOUBLE`: `double` 64-bit float.
- `TYPE_STRING`: `std::string`.
- `TYPE_ARRAY`: `std::shared_ptr<std::vector<var>>`.
- `TYPE_OBJECT`: `std::shared_ptr<std::map<std::string, var>>`.
- `TYPE_FUNCTION`: `std::function<var(const std::vector<var>&)>`.
- `TYPE_PROMISE`: Thread-safe asynchronous promise.
- `TYPE_MATRIX`: Multi-dimensional tensor/matrix for ML and Robotics math.

### Key Rules for Writing Runtime Code:
1. **Thread-Safe Callbacks**: Networking threads (`HTTP`, `WebSocket`, `Titan`) MUST queue callbacks into `DolphinRuntime::EventLoop::instance().queueCallback(fn, args)` rather than executing them directly on raw background threads to avoid race conditions.
2. **Windows Winsock Initialization**: Always ensure `WSAStartup` is initialized in `dolphin_init()` in [runtime/builtins.hpp](file:///d:/dolphin-cpp/dolphin-language/runtime/builtins.hpp) on `_WIN32`.
3. **Copy Constructor Semantics**: `var` uses shared pointers for heap structures (`array_val`, `object_val`). Copying a `var` shares reference identity (JavaScript/Python reference semantics).

---

## 🧪 5. Testing & Verification Standard

Always run the full test suite after making any changes:

```bash
# Build the compiler
g++ -std=c++17 -O2 -static -Iinclude -Iinclude/dolphin -I. src/cli/dolphin.cpp src/cli/repl.cpp src/cli/toolchain_installer.cpp src/compiler/*.cpp -lws2_32 -o dolphin.exe

# Run test suite
python tests/run_tests.py
```

### Test Suite Output Verification:
The test runner compares stdout lines with `.expected` files:
- **Exact Line**: String matches verbatim.
- **Regex Line**: Lines beginning with `re:` (e.g. `re:Random float: \d+\.\d+`) are validated using full regex matching.

---

## 🚀 6. Golden Rules for AI Agents Working on this Repo

1. **Maintain Clean Directory Boundaries**: NEVER create loose `.cpp`, `.hpp`, or test `.dolphin` files in the root folder. Always place them in `src/`, `include/dolphin/`, `runtime/`, or `tests/integration/`.
2. **Never Break Existing Tests**: Before submitting any code, execute `python tests/run_tests.py` and ensure `[OK] All deterministic test suite(s) passed successfully!`.
3. **Keep Hardware Compatibility in Mind**: When modifying `generator.cpp`, ensure hardware generation (`generateHardwareCode`) remains compatible with minimal memory footprints for 8-bit PIC and AVR targets.
4. **Use Static Linking for Windows**: Windows builds require `-static -lws2_32` to avoid external DLL dependencies.

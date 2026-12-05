# Contributing to Dolphin Language

Dolphin project मा contribute गर्नु भएकोमा धन्यवाद! 🐬

---

## Development Setup

```bash
git clone https://github.com/Phuyalshankar/dolphin-language
cd dolphin-language
make -j4        # build
make test       # run test suite
```

## Repository Structure

```
dolphin-language/
├── dolphin.cpp             ← Main CLI entry point
├── lexer.cpp / lexer.hpp   ← Tokenizer
├── parser.cpp / parser.hpp ← Recursive-descent parser
├── ast.hpp                 ← AST node types
├── generator.cpp           ← C++ code generator (transpiler)
├── checker.cpp             ← Static type checker
├── repl.cpp                ← Interactive REPL
├── utils.cpp / utils.hpp   ← Shared utilities
├── dolphin_runtime.hpp     ← PC runtime (var, IO, async, etc.)
├── dolphin_hardware_runtime.hpp ← MCU runtime (Pin, WiFi, etc.)
├── runtime/                ← Modular runtime headers
├── examples/               ← Example .dolphin programs
├── vscode-dolphin/         ← VS Code extension
└── .github/workflows/      ← CI/CD
```

## Adding a Language Feature

1. **Lexer** (`lexer.cpp`): नयाँ keyword/token थप्नुस् `TOKEN_*` enum मा
2. **Parser** (`parser.cpp`): नयाँ syntax parse गर्ने function थप्नुस्
3. **AST** (`ast.hpp`): नयाँ node type define गर्नुस्
4. **Code Generator** (`generator.cpp`): AST → C++ emit गर्नुस्
5. **Test**: `test_<feature>.dolphin` र `test_<feature>.expected` बनाउनुस्
6. **Run tests**: `make test`

## Running Tests

```bash
make test                          # full suite
python3 run_tests.py               # same
./dolphin run examples/blink.dolphin  # manual test
```

Test file थप्न:
```bash
echo 'print("my output")' > test_myfeature.dolphin
echo 'my output'           > test_myfeature.expected
```

`run_tests.py` ले automatically `.dolphin` + `.expected` pair detect गर्छ।

## Code Style

- **C++17** standard
- Indent: **4 spaces** (no tabs in .cpp/.hpp)
- Header guards: `#pragma once`
- Error messages: always include line number — `"Parse error at line N: ..."`
- No `std::cout` in library code — use `std::cerr` for errors
- Keep `dolphin_runtime.hpp` self-contained (single-header)

## Commit Messages

```
type: short description

feat:     new language feature
fix:      bug fix
test:     add/fix tests
docs:     documentation only
refactor: no functional change
build:    Makefile / CI changes
```

## Submitting a PR

1. Fork गर्नुस्
2. Feature branch बनाउनुस्: `git checkout -b feat/my-feature`
3. Changes commit गर्नुस्
4. `make test` pass भएको verify गर्नुस्
5. PR खोल्नुस् `main` मा

---

## Questions?

Issue खोल्नुस् वा shankarphunyal@gmail.com मा email गर्नुस्।

# Dolphin-CPP Production & MCU/Toolchain Plan

## 1. Goal

Make `dolphin-cpp` production-ready, especially for IoT/MCU use cases, and remove the runtime dependency on `arduino-cli` by building our own toolchain manager and (eventually) native flasher.

The work is intentionally split into small, testable stages so another AI or developer can resume safely.

## 2. Current Baseline (already done)

### Compiler / runtime fixes
- Patro BS tables corrected in:
  - `runtime/patro.hpp`
  - `modules/core/include/patro.hpp`
  - `modules/patro/include/patro.hpp`
- CLI cache fixed for collisions by hashing source path/content, compiler build stamp, runtime headers and env flags.
- Process execution hardened: direct `_spawnv` on Windows and `fork`/`waitpid` on POSIX instead of shell strings for running built binaries.
- Static Windows build flags fixed (`-static -lws2_32 -lpthread`).
- Compiler validation improved: hex/binary literals and `break`/`continue` loop depth.
- Variable shadowing fixed (`count` etc. shadow built-ins safely).
- Native array/string/var methods expanded; object-stored method dispatch fixed (`has`, `find`, `findOne` for DB collections).
- Danphe NDK generator top-level state hoisted and initialization order preserved.
- Danphe C ABI harness added and passing.
- **MCU Pin bug fixed:** `Pin` now uses shared state so pins captured by value in callbacks update the original pin. Updated both PC simulation and hardware runtime:
  - `runtime/builtins.hpp`
  - `modules/core/include/builtins.hpp`
  - `dolphin_hardware_runtime.hpp`
  - `modules/mcu/include/dolphin_hardware_runtime.hpp`
  - `tests/integration/test_iot_sim.expected`

### Tests at this point
- Full deterministic suite state: **33 passed, 12 skipped** (skipped tests have no `.expected` file).
- `test_iot_sim` and `test_gpio` pass after the Pin fix.
- Danphe NDK harness passes:
  - `g++ -std=c++17 -O2 -pthread -I. tests/test_danphe_ndk_harness.cpp tests/test_danphe_ndk_generated.cpp -o tests/test_danphe_ndk_harness.exe -static -lws2_32 -lpthread`
  - output: `[PASS] Zero-Magic-Number Danphe-Native NDK C++ ABI & SISO bus verified!`

### Repo cleanup / hygiene done
- Removed tracked `editors/vscode-dolphin/node_modules` (4,528 files), `.vsix`, `.map`, `.exe`, `.db` artifacts and obsolete scratch docs/scripts.
- Updated `.gitignore`, CMake/Makefile version `2.0.0`, CI workflow, README, package version.
- Preserved user files: `blink_sketch/`, `solar-nodemcu/`, Danphe runtime/test files, `src/hex/blink.bin`.

### Phase 1 progress (direct toolchain)
- Added `src/cli/mcu_toolchain.hpp/.cpp`:
  - In-tree board registry (`uno`, `nano`, `mega`, `esp32`, `esp8266`, `stm32`, `8051`, `sdcc`, `pic`) with MCU/F_CPU/variant/protocol/speed/compiler metadata.
  - Toolchain discovery without executing `arduino-cli`: Dolphin-managed `~/.dolphin/toolchains/<family>` (`DOLPHIN_HOME` / `DOLPHIN_TOOLCHAIN_DIR`), existing Arduino15 package folders (`DOLPHIN_ARDUINO15`, `%LOCALAPPDATA%\Arduino15`, `~/.arduino15`, etc.), then PATH.
  - Direct AVR compile: compiles core + variant + generated sketch with `avr-g++`/`avr-gcc`, links ELF with LTO/GC-sections, runs `avr-objcopy` to Intel HEX. No shell; argv-vector process spawn.
  - Direct AVR upload with bundled/system `avrdude` (`-C`, `-p`, `-c`, `-P`, `-b`, `-D`, `-Uflash:w:...:i`).
  - Direct AVR toolchain installer downloads pinned Arduino AVR core 1.8.8, avr-gcc 7.3.0 and avrdude 8.0.0 with SHA-256 verification and extracts into `toolchains/avr/{platform,compiler,avrdude}`.
- `src/cli/dolphin.cpp`: `cmd_hex` and `cmd_flash` now use direct AVR build/upload when a toolchain is discovered; Arduino15-installed AVR core/compiler works without `arduino-cli` on PATH. Temporary `arduino-cli` fallback remains only for ESP32/ESP8266/STM32/SDCC paths not yet implemented directly.
- `src/cli/toolchain_installer.cpp`: rewritten without `arduino-cli`/winget/choco; supports `list`, `info`, `install`, `remove` using registry/discovery; AVR install works offline-first (reuses discovered toolchain) or downloads pinned assets.
- `src/compiler/utils.cpp`: fixed `inject_into_json_manifest` formatting/key detection (clean `toolchains` entries in manifests).
- Added `tests/test_mcu_toolchain.cpp` (registry, aliases, discovery, direct AVR hex build smoke test); added to CI Linux/macOS/Windows; build scripts updated for new source.
- Verified direct `dolphin hex tests/integration/test_gpio.dolphin uno` with `arduino-cli` absent from PATH, both with local Arduino15 AVR core and with a freshly installed Dolphin-managed AVR toolchain in a temp directory.
- Remaining Phase 1 work: direct compiler recipe for STM32 (pending local core), then remove temporary `arduino-cli` fallback.

### Pinned ESP8266/ESP32 installers & Phase 2 native flasher foundation (done)
- `install_toolchain()` in `src/cli/mcu_toolchain.cpp` now includes official pinned URLs and SHA-256 checksums for **`avr`**, **`esp8266` 3.1.2**, and **`esp32` 3.3.10** across Windows, Linux, and macOS (x64 & arm64).
- Added `src/cli/native_flasher.hpp/.cpp`: cross-platform serial transport (Windows/POSIX), Intel HEX parser, AVR STK500v1/Optiboot flash+verify protocol (**default** on `uno`/`nano` with `avrdude` fallback, verified on real ATmega328P `COM5`), and complete ESP8266/ESP32 native ROM serial bootloader flasher (**default** on `esp8266` with `upload.py` fallback, verified on real ESP8266EX `COM4`; `--native-flash` opt-in on `esp32` pending real hardware).
- `src/compiler/lexer.cpp`: strips optional UTF-8 BOM (`0xEF 0xBB 0xBF`).
- Added `tests/test_native_flasher.cpp` (mock Optiboot, Intel HEX, SLIP, ESP8266/ESP32 mock ROM flasher) and wired into CI Linux/macOS/Windows; **PASS** (0 warnings).

### Native library manager & direct ESP8266/ESP32 backends (done)
- `src/cli/library_manager.hpp/.cpp`: replaces `arduino-cli lib` (`update`, `list`, `search`, `install`, `remove`) using the public Arduino Library Index directly.
- `src/cli/mcu_toolchain.hpp/.cpp`: added `build_esp8266`/`upload_esp8266` and `build_esp32`/`upload_esp32` with parallel compilation, GCC response files for Windows quote-safe defines/linking, architecture-aware library resolution (checking already-matched libs first + local sketch header recursion), and platform-guard filtering.
- Verified `dolphin hex tests/integration/test_gpio.dolphin` directly without `arduino-cli` on `uno` (58,362B HEX), `esp8266` (284,928B BIN), and `esp32` (412,864B app BIN + bootloader + partitions + `boot_app0.bin`).
- Fixed UTF-8 test runner encoding (`tests/run_tests.py` + `tests/integration/test_rtsp_nvr.expected`); full deterministic suite: **33 passed, 0 failed, 12 skipped**; `test_mcu_toolchain` PASS (AVR, Arduino libs, ESP8266, ESP32, library manager); Danphe harness PASS.

### Arduino library bridge (direct AVR)
- Direct AVR build resolves/compiles installed Arduino libraries automatically: project/sketch `libraries/`, `DOLPHIN_ARDUINO_LIBS`/`DOLPHIN_LIBRARIES`, Arduino user libraries (`Documents/Arduino/libraries`, Arduino15/libraries, `~/.dolphin/libraries`) and core-bundled libraries (`Wire`, `SPI`, `EEPROM`, ...). Modern `src/` and legacy layouts supported; recursive header dependencies resolved.
- Fixed generator/library bridge for `var x = Lib(...)` (native C++ declarations + direct method calls, no-arg constructors safe) and AVR `var` numeric constructors (`float`/integer types).
- Verified `examples/dht_servo_demo.dolphin` (DHT + Servo + Adafruit_Sensor) direct AVR HEX build without `arduino-cli` on PATH.
- `dolphin lib` install/search/list/update/remove now uses native `src/cli/library_manager.cpp` (no `arduino-cli`).

### Important notes
- All changes may be **uncommitted**; check `git status` before continuing.
- Build command (Windows static):
  ```powershell
  g++ -std=c++17 -O2 -pthread -Wall -Wextra -Wno-unused-parameter `
    -Iinclude -Iinclude/dolphin -Iruntime -Isrc/compiler -Isrc/cli -I. `
    src/cli/dolphin.cpp src/cli/repl.cpp src/cli/toolchain_installer.cpp `
    src/cli/mcu_toolchain.cpp src/cli/library_manager.cpp src/cli/native_flasher.cpp `
    src/compiler/lexer.cpp src/compiler/parser.cpp src/compiler/checker.cpp `
    src/compiler/generator.cpp src/compiler/lib_parser.cpp src/compiler/utils.cpp `
    -o dolphin.exe -static -lws2_32 -lpthread
  ```
- Test command:
  ```powershell
  $env:DOLPHIN_RUNTIME='D:\dolphin-cpp\runtime'
  python tests/run_tests.py --bin dolphin.exe
  ```
- Do not delete user directories `blink_sketch/` or `solar-nodemcu/`.

## 3. Main Problem to Solve: Remove `arduino-cli` Dependency

Currently `dolphin flash` and `dolphin hex` depend on external `arduino-cli`. That makes MCU support fragile and requires users to install/configure a large external tool.

We want `dolphin` itself to manage board support, compilation and flashing.

### Scope

#### Phase 1 — Direct toolchain, no `arduino-cli` invocation (highest priority)
1. Define a board registry in C++ (extend existing `boardFqbns` logic):
   - board id, FQBN equivalents, compiler family, MCU flags, upload protocol, core package URL.
2. Extend `dolphin toolchain install <board>`:
   - download and extract pinned board support package + compiler for host OS/arch.
   - store under `~/.dolphin/toolchains/<board>/` (or `DOLPHIN_HOME`).
   - support offline/error messages, checksum verification, resume/atomic install.
3. Replace `arduino-cli compile` calls in `src/cli/dolphin.cpp`:
   - invoke compiler directly (`avr-gcc`, `xtensa-esp32-elf-g++`, `xtensa-lx106-elf-g++`, `arm-none-eabi-g++`).
   - link against bundled board core libraries/headers.
   - generate `.hex`/`.bin` using board-specific recipe.
4. Replace `arduino-cli upload`:
   - first stage may call `avrdude`/`esptool` directly (no Arduino CLI).
   - later stage implements native protocols.
5. Keep `dolphin flash`/`dolphin hex` CLI compatibility.
6. Add clear failure diagnostics when a toolchain is missing or port is unavailable.

Acceptance criteria for Phase 1:
- `dolphin flash file.dolphin uno COM3` works with only Dolphin + downloaded AVR toolchain.
- ESP32/ESP8266 compile path works with direct compiler invocation.
- `arduino-cli` is not required on PATH.
- Unit tests for board registry/command construction and integration smoke tests.

#### Phase 2 — Own native flasher protocols
Implement in-tree protocols so external flasher tools are optional:
- ESP32/ESP8266 ROM serial bootloader protocol:
  - SLIP framing, sync, flash begin/data/end, checksum, reset.
- AVR STK500 / optiboot serial protocol.
- STM32 DFU or reuse `dfu-util` initially.
- Board port detection by USB VID/PID where possible.
- Firmware image assembly for ESP32 (bootloader + partition table + app).

#### Phase 3 — Eventually reduce Arduino core dependency
Current hardware runtime mimics Arduino APIs (`pinMode`, `digitalWrite`, `Serial`, `WiFi`).
Long-term:
- AVR: bare-metal/avr-libc HAL.
- ESP32: ESP-IDF HAL.
- STM32: vendor HAL/LL.
This phase is optional until Phases 1–2 are stable.

## 4. MCU / IoT Hardening (parallel work)

1. Add hardware-in-loop test checklist and scripts for at least:
   - Arduino Uno/Nano (AVR)
   - ESP32
   - ESP8266 NodeMCU
2. Verify `dolphin_hardware_runtime.hpp` compiles under real Arduino/ESP toolchains.
3. Add more MCU tests around:
   - pin callbacks (already fixed shared-state bug)
   - input pull-up behavior
   - PWM/analog mapping
   - multiple pins and shared listeners
4. Improve `flash` / `hex` path handling, quoting, temp directory cleanup, and port validation.
5. Document supported boards, wiring, toolchain requirements and limitations.

## 5. Web / Production Hardening (after MCU Phase 1 or in parallel)

- Add TLS/reverse-proxy deployment guidance.
- Auth/session/CSRF/rate-limit helpers.
- SQLite/PostgreSQL drivers or documented DB limitations.
- HTTP/WebSocket parser fuzzing and load testing.
- Graceful shutdown, request limits, logging.

## 6. Test & Release Discipline

- Enable or document the 12 skipped tests (`tests/integration/test_async.dolphin`, `test_server.dolphin`, etc.).
- CI should run:
  - Linux, macOS, Windows build
  - full test suite
  - Danphe NDK harness
  - smoke tests
- Before release:
  - fresh build warning-free
  - deterministic tests pass
  - remove temporary logs/binaries/caches
  - update `context.md`

## 7. Working Rules for the Next AI

1. Read this file and `context.md` (if present) first.
2. Check `git status --short` and `git diff --stat`.
3. Preserve user-generated directories and Danphe files.
4. Prefer small commits/steps; test after every toolchain/flasher change.
5. Never remove `arduino-cli` from code paths until replacement has been tested on actual board recipes or a mocked toolchain.
6. Keep `dolphin_hardware_runtime.hpp` and `modules/mcu/include/dolphin_hardware_runtime.hpp` in sync.
7. Keep `runtime/*.hpp` and `modules/core/include/*.hpp` copies in sync when runtime behavior changes.
8. Write `context.md` at the end of the work session with exact current state, commands, decisions and next steps.

## 8. Immediate Next Steps

1. Fix `modules/core/include/builtins.hpp` / hardware copies verification (ensure sync after Pin fix).
2. Inspect `src/cli/toolchain_installer.cpp` and `cmd_flash`/`cmd_hex` in `src/cli/dolphin.cpp`; design direct toolchain abstraction.
3. Implement Phase 1 board registry + direct compiler path first for one board (prefer AVR/Uno or ESP32 depending on available local toolchain).
4. Add tests/mocks for command construction and failure handling.
5. Run targeted tests, then full deterministic suite.
6. Write `context.md` before finishing the session.

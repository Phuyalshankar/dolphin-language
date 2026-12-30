# Dolphin-CPP Work Context / AI Handoff

Last updated: 2026-12-30

## 1. Project

- Workspace: `D:\dolphin-cpp` (Windows, git repo, branch `main`).
- Language implementation: Dolphin `.dolphin` syntax transpiled to native C++17, compiled with `g++`.
- Runtime is header-only under `runtime/` and mirrored in `modules/core/include/`.
- CLI is in `src/cli/dolphin.cpp` (+ `repl.cpp`, `toolchain_installer.cpp`, `mcu_toolchain.cpp`).
- Compiler is in `src/compiler/` (`lexer.cpp`, `parser.cpp`, `checker.cpp`, `generator.cpp`, `lib_parser.cpp`, `utils.cpp`).
- MCU hardware runtime lives in:
  - `dolphin_hardware_runtime.hpp`
  - `modules/mcu/include/dolphin_hardware_runtime.hpp` (must stay identical)
  - PC simulation `Pin` lives in `runtime/builtins.hpp` and `modules/core/include/builtins.hpp`.
- Current user goal: make Dolphin production-ready/world-class, starting with MCU integration and removing `arduino-cli` dependency; long work split into phases.

## 2. Completed Work

### Compiler / CLI / Runtime fixes
- Patro BS calendar tables corrected in all copies:
  - `runtime/patro.hpp`, `modules/core/include/patro.hpp`, `modules/patro/include/patro.hpp`
  - 101 month rows sum correctly to 365/366; years 2081–2100 checked/corrected.
- CLI cache collision fixed in `src/cli/dolphin.cpp`:
  - cache filename is hash-based.
  - key includes absolute source path, source bytes, compiler version/build stamp, runtime header stamps, env flags (`DOLPHIN_FLAGS`, `DOLPHIN_CXX`, `DOLPHIN_PROD`).
- Direct binary execution:
  - Windows: `_spawnv`; POSIX: `fork`/`waitpid` in `run_program()`.
- Windows static build works:
  - `-static -lws2_32 -lpthread`
- Compiler validation:
  - `lexer.cpp`: invalid `0x`/`0b` literal digits rejected; unused variable removed.
  - `checker.cpp` + `include/dolphin/checker.hpp`: loop-depth tracking, invalid `break`/`continue` rejected, scope initializer fixes.
  - `generator.cpp`: declared variables shadow built-in mappings (`count` etc.); expanded native var methods; fixed Danphe NDK generation; fixed block newline emission.
- DB/object method dispatch fixed in `runtime/core.hpp` (and copied to `modules/core/include/core.hpp`):
  - `var::has()` dispatches stored object `"has"` function.
  - `var::find()` and `var::findOne()` dispatch stored collection functions, fixing DB collection CRUD.
- Danphe NDK work preserved/completed:
  - `runtime/danphe_core.hpp`, `include/dolphin/danphe_siso.hpp`, module copies added.
  - `modules/core/include/dolphin_runtime.hpp` includes Danphe optional block.
  - `tests/test_danphe_native_compat.dolphin` + `.expected`
  - `tests/test_danphe_ndk_generated.cpp`
  - `tests/test_danphe_ndk_harness.cpp`
  - Harness output: `[PASS] Zero-Magic-Number Danphe-Native NDK C++ ABI & SISO bus verified!`
- **MCU Pin bug fixed (latest work):**
  - Problem: `pin led_pin = pin(...)` captured by value in a callback lambda copied the `Pin` object, so writes inside the callback did not update the outer pin.
  - Fix: `Pin` now wraps shared state (`std::shared_ptr<State>` / shim `shared_ptr` on AVR) in:
    - `runtime/builtins.hpp`
    - `modules/core/include/builtins.hpp`
    - `dolphin_hardware_runtime.hpp`
    - `modules/mcu/include/dolphin_hardware_runtime.hpp`
  - Updated `tests/integration/test_iot_sim.expected`:
    - first LED read after button HIGH is now `true` (was stale `false`).
  - Verified `test_iot_sim` and `test_gpio` PASS.

### Tests updated
- Stale expectations updated:
  - `tests/integration/test_conversions.expected`
  - `test_count.expected`
  - `test_db.expected`
  - `test_functional.expected`
  - `test_object_rotate.expected`
  - `test_sip.expected`
  - `test_iot_sim.expected`
  - `tests/integration/test.expected` (LED change callback lines after Pin shared-state fix)
- Test source cleanup:
  - `test_db.dolphin`: removes `test_app.db` at start (hermetic).
  - `test_functional_crud.dolphin`: removes `test_crud_advanced.db` at end.
- Test state after direct AVR/ESP8266/ESP32 + native library manager work: full deterministic suite **33 passed, 0 failed, 12 skipped**; MCU toolchain unit/smoke tests PASS (AVR, Arduino library resolution, ESP8266, ESP32, native library manager); Danphe harness PASS.
- Fixed UTF-8 handling in `tests/run_tests.py` (`encoding="utf-8", errors="replace"`) and replaced cp1252 mojibake in `tests/integration/test_rtsp_nvr.expected` with real UTF-8 `🎥`.
- 12 skipped tests have no `.expected` file:
  - `test_async`, `test_async_exceptions`, `test_crud`, `test_event_driven`, `test_hl7`, `test_iot`, `test_matrix_ml`, `test_server`, `test_shifting`, `test_titan`, `test_titan_iot`, `test_ws`.

### Repo cleanup / hygiene
- Removed tracked `editors/vscode-dolphin/node_modules` (4,528 files), `.vsix`, `.map`, tracked `.exe`/`.db` binaries, obsolete fix scripts/docs (`README_FIXED.md`, `START_HERE.md`, `WHY_IT_BREAKS.md`, `fix.bat`, `fix-dolphin.ps1`, `RESTORE-IF-BROKEN.bat`).
- Updated `.gitignore` for node_modules, out, vsix, binaries, db, logs.
- Updated `CMakeLists.txt` version to `2.0.0`, `package.json` to `2.0.0`, Makefile Windows OS detection.
- Updated `.github/workflows/ci.yml`: Danphe harness step, macOS tests, MSYS2 Python.
- Updated README with Danphe bullet and CI badge fix.
- Preserved untracked user files:
  - `blink_sketch/`
  - `solar-nodemcu/`
  - `src/hex/blink.bin`
  - Danphe runtime/test files
  - `dolphin_modules/` (user installed modules, ignored)
- Local `dolphin.exe` was replaced with fresh static build; `dolphin_new.exe` and logs removed.

### Arduino library support for direct AVR builds (latest session)
- `src/cli/mcu_toolchain.cpp`: direct AVR build now resolves and compiles Arduino libraries:
  - Search roots: `<sketch>/libraries`, `<cwd>/libraries`, `DOLPHIN_ARDUINO_LIBS` / `DOLPHIN_LIBRARIES` path lists, `~/Documents/Arduino/libraries`, `%LOCALAPPDATA%/Arduino15/libraries`, `~/.dolphin/libraries`, and core-bundled `hardware/avr/<ver>/libraries` (Wire, SPI, EEPROM, ...).
  - Resolves `<Header.h>` includes from the sketch and recursively from library headers (e.g. `DHT_U.h` -> `Adafruit_Sensor.h`); supports modern `src/` layout and legacy root layout; compiles library `.c/.cpp/.S` sources with board flags and adds include paths.
- `src/compiler/generator.cpp`: fixed Arduino Library Bridge for `var x = Lib(...)` (parses as `TypedDeclStmt`): emits native C++ library object declarations (`DHT dht(...)`, `Servo myservo;` instead of malformed `Servo myservo()`) and direct method calls.
- `dolphin_hardware_runtime.hpp` (+ `modules/mcu/include/dolphin_hardware_runtime.hpp`): added AVR `var` numeric overloads (`float`, unsigned/short/char types) so library return values (e.g. `DHT::readTemperature()` float) are not swallowed by the generic AVR function-wrapper template.
- Verified `dolphin hex examples/dht_servo_demo.dolphin uno` compiles successfully **without `arduino-cli` on PATH**, resolving DHT_sensor_library + Servo + Adafruit_Unified_Sensor, producing a 62,752-byte HEX.
- `tests/test_mcu_toolchain.cpp` now also creates temporary Arduino libraries (including a recursive dependency) and verifies direct AVR library compile/link.
### Native Arduino library manager & direct ESP8266/ESP32 backends (latest session)
- `src/cli/library_manager.hpp/.cpp` (already wired into `dolphin.cpp`, `CMakeLists.txt`, `Makefile`, `install-windows.ps1`, `install.sh`):
  - Replaces `arduino-cli lib` (`update`, `list`, `search`, `install`, `remove`) using the public Arduino Library Index directly with on-disk JSON cache.
- `src/cli/mcu_toolchain.hpp/.cpp`:
  - `install_toolchain()` now supports **`avr`, `esp8266`, and `esp32`** with official pinned URLs and SHA-256 checksums for Windows, Linux, and macOS (x64 & arm64 for ESP32):
    - `avr`: Arduino AVR core 1.8.8, avr-gcc 7.3.0, avrdude 8.0.0.
    - `esp8266`: core 3.1.2, xtensa-lx106-elf-gcc 10.3 (`3.1.0-gcc10.3`), python3 (when not on PATH).
    - `esp32`: core 3.3.10, xtensa-esp-elf 14.2.0, `esp32-libs` 3.3.10, `esptool` v5.3.0.
  - Discovery helpers (`find_python_for_esp8266`, `find_esptool_for_esp32`, `find_esp32_sdk`) also search nested archive wrapper directories inside Dolphin-managed toolchains.
  - Extended `ToolchainLocation` with `sdk_dir` and `python_bin`; `discover_toolchain()` now locates ESP8266 `tools/sdk`, `python3`, `tools/upload.py`, and ESP32 `esp32-libs`/`esp32-arduino-libs` SDK and `esptool(.exe)`.
  - Fixed `find_compiler_in_arduino15()` to select the newest version directory via `version_greater()`.
  - Added simple `#ifdef`/`#elif`/`#else`/`#endif` platform-guard filtering (`__AVR__`, `ESP8266`, `ESP32`) in `collect_library_includes()`.
  - Fixed `resolve_arduino_libraries()` to:
    1. Recurse into local sketch headers (e.g. `dolphin_hardware_runtime.hpp`) so libraries they include are resolved.
    2. Check already-matched libraries before searching new ones (prevents `WiFi101` shadowing `WiFiClient.h` inside `ESP8266WiFi`/`WiFi`).
    3. Read `library.properties` `architectures=`, skip incompatible libraries, and prefer exact arch + matching library name.
  - Added parallel object compilation (`run_compile_jobs`), response-file helpers (`write_rsp_file`), and archiver helper (`archive_objects`).
  - Added `build_esp8266()` + `upload_esp8266()` (preprocesses `eagle.flash.4m2m.ld`/`eagle.app.v6.common.ld.h`, preserves `.cpp.o`/`.c.o` object filenames so `eagle.app.v6.common.ld` places code into Flash `.irom0.text` instead of 32KB IRAM, archives `core.a`, runs `elf2bin.py` with `eboot.elf`, uploads via `tools/upload.py`).
  - Added `build_esp32()` + `upload_esp32()` (uses SDK `@flags/*` response files, generates `partitions.bin` via `gen_esp32part` and `bootloader.bin` via `esptool elf2image`, copies `boot_app0.bin`, passes string-valued `-D` macros via `@defs.rsp` so Windows `_spawnv` preserves quotes, archives `core.a`, links with `@objs.rsp`, emits app `.bin` via `esptool elf2image`, uploads all 4 images via `esptool write-flash`).
- `src/cli/dolphin.cpp`:
  - `cmd_hex` and `cmd_flash` now dispatch `AVR`, `ESP8266`, and `ESP32` directly without `arduino-cli` (`arduino-cli` fallback remains only when direct toolchain isn't found or for STM32).
  - Added `is_verbose_env()` so `DOLPHIN_VERBOSE=0` disables verbose mode cleanly.
- `src/cli/toolchain_installer.cpp`: `dolphin toolchain info` displays `SDK dir` and `Python` when present.
- `tests/test_mcu_toolchain.cpp`: added direct ESP8266 and ESP32 build smoke tests (run whenever local toolchains are discovered).
- Verified end-to-end `dolphin hex tests/integration/test_gpio.dolphin <board>`:
  - `uno`: `src/hex/test_gpio.hex` (58,362 bytes) — PASS
  - `esp8266`: `src/hex/test_gpio.bin` (284,928 bytes) — PASS
  - `esp32`: `src/hex/test_gpio.bin` (412,864 bytes) + `test_gpio.bootloader.bin` (23,552 bytes) + `test_gpio.partitions.bin` (3,072 bytes) + `boot_app0.bin` — PASS
- **Real hardware verification (ESP8266EX on `COM4`, CH340 `VID_1A86&PID_7523`, 4MB Flash, MAC `68:c6:3a:d5:5a:f1`):**
  - `dolphin.exe flash examples/blink.dolphin esp8266 COM4` (zero `arduino-cli`):
    - Transpiled, compiled with `xtensa-lx106-elf-gcc`, generated `src/hex/blink.bin` (**281,920 bytes**, compressed 207,029 bytes).
    - Flashed at `0x00000000` in 18.4s (`Hash of data verified.`), hard reset via RTS.
    - Serial capture at `115200` baud after RTS reset printed **`Starting blink loop on pin 2...`** (total end-to-end 35s).
  - `dolphin.exe flash examples/blink.dolphin esp8266 COM4 --native-flash` (**zero `arduino-cli`, zero `esptool`, zero `upload.py`, zero `python` for upload**):
    - Flashed **first try** using Dolphin's native C++ SLIP ROM bootloader flasher (`flash_esp8266_native` in `src/cli/native_flasher.cpp`) in **44s total** (compile + flash + hard reset).
    - Serial capture at `115200` baud after RTS reset printed **`Starting blink loop on pin 2...`**.
- **Real hardware verification (Arduino ATmega328P on `COM5`, CH340 `VID_1A86&PID_7523`, signature `0x1E 0x95 0x0F`, Optiboot @ `115200`):**
  - `dolphin.exe flash <pin13_blink.dolphin> uno COM5 --native-flash` (**zero `arduino-cli`, zero `avrdude`**):
    - Transpiled, compiled directly with `avr-gcc` (**55,188 bytes** HEX).
    - Flashed & read-back verified page-by-page using Dolphin's native C++ STK500v1/Optiboot flasher (`src/cli/native_flasher.cpp`) with signature check (`0x1E 0x95 0x0F`).
    - Serial capture at `115200` baud printed **`Dolphin AVR native flash OK!`**.
### Phase 2 native serial flasher module (latest session)
- Added `src/cli/native_flasher.hpp/.cpp` (zero external dependencies):
  - `SerialTransport` abstract interface + real OS serial port (`WinSerialPort` with `\\.\COM*` support + `PosixSerialPort` using `termios`).
  - `parse_intel_hex()` / `load_intel_hex_file()` (handles `00`/`01`/`02`/`04` records, checksum validation, `0xFF` gap fill).
  - `flash_stk500v1()` / `flash_avr_hex_native()` (DTR/RTS reset pulse, `STK_GET_SYNC`, optional `STK_READ_SIGN` signature check, `STK_ENTER_PROGMODE`, page-by-page `STK_LOAD_ADDRESS`/`STK_PROG_PAGE`, optional `STK_READ_PAGE` verify, `STK_LEAVE_PROGMODE`).
  - ESP32/ESP8266 SLIP framing (`slip_encode`/`slip_decode`, `esp_read_slip_frame`), ROM command helpers (`esp_checksum`, `esp_build_command`), and full ROM serial bootloader flasher (`flash_esp_rom`, `flash_esp8266_native`, `flash_esp32_native`: auto-reset pulse, `ESP_SYNC`, `ESP_SPI_ATTACH` for ESP32, `FLASH_BEGIN`/`FLASH_DATA` in 1024B padded blocks/`FLASH_END`, hard reset).
- Wired `native_flasher.cpp` into `dolphin.cpp`, `CMakeLists.txt`, `Makefile`, `install-windows.ps1`, `install.sh`, and `.github/workflows/ci.yml`.
- `dolphin flash <file> uno|nano <port>` now uses the **native STK500v1 flasher by default** (verified on real ATmega328P `COM5`), automatically falling back to `avrdude` if native fails; pass `--use-avrdude` (or `DOLPHIN_NATIVE_FLASH=0`) to skip native, or `--native-flash` to disable fallback.
- `dolphin flash <file> esp8266 <port>` now uses the **native ESP8266 SLIP ROM bootloader flasher by default** (verified on real ESP8266EX `COM4`), automatically falling back to `upload.py` if native fails; pass `--use-esptool` (or `DOLPHIN_NATIVE_FLASH=0`) to skip native, or `--native-flash` to disable fallback.
- `dolphin flash <file> esp32 <port> --native-flash` (or `DOLPHIN_NATIVE_FLASH=1`) invokes the native ESP32 ROM bootloader flasher (`esptool` remains default until verified on physical ESP32 hardware).
- `src/compiler/lexer.cpp`: strips optional UTF-8 BOM (`0xEF 0xBB 0xBF`, e.g. PowerShell 5.1 `Set-Content -Encoding UTF8`). Verified with `dolphin.exe run`.
- Added `tests/test_native_flasher.cpp` (mock Optiboot bootloader, Intel HEX, bad checksum, verify failure, SLIP round-trip, ESP8266 & ESP32 mock ROM flashers including `SPI_ATTACH`, multi-segment, and ROM error status) — **PASS** (0 warnings).
- Build note: include `src/cli/native_flasher.cpp` when building `dolphin.exe`.

### Build command update (Windows static, 0 warnings)
```powershell
cd D:\dolphin-cpp
g++ -std=c++17 -O2 -pthread -Wall -Wextra -Wno-unused-parameter `
  -Iinclude -Iinclude/dolphin -Iruntime -Isrc/compiler -Isrc/cli -I. `
  src/cli/dolphin.cpp src/cli/repl.cpp src/cli/toolchain_installer.cpp `
  src/cli/mcu_toolchain.cpp src/cli/library_manager.cpp src/cli/native_flasher.cpp `
  src/compiler/lexer.cpp src/compiler/parser.cpp src/compiler/checker.cpp `
  src/compiler/generator.cpp src/compiler/lib_parser.cpp src/compiler/utils.cpp `
  -o dolphin.exe -static -lws2_32 -lpthread
```

- Note: `dolphin lib` CLI (`install/search/list/update/remove`) now uses `library_manager.cpp` directly (no `arduino-cli`).

### Phase 1 AVR direct toolchain (latest session)
- Added `src/cli/mcu_toolchain.hpp/.cpp` with board registry, toolchain discovery (Dolphin-managed -> Arduino15 -> PATH, no `arduino-cli` execution), argv-vector process runner, direct AVR compiler/linker/objcopy build, direct `avrdude` upload, and AVR toolchain installer (pinned core 1.8.8 / avr-gcc 7.3.0 / avrdude 8.0.0 with SHA-256 verification).
- `src/cli/dolphin.cpp`: `cmd_hex`/`cmd_flash` use direct AVR path when toolchain discovered; temporary `arduino-cli` fallback remains for other families; SDCC path runs `sdcc` directly.
- `src/cli/toolchain_installer.cpp`: rewritten for `list/info/install/remove` without `arduino-cli`/winget/choco.
- `src/compiler/utils.cpp`: fixed `inject_into_json_manifest` formatting/detection.
- `tests/test_mcu_toolchain.cpp` added and wired into CI; build scripts (`Makefile`, `CMakeLists.txt`, installer scripts) include `mcu_toolchain.cpp`.
- Verified `dolphin hex tests/integration/test_gpio.dolphin uno` works with `arduino-cli` removed from PATH using local Arduino15 AVR core and using a freshly installed Dolphin-managed temp toolchain (`DOLPHIN_TOOLCHAIN_DIR`); fresh installer downloaded and verified all 3 AVR assets.
- Generated test artifacts (`test_gpio_sketch/`, `src/hex/test_gpio*`) were temp scratch and must be cleaned.

## 3. Current Uncommitted Changes

Most changes are **uncommitted**. Run `git status --short` first; do not accidentally revert user work. Recently added documentation files:
- `plan.md` — detailed roadmap (Phase 1 remove arduino-cli, Phase 2 native flasher, Phase 3 HAL).
- `context.md` — this handoff file.

Untracked user/Danphe files include `blink_sketch/`, `solar-nodemcu/`, `runtime/danphe_core.hpp`, `include/dolphin/danphe_siso.hpp`, `modules/core/include/danphe_core.hpp`, `modules/core/include/danphe_siso.hpp`, `tests/test_danphe_*`.

## 4. Build & Test Commands

Build (Windows static, expected 0 warnings):
```powershell
cd D:\dolphin-cpp
g++ -std=c++17 -O2 -pthread -Wall -Wextra -Wno-unused-parameter `
  -Iinclude -Iinclude/dolphin -Iruntime -Isrc/compiler -Isrc/cli -I. `
  src/cli/dolphin.cpp src/cli/repl.cpp src/cli/toolchain_installer.cpp `
  src/cli/mcu_toolchain.cpp src/cli/library_manager.cpp `
  src/compiler/lexer.cpp src/compiler/parser.cpp src/compiler/checker.cpp `
  src/compiler/generator.cpp src/compiler/lib_parser.cpp src/compiler/utils.cpp `
  -o dolphin.exe -static -lws2_32 -lpthread
```

MCU toolchain & library manager unit/smoke tests:
```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -Isrc/cli `
  tests/test_mcu_toolchain.cpp src/cli/mcu_toolchain.cpp src/cli/library_manager.cpp `
  -o tests/test_mcu_toolchain.exe -static -lpthread
.\tests\test_mcu_toolchain.exe
```

Test:
```powershell
$env:DOLPHIN_RUNTIME='D:\dolphin-cpp\runtime'
python tests/run_tests.py --bin dolphin.exe
# single filter:
python tests/run_tests.py --bin dolphin.exe --filter iot_sim --verbose
```

Danphe harness:
```powershell
g++ -std=c++17 -O2 -pthread -I. tests/test_danphe_ndk_harness.cpp tests/test_danphe_ndk_generated.cpp -o tests/test_danphe_ndk_harness.exe -static -lws2_32 -lpthread
.\tests\test_danphe_ndk_harness.exe
```

## 5. Key Decisions / Constraints

- Do not lose user uncommitted Danphe NDK work or user directories.
- Keep duplicate runtime headers in sync when editing:
  - `runtime/core.hpp` ↔ `modules/core/include/core.hpp`
  - `runtime/builtins.hpp` ↔ `modules/core/include/builtins.hpp`
  - `runtime/patro.hpp` ↔ `modules/core/include/patro.hpp` ↔ `modules/patro/include/patro.hpp`
  - `dolphin_hardware_runtime.hpp` ↔ `modules/mcu/include/dolphin_hardware_runtime.hpp`
- `arduino-cli` removal is mostly complete for Phase 1: AVR, ESP8266, and ESP32 direct compile/upload are implemented and verified without `arduino-cli`, and `dolphin lib` uses the native `library_manager.cpp`. Temporary `arduino-cli` fallback remains only for STM32 (or when a direct toolchain is missing).
- `dolphin toolchain` no longer invokes `arduino-cli`/winget/choco; it uses `mcu_toolchain` registry/discovery and direct downloads (AVR installer implemented; other families report next-step error).
- Build output/cache directories are ignored: `.dolphin/cache/`, `*.exe`, logs, etc.
- Local environment has `g++` and Python, but no `make`, `cmake`, `clang++`, or `arduino-cli` confirmed; external board toolchains not tested on hardware.
- Windows PowerShell redirection can create UTF-16 logs; prefer Python or explicit `-Encoding`.
- Root `dolphin.exe` is ignored/untracked local build; source changes require rebuild to update it.

## 6. Next Steps (Phase 1 remaining & Phase 2)

1. Reread `plan.md`; check `git status`.
2. Hardware-in-loop test ESP8266/ESP32 `--native-flash` on real boards (`COM4` ESP8266EX & ESP32 Dev Module); once verified, promote native ESP ROM flasher to default with `upload.py`/`esptool` fallback.
3. Add USB VID/PID serial port auto-detection helper.
4. Direct compiler/uploader support for STM32 (once a local STM32 core/toolchain is available for verification), then remove the temporary `arduino-cli` fallback completely.
5. Enable or document the 12 skipped integration tests.

## 7. Known Caveats / Risks

- `dolphin_modules/` contains user-installed copies of old module headers (data, mcu, web, ub, etc.). CLI compile flags put `dolphin_modules/*/include` before runtime include dirs, so stale project modules can shadow updated runtime headers. Verify this when testing locally; consider warning/update mechanism.
- MCU hardware runtime for AVR is best-effort and depends on libstdc++ STL availability/ArduinoSTL shim; ESP32/ESP8266/STM32 are primary targets.
- `dolphin_hardware_runtime.hpp` (+ synced `modules/mcu/include/dolphin_hardware_runtime.hpp`) now includes zero-heap **Native Titan-Bus MCU protocol** (`Titan.*`), byte-for-byte compatible with `D:\titan-bus` (`everest-bus v2.0.0`):
  - **6-byte SISO** (`'S','I', reg_hi, reg_lo, val_hi, val_lo`), **7-byte Secure SISO** (`'S','S', token, ...` with XOR mask `(token << 8) | token`), and **24-byte Macro** (`'T','B'`, `cmd < 64` fixed).
  - API: `Titan.init(nodeId)`, `Titan.siso(reg, val)` / `Titan.emitSiso(reg, val)`, `Titan.emitSecureSiso(reg, val, token)`, `Titan.bindPin(reg, pin)`, `Titan.autoGpio(bool)`, `Titan.echoAck(bool)`, `Titan.onSiso(cb)`, `Titan.onPacket(cb)`, `Titan.write(reg, val)`, `Titan.read(reg)`, `Titan.poll()` (auto-polled inside `DolphinRuntime::pollPins()`).
  - Memory budget: `<160B` static SRAM on AVR (`RING_SZ=64`, `MAX_BINDS=8`, `MAX_REGS=8`); larger on ESP8266/ESP32 (`256/32/64`).
  - Verified compiling cleanly on **`uno` (AVR)**, **`esp8266`**, and **`esp32`**.
  - Note: in external `D:\titan-bus\cpp\TitanMicroBus_Arduino.h` line 178, `cmd < 32` should be `cmd < 64` (left untouched outside this repo).
- **Direct `.dolp` capsule flashing + in-PROGMEM `DLS1` Backend VM + gzip CSS bundling (`src/cli/dolphin.cpp`):**
  - `dolphin hex|flash <file.dolp> esp8266|esp32 [port] [--ap-ssid X] [--ap-pass Y] [--ssid S] [--pass P] [--css <file> ...]` bakes any Danphe `.dolp` (`DLS1` server bundle or raw UI capsule) into `PROGMEM` (`dolp_bundle.h`), runs an embedded **C++ `DLS1` Backend VM** straight out of `PROGMEM` (`0x07` `META_INFO`, `0x01` `REG_SCHEMA`, `0x02` `RULES_VM` bytecode interpreter with `ON_BOOT`/`ON_REG_CHANGE`/`ON_TIMER` & `SET_*`/`COPY`/`ADD`/`MUL`/`SUB`/`CMP_*_SKIP`/`START_TIMER`/`CANCEL_TIMER`/`BROADCAST_REG`, `0x03` `ROUTES` dispatcher, `0x05` `STORAGE` CSV export), plus **live `GET /sse`**, **`TCP :9091` 6-byte Titan-Bus SISO server**, `/api/status` (incl. `cssBytes`, `cssGzipped`), and `/api/siso`.
  - **Errorless CSS bundling for demos:** repeatable `--css <file>` concatenates & **gzip-9 compresses** stylesheets via a temp `.py` script (skips Windows `WindowsApps` Store stub, falls back to Arduino15 `python_bin`), auto-discovers sibling `dolphincss.css` / `dolphin-css.css` / `../ui/dolphincss.css`, serves `/dolphincss.css` & `/dolphin-css.css` with `Cache-Control: public, max-age=86400`, fails cleanly on missing flag values / missing CSS files / `--ap-pass < 8 chars`, and warns loudly if `boot.html.gz` links external CSS without `--css`.
  - AVR targets (`uno`/`nano`/`mega`) fail cleanly with an explicit Wi-Fi/flash-size error.
  - **Demo capsules stored in `examples/dolp/`:** `school.server.dolp` (342,854 B, 48-page School ERP with mobile `#side-rail` menu fix verified in `390x844` browser) and `solar.server.dolp` (183,794 B, 8-page Solar SCADA).
  - **ESP8266 HTTP reliability fixes:** replaced manual `if (written == 0) break;` streaming with core `httpServer.send_P()`, added `WIFI_NONE_SLEEP`, `WiFi.persistent(false)`, explicit `WiFi.softAPConfig(192.168.4.1)`, explicit `/`, `/index.html`, `/dolphincss.css`, `/dolphin-css.css` routes, and `[http]` + `heap=` Serial logging.
  - Verified on the real 8-page `examples/dolp/solar.server.dolp` (183,794 bytes, no `--css`, zero warnings):
    - `esp8266`: **500,640 bytes** `.bin` (~11KB smaller than `arduino-cli`'s 511,408B!) — **PASS**
    - `esp32`: **1,155,296 bytes** `.bin` (~6KB smaller than `arduino-cli`'s 1,161,728B!) + bootloader (23,552B) + partitions (3,072B) — **PASS**
    - **Real hardware (`COM4` ESP8266EX, `--native-flash` with ZERO `arduino-cli`/`node`/`esptool`/`upload.py`):** **PASS first try!** (`ESP_FLASH_END` fix verified on 500KB image!).
    - Serial boot output at `115200`: Titan-Bus `'SI'` + **`dolp ready: energy_scada (183794 B, dls1=true, regs=3, rules=1, routes=5) http://192.168.4.1 | tcp:9091 | /sse`**.
  - Verified on the **48-page `examples/dolp/school.server.dolp` (342,854 bytes, 12 DLS1 sections)** with `--css dolphin-css.css --css danphe-school.css` (`380,480 B` raw -> **`49,922 B` gzip-9**):
    - `esp8266` (`COM4`, `--native-flash`): **710,448 bytes** `.bin` (~17% of 4MB flash) — **PASS first try!** Confirmed working live on phone!
    - Serial boot output at `115200`: Titan-Bus `'SI'` + **`dolp ready: danphe_school (342854 B, dls1=true, regs=31, rules=1, routes=3, heap=35488, css=49922B gz) http://192.168.4.1 | tcp:9091 | /sse`** (AP `Danphe-School-48P`).
    - `esp32`: **1,353,968 bytes** `.bin` (`css-gz 380480 B -> 49922 B gzipped`) — **PASS**.
- `dolphin_hardware_runtime.hpp` currently uses Arduino API (`pinMode`, `digitalWrite`, `Serial`, etc.); full removal of Arduino cores requires Phase 3 HAL work.
- 12 skipped tests need enabling or documented intentional skip.
- `dolphin vscode` extension packaging currently depends on local `.vsix`/source copy; not part of current MCU focus.

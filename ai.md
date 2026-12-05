# ðŸ¬ Dolphin Ecosystem & Commercial Smart NVR Project AI Guide

à¤¯à¥‹ à¤«à¤¾à¤‡à¤² `D:\dolphin-cpp`, `D:\danphe-2`, à¤° `D:\nvr` à¤¬à¥€à¤šà¤•à¥‹ à¤¸à¤®à¥à¤¬à¤¨à¥à¤§, à¤‰à¤¦à¥à¤¦à¥‡à¤¶à¥à¤¯, à¤° à¤µà¥à¤¯à¤¾à¤µà¤¸à¤¾à¤¯à¤¿à¤• NVR à¤à¤ªà¥à¤²à¤¾à¤¯à¤¨à¥à¤¸à¤•à¥‹ à¤®à¤¾à¤¸à¥à¤Ÿà¤° à¤†à¤°à¥à¤•à¤¿à¤Ÿà¥‡à¤•à¥à¤šà¤° à¤—à¤¾à¤‡à¤¡ à¤¹à¥‹à¥¤

à¤ªà¥‚à¤°à¥à¤£ à¤µà¤¿à¤¸à¥à¤¤à¥ƒà¤¤ à¤—à¤¾à¤‡à¤¡à¤•à¥‹ à¤²à¤¾à¤—à¤¿ à¤¹à¥‡à¤°à¥à¤¨à¥à¤¹à¥‹à¤¸à¥: [D:\nvr\AI.md](file:///d:/nvr/AI.md)

---

## ðŸ“ à¤®à¥à¤–à¥à¤¯ à¤ªà¤¾à¤¥à¤¹à¤°à¥‚ (Core Workspace Paths)

1. **Commercial NVR Project**: `D:\nvr` (à¤µà¥à¤¯à¤¾à¤µà¤¸à¤¾à¤¯à¤¿à¤• NVR à¤à¤ªà¥à¤²à¤¾à¤¯à¤¨à¥à¤¸)
2. **Danphe-2 UI Framework**: `D:\danphe-2` (Samsung ThorVG + LVGL Native C++ UI Framework)
3. **Dolphin Language Core & Runtime**: `D:\dolphin-cpp` (Dolphin C++ Language Engine)
4. **Legacy NVR Backup**: `D:\nvr_old_backup` (à¤ªà¥à¤°à¤¾à¤¨à¥‹ à¤¬à¥à¤¯à¤¾à¤•à¤…à¤ª)

---

## ðŸŽ¯ à¤®à¥à¤–à¥à¤¯ à¤‰à¤¦à¥à¤¦à¥‡à¤¶à¥à¤¯ (Core Mission)
à¤¸à¤¸à¥à¤¤à¥‹ **Android TV Box (à¤°à¥‚. à¥«,à¥¦à¥¦à¥¦ - à¥§à¥¦,à¥¦à¥¦à¥¦)** à¤¤à¤¥à¤¾ Mini PC à¤²à¤¾à¤ˆ à¤µà¥à¤¯à¤¾à¤µà¤¸à¤¾à¤¯à¤¿à¤• **Smart NVR Appliance** à¤¬à¤¨à¤¾à¤‰à¤¨à¥‡, à¤œà¤¸à¤®à¤¾:
- **Dolphin Language C++** à¤° **Titan Protocol (0x5442)** à¤²à¥‡ à¥¨à¥ª/à¥­ RTSP à¤­à¤¿à¤¡à¤¿à¤¯à¥‹ à¤°à¤¿à¤²à¥‡ à¤—à¤°à¥à¤›à¥¤
- **Danphe-2 (ThorVG)** à¤²à¥‡ à¤Ÿà¤¿à¤­à¥€ à¤¸à¥à¤•à¥à¤°à¤¿à¤¨à¤®à¤¾ à¥¬à¥¦ FPS à¤¬à¤¿à¤¨à¤¾ à¤²à¥à¤¯à¤¾à¤— 4-à¤•à¥à¤¯à¤¾à¤®à¥‡à¤°à¤¾ à¤—à¥à¤°à¤¿à¤¡ à¤° à¥§à¥¦à¥¦ à¤µà¤°à¥à¤·à¥‡ à¤¨à¥‡à¤ªà¤¾à¤²à¥€ à¤®à¤¿à¤¤à¤¿/OSD à¤˜à¤¡à¥€ à¤°à¥‡à¤¨à¥à¤¡à¤° à¤—à¤°à¥à¤›à¥¤
- à¤µà¤¾à¤¸à¥à¤¤à¤µà¤¿à¤• à¤µà¥à¤¯à¤¾à¤µà¤¸à¤¾à¤¯à¤¿à¤• à¤²à¥‹à¤¡à¤®à¤¾ Dolphin, Titan, à¤° Danphe-2 à¤•à¥‹ à¤®à¥‡à¤®à¥‹à¤°à¥€, à¤¸à¥à¤ªà¤¿à¤¡, à¤° à¤¸à¥à¤Ÿà¥à¤°à¥‡à¤¸ à¤²à¤¿à¤®à¤¿à¤Ÿ (à¤•à¤®à¤œà¥‹à¤°à¥€/à¤¸à¤•à¥à¤·à¤®à¤¤à¤¾) à¤ªà¤°à¥€à¤•à¥à¤·à¤£ à¤¹à¥à¤¨à¥à¤›à¥¤

---

## ?? AI DIRECTIVE: DOLPHIN UB 2.0 & ZERO CUSTOM CSS POLICY

1. **Dolphin UB 2.0 In-Memory Engine (`@dolphin/ub` / `UB.compile()`) is EXTREMELY POWERFUL**:
   - Synthesizes OKLCH wide-gamut colors, 3D skeuomorphic hardware controls (faders, knobs), 2D declarative vectors, and 256 hardware animations in native C++ with <0.05ms speed.
2. **DO NOT WRITE MANUAL / CUSTOM CSS UNLESS ABSOLUTELY ESSENTIAL**:
   - 90%+ of all styling, layouts, cards, and UI components must be handled natively by **Dolphin UB 2.0** and **Danphe UI**.
   - Custom CSS is strictly reserved for rare cases where UB cannot represent the component.
3. **100% PURE `.dolphin` SOURCE CODE IN `src/`**:
   - No `.js`, `.py`, or `.cpp` source files in `src/`. All files must be `.dolphin`.
4. **OFFICIAL DOLPHIN CLI TOOLCHAIN**:
   - `dolphin init web` -> `dolphin install web ub titan` -> `import "@dolphin/web"` -> `dolphin build src/main.dolphin -o <exe>`
   - State managed natively via **Titan Bus (`0x5442`)** registers (`0 - 65535`).

---

## Video Editor & Universal Spatial Architecture (Latest)

- `video_editor.dolphin` / `video_editor.cpp` — Native Dolphin C++ Server with Everest Bus Relay
- `views/editor.html` — 60FPS Canvas video editor with Titan-Bus data binding
- Architecture: `video_editor.exe` (Port 8080 HTTP / WS, Port 9092 Titan TCP Relay)

---

## 🏔️ Titan Geometry Engine & Everest Bus (0x5442) Architecture

1. **Header-Only C++20 Core**: `runtime/titan_geometry_engine.hpp`
   - **Zero-Allocation 24-Byte Binary Framing**: Exact 24-byte Big-Endian header + CRC8 (`TITAN_SIGNATURE = 0x5442`).
   - **Zero JSON & Zero Modbus Policy**: Fast binary transport for machine-to-machine, SCADA, and PLC operations.
   - **Everest Bus 16-Bit Registers**: `0x0000 - 0xFFFF` mapping to rotational dials, tank levels, conveyor translation, opacity alarms.
2. **Native Binary Interaction Opcodes (120 FPS Relay)**:
   - `CMD_SPATIAL_SELECT` (`0x60`, 29B) — Single/multi selection.
   - `CMD_SPATIAL_DRAG` (`0x61`, 45B) — Sub-pixel smooth translation delta (`dx, dy, x, y, phase`).
   - `CMD_SPATIAL_SCALE` (`0x62`, 38B) — 8-handle gizmo resizing.
   - `CMD_SPATIAL_ROTATE` (`0x63`, 41B) — Pivot-based rotation angle.
   - `CMD_SPATIAL_CROP` (`0x64`, 45B) — Non-destructive bounding box clipping.
   - `CMD_SPATIAL_TRANSFORM` (`0x65`, 72B) — Full world matrix snapshot.
   - `CMD_EVEREST_REG_WRITE` (`0x66`, 30B) — 16-bit register update.
   - `CMD_SPATIAL_DUPLICATE` (`0x69`, 40B) — Zero-latency node cloning with offset.
   - `CMD_SPATIAL_DELETE` (`0x6A`, 28B) — Spatial node removal.
   - `CMD_SPATIAL_DRAW_PATH` (`0x6B`, 49B) — Vector CAD pen stream with stylus pressure.
3. **Browser vs. Titan Node Communication**:
   - **Browser Client**: Native WebSocket with `binaryType = "arraybuffer"` (transfers exact 0x5442 binary frames).
   - **Titan Nodes (PLC, SCADA, Hardware)**: Direct Raw TCP Relay on Port 9092.
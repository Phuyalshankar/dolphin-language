#pragma once
// ============================================================
//  Dolphin Language — Core Runtime Umbrella
//  @dolphin/core
// ------------------------------------------------------------
//  Always-present base of every Dolphin program:
//     core.hpp      — dynamic `var` type + runtime primitives
//     patro.hpp     — Bikram Sambat / Nepali calendar
//     async.hpp     — cooperative event loop
//     builtins.hpp  — print / Math / JSON / File / Geometry / Motion
//
//  Optional feature modules are pulled in ONLY when installed
//  (their headers are found on the include path). Dependency DAG:
//
//     @dolphin/core  (base)
//       ├── @dolphin/data   -> data.hpp    (templating + storage)
//       │     ├── @dolphin/web -> net.hpp, integrations.hpp,
//       │     │                    protocols.hpp, websocket.hpp
//       │     └── @dolphin/ub  -> ub.hpp (+ ub_icons.hpp)
//       ├── @dolphin/mcu    -> dolphin_hardware_runtime.hpp
//       └── @dolphin/titan  -> titan.hpp
// ============================================================

// ─── Core (unconditional) ───────────────────────────────────
#include "core.hpp"
#include "patro.hpp"
#include "async.hpp"
#include "builtins.hpp"

// ─── Optional modules (compiled only when installed) ────────
#if defined(__has_include)

  // @dolphin/data — templating + storage (required by web & ub)
  #if __has_include("data.hpp")
    #include "data.hpp"

    // @dolphin/web — HTTP / REST server (depends on data)
    #if __has_include("net.hpp")
      #include "net.hpp"
      #include "integrations.hpp"
      #include "protocols.hpp"
      #include "websocket.hpp"
    #endif

    // @dolphin/ub — reactive UI engine (depends on data)
    #if __has_include("ub.hpp")
      #include "ub.hpp"
    #endif
  #endif

#endif

// Danphe-Native Pro SISO & register bridge (optional)
#if __has_include("danphe_core.hpp")
  #include "danphe_core.hpp"
#endif

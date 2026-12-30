#pragma once
#if __has_include("full.hpp")
  #include "full.hpp"
#elif __has_include("dolphin/full.hpp")
  #include "dolphin/full.hpp"
#elif __has_include("runtime/full.hpp")
  #include "runtime/full.hpp"
#elif __has_include("core.hpp")
  #include "core.hpp"
#endif
#if __has_include("ub.hpp")
  #include "ub.hpp"
#elif __has_include("dolphin/ub.hpp")
  #include "dolphin/ub.hpp"
#elif __has_include("runtime/ub.hpp")
  #include "runtime/ub.hpp"
#endif
#if __has_include("danphe_core.hpp")
  #include "danphe_core.hpp"
#elif __has_include("runtime/danphe_core.hpp")
  #include "runtime/danphe_core.hpp"
#endif

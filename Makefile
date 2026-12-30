# ============================================================
# Dolphin Language — Universal Makefile
# ============================================================
# make            → build dolphin + transpiler
# make install    → build + install to ~/.local/bin
# make uninstall  → remove from ~/.local/bin
# make test       → run full test suite
# make run FILE=x → run a .dolphin file
# make release    → optimised release build (stripped)
# make clean      → remove build artefacts
# ============================================================

CXX      ?= g++
CXXFLAGS  = -std=c++17 -O2 -pthread -Wall -Wextra -Wno-unused-parameter -Iinclude -Iinclude/dolphin -Iruntime -Isrc/compiler -Isrc/cli -I.
LDFLAGS   =

# ── Override for debug builds ─────────────────────────────
ifdef DEBUG
  CXXFLAGS = -std=c++17 -g -O0 -pthread -Wall -Wextra -DDEBUG -Iinclude -Iinclude/dolphin -Iruntime -Isrc/compiler -Isrc/cli -I.
endif

# ── Release build (stripped, max optimisation) ────────────
ifdef RELEASE
  CXXFLAGS = -std=c++17 -O3 -pthread -DNDEBUG -flto -Iinclude -Iinclude/dolphin -Iruntime -Isrc/compiler -Isrc/cli -I.
  LDFLAGS  = -s
endif

# ── Auto-detect OS ────────────────────────────────────────
ifeq ($(OS),Windows_NT)
  UNAME_S := Windows
else
  UNAME_S := $(shell uname -s 2>/dev/null || echo Unknown)
endif
ifneq (,$(filter MINGW% MSYS% CYGWIN% Windows,$(UNAME_S)))
  EXT = .exe
  RM  = rm -f
  LIBS = -static -lws2_32 -lpthread
else
  EXT =
  RM  = rm -f
  LIBS = -lpthread
endif

DOLPHIN    = dolphin$(EXT)
TRANSPILER = transpiler$(EXT)

COMPILER_SRCS = src/compiler/lexer.cpp \
                src/compiler/parser.cpp \
                src/compiler/checker.cpp \
                src/compiler/generator.cpp \
                src/compiler/lib_parser.cpp \
                src/compiler/utils.cpp

DOLPHIN_SRCS    = src/cli/dolphin.cpp \
                  src/cli/repl.cpp \
                  src/cli/toolchain_installer.cpp \
                  src/cli/mcu_toolchain.cpp \
                  src/cli/library_manager.cpp \
                  src/cli/native_flasher.cpp \
                  $(COMPILER_SRCS)

TRANSPILER_SRCS = src/compiler/transpiler.cpp \
                  $(COMPILER_SRCS)

# ── Install paths ─────────────────────────────────────────
PREFIX      ?= $(HOME)/.local
BINDIR       = $(PREFIX)/bin
RUNTIME_DIR  = $(HOME)/.dolphin/runtime

.PHONY: all transpiler dolphin install uninstall test run release clean help

# ── Default target ────────────────────────────────────────
all: $(TRANSPILER) $(DOLPHIN)

$(TRANSPILER): $(TRANSPILER_SRCS)
	@echo "  CXX  $@"
	$(CXX) $(CXXFLAGS) -DBUILD_TRANSPILER_EXE $(TRANSPILER_SRCS) -o $@ $(LDFLAGS) $(LIBS)

$(DOLPHIN): $(DOLPHIN_SRCS)
	@echo "  CXX  $@"
	$(CXX) $(CXXFLAGS) $(DOLPHIN_SRCS) -o $@ $(LDFLAGS) $(LIBS)

# ── Install ───────────────────────────────────────────────
install: all
	@echo "Installing dolphin → $(BINDIR)/dolphin$(EXT)"
	@mkdir -p "$(BINDIR)"
	cp $(DOLPHIN) "$(BINDIR)/dolphin$(EXT)"
	chmod +x "$(BINDIR)/dolphin$(EXT)"
	@echo "Installing runtime headers → $(RUNTIME_DIR)"
	@mkdir -p "$(RUNTIME_DIR)"
	@cp -r runtime/*.hpp "$(RUNTIME_DIR)/" 2>/dev/null || true
	@cp dolphin_runtime.hpp "$(RUNTIME_DIR)/" 2>/dev/null || true
	@cp dolphin_hardware_runtime.hpp "$(RUNTIME_DIR)/" 2>/dev/null || true
	@echo ""
	@echo "✔  Dolphin installed. Add to PATH if needed:"
	@echo "   export PATH=\"$(BINDIR):\$$PATH\""
	@echo "   export DOLPHIN_RUNTIME=\"$(RUNTIME_DIR)\""

uninstall:
	@echo "Removing dolphin from $(BINDIR) ..."
	$(RM) "$(BINDIR)/dolphin$(EXT)" 2>/dev/null || true
	@echo "Removing runtime from $(RUNTIME_DIR) ..."
	rm -rf "$(RUNTIME_DIR)" 2>/dev/null || true
	@echo "✔  Dolphin uninstalled."

# ── Release build ─────────────────────────────────────────
release:
	$(MAKE) RELEASE=1 all

# ── Run a .dolphin file ───────────────────────────────────
run: all
ifndef FILE
	$(error Usage: make run FILE=<path/to/file.dolphin>)
endif
	./$(DOLPHIN) run $(FILE)

# ── Test suite ────────────────────────────────────────────
test: all
	python tests/run_tests.py

# ── Clean ────────────────────────────────────────────────
clean:
	$(RM) $(DOLPHIN) $(TRANSPILER) *.o
	$(RM) temp_dolphin_output.cpp temp_dolphin_output

# ── Help ─────────────────────────────────────────────────
help:
	@echo "Dolphin Language — Build Targets"
	@echo ""
	@echo "  make              Build dolphin + transpiler"
	@echo "  make install      Install to \$$PREFIX/bin (default: ~/.local/bin)"
	@echo "  make uninstall    Remove installed binary and runtime headers"
	@echo "  make run FILE=x   Run a .dolphin file (builds first)"
	@echo "  make test         Run the full test suite"
	@echo "  make release      Optimised release build (stripped)"
	@echo "  make clean        Remove build artefacts"
	@echo "  make DEBUG=1      Debug build (no optimisation, symbols)"
	@echo ""
	@echo "  CXX=$(CXX)  PREFIX=$(PREFIX)"

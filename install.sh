#!/usr/bin/env bash
# ============================================================
# Dolphin Language — Hardened installer (Linux / macOS)
# Usage:
#   curl -fsSL https://raw.githubusercontent.com/Phuyalshankar/dolphin-language/main/install.sh | bash
#
# Strategy (never breaks an existing working install):
#   1. If run inside a local source checkout -> build from local source
#   2. Otherwise -> download prebuilt GitHub Release tarball (NO git clone)
#   3. Fallback (if no release exists or --from-source) -> shallow clone
#      into a temp directory with core.autocrlf=false and build safely
# ============================================================
set -euo pipefail

REPO_URL="https://github.com/Phuyalshankar/dolphin-language"
INSTALL_DIR="${DOLPHIN_INSTALL_DIR:-$HOME/.dolphin}"
BIN_DIR="${DOLPHIN_BIN_DIR:-$HOME/.local/bin}"
RUNTIME_DIR="$INSTALL_DIR/runtime"
FROM_SOURCE=0

for arg in "$@"; do
  case "$arg" in
    --from-source) FROM_SOURCE=1 ;;
  esac
done

# ─── Colors ────────────────────────────────────────────────
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
BOLD='\033[1m'
NC='\033[0m'

info()    { echo -e "${CYAN}[dolphin]${NC} $*"; }
success() { echo -e "${GREEN}[OK]${NC} $*"; }
warn()    { echo -e "${YELLOW}[!]${NC} $*"; }
die()     { echo -e "${RED}[ERR]${NC} $*" >&2; exit 1; }

repair_header() {
  local hdr="$1"
  [[ -f "$hdr" ]] || return 0
  if grep -q '^#pragma once\\n' "$hdr"; then
    warn "Detected escaped '\\n' corruption in $hdr — repairing..."
    python3 - "$hdr" <<'PY'
import sys
p = sys.argv[1]
s = open(p, "r", encoding="utf-8").read()
s = s.replace("\\r\\n", "\n").replace("\\n", "\n")
open(p, "w", encoding="utf-8", newline="\n").write(s)
PY
    success "Repaired $hdr"
  fi
}

install_runtime_files() {
  local src_dir="$1"
  local dst_dir="$2"
  mkdir -p "$dst_dir"
  if [[ -d "$src_dir/runtime" ]]; then
    cp -r "$src_dir/runtime/"* "$dst_dir/" 2>/dev/null || true
  fi
  for hdr in dolphin_runtime.hpp dolphin_hardware_runtime.hpp; do
    if [[ -f "$src_dir/$hdr" && ! -f "$dst_dir/$hdr" ]]; then
      cp "$src_dir/$hdr" "$dst_dir/$hdr"
    fi
  done
  repair_header "$dst_dir/dolphin_runtime.hpp"
  repair_header "$dst_dir/dolphin_hardware_runtime.hpp"
  [[ -f "$dst_dir/dolphin_runtime.hpp" ]] || die "Missing dolphin_runtime.hpp in $dst_dir"
}

build_from_source() {
  local work_dir="$1"
  local out_bin="$2"
  command -v g++ &>/dev/null || die "Required tool not found: 'g++'. Please install it and retry."
  info "Compiler: $(g++ --version | head -1)"
  repair_header "$work_dir/dolphin_runtime.hpp"
  repair_header "$work_dir/runtime/dolphin_runtime.hpp"

  if [[ -f "$work_dir/src/cli/dolphin.cpp" ]]; then
    info "Building Dolphin (src/cli + src/compiler layout)..."
    g++ -std=c++17 -O2 -pthread -I"$work_dir" -I"$work_dir/include" -I"$work_dir/include/dolphin" -I"$work_dir/runtime" -I"$work_dir/src/compiler" -I"$work_dir/src/cli" \
      "$work_dir/src/cli/dolphin.cpp" \
      "$work_dir/src/cli/repl.cpp" \
      "$work_dir/src/cli/toolchain_installer.cpp" \
      "$work_dir/src/cli/mcu_toolchain.cpp" \
      "$work_dir/src/cli/library_manager.cpp" \
      "$work_dir/src/cli/native_flasher.cpp" \
      "$work_dir/src/compiler/lexer.cpp" \
      "$work_dir/src/compiler/parser.cpp" \
      "$work_dir/src/compiler/checker.cpp" \
      "$work_dir/src/compiler/generator.cpp" \
      "$work_dir/src/compiler/lib_parser.cpp" \
      "$work_dir/src/compiler/utils.cpp" \
      -lpthread -o "$out_bin"
  elif [[ -f "$work_dir/Makefile" ]]; then
    info "Building Dolphin with make..."
    make -C "$work_dir" -j"$(nproc 2>/dev/null || sysctl -n hw.logicalcpu 2>/dev/null || echo 2)" dolphin
    cp "$work_dir/dolphin" "$out_bin"
  else
    die "No Dolphin compiler source files found in $work_dir"
  fi
}

echo -e "${BOLD}"
echo "  Dolphin Language Installer"
echo "  =========================="
echo -e "${NC}"

TMP_ROOT=$(mktemp -d /tmp/dolphin_install_XXXXXX)
trap 'rm -rf "$TMP_ROOT"' EXIT

BUILT_BIN=""
SOURCE_DIR=""

# ─── Priority 1: Local source checkout ─────────────────────
if [[ -f "./src/cli/dolphin.cpp" ]]; then
  SOURCE_DIR="$(pwd)"
elif [[ -f "./dolphin-language/src/cli/dolphin.cpp" ]]; then
  SOURCE_DIR="$(pwd)/dolphin-language"
fi

if [[ -n "$SOURCE_DIR" ]]; then
  info "Found local source: $SOURCE_DIR"
  BUILT_BIN="$TMP_ROOT/dolphin"
  build_from_source "$SOURCE_DIR" "$BUILT_BIN"
elif [[ "$FROM_SOURCE" -eq 0 ]]; then
  # ─── Priority 2: Prebuilt GitHub Release (no git clone) ──
  OS_NAME="$(uname -s)"
  case "$OS_NAME" in
    Linux)  ASSET="dolphin-linux-x64.tar.gz" ;;
    Darwin) ASSET="dolphin-macos-arm64.tar.gz" ;;
    *)      ASSET="" ;;
  esac

  if [[ -n "$ASSET" ]] && command -v curl &>/dev/null; then
    ASSET_URL="$REPO_URL/releases/latest/download/$ASSET"
    info "Downloading prebuilt release ($ASSET, no git clone)..."
    if curl -fsSL "$ASSET_URL" -o "$TMP_ROOT/$ASSET"; then
      mkdir -p "$TMP_ROOT/extract"
      tar -xzf "$TMP_ROOT/$ASSET" -C "$TMP_ROOT/extract"
      FOUND_BIN=$(find "$TMP_ROOT/extract" -type f -name dolphin | head -1)
      if [[ -n "$FOUND_BIN" ]]; then
        chmod +x "$FOUND_BIN"
        BUILT_BIN="$FOUND_BIN"
        SOURCE_DIR="$(dirname "$FOUND_BIN")"
        success "Downloaded prebuilt Dolphin binary"
      fi
    else
      warn "Prebuilt release unavailable. Falling back to source build..."
    fi
  fi
fi

# ─── Priority 3: Fallback shallow clone in temp dir ────────
if [[ -z "$BUILT_BIN" ]]; then
  command -v git &>/dev/null || die "Required tool not found: 'git'. Please install it and retry."
  CLONE_DIR="$TMP_ROOT/src"
  info "Cloning source into temp directory (core.autocrlf=false)..."
  git clone --depth=1 -c core.autocrlf=false "$REPO_URL" "$CLONE_DIR"
  if [[ -f "$CLONE_DIR/src/cli/dolphin.cpp" ]]; then
    SOURCE_DIR="$CLONE_DIR"
  elif [[ -f "$CLONE_DIR/dolphin-language/src/cli/dolphin.cpp" ]]; then
    SOURCE_DIR="$CLONE_DIR/dolphin-language"
  else
    SOURCE_DIR="$CLONE_DIR"
  fi
  BUILT_BIN="$TMP_ROOT/dolphin"
  build_from_source "$SOURCE_DIR" "$BUILT_BIN"
fi

# ─── Install binary & runtime headers ──────────────────────
mkdir -p "$BIN_DIR"
cp "$BUILT_BIN" "$BIN_DIR/dolphin"
chmod +x "$BIN_DIR/dolphin"
success "Binary installed -> $BIN_DIR/dolphin"

install_runtime_files "$SOURCE_DIR" "$RUNTIME_DIR"
success "Runtime headers installed -> $RUNTIME_DIR"

# ─── PATH setup ────────────────────────────────────────────
SHELL_NAME="$(basename "${SHELL:-/bin/sh}")"
case "$SHELL_NAME" in
  bash) RC_FILE="$HOME/.bashrc" ;;
  zsh)  RC_FILE="$HOME/.zshrc"  ;;
  fish) RC_FILE="$HOME/.config/fish/config.fish" ;;
  *)    RC_FILE="$HOME/.profile" ;;
esac

if [[ -f "$RC_FILE" ]] && grep -q 'DOLPHIN_RUNTIME' "$RC_FILE"; then
  warn "Shell config already has DOLPHIN_RUNTIME — skipping."
else
  {
    echo ""
    echo "# Dolphin Language"
    echo "export PATH=\"$BIN_DIR:\$PATH\""
    echo "export DOLPHIN_RUNTIME=\"$RUNTIME_DIR\""
  } >> "$RC_FILE"
  success "Added to $RC_FILE"
fi

export PATH="$BIN_DIR:$PATH"
export DOLPHIN_RUNTIME="$RUNTIME_DIR"

# ─── Smoke test ────────────────────────────────────────────
info "Running smoke test..."
TMPFILE="$TMP_ROOT/smoke_test.dolphin"
echo 'println("Dolphin OK")' > "$TMPFILE"
OUTPUT=$("$BIN_DIR/dolphin" run "$TMPFILE" 2>&1) || die "Smoke test failed: $OUTPUT"
success "Smoke test passed: $OUTPUT"

echo ""
echo -e "${GREEN}${BOLD}Dolphin Language installed successfully!${NC}"
echo "  Reload your shell:  source $RC_FILE"
echo "  Check health:       $BIN_DIR/dolphin doctor"
echo ""

#!/usr/bin/env bash
# ============================================================
# Dolphin Language — One-line installer (Linux / macOS)
# Usage:
#   curl -fsSL https://raw.githubusercontent.com/Phuyalshankar/dolphin-language/main/install.sh | bash
# or after git clone:
#   chmod +x install.sh && ./install.sh
# ============================================================
set -euo pipefail

REPO_URL="https://github.com/Phuyalshankar/dolphin-language"
INSTALL_DIR="${DOLPHIN_INSTALL_DIR:-$HOME/.dolphin}"
BIN_DIR="${DOLPHIN_BIN_DIR:-$HOME/.local/bin}"
RUNTIME_DIR="$INSTALL_DIR/runtime"

# ─── Colors ────────────────────────────────────────────────
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
BOLD='\033[1m'
NC='\033[0m'

info()    { echo -e "${CYAN}[dolphin]${NC} $*"; }
success() { echo -e "${GREEN}[✔]${NC} $*"; }
warn()    { echo -e "${YELLOW}[!]${NC} $*"; }
die()     { echo -e "${RED}[✘]${NC} $*" >&2; exit 1; }

echo -e "${BOLD}"
echo "  🐬 Dolphin Language Installer"
echo "  ================================"
echo -e "${NC}"

# ─── Dependency check ──────────────────────────────────────
check_dep() {
  command -v "$1" &>/dev/null || die "Required tool not found: '$1'. Please install it and retry."
}

check_dep g++
check_dep git
check_dep make

CXX_VERSION=$(g++ --version | head -1)
info "Compiler: $CXX_VERSION"

# ─── Clone or update ───────────────────────────────────────
if [[ -d "$INSTALL_DIR/.git" ]]; then
  info "Updating existing installation in $INSTALL_DIR ..."
  git -C "$INSTALL_DIR" pull --ff-only
else
  info "Cloning from $REPO_URL ..."
  git clone --depth=1 "$REPO_URL" "$INSTALL_DIR"
fi

# ─── Build ─────────────────────────────────────────────────
info "Building Dolphin compiler (this may take ~30s) ..."
make -C "$INSTALL_DIR" -j"$(nproc 2>/dev/null || sysctl -n hw.logicalcpu 2>/dev/null || echo 2)" all

# ─── Install runtime headers ───────────────────────────────
info "Installing runtime headers to $RUNTIME_DIR ..."
mkdir -p "$RUNTIME_DIR"
cp -r "$INSTALL_DIR/runtime/"*.hpp "$RUNTIME_DIR/" 2>/dev/null || true
cp "$INSTALL_DIR/dolphin_runtime.hpp"          "$RUNTIME_DIR/" 2>/dev/null || true
cp "$INSTALL_DIR/dolphin_hardware_runtime.hpp" "$RUNTIME_DIR/" 2>/dev/null || true
cp -r "$INSTALL_DIR/runtime" "$RUNTIME_DIR/" 2>/dev/null || true

# ─── Install binary ────────────────────────────────────────
mkdir -p "$BIN_DIR"
cp "$INSTALL_DIR/dolphin" "$BIN_DIR/dolphin"
chmod +x "$BIN_DIR/dolphin"

success "Binary installed → $BIN_DIR/dolphin"

# ─── PATH setup ────────────────────────────────────────────
SHELL_NAME="$(basename "${SHELL:-/bin/sh}")"
RC_FILE=""
case "$SHELL_NAME" in
  bash) RC_FILE="$HOME/.bashrc" ;;
  zsh)  RC_FILE="$HOME/.zshrc"  ;;
  fish) RC_FILE="$HOME/.config/fish/config.fish" ;;
  *)    RC_FILE="$HOME/.profile" ;;
esac

PATH_LINE='export PATH="$HOME/.local/bin:$PATH"'
DOLPHIN_ENV='export DOLPHIN_RUNTIME='"\"$RUNTIME_DIR\""

if [[ -f "$RC_FILE" ]] && grep -q 'DOLPHIN_RUNTIME' "$RC_FILE"; then
  warn "Shell config already has DOLPHIN_RUNTIME — skipping."
else
  echo "" >> "$RC_FILE"
  echo "# Dolphin Language" >> "$RC_FILE"
  echo "$PATH_LINE"    >> "$RC_FILE"
  echo "$DOLPHIN_ENV"  >> "$RC_FILE"
  success "Added to $RC_FILE"
fi

export PATH="$BIN_DIR:$PATH"
export DOLPHIN_RUNTIME="$RUNTIME_DIR"

# ─── Smoke test ────────────────────────────────────────────
info "Running smoke test ..."
TMPFILE=$(mktemp /tmp/dolphin_test_XXXXXX.dolphin)
echo 'print("Dolphin OK")' > "$TMPFILE"
OUTPUT=$("$BIN_DIR/dolphin" run "$TMPFILE" 2>&1) || die "Smoke test failed: $OUTPUT"
rm -f "$TMPFILE"
success "Smoke test passed: $OUTPUT"

echo ""
echo -e "${GREEN}${BOLD}🎉 Dolphin Language installed successfully!${NC}"
echo ""
echo -e "  Reload your shell:  ${BOLD}source $RC_FILE${NC}"
echo -e "  Or start using now: ${BOLD}$BIN_DIR/dolphin --version${NC}"
echo ""
echo -e "  Quick start:"
echo -e "    echo 'print(\"Hello, Nepal!\")' > hello.dolphin"
echo -e "    dolphin run hello.dolphin"
echo ""

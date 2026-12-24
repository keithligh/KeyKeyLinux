#!/usr/bin/env bash
# Install KeyKey for Ubuntu. Default is a user install under ~/.local.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
PREFIX="${PREFIX:-$HOME/.local}"
SYSTEM=0

usage() {
  cat <<'EOF'
Usage: ./Packaging/ubuntu/install.sh [--system] [--prefix DIR]

  --system     Install to /usr (requires sudo)
  --prefix DIR Install prefix (default: ~/.local, or /usr with --system)
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --system) SYSTEM=1; PREFIX="/usr"; shift ;;
    --prefix) PREFIX="$2"; shift 2 ;;
    -h|--help) usage; exit 0 ;;
    *) echo "Unknown option: $1" >&2; usage >&2; exit 2 ;;
  esac
done

need_cmd() {
  command -v "$1" >/dev/null 2>&1 || {
    echo "Missing $1. On Ubuntu: sudo apt-get install -y $2" >&2
    exit 1
  }
}

need_cmd cargo "cargo"
need_cmd cc "build-essential"
need_cmd pkg-config "pkg-config"
pkg-config --exists gtk+-3.0 || { echo "Missing GTK 3 development files: sudo apt-get install -y libgtk-3-dev" >&2; exit 1; }
pkg-config --exists ibus-1.0 || { echo "Missing IBus development files: sudo apt-get install -y libibus-1.0-dev ibus" >&2; exit 1; }
pkg-config --exists sqlite3 || { echo "Missing SQLite development files: sudo apt-get install -y libsqlite3-dev" >&2; exit 1; }

make -C "$ROOT_DIR/Linux" -j"$(nproc)"

BINDIR="$PREFIX/bin"
LIBEXECDIR="$PREFIX/libexec"
DATADIR="$PREFIX/share/keykey"
APPDIR="$PREFIX/share/applications"
IBUSDIR="$PREFIX/share/ibus/component"

install_files() {
  install -d "$BINDIR" "$LIBEXECDIR" "$DATADIR/Databases" "$DATADIR/DataTables" "$APPDIR" "$IBUSDIR"
  install -m 0755 "$ROOT_DIR/build/keykey-cli" "$BINDIR/keykey-cli"
  install -m 0755 "$ROOT_DIR/build/keykey-pad" "$BINDIR/keykey-pad"
  install -m 0755 "$ROOT_DIR/build/keykey-preferences" "$BINDIR/keykey-preferences"
  install -m 0755 "$ROOT_DIR/build/keykey-setup" "$BINDIR/keykey-setup"
  install -m 0755 "$ROOT_DIR/build/ibus-engine-keykey" "$LIBEXECDIR/ibus-engine-keykey"
  for loc in zh_HK zh_TW zh_CN; do
    install -d "$PREFIX/share/locale/$loc/LC_MESSAGES"
    install -m 0644 "$ROOT_DIR/build/locale/$loc/LC_MESSAGES/keykey.mo" "$PREFIX/share/locale/$loc/LC_MESSAGES/keykey.mo"
  done
  install -m 0644 "$ROOT_DIR/Databases/KeyKeyLexicon.klm" "$DATADIR/Databases/KeyKeyLexicon.klm"
  install -m 0644 "$ROOT_DIR/DataTables/Relaxhk.cin" "$DATADIR/DataTables/Relaxhk.cin"
  install -m 0644 "$ROOT_DIR/DataTables/NewYale.cin" "$DATADIR/DataTables/NewYale.cin"
  install -m 0644 "$ROOT_DIR/Linux/data/keykey-setup.desktop" "$APPDIR/keykey-setup.desktop"
  install -m 0644 "$ROOT_DIR/Linux/data/keykey-pad.desktop" "$APPDIR/keykey-pad.desktop"
  install -m 0644 "$ROOT_DIR/Linux/data/keykey-preferences.desktop" "$APPDIR/keykey-preferences.desktop"
  sed "s|@LIBEXECDIR@|$LIBEXECDIR|g" "$ROOT_DIR/Linux/data/keykey.xml.in" > "$IBUSDIR/keykey.xml"
  # IBus only scans the system component directory by default.
  if [[ "$IBUSDIR" != "/usr/share/ibus/component" ]]; then
    if [[ -w /usr/share/ibus/component ]]; then
      sed "s|@LIBEXECDIR@|$LIBEXECDIR|g" "$ROOT_DIR/Linux/data/keykey.xml.in" > /usr/share/ibus/component/keykey.xml
    elif command -v sudo >/dev/null 2>&1; then
      sed "s|@LIBEXECDIR@|$LIBEXECDIR|g" "$ROOT_DIR/Linux/data/keykey.xml.in" | sudo tee /usr/share/ibus/component/keykey.xml >/dev/null
    fi
  fi
}

if [[ "$SYSTEM" -eq 1 ]]; then
  sudo bash -c "$(declare -f install_files); PREFIX='$PREFIX' BINDIR='$BINDIR' LIBEXECDIR='$LIBEXECDIR' DATADIR='$DATADIR' APPDIR='$APPDIR' IBUSDIR='$IBUSDIR' ROOT_DIR='$ROOT_DIR' install_files"
else
  install_files
fi

if command -v ibus >/dev/null 2>&1; then
  ibus write-cache >/dev/null 2>&1 || true
  ibus restart >/dev/null 2>&1 || true
fi

cat <<EOF
KeyKey for Ubuntu is installed.

Open 開始使用 KeyKey, or run: $BINDIR/keykey-setup
That window lets you try typing first, then add KeyKey to Ubuntu input sources.
After that, switch with Super+Space and type Cantonese, for example:
  mgoi [Space]  → 唔該
  neihou [Space] → 你好

User data lives in ~/.local/share/KeyKey
EOF

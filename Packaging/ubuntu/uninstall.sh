#!/usr/bin/env bash
set -euo pipefail

PREFIX="${PREFIX:-$HOME/.local}"
SYSTEM=0
PURGE=0

while [[ $# -gt 0 ]]; do
  case "$1" in
    --system) SYSTEM=1; PREFIX="/usr"; shift ;;
    --prefix) PREFIX="$2"; shift 2 ;;
    --purge-user-data) PURGE=1; shift ;;
    *) echo "Unknown option: $1" >&2; exit 2 ;;
  esac
done

remove_files() {
  rm -f "$PREFIX/bin/keykey-cli" "$PREFIX/bin/keykey-pad" "$PREFIX/bin/keykey-preferences" "$PREFIX/bin/keykey-setup"
  rm -f "$PREFIX/libexec/ibus-engine-keykey"
  rm -f "$PREFIX/share/applications/keykey-setup.desktop" "$PREFIX/share/applications/keykey-pad.desktop" "$PREFIX/share/applications/keykey-preferences.desktop"
  rm -f "$PREFIX/share/ibus/component/keykey.xml"
  rm -rf "$PREFIX/share/keykey"
  if [[ "$PREFIX" != "/usr" ]]; then
    if [[ -w /usr/share/ibus/component/keykey.xml || -w /usr/share/ibus/component ]]; then
      rm -f /usr/share/ibus/component/keykey.xml
    elif command -v sudo >/dev/null 2>&1; then
      sudo rm -f /usr/share/ibus/component/keykey.xml
    fi
  fi
}

if [[ "$SYSTEM" -eq 1 ]]; then
  sudo bash -c "PREFIX='$PREFIX' $(declare -f remove_files); remove_files"
else
  remove_files
fi

if [[ "$PURGE" -eq 1 ]]; then
  rm -rf "${XDG_DATA_HOME:-$HOME/.local/share}/KeyKey"
fi

if command -v ibus >/dev/null 2>&1; then
  ibus write-cache >/dev/null 2>&1 || true
  ibus restart >/dev/null 2>&1 || true
fi

echo "KeyKey for Ubuntu has been removed."

#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
make -C "$ROOT_DIR/Linux" -j"$(nproc)"
echo "Built:"
echo "  $ROOT_DIR/build/keykey-cli"
echo "  $ROOT_DIR/build/keykey-pad"
echo "  $ROOT_DIR/build/keykey-preferences"
echo "  $ROOT_DIR/build/keykey-setup"
echo "  $ROOT_DIR/build/ibus-engine-keykey"
echo "UX: floating bar, candidate panel, symbols, punctuation keyboard, eight preference tabs"

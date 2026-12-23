#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
export KEYKEY_DATA_DIR="${KEYKEY_DATA_DIR:-$ROOT_DIR}"
export KEYKEY_USER_DIR="${KEYKEY_USER_DIR:-$(mktemp -d /tmp/keykey-smoke-XXXX)}"
CLI="$ROOT_DIR/build/keykey-cli"

fail() { echo "SMOKE FAIL: $*" >&2; exit 1; }

"$CLI" --list-ims | grep -q "SmartCantonese" || fail "SmartCantonese missing"

out="$("$CLI" --keys "mgoi ")"
echo "$out" | grep -q "committed=唔該" || fail "mgoi did not commit 唔該: $out"

out="$("$CLI" --keys "neihou ")"
echo "$out" | grep -q "committed=你好" || fail "neihou did not commit 你好: $out"

out="$("$CLI" --im Generic-Relaxhk-cin --keys "ngo1")"
echo "$out" | grep -q "committed=我" || fail "RelaxHK ngo1 did not commit 我: $out"

out="$("$CLI" --im Generic-cj5-hk-cin --keys "a 1")"
echo "$out" | grep -q "committed=日" || fail "Cangjie 5 a did not commit 日: $out"

out="$("$CLI" --im Generic-NewYale-cin --keys "m1")"
echo "$out" | grep -q "committed=唔" || fail "NewYale m1 did not commit 唔: $out"

echo "SMOKE OK"

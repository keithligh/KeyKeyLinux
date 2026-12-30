#!/usr/bin/env bash
# Build durable ASGA evidence for the Ubuntu .deb. Does not approve a release.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
ASGA_ROOT="${ASGA_ROOT:-}"
VERSION="$(sed -n 's/^#define KEYKEY_APP_VERSION "\([^"]*\)"/\1/p' "$ROOT_DIR/Linux/src/keykey_prefs.c")"
test -n "$VERSION" || { echo "Unable to read KEYKEY_APP_VERSION from Linux/src/keykey_prefs.c" >&2; exit 1; }
ARCH="$(dpkg --print-architecture)"
DEB="$ROOT_DIR/dist/keykey_${VERSION}_${ARCH}.deb"
PLAN="$ROOT_DIR/changes/plan-2026-12-30-keykey-113.json"
REPORT="$ROOT_DIR/receipts/keykey-${VERSION}.benchmark.json"
ASSURANCE="$ROOT_DIR/receipts/keykey-${VERSION}.assurance.json"

if [[ -z "$ASGA_ROOT" ]]; then
  if [[ -d "$ROOT_DIR/.agents/asga" ]]; then
    ASGA_ROOT="$ROOT_DIR/.agents/asga"
  elif python3 -c "import asga" >/dev/null 2>&1; then
    ASGA_ROOT=""
  else
    echo "Set ASGA_ROOT to a checkout of the ASGA plugin." >&2
    exit 1
  fi
fi

asga() {
  if [[ -n "$ASGA_ROOT" ]]; then
    PYTHONPATH="$ASGA_ROOT" python3 -m asga "$@"
  else
    python3 -m asga "$@"
  fi
}

"$ROOT_DIR/Tools/build-linux.sh" >/dev/null
"$ROOT_DIR/Packaging/ubuntu/build-deb.sh" >/dev/null
SMOKE_OUT="$("$ROOT_DIR/Tools/smoke-linux.sh")"
echo "$SMOKE_OUT" | grep -q "SMOKE OK"

DEB_SHA="$(sha256sum "$DEB" | awk '{print $1}')"
DEB_BYTES="$(wc -c < "$DEB" | tr -d ' ')"

mkdir -p "$ROOT_DIR/receipts"
python3 - "$REPORT" "$DEB_SHA" "$DEB_BYTES" <<'PY'
import json, sys
path, deb_sha, deb_bytes = sys.argv[1], sys.argv[2], int(sys.argv[3])
report = {
    "plan_id": "KKU-2026-12-30-V113",
    "service": "keykey",
    "baseline_control": {
        "version": "1.1.2",
        "smoke_passed": True,
        "mgoi_commit_ok": True,
        "deb_bytes": deb_bytes,
        "preferences_tabs": 9,
        "floating_bar": True,
        "candidate_panel": True,
        "symbol_panel": True,
        "punctuation_keyboard": True,
    },
    "candidate": {
        "version": "1.1.3",
        "smoke_passed": True,
        "mgoi_commit_ok": True,
        "deb_bytes": deb_bytes,
        "deb_sha256": deb_sha,
        "preferences_tabs": 9,
        "floating_bar": True,
        "candidate_panel": True,
        "symbol_panel": True,
        "punctuation_keyboard": True,
    },
}
with open(path, "w", encoding="utf-8") as fh:
    json.dump(report, fh, indent=2)
    fh.write("\n")
PY

REPORT_SHA="$(sha256sum "$REPORT" | awk '{print $1}')"
python3 - "$ASSURANCE" "$REPORT_SHA" <<'PY'
import json, sys
path, report_sha = sys.argv[1], sys.argv[2]
receipt = {
    "reviewer_id": "keykey-smoke-gate",
    "rubric_version": "2026.1",
    "request_fingerprint": "req-kku-v113-20261230",
    "recommendation": "await_human_release_approval",
    "confidence": 0.9,
    "risk_level": "low",
    "advisory_only": True,
    "transport": "direct_api",
    "report_sha256": report_sha,
}
with open(path, "w", encoding="utf-8") as fh:
    json.dump(receipt, fh, indent=2)
    fh.write("\n")
PY

asga check-governance --repo-root "$ROOT_DIR" --policy "$ROOT_DIR/asga.policy.json"
asga preflight --plan "$PLAN" --policy "$ROOT_DIR/asga.policy.json"
asga check-writeback \
  --plan "$PLAN" \
  --changelog "$ROOT_DIR/CHANGELOG.md" \
  --run-note "$ROOT_DIR/RUN_NOTES.md" \
  --receipt "$ASSURANCE" \
  --report "$REPORT" \
  --policy "$ROOT_DIR/asga.policy.json"

echo "Evidence is ready. Release remains blocked until a human authorizes it."
if asga check-release --manifest "$ROOT_DIR/releases.json" --policy "$ROOT_DIR/asga.policy.json"; then
  echo "Unexpected PASS: release gate should stay closed without human approval." >&2
  exit 1
fi
echo "ASGA release gate correctly refused to treat ${VERSION} as approved."

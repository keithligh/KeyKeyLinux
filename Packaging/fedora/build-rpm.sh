#!/usr/bin/env bash
# Build a native Fedora Workstation (GNOME / IBus) .rpm package.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION="$(sed -n 's/^#define KEYKEY_APP_VERSION "\([^"]*\)"/\1/p' "$ROOT_DIR/Linux/src/keykey_prefs.c")"
test -n "$VERSION" || { echo "Unable to read KEYKEY_APP_VERSION from Linux/src/keykey_prefs.c" >&2; exit 1; }
ARCH="$(uname -m)"

need_cmd() {
  command -v "$1" >/dev/null 2>&1 || {
    echo "Missing $1" >&2
    exit 1
  }
}

need_cmd rpmbuild
need_cmd make
need_cmd msgfmt

make -C "$ROOT_DIR/Linux" -j"$(nproc)"

RPMTOP="$(mktemp -d /tmp/keykey-rpmbuild-XXXXXX)"
trap 'rm -rf "$RPMTOP"' EXIT
mkdir -p "$RPMTOP"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS}

rpmbuild -bb \
  --define "_topdir $RPMTOP" \
  --define "_kk_version $VERSION" \
  --define "_kk_root $ROOT_DIR" \
  "$ROOT_DIR/Packaging/fedora/keykey.spec"

BUILT_RPM="$RPMTOP/RPMS/${ARCH}/keykey-${VERSION}-1.${ARCH}.rpm"
test -f "$BUILT_RPM" || { echo "Expected RPM not found: $BUILT_RPM" >&2; exit 1; }

mkdir -p "$ROOT_DIR/dist"
OUT="$ROOT_DIR/dist/keykey-${VERSION}-1.${ARCH}.rpm"
cp -f "$BUILT_RPM" "$OUT"

(
  cd "$ROOT_DIR/dist"
  shopt -s nullglob
  pkgs=(keykey_"${VERSION}"_*.deb keykey-"${VERSION}"-*.rpm)
  sha256sum "${pkgs[@]}" > SHA256SUMS.txt
  sha256sum -c SHA256SUMS.txt >/dev/null
)

echo "Built $OUT"
echo "Built $ROOT_DIR/dist/SHA256SUMS.txt"
echo "Fedora Workstation users: double-click the .rpm (or run: sudo dnf install ./keykey-${VERSION}-1.${ARCH}.rpm)."

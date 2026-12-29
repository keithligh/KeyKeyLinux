#!/usr/bin/env bash
# Build a double-clickable Ubuntu .deb for desktop users.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION="$(sed -n 's/^#define KEYKEY_APP_VERSION "\([^"]*\)"/\1/p' "$ROOT_DIR/Linux/src/keykey_prefs.c")"
test -n "$VERSION" || { echo "Unable to read KEYKEY_APP_VERSION from Linux/src/keykey_prefs.c" >&2; exit 1; }
ARCH="$(dpkg --print-architecture)"
STAGE="$ROOT_DIR/dist/keykey_${VERSION}_${ARCH}"
OUT="$ROOT_DIR/dist/keykey_${VERSION}_${ARCH}.deb"

need_cmd() {
  command -v "$1" >/dev/null 2>&1 || {
    echo "Missing $1" >&2
    exit 1
  }
}

need_cmd dpkg-deb
need_cmd make
need_cmd msgfmt

make -C "$ROOT_DIR/Linux" -j"$(nproc)"

rm -rf "$STAGE"
mkdir -p \
  "$STAGE/DEBIAN" \
  "$STAGE/usr/bin" \
  "$STAGE/usr/libexec" \
  "$STAGE/usr/share/keykey/Databases" \
  "$STAGE/usr/share/keykey/DataTables" \
  "$STAGE/usr/share/applications" \
  "$STAGE/usr/share/ibus/component" \
  "$STAGE/usr/share/icons/hicolor/scalable/apps" \
  "$STAGE/etc/xdg/autostart" \
  "$STAGE/usr/share/doc/keykey" \
  "$STAGE/usr/share/mime/packages" \
  "$STAGE/usr/share/locale/zh_HK/LC_MESSAGES" \
  "$STAGE/usr/share/locale/zh_TW/LC_MESSAGES" \
  "$STAGE/usr/share/locale/zh_CN/LC_MESSAGES"

install -m 0755 "$ROOT_DIR/build/keykey-cli" "$STAGE/usr/bin/keykey-cli"
install -m 0755 "$ROOT_DIR/build/keykey-pad" "$STAGE/usr/bin/keykey-pad"
install -m 0755 "$ROOT_DIR/build/keykey-preferences" "$STAGE/usr/bin/keykey-preferences"
install -m 0755 "$ROOT_DIR/build/keykey-setup" "$STAGE/usr/bin/keykey-setup"
install -m 0755 "$ROOT_DIR/build/ibus-engine-keykey" "$STAGE/usr/libexec/ibus-engine-keykey"
install -m 0644 "$ROOT_DIR/Databases/KeyKeyLexicon.klm" "$STAGE/usr/share/keykey/Databases/KeyKeyLexicon.klm"
install -m 0644 "$ROOT_DIR/DataTables/Relaxhk.cin" "$STAGE/usr/share/keykey/DataTables/Relaxhk.cin"
install -m 0644 "$ROOT_DIR/DataTables/NewYale.cin" "$STAGE/usr/share/keykey/DataTables/NewYale.cin"
install -m 0644 "$ROOT_DIR/LICENSE.txt" "$STAGE/usr/share/keykey/LICENSE.txt"
install -m 0644 "$ROOT_DIR/THIRD_PARTY_NOTICES.md" "$STAGE/usr/share/keykey/THIRD_PARTY_NOTICES.md"
install -m 0644 "$ROOT_DIR/Linux/data/keykey-setup.desktop" "$STAGE/usr/share/applications/keykey-setup.desktop"
install -m 0644 "$ROOT_DIR/Linux/data/keykey-pad.desktop" "$STAGE/usr/share/applications/keykey-pad.desktop"
install -m 0644 "$ROOT_DIR/Linux/data/keykey-preferences.desktop" "$STAGE/usr/share/applications/keykey-preferences.desktop"
install -m 0644 "$ROOT_DIR/Linux/data/keykey-setup-autostart.desktop" "$STAGE/etc/xdg/autostart/keykey-setup.desktop"
install -m 0644 "$ROOT_DIR/Linux/data/keykey.svg" "$STAGE/usr/share/icons/hicolor/scalable/apps/keykey.svg"
install -m 0644 "$ROOT_DIR/README.md" "$STAGE/usr/share/doc/keykey/README.md"
install -m 0644 "$ROOT_DIR/LICENSE" "$STAGE/usr/share/doc/keykey/copyright"
install -m 0644 "$ROOT_DIR/THIRD_PARTY_NOTICES.md" "$STAGE/usr/share/doc/keykey/THIRD_PARTY_NOTICES.md"
install -m 0644 "$ROOT_DIR/Linux/data/keykey-cin.xml" "$STAGE/usr/share/mime/packages/keykey-cin.xml"
install -m 0644 "$ROOT_DIR/build/locale/zh_HK/LC_MESSAGES/keykey.mo" "$STAGE/usr/share/locale/zh_HK/LC_MESSAGES/keykey.mo"
install -m 0644 "$ROOT_DIR/build/locale/zh_TW/LC_MESSAGES/keykey.mo" "$STAGE/usr/share/locale/zh_TW/LC_MESSAGES/keykey.mo"
install -m 0644 "$ROOT_DIR/build/locale/zh_CN/LC_MESSAGES/keykey.mo" "$STAGE/usr/share/locale/zh_CN/LC_MESSAGES/keykey.mo"
sed "s|@LIBEXECDIR@|/usr/libexec|g" "$ROOT_DIR/Linux/data/keykey.xml.in" > "$STAGE/usr/share/ibus/component/keykey.xml"
sed "s|@ARCH@|$ARCH|g" "$ROOT_DIR/Packaging/ubuntu/debian/control" > "$STAGE/DEBIAN/control"
install -m 0755 "$ROOT_DIR/Packaging/ubuntu/debian/postinst" "$STAGE/DEBIAN/postinst"
install -m 0755 "$ROOT_DIR/Packaging/ubuntu/debian/prerm" "$STAGE/DEBIAN/prerm"
install -m 0755 "$ROOT_DIR/Packaging/ubuntu/debian/postrm" "$STAGE/DEBIAN/postrm"

# Desktop files should use the KeyKey icon.
sed -i 's/^Icon=.*/Icon=keykey/' \
  "$STAGE/usr/share/applications/keykey-pad.desktop" \
  "$STAGE/usr/share/applications/keykey-preferences.desktop"

mkdir -p "$ROOT_DIR/dist"
dpkg-deb --root-owner-group --build "$STAGE" "$OUT"
(
  cd "$ROOT_DIR/dist"
  shopt -s nullglob
  pkgs=(keykey_"${VERSION}"_*.deb keykey-"${VERSION}"-*.rpm)
  sha256sum "${pkgs[@]}" > SHA256SUMS.txt
  sha256sum -c SHA256SUMS.txt >/dev/null
)
echo "Built $OUT"
echo "Built $ROOT_DIR/dist/SHA256SUMS.txt"
echo "Desktop users: double-click the .deb, then follow 開始使用 KeyKey."

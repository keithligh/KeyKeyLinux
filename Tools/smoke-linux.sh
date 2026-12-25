#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
export KEYKEY_DATA_DIR="${KEYKEY_DATA_DIR:-$ROOT_DIR}"
# Always isolate smoke from leftover GUI profiles such as a NewYale user dir.
export KEYKEY_USER_DIR="$(mktemp -d /tmp/keykey-smoke-XXXX)"
CLI="$ROOT_DIR/build/keykey-cli"

fail() { echo "SMOKE FAIL: $*" >&2; exit 1; }

ims="$("$CLI" --list-ims)"
echo "$ims" | grep -q $'SmartCantonese\t智慧粵語' || fail "SmartCantonese zh-HK name mismatch: $ims"
echo "$ims" | grep -q $'SmartMandarin\t好打注音' || fail "SmartMandarin runtime name mismatch: $ims"
echo "$ims" | grep -q $'Generic-Relaxhk-cin\t鬆馳耶魯' || fail "RelaxHK zh-HK name mismatch: $ims"
echo "$ims" | grep -q $'Generic-NewYale-cin\t新耶魯' || fail "NewYale zh-HK name mismatch: $ims"

en_dir="$(mktemp -d /tmp/keykey-en-XXXX)"
cat > "$en_dir/com.keykeywin.KeyKey.plist" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>UiLanguage</key><string>en</string>
</dict></plist>
EOF
en_ims="$(KEYKEY_USER_DIR="$en_dir" "$CLI" --user-dir "$en_dir" --list-ims)"
echo "$en_ims" | grep -q $'Generic-Relaxhk-cin\tRelaxHK' || fail "RelaxHK English runtime name mismatch: $en_ims"
echo "$en_ims" | grep -q $'Generic-NewYale-cin\tNewYale' || fail "NewYale English runtime name mismatch: $en_ims"
echo "$en_ims" | grep -q $'SmartCantonese\tSmart Cantonese' || fail "SmartCantonese English name mismatch: $en_ims"
rm -rf "$en_dir"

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

PREFS="$ROOT_DIR/build/keykey-preferences"
UX="$("$PREFS" --dump-ux)"
echo "$UX" | grep -q "preferences_tabs=9" || fail "preferences are not the nine upstream tabs"
echo "$UX" | grep -q "floating_bar=1" || fail "floating bar missing from UX contract"
echo "$UX" | grep -q "candidate_panel=1" || fail "candidate panel missing from UX contract"
echo "$UX" | grep -q "symbol_panel=1" || fail "symbol panel missing from UX contract"
echo "$UX" | grep -q "punctuation_keyboard=1" || fail "punctuation keyboard missing from UX contract"
echo "$UX" | grep -q "ssot=KeyKeyMac" || fail "UX SSOT is not KeyKeyMac"
echo "$UX" | grep -q "^tab.0=" || fail "dump-ux did not emit live Preferences tab titles"
echo "$UX" | grep -q "^sandbox_placeholder=" || fail "dump-ux did not emit the Mac sandbox placeholder"
ui_lang="$(echo "$UX" | awk -F= '/^ui_language=/{print $2; exit}')"
case "$ui_lang" in
  en) want_symbol_title="Symbols & Snippets"; want_punct_title="Punctuation Keyboard" ;;
  zh-CN) want_symbol_title="符号与罐头讯息表"; want_punct_title="标点符号键盘" ;;
  *) want_symbol_title="符號與罐頭訊息表"; want_punct_title="標點符號鍵盤" ;;
esac
echo "$UX" | grep -q "^symbol_window_title=${want_symbol_title}$" || fail "symbol table title is not the KeyKeyMac window title: $UX"
echo "$UX" | grep -q "^punctuation_window_title=${want_punct_title}$" || fail "punctuation keyboard title is not the KeyKeyMac window title: $UX"
echo "$UX" | grep -q "^im.SmartCantonese=" || fail "dump-ux did not emit localized SmartCantonese"
grep -q 'kk-about-github' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "About GitHub link is not the KeyKeyMac leading caption link"
grep -q 'gtk_label_set_single_line_mode' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Preferences tab titles can wrap unlike KeyKeyMac lineLimit(1)"
grep -q '#kk-tab label.*font-size: 11pt' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Preferences tab titles are not the KeyKeyMac 11 pt size"
grep -q '僅傳統 Big5 字集（預設）' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Character-set picker is missing the KeyKeyMac Traditional Big5 default label"
grep -q '跟隨 Ubuntu 系統主題' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Appearance Auto theme still names macOS instead of Ubuntu"
grep -q '橫式候選窗 (現代 Ubuntu)' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Appearance horizontal candidate label still names macOS instead of Ubuntu"
if grep -n 'macOS' "$ROOT_DIR/Linux/src/keykey_prefs.c" | grep -v 'KeyKeyMac'; then
  fail "Preferences still shows macOS copy on Ubuntu"
fi
order_dir="$(mktemp -d /tmp/keykey-order-XXXX)"
mkdir -p "$order_dir/DataTables/Generic"
printf '%%ename Zebra\n%%tcname 斑馬\n%%keyname begin\na a\n%%keyname end\n%%chardef begin\na 甲\n%%chardef end\n' > "$order_dir/DataTables/Generic/Zebra.cin"
printf '%%ename Alpha\n%%tcname 字母\n%%keyname begin\na a\n%%keyname end\n%%chardef begin\na 乙\n%%chardef end\n' > "$order_dir/DataTables/Generic/alpha.cin"
order_ux="$(KEYKEY_USER_DIR="$order_dir" "$PREFS" --dump-ux)"
alpha_at="$(echo "$order_ux" | grep -n '^im.Generic-alpha-cin=' | cut -d: -f1)"
zebra_at="$(echo "$order_ux" | grep -n '^im.Generic-Zebra-cin=' | cut -d: -f1)"
if [ -z "$alpha_at" ] || [ -z "$zebra_at" ] || [ "$alpha_at" -ge "$zebra_at" ]; then
  fail "Preferences custom tables are not in KeyKeyMac filename order: $order_ux"
fi
rm -rf "$order_dir"
loc_dir="$(mktemp -d /tmp/keykey-cin-lang-XXXX)"
mkdir -p "$loc_dir/DataTables/Generic"
printf '%%ename Demo\n%%cname 示範\n%%tcname 示範\n%%scname 示范\n%%selkey 1234567890\n%%chardef begin\na 甲\n%%chardef end\n' > "$loc_dir/DataTables/Generic/custom-juFE.cin"
printf '%%ename MyCustomEN\n%%cname 舊名\n%%tcname 繁體顯示\n%%scname 简体显示\n%%selkey 123456789\n%%chardef begin\na 測\n%%chardef end\n' > "$loc_dir/DataTables/Generic/MyTable.cin"
for loc in zh-HK zh-CN en; do
  printf '<?xml version="1.0" encoding="UTF-8"?>\n<plist version="1.0"><dict>\n<key>UiLanguage</key><string>%s</string>\n</dict></plist>\n' "$loc" > "$loc_dir/com.keykeywin.KeyKey.plist"
  loc_ux="$(KEYKEY_USER_DIR="$loc_dir" "$PREFS" --dump-ux)"
  case "$loc" in
    en)
      echo "$loc_ux" | grep -q '^im.Generic-custom-juFE-cin=Demo$' || fail "English Preferences custom .cin name is not the KeyKeyMac CinHelper name: $loc_ux"
      echo "$loc_ux" | grep -q '^im.Generic-MyTable-cin=MyCustomEN$' || fail "English Preferences MyTable name is not the KeyKeyMac CinHelper name: $loc_ux"
      ;;
    zh-CN)
      echo "$loc_ux" | grep -q '^im.Generic-custom-juFE-cin=示范$' || fail "zh-CN Preferences custom .cin name is not the KeyKeyMac CinHelper name: $loc_ux"
      echo "$loc_ux" | grep -q '^im.Generic-MyTable-cin=简体显示$' || fail "zh-CN Preferences MyTable name is not the KeyKeyMac CinHelper name: $loc_ux"
      ;;
    *)
      echo "$loc_ux" | grep -q '^im.Generic-custom-juFE-cin=示範$' || fail "zh-HK Preferences custom .cin name is not the KeyKeyMac CinHelper name: $loc_ux"
      echo "$loc_ux" | grep -q '^im.Generic-MyTable-cin=繁體顯示$' || fail "zh-HK Preferences MyTable name is not the KeyKeyMac CinHelper name: $loc_ux"
      ;;
  esac
done
rm -rf "$loc_dir"
case "$ui_lang" in
  en)
    echo "$UX" | grep -q "^im.Generic-Relaxhk-cin=RelaxHK Cantonese (鬆馳耶魯)$" || fail "dump-ux English RelaxHK name is not the KeyKeyMac Preferences name: $UX"
    echo "$UX" | grep -q "^im.Generic-NewYale-cin=NewYale Cantonese (新耶魯)$" || fail "dump-ux English NewYale name is not the KeyKeyMac Preferences name: $UX"
    echo "$UX" | grep -q "^im.Generic-simplex5-hk-cin=Quick 5 (HK)$" || fail "dump-ux English Quick 5 name is not the KeyKeyMac Preferences name: $UX"
    echo "$UX" | grep -q "^im.Generic-cj5-hk-cin=Cangjie 5 (HK)$" || fail "dump-ux English Cangjie 5 name is not the KeyKeyMac Preferences name: $UX"
    echo "$UX" | grep -q "^im.Generic-stroke5-cin=5-Stroke$" || fail "dump-ux English 5-Stroke name is not the KeyKeyMac Preferences name: $UX"
    ;;
  zh-CN)
    echo "$UX" | grep -q "^im.Generic-Relaxhk-cin=松驰耶鲁$" || fail "dump-ux zh-CN RelaxHK name mismatch: $UX"
    echo "$UX" | grep -q "^im.SmartMandarin=好打注音$" || fail "dump-ux zh-CN Smart Phonetic name mismatch: $UX"
    ;;
  *)
    echo "$UX" | grep -q "^im.Generic-Relaxhk-cin=鬆馳耶魯$" || fail "dump-ux zh-HK RelaxHK name mismatch: $UX"
    echo "$UX" | grep -q "^im.SmartMandarin=好打注音$" || fail "dump-ux zh-HK Smart Phonetic name mismatch: $UX"
    ;;
esac

grep -q 'Name\[zh_CN\]=KeyKey 偏好设置' "$ROOT_DIR/Linux/data/keykey-preferences.desktop" || fail "Preferences desktop entry is missing Simplified Chinese"
grep -q 'Name\[zh_CN\]=开始使用 KeyKey' "$ROOT_DIR/Linux/data/keykey-setup.desktop" || fail "Setup desktop entry is missing Simplified Chinese"
grep -q 'Name\[zh_CN\]=KeyKey 打字练习' "$ROOT_DIR/Linux/data/keykey-pad.desktop" || fail "Typing pad desktop entry is missing Simplified Chinese"
grep -q 'xml:lang="zh_CN"' "$ROOT_DIR/Linux/data/keykey-cin.xml" || fail ".cin MIME comment is missing Simplified Chinese"
test -f "$ROOT_DIR/build/locale/zh_HK/LC_MESSAGES/keykey.mo" || fail "zh_HK IBus catalog missing"
test -f "$ROOT_DIR/build/locale/zh_CN/LC_MESSAGES/keykey.mo" || fail "zh_CN IBus catalog missing"
zh_cn_desc="$(LANGUAGE=zh_CN LANG=C.UTF-8 TEXTDOMAINDIR="$ROOT_DIR/build/locale" gettext -d keykey "Cantonese-first Traditional Chinese input (Yale, Jyutping, Quick, Cangjie, Stroke, Pinyin, Phonetic, .cin)")"
echo "$zh_cn_desc" | grep -q "粤语优先" || fail "zh_CN IBus description was not translated: $zh_cn_desc"
grep -q 'fonts-hanazono' "$ROOT_DIR/Packaging/ubuntu/debian/control" || fail "package does not depend on a CJK Extension B font"
fc-list :charset=2011E family | grep -q . || fail "no installed font covers HKSCS Plane-2 candidate U+2011E"

assoc_ok="$(mktemp /tmp/keykey-assoc-ok-XXXX)"
assoc_bad="$(mktemp /tmp/keykey-assoc-bad-XXXX)"
printf '唔 該,該晒\n傾 偈\n' > "$assoc_ok"
printf '' > "$assoc_bad"
"$CLI" --parse-assoc "$assoc_ok" | grep -q "heads=2 tails=3" || fail "custom associated-phrase parser rejected a valid table"
if "$CLI" --parse-assoc "$assoc_bad" >/dev/null 2>&1; then
  fail "custom associated-phrase parser accepted an empty table"
fi
assoc_bad_err="$("$CLI" --parse-assoc "$assoc_bad" 2>&1 || true)"
echo "$assoc_bad_err" | grep -q "The custom associated-phrase file is empty." || fail "empty associated-phrase import did not use the KeyKeyMac error text"
assoc_tails="$(mktemp /tmp/keykey-assoc-tails-XXXX)"
printf '唔\t,,,\n' > "$assoc_tails"
assoc_tails_err="$("$CLI" --parse-assoc "$assoc_tails" 2>&1 || true)"
echo "$assoc_tails_err" | grep -q "Line 1 has no continuation tails after the delimiter." || fail "delimiter-only associated-phrase line did not use the KeyKeyMac error text"
rm -f "$assoc_tails"
rm -f "$assoc_ok" "$assoc_bad"
assoc_utf16_nul="$(mktemp /tmp/keykey-assoc-utf16-nul-XXXX)"
python3 - "$assoc_utf16_nul" <<'PY'
import sys
text = "唔 該,該晒\n".encode("utf-16le")
open(sys.argv[1], "wb").write(b"\xff\xfe" + text[:8] + b"\x00\x00" + text[8:])
PY
assoc_utf16_err="$("$CLI" --parse-assoc "$assoc_utf16_nul" 2>&1 || true)"
echo "$assoc_utf16_err" | grep -q "Binary NUL code unit detected in UTF-16LE file." || fail "UTF-16LE NUL associated-phrase file did not use the KeyKeyMac CinHelper error text"
rm -f "$assoc_utf16_nul"

"$CLI" --parity-selftest | grep -q "parity-selftest OK" || fail "KeyKeyMac Shift/associated key parity checks failed"

echo "SMOKE OK"

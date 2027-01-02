#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
export KEYKEY_DATA_DIR="${KEYKEY_DATA_DIR:-$ROOT_DIR}"
# Always isolate smoke from leftover GUI profiles such as a NewYale user dir.
export KEYKEY_USER_DIR="$(mktemp -d /tmp/keykey-smoke-XXXX)"
CLI="$ROOT_DIR/build/keykey-cli"

fail() { echo "SMOKE FAIL: $*" >&2; exit 1; }

# grep -q closes the pipe early; with pipefail that can turn a match into SIGPIPE.
has() { grep -q -- "$1" <<< "$2"; }

ims="$("$CLI" --list-ims)"
has $'SmartCantonese\t智慧粵語' "$ims" || fail "SmartCantonese zh-HK name mismatch: $ims"
has $'BlendedMixed\t混合輸入（倉頡＋粵語＋英譯）' "$ims" || fail "BlendedMixed zh-HK name mismatch: $ims"
has $'SmartMandarin\t好打注音' "$ims" || fail "SmartMandarin runtime name mismatch: $ims"
has $'Generic-Relaxhk-cin\t鬆馳耶魯' "$ims" || fail "RelaxHK zh-HK name mismatch: $ims"
if has 'Generic-NewYale-cin' "$ims"; then
  fail "Fresh profile --list-ims should suppress Generic-NewYale-cin by default: $ims"
fi

en_dir="$(mktemp -d /tmp/keykey-en-XXXX)"
cat > "$en_dir/com.keykeywin.KeyKey.plist" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>UiLanguage</key><string>en</string>
<key>ModulesSuppressedFromUI</key><array/>
</dict></plist>
EOF
en_ims="$(KEYKEY_USER_DIR="$en_dir" "$CLI" --user-dir "$en_dir" --list-ims)"
has $'Generic-Relaxhk-cin\tRelaxHK' "$en_ims" || fail "RelaxHK English runtime name mismatch: $en_ims"
has $'Generic-NewYale-cin\tNewYale (Single-Char Table)' "$en_ims" || fail "NewYale English runtime name mismatch: $en_ims"
has $'SmartCantonese\tSmart Cantonese' "$en_ims" || fail "SmartCantonese English name mismatch: $en_ims"
has $'BlendedMixed\tMixed (Cangjie + Cantonese + EN)' "$en_ims" || fail "BlendedMixed English name mismatch: $en_ims"
en_ux="$(KEYKEY_USER_DIR="$en_dir" "$ROOT_DIR/build/keykey-preferences" --dump-ux)"
has "^im.BlendedMixed=Mixed (Cangjie + Cantonese + EN)$" "$en_ux" || fail "English Preferences BlendedMixed name mismatch: $en_ux"
has "^tab.1=Smart Cantonese$" "$en_ux" || fail "English Preferences tab 1 is not Smart Cantonese: $en_ux"
has "^tab.2=Mixed & Tables$" "$en_ux" || fail "English Preferences tab 2 is not Mixed & Tables: $en_ux"
rm -rf "$en_dir"

out="$("$CLI" --keys "mgoi ")"
has "visible=1" "$out" || fail "v1.2.1 default SmartCantonese mgoi + Space should page instead of committing: $out"
if has "committed=唔該" "$out"; then
  fail "v1.2.1 default SmartCantonese mgoi + Space unexpectedly committed 唔該: $out"
fi

out="$("$CLI" --keys "mgoi1")"
has "committed=唔該" "$out" || fail "mgoi1 did not commit 唔該: $out"

out="$("$CLI" --keys "neihou1")"
has "committed=你好" "$out" || fail "neihou1 did not commit 你好: $out"

out="$("$CLI" --keys "ngogokdak1")"
has "committed=我覺得" "$out" || fail "v1.2.1 ngogokdak1 did not commit 我覺得: $out"

out="$("$CLI" --keys "keoiwaa1")"
has "committed=佢話" "$out" || fail "v1.2.1 keoiwaa1 did not commit 佢話: $out"

out="$("$CLI" --keys "yatgo1")"
has "committed=一個" "$out" || fail "v1.2.1 yatgo1 did not commit 一個: $out"

out="$("$CLI" --keys "mji1")"
has "committed=唔知" "$out" || fail "v1.2.1 mji1 did not commit 唔知: $out"

out="$("$CLI" --im Generic-Relaxhk-cin --keys "ngo1")"
has "committed=我" "$out" || fail "RelaxHK ngo1 did not commit 我: $out"

for pref in cheu cheun jeu jeun; do
  out="$("$CLI" --im Generic-Relaxhk-cin --keys "$pref")"
  has "visible=1" "$out" || fail "RelaxHK v1.1.1 prefix gap '$pref' hid candidate window: $out"
  if grep -Fxq -- "candidates=" <<< "$out"; then
    fail "RelaxHK v1.1.1 prefix gap '$pref' returned empty candidates: $out"
  fi
done

out="$("$CLI" --im Generic-cj5-hk-cin --keys "a 1")"
has "committed=日" "$out" || fail "Cangjie 5 a did not commit 日: $out"

out="$("$CLI" --im BlendedMixed --keys "tlw")"
has "candidates=苖|" "$out" || fail "BlendedMixed tlw did not rank Cangjie 3 exact match 苖 first: $out"
has "銅鑼灣" "$out" || fail "BlendedMixed tlw did not include 銅鑼灣: $out"
has "annotations=tlw · 倉|" "$out" || fail "BlendedMixed tlw did not emit Cangjie annotation: $out"

out="$("$CLI" --im BlendedMixed --keys "but")"
has "但係" "$out" || fail "BlendedMixed but did not include 但係: $out"

out="$("$CLI" --im BlendedMixed --keys $'meeting\n')"
has "committed=meeting" "$out" || fail "BlendedMixed meeting+Enter did not commit meeting: $out"

out="$("$CLI" --im BlendedMixed --keys "igp")"
has "candidates=應|" "$out" || fail "BlendedMixed CJ3 igp did not rank 應 first: $out"
has "composing=戈土心" "$out" || fail "BlendedMixed CJ3 igp preedit mismatch: $out"

out="$("$CLI" --im BlendedMixed --keys "iogp")"
has "candidates=應|" "$out" || fail "BlendedMixed dual-code CJ5 iogp did not rank 應 first: $out"
has "composing=戈人土心" "$out" || fail "BlendedMixed dual-code CJ5 iogp preedit mismatch: $out"

out="$("$CLI" --im BlendedMixed --keys "dlwv")"
has "candidates=樓|" "$out" || fail "BlendedMixed CJ3 dlwv did not rank 樓 first: $out"
has "composing=木中田女" "$out" || fail "BlendedMixed CJ3 dlwv preedit mismatch: $out"

out="$("$CLI" --im BlendedMixed --keys "dllv")"
has "candidates=樓|" "$out" || fail "BlendedMixed dual-code CJ5 dllv did not rank 樓 first: $out"
has "composing=木中中女" "$out" || fail "BlendedMixed dual-code CJ5 dllv preedit mismatch: $out"

out="$("$CLI" --im BlendedMixed --keys "grmb")"
has "頡" "$out" || fail "BlendedMixed grmb did not surface 頡: $out"
has "grmbc (+金) · 倉" "$out" || fail "BlendedMixed grmb missing dynamic remaining-radical hint: $out"

out="$("$CLI" --im BlendedMixed --keys $'tklau315@gmail.com\n')"
grep -Fxq -- "committed=tklau315@gmail.com" <<< "$out" || fail "BlendedMixed email ASCII token did not commit verbatim: $out"

out="$("$CLI" --im BlendedMixed --keys $'www.gov.hk\n')"
grep -Fxq -- "committed=www.gov.hk" <<< "$out" || fail "BlendedMixed URL ASCII token did not commit verbatim: $out"

out="$("$CLI" --im BlendedMixed --keys "12:30")"
has "^committed=$" "$out" || fail "BlendedMixed 12:30 did not pass through half-width: $out"
has "handled=0" "$out" || fail "BlendedMixed 12:30 unexpectedly handled trailing digit: $out"

out="$("$CLI" --im BlendedMixed --keys "3.14")"
has "^committed=$" "$out" || fail "BlendedMixed 3.14 did not pass through half-width: $out"

out="$("$CLI" --im BlendedMixed --keys "3 .")"
has "^committed=。$" "$out" || fail "BlendedMixed digit+Space+period did not reset to full-width 。: $out"

out="$("$CLI" --im BlendedMixed --keys "zero")"
has "零" "$out" || fail "BlendedMixed zero did not surface English translation 零: $out"

out="$("$CLI" --im BlendedMixed --keys "gas")"
has "煤氣" "$out" || fail "v1.2.1 BlendedMixed gas did not surface @E: 煤氣: $out"
has "英譯" "$out" || fail "v1.2.1 BlendedMixed gas missing 英譯 annotation: $out"

out="$("$CLI" --im BlendedMixed --keys "hqi ")"
has "committed=我" "$out" || fail "v1.2.1 BlendedMixed single-page hqi + Space did not commit 我: $out"

out="$("$CLI" --im Generic-NewYale-cin --keys "m1")"
has "committed=唔" "$out" || fail "NewYale m1 did not commit 唔: $out"

out="$("$CLI" --im Generic-cj-cin --keys "a 1")"
has "committed=日" "$out" || fail "Cangjie 3 a did not commit 日: $out"

out="$("$CLI" --im Generic-simplex-cin --keys "a 1")"
has "committed=日" "$out" || fail "Quick 3 a did not commit 日: $out"

out="$("$CLI" --im Generic-simplex5-hk-cin --keys "a 1")"
has "committed=日" "$out" || fail "Quick 5 a did not commit 日: $out"

out="$("$CLI" --im Generic-stroke5-cin --keys "hspnz ")"
has "committed=札" "$out" || fail "5-Stroke hspnz did not commit 札: $out"

v1037_dir="$(mktemp -d /tmp/keykey-v1037-XXXX)"
cat > "$v1037_dir/com.keykeywin.KeyKey.plist" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>EnableEnglishTranslation</key><true/>
</dict></plist>
EOF
v1037_go="$(KEYKEY_USER_DIR="$v1037_dir" "$CLI" --user-dir "$v1037_dir" --im Generic-stroke5-cin --keys "go")"
has "go · 英譯" "$v1037_go" || fail "5-Stroke go with EnableEnglishTranslation did not emit English annotation: $v1037_go"
has "candidates=去|" "$v1037_go" || fail "5-Stroke go with EnableEnglishTranslation did not rank 去 first: $v1037_go"
v1037_hpo="$(KEYKEY_USER_DIR="$v1037_dir" "$CLI" --user-dir "$v1037_dir" --im Generic-stroke5-cin --keys "hpo")"
has "candidates=厂|" "$v1037_hpo" || fail "5-Stroke hpo wildcard did not emit stroke candidates: $v1037_hpo"
if has "英譯" "$v1037_hpo"; then
  fail "5-Stroke hpo wildcard was unexpectedly hijacked by English translation: $v1037_hpo"
fi
v1037_but="$(KEYKEY_USER_DIR="$v1037_dir" "$CLI" --user-dir "$v1037_dir" --im Generic-simplex-cin --keys "but")"
has "但係" "$v1037_but" || fail "Quick 3 but with EnableEnglishTranslation did not include 但係: $v1037_but"
has "but · 英譯" "$v1037_but" || fail "Quick 3 but with EnableEnglishTranslation did not emit English annotation: $v1037_but"
rm -rf "$v1037_dir"

out="$("$CLI" --im HanyuPinyin --keys "wo1")"
has "committed=我" "$out" || fail "Hanyu Pinyin wo1 did not commit 我: $out"

out="$("$CLI" --im HanyuPinyin --keys $'dao\t1')"
has "committed=刀" "$out" || fail "Hanyu Pinyin dao Tab 1 did not commit 刀: $out"

out="$("$CLI" --im SmartMandarin --keys "su3 ")"
has "committed=你" "$out" || fail "Smart Phonetic su3 did not commit 你: $out"

out="$("$CLI" --im TraditionalMandarin --keys $'su3\n')"
has "committed=你" "$out" || fail "Traditional Phonetic su3 did not commit 你: $out"

PREFS="$ROOT_DIR/build/keykey-preferences"
PAD="$ROOT_DIR/build/keykey-pad"
SETUP="$ROOT_DIR/build/keykey-setup"
ENGINE="$ROOT_DIR/build/ibus-engine-keykey"
cli_help="$("$CLI" --help)"
has "Usage: keykey-cli" "$cli_help" || fail "CLI --help did not print usage on stdout: $cli_help"
cli_h="$("$CLI" -h)"
has "Usage: keykey-cli" "$cli_h" || fail "CLI -h did not print usage on stdout: $cli_h"
prefs_help="$("$PREFS" --help)"
has "Usage: keykey-preferences" "$prefs_help" || fail "Preferences --help did not print usage: $prefs_help"
pad_help="$("$PAD" --help)"
has "Usage: keykey-pad" "$pad_help" || fail "Typing pad --help did not print usage: $pad_help"
setup_help="$("$SETUP" --help)"
has "Usage: keykey-setup" "$setup_help" || fail "Setup --help did not print usage: $setup_help"
engine_help="$("$ENGINE" --help)"
has "Usage: ibus-engine-keykey --ibus" "$engine_help" || fail "IBus engine --help did not print usage: $engine_help"
UX="$("$PREFS" --dump-ux)"
has "preferences_tabs=8" "$UX" || fail "preferences are not the eight KeyKey tabs"
has "floating_bar=1" "$UX" || fail "floating bar missing from UX contract"
has "candidate_panel=1" "$UX" || fail "candidate panel missing from UX contract"
has "symbol_panel=1" "$UX" || fail "symbol panel missing from UX contract"
has "punctuation_keyboard=1" "$UX" || fail "punctuation keyboard missing from UX contract"
has "ssot=KeyKey" "$UX" || fail "UX contract is not the native Linux KeyKey product"
has "^tab.0=" "$UX" || fail "dump-ux did not emit live Preferences tab titles"
has "^sandbox_placeholder=" "$UX" || fail "dump-ux did not emit the Preferences sandbox placeholder"
ui_lang="$(awk -F= '/^ui_language=/{print $2; exit}' <<< "$UX")"
case "$ui_lang" in
  en) want_symbol_title="Symbols & Snippets"; want_punct_title="Punctuation Keyboard" ;;
  zh-CN) want_symbol_title="符号与罐头讯息表"; want_punct_title="标点符号键盘" ;;
  *) want_symbol_title="符號與罐頭訊息表"; want_punct_title="標點符號鍵盤" ;;
esac
has "^symbol_window_title=${want_symbol_title}$" "$UX" || fail "symbol table title is not the KeyKey window title: $UX"
has "^punctuation_window_title=${want_punct_title}$" "$UX" || fail "punctuation keyboard title is not the KeyKey window title: $UX"
has "^im.SmartCantonese=" "$UX" || fail "dump-ux did not emit localized SmartCantonese"
grep -q 'kk-about-github' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "About GitHub link is not the leading caption link"
grep -q 'gtk_label_set_single_line_mode' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Preferences tab titles can wrap"
grep -q '#kk-tab label.*font-size: 11pt' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Preferences tab titles are not the 11 pt size"
grep -q '僅傳統 Big5 字集（預設）' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Character-set picker is missing the Traditional Big5 default label"
grep -q '跟隨 Linux 系統主題' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Appearance Auto theme still names macOS instead of Linux"
grep -q 'Could not load the KeyKey lexicon' "$ROOT_DIR/Linux/src/keykey_pad.c" || fail "Typing pad lexicon error is not localized for English"
grep -q '无法加载 KeyKey 词库' "$ROOT_DIR/Linux/src/keykey_pad.c" || fail "Typing pad lexicon error is not localized for zh-CN"
grep -q '橫式候選窗 (現代 Linux)' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Appearance horizontal candidate label still names macOS instead of Linux"
grep -q 'loaded_primary' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Preferences can overwrite a live input-method change"
grep -q 'plist_monitor' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Preferences does not watch live input-method changes"
grep -q 'poll_prefs_plist' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Preferences does not poll the shared plist for live input-method changes"
grep -q 'g_file_monitor_directory' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Preferences watches the plist inode instead of the user-data directory"
grep -q 'kk_linux_list_reverse_lookups' "$ROOT_DIR/Linux/src/keykey_ui.c" || fail "Gear menu does not use shared kk_linux_list_reverse_lookups SSOT"
grep -q 'kk_linux_list_reverse_lookups' "$ROOT_DIR/Linux/src/keykey_prefs.c" || fail "Preferences does not use shared kk_linux_list_reverse_lookups SSOT"
grep -q 'kk_linux_list_reverse_lookups' "$ROOT_DIR/Linux/src/ibus_engine.c" || fail "IBus property menu does not use shared kk_linux_list_reverse_lookups SSOT"
grep -q 'engine_class->property_activate' "$ROOT_DIR/Linux/src/ibus_engine.c" || fail "IBus engine does not wire property_activate"
grep -q 'ibus_engine_register_properties' "$ROOT_DIR/Linux/src/ibus_engine.c" || fail "IBus engine does not register top-bar properties"
grep -q 'ibus_engine_update_property' "$ROOT_DIR/Linux/src/ibus_engine.c" || fail "IBus engine does not emit ibus_engine_update_property for GNOME Shell"
grep -q 'kk_linux_write_atomic' "$ROOT_DIR/Linux/src/kk_core.c" || fail "kk_core.c missing kk_linux_write_atomic SSOT"
if grep -En 'fopen\([^,]+,[[:space:]]*"w' \
  "$ROOT_DIR/Linux/src/kk_core.c" \
  "$ROOT_DIR/Linux/src/keykey_prefs.c" \
  "$ROOT_DIR/Linux/src/keykey_setup.c" \
  "$ROOT_DIR/Linux/src/keykey_ui.c" \
  "$ROOT_DIR/Linux/src/keykey_pad.c" \
  "$ROOT_DIR/Linux/src/ibus_engine.c"; then
  fail "Non-atomic production fopen(..., \"w*\") found in Linux/src (must route through kk_linux_write_atomic)"
fi
sync_dir="$(mktemp -d /tmp/keykey-sync-XXXX)"
sync_err="$(mktemp /tmp/keykey-sync-err-XXXX)"
if [ -n "${DISPLAY:-}" ]; then
  sync_out="$(KEYKEY_USER_DIR="$sync_dir" "$PREFS" --prefs-sync-selftest 2>"$sync_err")"
elif command -v xvfb-run >/dev/null 2>&1; then
  sync_out="$(KEYKEY_USER_DIR="$sync_dir" xvfb-run -a "$PREFS" --prefs-sync-selftest 2>"$sync_err")"
else
  fail "Preferences live-reload selftest needs a display"
fi
if grep -q 'Theme parsing error' "$sync_err"; then
  fail "Preferences CSS is invalid on GTK 3: $(cat "$sync_err")"
fi
rm -f "$sync_err"
has "reload_primary=Generic-simplex-cin" "$sync_out" || fail "Preferences did not reload a live input-method change: $sync_out"
has "dirty_ui_primary=Generic-simplex-cin" "$sync_out" || fail "Dirty Preferences reloaded over unsaved edits: $sync_out"
has "apply_disk_primary=HanyuPinyin" "$sync_out" || fail "Apply overwrote a live input-method change: $sync_out"
has "prefs-sync-selftest OK" "$sync_out" || fail "Preferences live-reload selftest failed: $sync_out"
rm -rf "$sync_dir"
if grep -n 'macOS' "$ROOT_DIR/Linux/src/keykey_prefs.c" | grep -v 'KeyKeyMac'; then
  fail "Preferences still shows macOS copy on Ubuntu"
fi
order_dir="$(mktemp -d /tmp/keykey-order-XXXX)"
mkdir -p "$order_dir/DataTables/Generic"
printf '%%ename Zebra\n%%tcname 斑馬\n%%keyname begin\na a\n%%keyname end\n%%chardef begin\na 甲\n%%chardef end\n' > "$order_dir/DataTables/Generic/Zebra.cin"
printf '%%ename Alpha\n%%tcname 字母\n%%keyname begin\na a\n%%keyname end\n%%chardef begin\na 乙\n%%chardef end\n' > "$order_dir/DataTables/Generic/alpha.cin"
order_ux="$(KEYKEY_USER_DIR="$order_dir" "$PREFS" --dump-ux)"
alpha_at="$(grep -n '^im.Generic-alpha-cin=' <<< "$order_ux" | cut -d: -f1)"
zebra_at="$(grep -n '^im.Generic-Zebra-cin=' <<< "$order_ux" | cut -d: -f1)"
if [ -z "$alpha_at" ] || [ -z "$zebra_at" ] || [ "$alpha_at" -ge "$zebra_at" ]; then
  fail "Preferences custom tables are not in filename order: $order_ux"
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
      has '^im.Generic-custom-juFE-cin=Demo$' "$loc_ux" || fail "English Preferences custom .cin name is not the localized table name: $loc_ux"
      has '^im.Generic-MyTable-cin=MyCustomEN$' "$loc_ux" || fail "English Preferences MyTable name is not the localized table name: $loc_ux"
      ;;
    zh-CN)
      has '^im.Generic-custom-juFE-cin=示范$' "$loc_ux" || fail "zh-CN Preferences custom .cin name is not the localized table name: $loc_ux"
      has '^im.Generic-MyTable-cin=简体显示$' "$loc_ux" || fail "zh-CN Preferences MyTable name is not the localized table name: $loc_ux"
      ;;
    *)
      has '^im.Generic-custom-juFE-cin=示範$' "$loc_ux" || fail "zh-HK Preferences custom .cin name is not the localized table name: $loc_ux"
      has '^im.Generic-MyTable-cin=繁體顯示$' "$loc_ux" || fail "zh-HK Preferences MyTable name is not the localized table name: $loc_ux"
      ;;
  esac
done
rm -rf "$loc_dir"
case "$ui_lang" in
  en)
    has "^im.Generic-Relaxhk-cin=RelaxHK Cantonese (鬆馳耶魯)$" "$UX" || fail "dump-ux English RelaxHK name mismatch: $UX"
    has "^im.Generic-NewYale-cin=NewYale (Single-Char Table)$" "$UX" || fail "dump-ux English NewYale name mismatch: $UX"
    has "^im.Generic-simplex5-hk-cin=Quick 5 (HK)$" "$UX" || fail "dump-ux English Quick 5 name mismatch: $UX"
    has "^im.Generic-cj5-hk-cin=Cangjie 5 (HK)$" "$UX" || fail "dump-ux English Cangjie 5 name mismatch: $UX"
    has "^im.Generic-stroke5-cin=5-Stroke$" "$UX" || fail "dump-ux English 5-Stroke name mismatch: $UX"
    ;;
  zh-CN)
    has "^im.Generic-Relaxhk-cin=松驰耶鲁$" "$UX" || fail "dump-ux zh-CN RelaxHK name mismatch: $UX"
    has "^im.Generic-NewYale-cin=新耶鲁（单字码表）$" "$UX" || fail "dump-ux zh-CN NewYale name mismatch: $UX"
    has "^im.SmartMandarin=好打注音$" "$UX" || fail "dump-ux zh-CN Smart Phonetic name mismatch: $UX"
    ;;
  *)
    has "^im.Generic-Relaxhk-cin=鬆馳耶魯$" "$UX" || fail "dump-ux zh-HK RelaxHK name mismatch: $UX"
    has "^im.Generic-NewYale-cin=新耶魯（單字碼表）$" "$UX" || fail "dump-ux zh-HK NewYale name mismatch: $UX"
    has "^im.SmartMandarin=好打注音$" "$UX" || fail "dump-ux zh-HK Smart Phonetic name mismatch: $UX"
    ;;
esac

grep -q 'Name\[zh_CN\]=KeyKey 偏好设置' "$ROOT_DIR/Linux/data/keykey-preferences.desktop" || fail "Preferences desktop entry is missing Simplified Chinese"
grep -q 'Name\[zh_CN\]=开始使用 KeyKey' "$ROOT_DIR/Linux/data/keykey-setup.desktop" || fail "Setup desktop entry is missing Simplified Chinese"
grep -q 'Name\[zh_CN\]=KeyKey 打字练习' "$ROOT_DIR/Linux/data/keykey-pad.desktop" || fail "Typing pad desktop entry is missing Simplified Chinese"
# v1.2.2 KeyKeyLinux#2: consolidate app-grid to 1 visible KeyKey Preferences launcher with quick actions.
if grep -q '^NoDisplay=true$' "$ROOT_DIR/Linux/data/keykey-preferences.desktop"; then
  fail "keykey-preferences.desktop must remain visible in the app grid (NoDisplay=true forbidden)"
fi
grep -q '^NoDisplay=true$' "$ROOT_DIR/Linux/data/keykey-pad.desktop" || fail "keykey-pad.desktop is missing NoDisplay=true"
grep -q '^NoDisplay=true$' "$ROOT_DIR/Linux/data/keykey-setup.desktop" || fail "keykey-setup.desktop is missing NoDisplay=true"
grep -q '^NoDisplay=true$' "$ROOT_DIR/Linux/data/keykey-setup-autostart.desktop" || fail "keykey-setup-autostart.desktop is missing NoDisplay=true"
grep -q '^Actions=setup;pad;$' "$ROOT_DIR/Linux/data/keykey-preferences.desktop" || fail "keykey-preferences.desktop is missing Actions=setup;pad;"
grep -q '^\[Desktop Action setup\]$' "$ROOT_DIR/Linux/data/keykey-preferences.desktop" || fail "keykey-preferences.desktop is missing [Desktop Action setup]"
grep -q '^\[Desktop Action pad\]$' "$ROOT_DIR/Linux/data/keykey-preferences.desktop" || fail "keykey-preferences.desktop is missing [Desktop Action pad]"
if command -v desktop-file-validate >/dev/null 2>&1; then
  for df in \
    "$ROOT_DIR/Linux/data/keykey-preferences.desktop" \
    "$ROOT_DIR/Linux/data/keykey-pad.desktop" \
    "$ROOT_DIR/Linux/data/keykey-setup.desktop" \
    "$ROOT_DIR/Linux/data/keykey-setup-autostart.desktop"; do
    desktop-file-validate "$df" || fail "desktop-file-validate failed for $df"
  done
fi
# v1.2.2 KeyKeyWin#46: SSOT checks for annotation font export and luminance-safe highlight_fg consumers.
grep -q 'kk_ui_candidate_annotation_font' "$ROOT_DIR/Linux/include/keykey_ui.h" || fail "keykey_ui.h missing kk_ui_candidate_annotation_font export"
grep -q '"highlight_fg"' "$ROOT_DIR/Linux/src/keykey_ui.c" || fail "keykey_ui.c missing highlight_fg palette role"
grep -q '"highlight_fg"' "$ROOT_DIR/Linux/src/ibus_engine.c" || fail "ibus_engine.c not querying highlight_fg for inline preedit"
grep -q '"highlight_fg"' "$ROOT_DIR/Linux/src/keykey_pad.c" || fail "keykey_pad.c not querying highlight_fg for inline preedit"
grep -q 'xml:lang="zh_CN"' "$ROOT_DIR/Linux/data/keykey-cin.xml" || fail ".cin MIME comment is missing Simplified Chinese"
test -f "$ROOT_DIR/build/locale/zh_HK/LC_MESSAGES/keykey.mo" || fail "zh_HK IBus catalog missing"
test -f "$ROOT_DIR/build/locale/zh_CN/LC_MESSAGES/keykey.mo" || fail "zh_CN IBus catalog missing"
zh_cn_locale="C.UTF-8"
if locale -a 2>/dev/null | grep -qiE '^zh_CN\.utf-?8$'; then
  zh_cn_locale="zh_CN.UTF-8"
elif locale -a 2>/dev/null | grep -qiE '^en_US\.utf-?8$'; then
  zh_cn_locale="en_US.UTF-8"
fi
zh_cn_desc="$(LANGUAGE=zh_CN LC_ALL="$zh_cn_locale" LANG="$zh_cn_locale" TEXTDOMAINDIR="$ROOT_DIR/build/locale" gettext -d keykey "Cantonese-first Traditional Chinese input (Yale, Jyutping, Quick, Cangjie, Stroke, Pinyin, Phonetic, .cin)")"
has "粤语优先" "$zh_cn_desc" || fail "zh_CN IBus description was not translated: $zh_cn_desc"
grep -q 'fonts-hanazono' "$ROOT_DIR/Packaging/ubuntu/debian/control" || fail "package does not depend on a CJK Extension B font"
plane2_fonts="$(fc-list :charset=2011E family)"
has '.' "$plane2_fonts" || fail "no installed font covers HKSCS Plane-2 candidate U+2011E"

assoc_ok="$(mktemp /tmp/keykey-assoc-ok-XXXX)"
assoc_bad="$(mktemp /tmp/keykey-assoc-bad-XXXX)"
printf '唔 該,該晒\n傾 偈\n我\t你\n' > "$assoc_ok"
printf '' > "$assoc_bad"
assoc_ok_out="$("$CLI" --parse-assoc "$assoc_ok")"
has "heads=3 tails=4" "$assoc_ok_out" || fail "custom associated-phrase parser rejected a valid table (including trailing 0xA0 UTF-8): $assoc_ok_out"
has $'我\t你' "$assoc_ok_out" || fail "custom associated-phrase parser corrupted trailing 0xA0 character 你: $assoc_ok_out"
if "$CLI" --parse-assoc "$assoc_bad" >/dev/null 2>&1; then
  fail "custom associated-phrase parser accepted an empty table"
fi
assoc_bad_err="$("$CLI" --parse-assoc "$assoc_bad" 2>&1 || true)"
has "The custom associated-phrase file is empty." "$assoc_bad_err" || fail "empty associated-phrase import did not use the KeyKey error text"
assoc_tails="$(mktemp /tmp/keykey-assoc-tails-XXXX)"
printf '唔\t,,,\n' > "$assoc_tails"
assoc_tails_err="$("$CLI" --parse-assoc "$assoc_tails" 2>&1 || true)"
has "Line 1 has no continuation tails after the delimiter." "$assoc_tails_err" || fail "delimiter-only associated-phrase line did not use the KeyKey error text"
rm -f "$assoc_tails"
rm -f "$assoc_ok" "$assoc_bad"
assoc_utf16_nul="$(mktemp /tmp/keykey-assoc-utf16-nul-XXXX)"
python3 - "$assoc_utf16_nul" <<'PY'
import sys
text = "唔 該,該晒\n".encode("utf-16le")
open(sys.argv[1], "wb").write(b"\xff\xfe" + text[:8] + b"\x00\x00" + text[8:])
PY
assoc_utf16_err="$("$CLI" --parse-assoc "$assoc_utf16_nul" 2>&1 || true)"
has "Binary NUL code unit detected in UTF-16LE file." "$assoc_utf16_err" || fail "UTF-16LE NUL associated-phrase file did not use the KeyKey error text"
rm -f "$assoc_utf16_nul"

en_ok="$(mktemp /tmp/keykey-en-ok-XXXX)"
en_bad="$(mktemp /tmp/keykey-en-bad-XXXX)"
printf 'lift\t你\nlift\t你,好\n\xc2\xa0but=但係,不過\xc2\xa0\n' > "$en_ok"
printf '123\t無效\n' > "$en_bad"
en_ok_out="$("$CLI" --parse-english "$en_ok")"
has "words=2 cands=4" "$en_ok_out" || fail "custom English translation parser rejected a valid table: $en_ok_out"
has $'lift\t你,好' "$en_ok_out" || fail "custom English translation parser corrupted trailing 0xA0 character 你 or failed duplicate merge: $en_ok_out"
has $'but\t但係,不過' "$en_ok_out" || fail "custom English translation parser failed UTF-8 NBSP trimming: $en_ok_out"
if "$CLI" --parse-english "$en_bad" >/dev/null 2>&1; then
  fail "custom English translation parser accepted a non-ASCII-letter key"
fi
en_bad_err="$("$CLI" --parse-english "$en_bad" 2>&1 || true)"
has "English key must contain only ASCII letters A-Z." "$en_bad_err" || fail "invalid English key did not use expected error text: $en_bad_err"
rm -f "$en_ok" "$en_bad"

parity_out="$("$CLI" --parity-selftest)"
has "parity-selftest OK" "$parity_out" || fail "KeyKey Shift/associated/cycle/evaluator checks failed"

upd_out="$("$PREFS" --updater-selftest)"
has "updater-selftest OK" "$upd_out" || fail "Preferences updater selftest failed: $upd_out"

if grep -rn 'KeyKeyUbuntu' "$ROOT_DIR/Linux" "$ROOT_DIR/Packaging"; then
  fail "Stale KeyKeyUbuntu reference remains in Linux/ or Packaging/"
fi
grep -q '^Homepage: https://github.com/keithligh/KeyKeyLinux$' "$ROOT_DIR/Packaging/ubuntu/debian/control" || fail "debian/control Homepage is not KeyKeyLinux"
grep -q 'libc6 (>= 2.39)' "$ROOT_DIR/Packaging/ubuntu/debian/control" || fail "debian/control is missing libc6 (>= 2.39) ABI floor"
grep -q 'libgtk-3-0t64' "$ROOT_DIR/Packaging/ubuntu/debian/control" || fail "debian/control is missing libgtk-3-0t64"
grep -q 'libglib2.0-0t64' "$ROOT_DIR/Packaging/ubuntu/debian/control" || fail "debian/control is missing libglib2.0-0t64"
if grep -q 'libicu' "$ROOT_DIR/Packaging/ubuntu/debian/control"; then
  fail "debian/control still depends on version-fragile libicu"
fi
if ldd "$CLI" "$PREFS" "$PAD" "$SETUP" "$ENGINE" | grep -i 'libicu'; then
  fail "Linux binaries still link version-fragile libicu"
fi
test -f "$ROOT_DIR/Packaging/fedora/keykey.spec" || fail "missing Packaging/fedora/keykey.spec"
test -x "$ROOT_DIR/Packaging/fedora/build-rpm.sh" || fail "Packaging/fedora/build-rpm.sh is missing or not executable"
grep -q 'curl' "$ROOT_DIR/Packaging/ubuntu/debian/control" || fail "debian/control is missing curl for About updater"
grep -q 'ca-certificates' "$ROOT_DIR/Packaging/ubuntu/debian/control" || fail "debian/control is missing ca-certificates"
grep -q 'xdg-utils' "$ROOT_DIR/Packaging/ubuntu/debian/control" || fail "debian/control is missing xdg-utils"
grep -q 'setenv("GDK_BACKEND", "x11,wayland", 0)' "$ROOT_DIR/Linux/src/ibus_engine.c" || fail "ibus_engine.c does not set GDK_BACKEND=x11,wayland"
grep -q 'setenv("GDK_BACKEND", "x11,wayland", 0)' "$ROOT_DIR/Linux/src/keykey_pad.c" || fail "keykey_pad.c does not set GDK_BACKEND=x11,wayland"

if [ -f "$ROOT_DIR/dist/SHA256SUMS.txt" ]; then
  if grep -q '/' "$ROOT_DIR/dist/SHA256SUMS.txt"; then
    fail "dist/SHA256SUMS.txt must use bare filenames without directory prefixes"
  fi
  (cd "$ROOT_DIR/dist" && sha256sum -c SHA256SUMS.txt >/dev/null) || fail "dist/SHA256SUMS.txt checksum verification failed"
fi

if command -v weston >/dev/null 2>&1 && command -v Xwayland >/dev/null 2>&1; then
  wl_rt="$(mktemp -d /tmp/keykey-wl-rt-XXXX)"
  chmod 700 "$wl_rt"
  wl_sock="wl-kk-$$"
  wl_log="$(mktemp /tmp/keykey-wl-log-XXXX)"
  pad_log="$(mktemp /tmp/keykey-pad-wl-XXXX)"
  wl_user="$(mktemp -d /tmp/keykey-wl-user-XXXX)"
  XDG_RUNTIME_DIR="$wl_rt" weston -B headless --xwayland --width=1280 --height=900 --socket="$wl_sock" --no-config </dev/null >"$wl_log" 2>&1 &
  wl_pid=$!
  wl_xdisp=""
  for _ in $(seq 1 30); do
    if [ -S "$wl_rt/$wl_sock" ] && grep -q 'xserver listening on display :' "$wl_log"; then
      wl_xdisp="$(sed -n 's/.*xserver listening on display \(:[0-9][0-9]*\).*/\1/p' "$wl_log" | head -n 1)"
      break
    fi
    sleep 0.1
  done
  if [ -n "$wl_xdisp" ]; then
    env -u GDK_BACKEND XDG_RUNTIME_DIR="$wl_rt" WAYLAND_DISPLAY="$wl_sock" DISPLAY="$wl_xdisp" \
      KEYKEY_DATA_DIR="$ROOT_DIR" KEYKEY_USER_DIR="$wl_user" \
      timeout 2s "$PAD" </dev/null >"$pad_log" 2>&1 || true
  fi
  ibus_e2e_ok=1
  ibus_e2e_err=""
  if [ -n "$wl_xdisp" ] && command -v ibus-daemon >/dev/null 2>&1 && command -v xwininfo >/dev/null 2>&1 &&
     command -v dbus-run-session >/dev/null 2>&1 &&
     python3 -c "import gi; gi.require_version('IBus', '1.0'); from gi.repository import IBus" >/dev/null 2>&1; then
    wl_comp="$(mktemp -d /tmp/keykey-wl-comp-XXXX)"
    wl_cache="$(mktemp -d /tmp/keykey-wl-cache-XXXX)"
    wl_ibus_user="$(mktemp -d /tmp/keykey-wl-ibus-user-XXXX)"
    wl_ibus_log="$(mktemp /tmp/keykey-wl-ibus-log-XXXX)"
    sed "s|@LIBEXECDIR@|$ROOT_DIR/build|g" "$ROOT_DIR/Linux/data/keykey.xml.in" > "$wl_comp/keykey.xml"
    cat > "$wl_ibus_user/com.keykeywin.KeyKey.plist" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>ShouldShowFloatingBar</key><false/>
<key>ShouldUseNotifyWindow</key><string>false</string>
<key>ToggleInputMethodWithControlBackslash</key><string>true</string>
</dict></plist>
EOF
    rm -f /tmp/keykey-focus.log
    env -u GDK_BACKEND XDG_RUNTIME_DIR="$wl_rt" WAYLAND_DISPLAY="$wl_sock" DISPLAY="$wl_xdisp" \
      IBUS_COMPONENT_PATH="$wl_comp" XDG_CACHE_HOME="$wl_cache" \
      KEYKEY_DATA_DIR="$ROOT_DIR" KEYKEY_USER_DIR="$wl_ibus_user" KEYKEY_DEBUG_FOCUS=1 \
      dbus-run-session -- bash -c '
        set -euo pipefail
        ibus-daemon --daemonize --panel=disable --config=disable --cache=none </dev/null >/dev/null 2>&1
        sleep 1
        python3 - "$DISPLAY" "$KEYKEY_USER_DIR" <<'"'"'PY'"'"'
import os, plistlib, re, subprocess, sys
import gi
gi.require_version("IBus", "1.0")
from gi.repository import IBus, GLib

xdisp = sys.argv[1]
user_dir = sys.argv[2]
plist_path = os.path.join(user_dir, "com.keykeywin.KeyKey.plist")
IBus.init()
bus = IBus.Bus()
assert bus.is_connected(), "IBus bus not connected"

# Register a lightweight PanelService on org.freedesktop.IBus.Panel so ibus-daemon
# delivers live register-properties emissions from KeyKeyEngine.
bus.request_name(IBus.SERVICE_PANEL, 0)
panel = IBus.PanelService.new(bus.get_connection())
registered_snapshots = []

def flatten_props(prop_list):
    out = {}
    if not prop_list:
        return out
    idx = 0
    while True:
        p = prop_list.get(idx)
        if p is None:
            break
        key = p.get_key()
        sub = flatten_props(p.get_sub_props()) if p.get_prop_type() == IBus.PropType.MENU else {}
        out[key] = {
            "type": int(p.get_prop_type()),
            "state": int(p.get_state()),
            "label": p.get_label().get_text() if p.get_label() else "",
            "symbol": p.get_symbol().get_text() if p.get_symbol() else "",
            "sub": sub,
        }
        idx += 1
    return out

panel.connect("register-properties", lambda _p, pl: registered_snapshots.append(flatten_props(pl)))

# Model GNOME Shell 46 IBusManager + keyboard.js: disconnect register-properties
# after the first non-empty IBusPropList and apply all later changes exclusively
# via update-property (recursive across PROP_TYPE_MENU sub_props).
gnome_state = {
    "props": None,
    "reg_id": 0,
    "updated_keys": [],
    "fw_label_default": None,
    "fw_after_default_shift_space": None,
    "fw_label_opted_in": None,
    "fw_after_shift_space": None,
    "caps_sym": None,
    "alpha_after_caps_click": None,
    "sym_after_caps_off": None,
}

def on_gnome_register(_p, pl):
    flat = flatten_props(pl)
    if "KeyKey.UI.FloatingBar" not in flat:
        return
    gnome_state["props"] = flat
    if gnome_state["reg_id"]:
        panel.disconnect(gnome_state["reg_id"])
        gnome_state["reg_id"] = 0

def apply_gnome_update(props_map, prop):
    if not props_map or prop is None:
        return False
    key = prop.get_key()
    ptype = int(prop.get_prop_type())
    for k, entry in props_map.items():
        if k == key and entry["type"] == ptype:
            entry["state"] = int(prop.get_state())
            if prop.get_label():
                entry["label"] = prop.get_label().get_text()
            if prop.get_symbol():
                entry["symbol"] = prop.get_symbol().get_text()
            return True
        if entry["type"] == int(IBus.PropType.MENU) and apply_gnome_update(entry["sub"], prop):
            return True
    return False

def on_gnome_update(_p, prop):
    if prop is None:
        return
    gnome_state["updated_keys"].append(prop.get_key())
    apply_gnome_update(gnome_state["props"], prop)

gnome_state["reg_id"] = panel.connect("register-properties", on_gnome_register)
panel.connect("update-property", on_gnome_update)

ctx = bus.create_input_context("wayland-native-smoke")
ctx.set_capabilities(IBus.Capabilite.PREEDIT_TEXT | IBus.Capabilite.FOCUS)
ctx2 = bus.create_input_context("legacy-no-content-type-smoke")
ctx2.set_capabilities(IBus.Capabilite.PREEDIT_TEXT | IBus.Capabilite.FOCUS)
bus.set_global_engine("keykey")
ctx.set_engine("keykey")
ctx2.set_engine("keykey")
loop = GLib.MainLoop()
committed = []
cand_geom = []
bar_states = {}
pw_states = {}
ctx.connect("commit-text", lambda c, t: committed.append(t.get_text()))
ctx2.connect("commit-text", lambda c, t: committed.append(t.get_text()))

def bar_is_viewable():
    p = subprocess.run(["xwininfo", "-display", xdisp, "-name", "KeyKey"],
                       text=True, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    return p.returncode == 0 and "Map State: IsViewable" in p.stdout

def step1():
    ctx.focus_in()
    GLib.timeout_add(300, step1b)
    return False

def step1b():
    bar_states["initial_hidden"] = bar_is_viewable()
    # Restore Floating Bar from top-bar IBus property menu while hidden.
    ctx.property_activate("KeyKey.UI.FloatingBar", IBus.PropState.CHECKED)
    GLib.timeout_add(300, step1c)
    return False

def step1c():
    bar_states["after_restore"] = bar_is_viewable()
    # Select canonical Cantonese Jyutping reverse lookup and verify radio UNCHECKED guard.
    ctx.property_activate("KeyKey.Rev.Off", IBus.PropState.UNCHECKED)
    ctx.property_activate("KeyKey.Rev.ReverseLookup-Cantonese-Jyutping", IBus.PropState.CHECKED)
    ctx.property_activate("KeyKey.Rev.Off", IBus.PropState.UNCHECKED)
    GLib.timeout_add(250, step1d)
    return False

def step1d():
    ctx.process_key_event(ord("m"), 0, 0)
    GLib.timeout_add(250, step2)
    return False

def step2():
    # Send cursor location asynchronously AFTER keystroke #1 to verify live popup reposition.
    ctx.set_cursor_location(520, 340, 2, 20)
    GLib.timeout_add(300, step3)
    return False

def step3():
    tree = subprocess.check_output(["xwininfo", "-display", xdisp, "-root", "-tree"], text=True, stderr=subprocess.DEVNULL)
    for line in tree.splitlines():
        if "KeyKey Candidates" in line:
            cand_geom.append(line.strip())
    for ch in "goi1":
        ctx.process_key_event(ord(ch), 0, 0)
    for ch in "neihou":
        ctx.process_key_event(ord(ch), 0, 0)
    GLib.timeout_add(200, step4)
    return False

def step4():
    ctx.focus_out()
    GLib.timeout_add(250, step5)
    return False

def step5():
    ctx.focus_in()
    GLib.timeout_add(250, step5b)
    return False

def step5b():
    # Single-context Chromium-style password switch mid-composition:
    # compose 'm', enter PASSWORD purpose (must scrub without committing),
    # verify keystroke passes through unhandled, then return to FREE_FORM without focus_in.
    ctx.process_key_event(ord("m"), 0, 0)
    ctx.set_content_type(IBus.InputPurpose.PASSWORD, IBus.InputHints.NONE)
    GLib.timeout_add(150, step5c)
    return False

def step5c():
    pw_states["pw_key_handled"] = bool(ctx.process_key_event(ord("s"), 0, 0))
    pw_states["committed_during_pw"] = list(committed)
    ctx.set_content_type(IBus.InputPurpose.FREE_FORM, IBus.InputHints.NONE)
    GLib.timeout_add(150, step5d)
    return False

def step5d():
    for ch in "mgoi1":
        ctx.process_key_event(ord(ch), 0, 0)
    GLib.timeout_add(200, step5e)
    return False

def step5e():
    # Same-context password re-focus: enter PASSWORD on ctx, focus_out, then focus_in
    # on the SAME ctx (IBus 1.5.29 suppresses duplicate SetContentType signals); verify
    # ibus_engine_get_content_type keeps engine->secure active and keystroke passes through.
    ctx.set_content_type(IBus.InputPurpose.PASSWORD, IBus.InputHints.NONE)
    ctx.focus_out()
    GLib.timeout_add(200, step5e2)
    return False

def step5e2():
    ctx.focus_in()
    GLib.timeout_add(200, step5e3)
    return False

def step5e3():
    pw_states["same_ctx_refocus_handled"] = bool(ctx.process_key_event(ord("k"), 0, 0))
    # Cross-client password departure: focus_out from PASSWORD ctx, then focus_in
    # on a second context (ctx2) that never called set_content_type; verify engine->secure
    # clears and Chinese input works immediately on ctx2.
    ctx.focus_out()
    GLib.timeout_add(200, step5f)
    return False

def step5f():
    ctx2.focus_in()
    GLib.timeout_add(200, step5g)
    return False

def step5g():
    for ch in "hai1":
        ctx2.process_key_event(ord(ch), 0, 0)
    GLib.timeout_add(200, step5h)
    return False

def step5h():
    ctx2.focus_out()
    ctx.set_content_type(IBus.InputPurpose.FREE_FORM, IBus.InputHints.NONE)
    ctx.focus_in()
    GLib.timeout_add(200, step6)
    return False

def step6():
    # Switch sub-IM via property_activate and verify trailing PROP_STATE_UNCHECKED is ignored.
    ctx.property_activate("KeyKey.IM.SmartCantonese", IBus.PropState.UNCHECKED)
    ctx.property_activate("KeyKey.IM.Generic-cj5-hk-cin", IBus.PropState.CHECKED)
    ctx.property_activate("KeyKey.IM.SmartCantonese", IBus.PropState.UNCHECKED)
    GLib.timeout_add(250, step6b)
    return False

def step6b():
    # v1.1.2: Verify default-off ToggleFullWidthWithShiftSpace omits (Shift+Space) and ignores Shift+Space.
    if gnome_state["props"] and "KeyKey.Mode.FullWidth" in gnome_state["props"]:
        gnome_state["fw_label_default"] = gnome_state["props"]["KeyKey.Mode.FullWidth"]["label"]
    ctx.process_key_event(0xffe1, 50, 0)
    ctx.process_key_event(ord(" "), 65, IBus.ModifierType.SHIFT_MASK)
    ctx.process_key_event(0xffe1, 50, IBus.ModifierType.SHIFT_MASK | IBus.ModifierType.RELEASE_MASK)
    GLib.timeout_add(200, step6b2)
    return False

def step6b2():
    if gnome_state["props"] and "KeyKey.Mode.FullWidth" in gnome_state["props"]:
        gnome_state["fw_after_default_shift_space"] = gnome_state["props"]["KeyKey.Mode.FullWidth"]["state"]
    # Opt into ToggleFullWidthWithShiftSpace=true and signal reload so GNOME label updates dynamically.
    d = plistlib.loads(open(plist_path, "rb").read())
    d["ToggleFullWidthWithShiftSpace"] = "true"
    with open(plist_path, "wb") as fh:
        plistlib.dump(d, fh)
    with open(os.path.join(os.path.dirname(plist_path), ".keykey_reload_gen"), "w", encoding="utf-8") as fh:
        fh.write("v112-optin-1\n")
    GLib.timeout_add(250, step6b3)
    return False

def step6b3():
    if gnome_state["props"] and "KeyKey.Mode.FullWidth" in gnome_state["props"]:
        gnome_state["fw_label_opted_in"] = gnome_state["props"]["KeyKey.Mode.FullWidth"]["label"]
    # Toggle Full-Width ON via opted-in Shift+Space keyboard shortcut, verify GNOME Shell 46
    # receives update-property CHECKED, then disable it via top-bar switch UNCHECKED.
    ctx.process_key_event(0xffe1, 50, 0)
    ctx.process_key_event(ord(" "), 65, IBus.ModifierType.SHIFT_MASK)
    ctx.process_key_event(0xffe1, 50, IBus.ModifierType.SHIFT_MASK | IBus.ModifierType.RELEASE_MASK)
    GLib.timeout_add(200, step6c)
    return False

def step6c():
    if gnome_state["props"] and "KeyKey.Mode.FullWidth" in gnome_state["props"]:
        gnome_state["fw_after_shift_space"] = gnome_state["props"]["KeyKey.Mode.FullWidth"]["state"]
    ctx.property_activate("KeyKey.Mode.FullWidth", IBus.PropState.UNCHECKED)
    GLib.timeout_add(200, step6d)
    return False

def step6d():
    # v1.1.2: Hardware Caps Lock in Chinese mode commits uppercase "A" and projects neutral "A" symbol.
    ctx.process_key_event(ord("A"), 38, IBus.ModifierType.LOCK_MASK)
    GLib.timeout_add(200, step6e)
    return False

def step6e():
    if gnome_state["props"] and "KeyKey.IM.Generic-cj5-hk-cin" in gnome_state["props"]:
        gnome_state["caps_sym"] = gnome_state["props"]["KeyKey.IM.Generic-cj5-hk-cin"]["symbol"]
    # Attempting to check KeyKey.Mode.Alpha while Caps Lock is ON must not latch alphanumeric 0 -> 1.
    ctx.property_activate("KeyKey.Mode.Alpha", IBus.PropState.CHECKED)
    GLib.timeout_add(200, step6f)
    return False

def step6f():
    if gnome_state["props"] and "KeyKey.Mode.Alpha" in gnome_state["props"]:
        gnome_state["alpha_after_caps_click"] = gnome_state["props"]["KeyKey.Mode.Alpha"]["state"]
    # Clear Caps Lock (key release without LOCK_MASK) and verify symbol returns to 倉.
    ctx.process_key_event(ord("a"), 38, IBus.ModifierType.RELEASE_MASK)
    GLib.timeout_add(200, step6g)
    return False

def step6g():
    if gnome_state["props"] and "KeyKey.IM.Generic-cj5-hk-cin" in gnome_state["props"]:
        gnome_state["sym_after_caps_off"] = gnome_state["props"]["KeyKey.IM.Generic-cj5-hk-cin"]["symbol"]
    GLib.timeout_add(100, step7)
    return False

def step7():
    for ch in "a 1":
        ctx.process_key_event(ord(ch), 0, 0)
    GLib.timeout_add(250, step7b)
    return False

def step7b():
    # Verify Ctrl+\ IM cycling emits update-property even when ShouldUseNotifyWindow=false.
    ctx.process_key_event(ord("\\"), 51, IBus.ModifierType.CONTROL_MASK)
    GLib.timeout_add(250, step8)
    return False

def step8():
    ctx.focus_out()
    GLib.timeout_add(250, lambda: (loop.quit(), False)[1])
    return False

GLib.timeout_add(400, step1)
loop.run()

plist_data = plistlib.loads(open(plist_path, "rb").read())
print("COMMITTED=" + ",".join(committed))
print("CAND_GEOM=" + " | ".join(cand_geom))
print("BAR_STATES=" + repr(bar_states))
print("PROP_SNAPSHOTS=" + str(len(registered_snapshots)))

assert bar_states.get("initial_hidden") is False, f"Floating bar should stay hidden when ShouldShowFloatingBar=false: {bar_states}"
assert bar_states.get("after_restore") is True, f"Floating bar did not restore via KeyKey.UI.FloatingBar: {bar_states}"
assert plist_data.get("ShouldShowFloatingBar") in (True, "true"), f"ShouldShowFloatingBar not persisted true: {plist_data}"
assert "ReverseLookup-Cantonese-Jyutping" in plist_data.get("ActivatedAroundFilters", []), f"ReverseLookup-Cantonese-Jyutping not persisted: {plist_data}"
final_im = plist_data.get("PrimaryInputMethod")
assert final_im and final_im != "Generic-cj5-hk-cin" and final_im != "SmartCantonese", f"Ctrl+\\ did not cycle away from Generic-cj5-hk-cin with ShouldUseNotifyWindow=false: {plist_data}"

non_empty = [s for s in registered_snapshots if "KeyKey.UI.FloatingBar" in s]
assert len(non_empty) >= 3, f"Expected >= 3 KeyKey register-properties updates, got {len(non_empty)} of {len(registered_snapshots)}"
first_props = non_empty[0]
last_props = non_empty[-1]
for required_key in [
    "KeyKey.IM.SmartCantonese",
    "KeyKey.IM.Generic-cj5-hk-cin",
    "KeyKey.Mode.Alpha",
    "KeyKey.Mode.FullWidth",
    "KeyKey.Mode.Simplified",
    "KeyKey.Tool.Symbols",
    "KeyKey.Tool.Punctuation",
    "KeyKey.Menu.ReverseLookup",
    "KeyKey.UI.FloatingBar",
    "KeyKey.Action.Preferences",
]:
    assert required_key in first_props, f"Missing top-bar property {required_key}: {list(first_props.keys())}"

assert first_props["KeyKey.UI.FloatingBar"]["state"] == int(IBus.PropState.UNCHECKED), f"Initial FloatingBar prop should be UNCHECKED: {first_props}"
assert last_props["KeyKey.UI.FloatingBar"]["state"] == int(IBus.PropState.CHECKED), f"Final FloatingBar prop should be CHECKED: {last_props}"
assert last_props["KeyKey.IM.Generic-cj5-hk-cin"]["state"] == int(IBus.PropState.CHECKED) or last_props[f"KeyKey.IM.{final_im}"]["state"] == int(IBus.PropState.CHECKED), f"Final IM prop should check active IM: {last_props}"
assert last_props["KeyKey.IM.SmartCantonese"]["state"] == int(IBus.PropState.UNCHECKED), f"Final IM prop should uncheck SmartCantonese: {last_props}"

rev_sub = last_props["KeyKey.Menu.ReverseLookup"]["sub"]
expected_rev_keys = [
    "KeyKey.Rev.Off",
    "KeyKey.Rev.ReverseLookup-Generic-NewYale-cin",
    "KeyKey.Rev.ReverseLookup-Cantonese-Yale",
    "KeyKey.Rev.ReverseLookup-Cantonese-SidneyLau",
    "KeyKey.Rev.ReverseLookup-Cantonese-EduHK",
    "KeyKey.Rev.ReverseLookup-Generic-Relaxhk-cin",
    "KeyKey.Rev.ReverseLookup-Generic-cj-cin",
    "KeyKey.Rev.ReverseLookup-Generic-cj5-hk-cin",
    "KeyKey.Rev.ReverseLookup-Generic-stroke5-cin",
    "KeyKey.Rev.ReverseLookup-Mandarin-bpmf-cin",
    "KeyKey.Rev.ReverseLookup-Mandarin-bpmf-cin-HanyuPinyin",
    "KeyKey.Rev.ReverseLookup-Cantonese-Jyutping",
]
assert list(rev_sub.keys()) == expected_rev_keys, f"ReverseLookup submenu mismatch: {list(rev_sub.keys())}"
assert rev_sub["KeyKey.Rev.ReverseLookup-Cantonese-Jyutping"]["state"] == int(IBus.PropState.CHECKED), f"Jyutping reverse lookup should remain CHECKED: {rev_sub}"
assert rev_sub["KeyKey.Rev.Off"]["state"] == int(IBus.PropState.UNCHECKED), f"Off reverse lookup should be UNCHECKED: {rev_sub}"

# Verify GNOME Shell 46 one-shot register-properties + update-property state parity.
gprops = gnome_state["props"]
ukeys = gnome_state["updated_keys"]
assert gprops is not None and gnome_state["reg_id"] == 0, f"GNOME one-shot register-properties did not fire/disconnect: {gnome_state}"
for want_u in [
    "KeyKey.UI.FloatingBar",
    "KeyKey.Rev.ReverseLookup-Cantonese-Jyutping",
    "KeyKey.IM.Generic-cj5-hk-cin",
    "KeyKey.Mode.FullWidth",
]:
    assert want_u in ukeys, f"Missing update-property signal for {want_u}: {ukeys}"
assert gnome_state["fw_label_default"] == "全形模式", f"Default FullWidth label should omit (Shift+Space): {gnome_state}"
assert gnome_state["fw_after_default_shift_space"] == int(IBus.PropState.UNCHECKED), f"Default-off Shift+Space unexpectedly toggled FullWidth: {gnome_state}"
assert gnome_state["fw_label_opted_in"] == "全形模式 (Shift+Space)", f"Opted-in FullWidth label should include (Shift+Space): {gnome_state}"
assert gnome_state["fw_after_shift_space"] == int(IBus.PropState.CHECKED), f"Opted-in Shift+Space did not update GNOME FullWidth prop to CHECKED: {gnome_state}"
assert gnome_state["caps_sym"] == "A", f"Hardware Caps Lock did not project symbol A to GNOME top bar: {gnome_state}"
assert gnome_state["alpha_after_caps_click"] == int(IBus.PropState.UNCHECKED), f"KeyKey.Mode.Alpha latched CHECKED underneath Caps Lock: {gnome_state}"
assert gnome_state["sym_after_caps_off"] == "倉", f"Clearing Caps Lock did not restore symbol 倉: {gnome_state}"
assert gprops["KeyKey.Mode.FullWidth"]["state"] == int(IBus.PropState.UNCHECKED), f"Top-bar FullWidth UNCHECKED did not update GNOME state: {gprops}"
assert gprops["KeyKey.UI.FloatingBar"]["state"] == int(IBus.PropState.CHECKED), f"GNOME FloatingBar state not updated via update-property: {gprops}"
assert f"KeyKey.IM.{final_im}" in ukeys, f"Ctrl+\\ did not emit update-property for {final_im} when ShouldUseNotifyWindow=false: {ukeys}"
assert gprops[f"KeyKey.IM.{final_im}"]["state"] == int(IBus.PropState.CHECKED), f"GNOME final IM {final_im} not checked via update-property: {gprops}"
assert gprops["KeyKey.IM.Generic-cj5-hk-cin"]["state"] == int(IBus.PropState.UNCHECKED), f"GNOME Generic-cj5-hk-cin not unchecked after Ctrl+\\: {gprops}"
assert gprops["KeyKey.IM.SmartCantonese"]["state"] == int(IBus.PropState.UNCHECKED), f"GNOME old IM not unchecked via update-property: {gprops}"
assert gprops["KeyKey.Menu.ReverseLookup"]["sub"]["KeyKey.Rev.ReverseLookup-Cantonese-Jyutping"]["state"] == int(IBus.PropState.CHECKED), f"GNOME reverse-lookup sub-prop not updated via update-property: {gprops}"
assert gprops["KeyKey.Menu.ReverseLookup"]["sub"]["KeyKey.Rev.Off"]["state"] == int(IBus.PropState.UNCHECKED), f"GNOME reverse-lookup Off sub-prop not unchecked via update-property: {gprops}"

assert pw_states.get("pw_key_handled") is False, f"Keystroke in PASSWORD purpose was unexpectedly handled: {pw_states}"
assert pw_states.get("same_ctx_refocus_handled") is False, f"Same-context PASSWORD focus_out->focus_in lost secure state: {pw_states}"
assert pw_states.get("committed_during_pw") == ["唔該", "你好"], f"Entering PASSWORD purpose leaked preedit commit: {pw_states}"
assert committed == ["唔該", "你好", "唔該", "係", "A", "日"], f"Unexpected commits: {committed}"
m = None
for g in cand_geom:
    m = re.search(r"\+(\d+)\+(\d+)", g)
    if m:
        break
assert m is not None, f"KeyKey Candidates window not found in xwininfo: {cand_geom}"
cx, cy = int(m.group(1)), int(m.group(2))
assert cx >= 480 and cy >= 300, f"KeyKey Candidates did not follow async set_cursor_location(520,340): ({cx},{cy}) in {cand_geom}"
PY
        ibus exit </dev/null >/dev/null 2>&1 || true
      ' </dev/null >"$wl_ibus_log" 2>&1 || ibus_e2e_ok=0
    focus_log="$(cat /tmp/keykey-focus.log 2>/dev/null || true)"
    ibus_out="$(cat "$wl_ibus_log" 2>/dev/null || true)"
    if [ "$ibus_e2e_ok" -ne 1 ]; then
      ibus_e2e_err="Wayland + IBus daemon e2e check failed: $ibus_out | focus_log=$focus_log"
    elif ! grep -q 'ibus-focus-in watch=0x0 top=0x0 onscreen=1' <<< "$focus_log"; then
      ibus_e2e_ok=0
      ibus_e2e_err="Native Wayland FocusIn did not report onscreen=1: $focus_log"
    fi
    rm -rf "$wl_comp" "$wl_cache" "$wl_ibus_user" "$wl_ibus_log" /tmp/keykey-focus.log
  fi
  kill "$wl_pid" 2>/dev/null || true
  wait "$wl_pid" 2>/dev/null || true
  pad_out="$(cat "$pad_log" 2>/dev/null || true)"
  wl_out="$(cat "$wl_log" 2>/dev/null || true)"
  rm -rf "$wl_rt" "$wl_user" "$wl_log" "$pad_log"
  if [ -z "$wl_xdisp" ]; then
    fail "Headless weston --xwayland did not publish an Xwayland display: $wl_out"
  fi
  if grep -qE 'temporary window without parent|Gdk-CRITICAL|cannot open display' <<< "$pad_out"; then
    fail "Wayland + Xwayland popup check failed: $pad_out"
  fi
  if [ "$ibus_e2e_ok" -ne 1 ]; then
    fail "$ibus_e2e_err"
  fi
fi

# Issue #1: Verify live XDG Desktop Portal org.freedesktop.appearance color-scheme ReadOne/Read + SettingChanged
if command -v dbus-run-session >/dev/null 2>&1 && command -v xvfb-run >/dev/null 2>&1 && python3 -c "import gi; gi.require_version('Gio', '2.0')" >/dev/null 2>&1; then
  portal_out="$(dbus-run-session -- xvfb-run -a python3 - "$ROOT_DIR/build/keykey-preferences" <<'PY' 2>&1
import subprocess, sys, threading
import gi
gi.require_version("Gio", "2.0")
from gi.repository import Gio, GLib

prefs_bin = sys.argv[1]
XML = """
<node>
  <interface name="org.freedesktop.portal.Settings">
    <method name="Read">
      <arg type="s" name="namespace" direction="in"/>
      <arg type="s" name="key" direction="in"/>
      <arg type="v" name="value" direction="out"/>
    </method>
    <method name="ReadOne">
      <arg type="s" name="namespace" direction="in"/>
      <arg type="s" name="key" direction="in"/>
      <arg type="v" name="value" direction="out"/>
    </method>
    <signal name="SettingChanged">
      <arg type="s" name="namespace"/>
      <arg type="s" name="key"/>
      <arg type="v" name="value"/>
    </signal>
  </interface>
</node>
"""

state = {"scheme": 1, "rc": 1, "out": ""}
node_info = Gio.DBusNodeInfo.new_for_xml(XML)
bus = Gio.bus_get_sync(Gio.BusType.SESSION, None)
loop = GLib.MainLoop()

def on_method_call(conn, sender, path, iface, method, params, invocation):
    ns, key = params.unpack()
    if ns == "org.freedesktop.appearance" and key == "color-scheme":
        if method == "ReadOne":
            invocation.return_value(GLib.Variant("(v)", (GLib.Variant("u", state["scheme"]),)))
        else:
            invocation.return_value(GLib.Variant("(v)", (GLib.Variant("v", GLib.Variant("u", state["scheme"])),)))
        return
    invocation.return_dbus_error("org.freedesktop.portal.Error.NotFound", "missing")

reg_id = bus.register_object("/org/freedesktop/portal/desktop", node_info.interfaces[0], on_method_call, None, None)

def emit_scheme(val):
    state["scheme"] = val
    bus.emit_signal(
        None,
        "/org/freedesktop/portal/desktop",
        "org.freedesktop.portal.Settings",
        "SettingChanged",
        GLib.Variant("(ssv)", ("org.freedesktop.appearance", "color-scheme", GLib.Variant("u", val))),
    )
    return False

def run_child():
    proc = subprocess.Popen(
        [prefs_bin, "--theme-portal-selftest"],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
    )
    lines = []
    for line in proc.stdout:
        s = line.strip()
        lines.append(s)
        if s == "READY":
            GLib.idle_add(emit_scheme, 2)
        elif s == "STAGE1_LIGHT":
            GLib.idle_add(emit_scheme, 1)
    proc.wait(timeout=10)
    state["rc"] = proc.returncode
    state["out"] = "\n".join(lines)
    GLib.idle_add(loop.quit)

def on_name_acquired(conn, name):
    threading.Thread(target=run_child, daemon=True).start()

own_id = Gio.bus_own_name_on_connection(bus, "org.freedesktop.portal.Desktop", Gio.BusNameOwnerFlags.NONE, on_name_acquired, None)
GLib.timeout_add(12000, lambda: (loop.quit(), False)[1])
loop.run()
Gio.bus_unown_name(own_id)
bus.unregister_object(reg_id)
print(state["out"])
if state["rc"] != 0 or "theme-portal-selftest OK" not in state["out"]:
    sys.exit(1)
PY
)" || fail "XDG Desktop Portal color-scheme smoke failed: $portal_out"
fi

# v1.1.4: Verify live IBus ProcessKeyEvent for AssociatedPhraseSpacePages (multi-page cycle vs single-page passthrough)
# and ShowCantonesePronunciation (Jyutping annotation via CLI + clean committed text over IBus).
if command -v dbus-run-session >/dev/null 2>&1 && command -v xvfb-run >/dev/null 2>&1 && command -v ibus-daemon >/dev/null 2>&1 && python3 -c "import gi; gi.require_version('IBus', '1.0')" >/dev/null 2>&1; then
  v114_ibus_dir="$(mktemp -d)"
  v114_ibus_out="$(dbus-run-session -- xvfb-run -a bash -lc '
    set -euo pipefail
    WORK="$1"
    ROOT="$2"
    export HOME="$WORK/home"
    export XDG_CONFIG_HOME="$WORK/cfg"
    export XDG_DATA_HOME="$WORK/data"
    export XDG_CACHE_HOME="$WORK/cache"
    export KEYKEY_USER_DIR="$WORK/user"
    export KEYKEY_DATA_DIR="$ROOT"
    mkdir -p "$HOME" "$XDG_CONFIG_HOME" "$XDG_DATA_HOME" "$XDG_CACHE_HOME" "$KEYKEY_USER_DIR" "$WORK/comp"
    sed "s|@LIBEXECDIR@|$ROOT/build|g" "$ROOT/Linux/data/keykey.xml.in" > "$WORK/comp/keykey.xml"
    printf "日\t本,記,子,常,期,曆,出,落,光,報,語,文\n曰\t子,語\n" > "$KEYKEY_USER_DIR/CustomAssociatedPhrases.txt"
    python3 - "$KEYKEY_USER_DIR" <<'\''PYSEED'\''
import os, plistlib, sys
u = sys.argv[1]
with open(os.path.join(u, "com.keykeywin.KeyKey.plist"), "wb") as fh:
    plistlib.dump({
        "PrimaryInputMethod": "Generic-cj5-hk-cin",
        "ActivatedAroundFilters": ["AssociatedPhrase"],
        "AssociatedPhraseSpacePages": True,
        "ShouldShowFloatingBar": False,
        "ShouldUseNotifyWindow": False,
    }, fh)
with open(os.path.join(u, "com.keykeywin.KeyKey.SmartCantonese.plist"), "wb") as fh:
    plistlib.dump({
        "RomanizationScheme": "Jyutping",
        "ShowCantonesePronunciation": True,
    }, fh)
PYSEED
    IBUS_COMPONENT_PATH="$WORK/comp" ibus-daemon --daemonize --panel=disable --config=disable --cache=none </dev/null >/dev/null 2>&1
    sleep 1
    python3 - "$KEYKEY_USER_DIR" <<'\''PYIBUS'\''
import os, plistlib, sys
import gi
gi.require_version("IBus", "1.0")
from gi.repository import GLib, IBus

IBus.init()
bus = IBus.Bus()
assert bus.is_connected(), "IBus bus did not connect"
ctx = bus.create_input_context("keykey-v114-smoke")
ctx.set_capabilities(IBus.Capabilite.FOCUS | IBus.Capabilite.PREEDIT_TEXT)
bus.set_global_engine("keykey")
ctx.set_engine("keykey")

committed = []
ctx.connect("commit-text", lambda _c, text: committed.append(text.get_text()))
results = {}
loop = GLib.MainLoop()

def s1():
    ctx.focus_in()
    # Multi-page associated popup after 日 (a Space 1 -> 日): bare Space advances page 0->1 (True), Shift+1 commits Page 2 #1 (報).
    ctx.process_key_event(ord("a"), 38, 0)
    ctx.process_key_event(ord(" "), 65, 0)
    ctx.process_key_event(ord("1"), 10, 0)
    results["multi_sp1"] = ctx.process_key_event(ord(" "), 65, 0)
    results["multi_pick"] = ctx.process_key_event(ord("!"), 10, IBus.ModifierType.SHIFT_MASK)
    ctx.process_key_event(0xff1b, 9, 0)
    # Single-page associated popup after 曰 (a Space 2 -> 曰, 2 custom tails): bare Space must dismiss and return False.
    ctx.process_key_event(ord("a"), 38, 0)
    ctx.process_key_event(ord(" "), 65, 0)
    ctx.process_key_event(ord("2"), 11, 0)
    results["single_sp"] = ctx.process_key_event(ord(" "), 65, 0)
    # Switch to SmartCantonese with ShowCantonesePronunciation=true: commit text must remain clean 香港.
    ctx.property_activate("KeyKey.IM.SmartCantonese", IBus.PropState.CHECKED)
    GLib.timeout_add(150, s2)
    return False

def s2():
    for ch in "hoenggong1":
        ctx.process_key_event(ord(ch), 0, 0)
    GLib.timeout_add(150, s3)
    return False

def s3():
    ctx.focus_out()
    GLib.timeout_add(100, lambda: (loop.quit(), False)[1])
    return False

GLib.timeout_add(250, s1)
GLib.timeout_add(8000, lambda: (loop.quit(), False)[1])
loop.run()
print("V114_IBUS_RESULTS=" + repr(results) + " COMMITTED=" + repr(committed))
assert results.get("multi_sp1") is True, f"Multi-page Associated Space #1 not consumed: {results}"
assert results.get("multi_pick") is True, f"Shift+1 on Page 2 failed: {results}"
assert results.get("single_sp") is False, f"Single-page Associated Space was trapped instead of passthrough: {results}"
assert committed == ["日", "報", "曰", "香港"], f"Unexpected v1.1.4 IBus commits: {committed}"
PYIBUS
    ibus exit </dev/null >/dev/null 2>&1 || true
    cli_out="$("$ROOT/build/keykey-cli" --data-dir "$ROOT" --user-dir "$KEYKEY_USER_DIR" --im SmartCantonese --keys hoenggong)"
    grep -q "hoeng1 gong2" <<< "$cli_out" || { echo "v1.1.4 CLI missing hoeng1 gong2 annotation: $cli_out" >&2; exit 1; }
  ' -- "$v114_ibus_dir" "$ROOT_DIR" 2>&1)" || { rm -rf "$v114_ibus_dir"; fail "v1.1.4 IBus smoke failed: $v114_ibus_out"; }
  rm -rf "$v114_ibus_dir"

  # Philosophy alignment (P0-3): Verify unready ibus-engine-keykey surfaces KeyKey.Error.Init over IBus
  # instead of failing silently when KEYKEY_DATA_DIR is invalid.
  err_ibus_dir="$(mktemp -d)"
  err_ibus_out="$(dbus-run-session -- xvfb-run -a bash -lc '
    set -euo pipefail
    WORK="$1"
    ROOT="$2"
    export HOME="$WORK/home"
    export XDG_CONFIG_HOME="$WORK/cfg"
    export XDG_DATA_HOME="$WORK/data"
    export XDG_CACHE_HOME="$WORK/cache"
    export KEYKEY_USER_DIR="$WORK/user"
    export KEYKEY_DATA_DIR="$WORK/missing-data-dir"
    mkdir -p "$HOME" "$XDG_CONFIG_HOME" "$XDG_DATA_HOME" "$XDG_CACHE_HOME" "$KEYKEY_USER_DIR" "$WORK/comp"
    sed "s|@LIBEXECDIR@|$ROOT/build|g" "$ROOT/Linux/data/keykey.xml.in" > "$WORK/comp/keykey.xml"
    IBUS_COMPONENT_PATH="$WORK/comp" ibus-daemon --daemonize --panel=disable --config=disable --cache=none </dev/null >/dev/null 2>&1
    sleep 1
    python3 - <<'\''PYERR'\''
import gi
gi.require_version("IBus", "1.0")
from gi.repository import GLib, IBus

IBus.init()
bus = IBus.Bus()
assert bus.is_connected(), "IBus bus did not connect"
bus.request_name(IBus.SERVICE_PANEL, 0)
panel = IBus.PanelService.new(bus.get_connection())
seen_keys = []
seen_labels = {}

def on_reg(_p, pl):
    idx = 0
    while pl is not None:
        prop = pl.get(idx)
        if prop is None:
            break
        k = prop.get_key()
        seen_keys.append(k)
        seen_labels[k] = prop.get_label().get_text() if prop.get_label() else ""
        idx += 1

panel.connect("register-properties", on_reg)
ctx = bus.create_input_context("keykey-unready-smoke")
ctx.set_capabilities(IBus.Capabilite.FOCUS | IBus.Capabilite.PREEDIT_TEXT)
bus.set_global_engine("keykey")
ctx.set_engine("keykey")
loop = GLib.MainLoop()

def run_check():
    ctx.focus_in()
    GLib.timeout_add(300, lambda: (loop.quit(), False)[1])
    return False

GLib.timeout_add(250, run_check)
GLib.timeout_add(5000, lambda: (loop.quit(), False)[1])
loop.run()
print("UNREADY_KEYS=" + repr(seen_keys) + " LABELS=" + repr(seen_labels))
assert "KeyKey.Error.Init" in seen_keys, f"Unready IBus engine did not register KeyKey.Error.Init: {seen_keys}"
assert "KeyKey.Action.Preferences" in seen_keys, f"Unready IBus engine missing Preferences entry: {seen_keys}"
assert seen_labels.get("KeyKey.Error.Init", ""), f"KeyKey.Error.Init label is empty: {seen_labels}"
PYERR
    ibus exit </dev/null >/dev/null 2>&1 || true
  ' -- "$err_ibus_dir" "$ROOT_DIR" 2>&1)" || { rm -rf "$err_ibus_dir"; fail "P0-3 unready IBus error-surfacing smoke failed: $err_ibus_out"; }
  rm -rf "$err_ibus_dir"
fi

echo "SMOKE OK"

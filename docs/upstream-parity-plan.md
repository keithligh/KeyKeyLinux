# KeyKey Ubuntu Linux product plan

KeyKey for Ubuntu is a native Linux IME. This plan lists the shared KeyKey feature set and the Linux surfaces that ship it. Platform plumbing uses IBus, GTK 3, ABI-stable GLib NFC (`libglib-2.0.so.0`, zero `libicu` SONAME pin), Ubuntu `.deb` (Tier-1), and Fedora Workstation (GNOME + IBus) `.rpm`.

Status values: `present`, `partial`, `missing`, `platform`.

## 1. Built-in input methods and tables

| Feature | Shared KeyKey | Ubuntu Linux |
| :--- | :---: | :--- |
| Smart Cantonese (`智慧粵語`, badge `粵`) | yes | present, engine: a fresh profile follows the Ubuntu system locale, so `zh-CN` starts with simplified names until Preferences saves `UiLanguage` |
| NewYale default, then Yale, Sidney Lau, EduHK, Jyutping last | yes | present, Cantonese prefs |
| RelaxHK (`鬆馳耶魯`, `鬆`) | yes | present, engine |
| NewYale table (`新耶魯（單字碼表）`, `耶`) | yes | present, engine (#3 in canonical 12-item order; default-suppressed when `ModulesSuppressedFromUI` is absent and `PrimaryInputMethod != Generic-NewYale-cin`) |
| Quick 5 HK / Cangjie 5 HK (`速` / `倉`) | yes | present, engine |
| Quick 3 / Cangjie 3 | yes | present, engine |
| Mixed (`BlendedMixed`, `混合輸入（倉頡＋粵語＋英譯）`, badge `混`) | yes | present: seamless dual-code `CJ3 + CJ5 HK` exact + `3..4`-key prefix merging (`igp`/`iogp` → `應`, `dlwv`/`dllv` → `樓`, preferred `CangjieGeneration` locked at `#1`; Layer 1b cap `6` when no exact match and Layer 3.5 post-exact cap `12` after Cantonese/English and before `EN`, e.g., `rrr` → `#1 品` + `喿 (+木)`), active Smart Cantonese + `@CI:` acronyms (`tlw` → `苖` + `銅鑼灣`), offline `@E:` English-to-Cantonese/Traditional translations (`but` → `但係`, `sometimes` → `有時`, `zero` → `零`), `BLENDED_TOKEN_MAX_LEN = 64` continuous ASCII Token Mode (`tklau315@gmail.com`, `www.gov.hk`, `gpt4`) + idle post-digit half-width `.`/`,`/`:` pass-through (`12:30`, `3.14`), dynamic remaining-radical hints (`grmbc (+金) · 倉` / `+金·倉`), `#2+` bigram boost (excluding locked `#1`, Layer 3.5 prefix tail, and trailing `EN`), and `Enter` literal English commit |
| Global English translation (`EnableEnglishTranslation`) & `CustomEnglishTranslation.txt` | yes | present: opt-in across all Latin-key IMEs (excluding Bopomofo), plus staged import/reset and hot-reload override |
| 5-Stroke (`筆`): `hspnz`, `wsadz`, `jklui`, G6 numpad, UIOJKL | yes | present |
| Hanyu Pinyin (`漢語拼音`, badge `拼`) | yes | present: orthodox full-syllable input, `v` for `ü`, Tab tone cycle, HK education glyphs |
| Smart Phonetic / Traditional Phonetic (`注`) | yes | present: Smart Phonetic `su3` + Space commits `你`; Traditional Phonetic `su3` + Enter commits `你` |
| Custom `.cin` import UTF-8 / UTF-16 / Big5 | yes | present: Preferences import and `.cin` open-with validate and write normalized UTF-8 |
| Unlimited user tables, HKSCS Plane-2 | yes | present, engine; the `.deb` depends on `fonts-hanazono` so Plane-2 candidates render |

## 2. Everyday typing behavior

| Feature | Shared KeyKey | Ubuntu Linux |
| :--- | :--- | :--- |
| Switch OS input source to KeyKey | Ctrl+Space / Globe | platform: Super+Space |
| Shift tap Chinese/English, 300 ms, opt-in, off by default | yes | present: flushes residue while composing, clears associated candidates without extra commit, ignores Shift chords with Ctrl/Alt/Super or overlapping L/R Shift holds, and blocks bare Shift tap `false -> true` underneath hardware Caps Lock (`true -> false` stays allowed) |
| Caps Lock Chinese/English, opt-in | yes | present: Caps Lock key flushes residue and follows lock state; when off (default), hardware Caps Lock preserves `MOD_CAPSLOCK` uppercase A-Z and projects neutral `[ A ]` (with localized `"Caps Lock"` hover tooltip and click hint without flipping `alphanumeric` `false -> true`) on both Floating Bar and GNOME Top-Bar |
| Cycle enabled methods | Ctrl+\ | present: Ctrl/Alt shortcuts follow the hardware key, including raw evdev IBus keycodes; cycling while composing or while associated phrases are open clears the candidate panel |
| Half / full width | `[半/全]` default; `Shift+Space` opt-in (`ToggleFullWidthWithShiftSpace`, default `false`) | present: disabled by default; when opted in, standalone `Shift+Space` dismisses associated-phrase panels, mid-composition stays a no-op keeping the live candidate snapshot, and held-`Shift` rollover (including overlapping L/R Shift holds) never toggles full-width |
| Direct candidate select | 1–9, 0 | present |
| Space commits first/highlighted or pages | Cantonese prefs | present: IBus Space commits even when the backend reports raw evdev keycodes |
| Inline Cantonese phrase save | Ctrl+2..6 or Shift+arrows + Enter | present |
| Manual syllable split | Tab | present: Hanyu Pinyin Tab cycles tones, and Tab/Return/Esc/arrows keep their key identity when IBus sends hardware keycodes |
| Symbol picker | Ctrl+Opt+. | present: Ctrl+Alt+., including evdev keycodes and transformed Ctrl/Alt keyvals |
| Punctuation keyboard | Ctrl+Opt+, | present: Ctrl+Alt+, and the 4×13 map |
| Traditional/Simplified toggle | Ctrl+Opt+S, opt-in | present: Ctrl+Alt+S dismisses associated phrases before switching |
| Repeat last commit | Ctrl+Opt+G, opt-in, idle only | present: Ctrl+Alt+G |
| Inline evaluator | Ctrl+9 | present: Ctrl+9 `1+2` + Space commits `3` |
| One-Key menu | `` ` ``, opt-in | present |
| Associated phrases after commit | Shift+1..9 | present, engine: opening symbols, punctuation, or the simplified toggle dismisses the associated-phrase panel |
| Reverse lookup tooltip, 10 s | after commit | present: 10 s hold, next key, and click dismiss |
| Flush residue on focus loss / IM cycle / mode toggle | yes | present: clicking away or Alt-Tab stages residue in the departing client so Pinyin `dao` commits `倒` and `xianggang` commits `香港`, while Cantonese `唔該` still commits as marked text. While the pointer is outside the field and the field is still focused, a reading cover keeps the live reading visible until the pointer returns or focus leaves. IBus reset commits residue; IBus disable also deactivates the session and flushes learned phrases. |
| Command shortcuts pass through | yes | platform: Super shortcuts pass through |
| Caps Lock case inversion while locked | yes | present |

## 3. IME windows

| Window | Shared KeyKey | Ubuntu Linux |
| :--- | :--- | :--- |
| Floating bar | IM name, 中/英 (or neutral `[ A ]` under Caps Lock with localized `"Caps Lock"` hover tooltip & click hint), 半/全, 繁/簡, symbols, keyboard, gear menu (showing `(Shift+Space)` only when `ToggleFullWidthWithShiftSpace` is enabled), drag, saved `FloatingBarPosX/Y`, hide 中/英 when Caps Lock drives mode, mini mode shows the method badge and keeps 半/全 | present |
| Candidate panel | vertical/horizontal, header preedit, paging, click select, `⇧1`–`⇧9`, `␣`, OneKey masked `·` keys, locked vs live highlight, clamp to monitor, candidate font 11–32 with key font 10–28, header font 11–28, and `0.80x` (`11–26 pt`) `Sans Medium` right-aligned source/radical/Jyutping+tone annotations | present: Cairo-drawn panel walks UTF-8 selection keys, blends live row 0 highlight from active theme accent or custom highlight color (preserving Classic purple's tuned live tint) with luminance-safe `highlight_fg` and WCAG contrast guards, draws high-contrast `Sans Medium` right-aligned annotations (`pal.ann`, locked `a=0.92`) up to `KK_CAND_ANN_MAX` (`160`) bytes (vertical full `<key> · 倉 / 粵 / 英譯 / EN` or plain `hoeng1 gong2` Jyutping+tone; horizontal compact `倉 / 粵 / 譯 / 譯·粵 / +<rad>·倉 / EN` while preserving plain space-separated Jyutping+tone verbatim), and draws every candidate on the current page, including pages longer than 32 |
| Inline preedit | single underline, double underline for highlight and reading ranges; highlight uses the same candidate highlight color and adaptive `highlight_fg`, including Classic purple and bright custom highlights | present |
| Floating input buffer | used when `ShouldUseFloatingInputBuffer`; font `max(13, min(32, candidateFontSize))` | present: drawn text, underline, and caret |
| Reverse-lookup tooltip | 10 s, dismiss on next key or click; font `max(12, min(22, candidateFontSize - 1))` | present: floating-bar 中/英, 半/全, and 繁/簡 clicks keep the tooltip |
| Mode toast | 750 ms, only if `ShouldUseNotifyWindow` | present: shown only while a text field is focused |
| Symbol table | 380×270, category popup, 8-column 38×32 grid or 26 px list, last page remembered | present: closing and reopening restores the last category; Escape stays with the engine and leaves the table open |
| Punctuation keyboard | 576×184, 4×13 QWERTY map | present |
| Gear menu & GNOME Top-Bar / IBus Property Menu | methods, mode, width, simplified, symbols, keyboard, reverse lookup, floating bar, updates, preferences | present: idle gear menu omits mode, width, symbols, keyboard, and reverse lookup when no text field is focused; Ubuntu GNOME Top-Bar / IBus cached `IBusPropList` + `ibus_engine_update_property` + `property_activate` exposes enabled sub-IM radio items, `中/英` (hidden when `caps_lock_alphanumeric`), full-width, simplified, symbols, punctuation keyboard, canonical `反查編碼` submenu, `顯示浮動語言列` (persisting `ShouldShowFloatingBar` and immediately restoring/hiding the Floating Bar), and `偏好設定...` (updating GNOME Shell 46 live via `update-property` without rescanning `.cin` files on toggles); Gear menu, IBus top-bar menu, and Preferences share `kk_linux_list_reverse_lookups` SSOT |

## 4. Preferences: eight tabs

### General
Promoted UI language (`zh-HK` / `zh-CN` / `en`) above the fold, enabled modules (canonical 12-item order `#1 SmartCantonese -> #2 BlendedMixed -> #3 Generic-NewYale-cin -> #4 Generic-Relaxhk-cin ...`), primary IM, single 3-option Chinese/English toggle dropdown (`None` / `Shift` / `CapsLock`), initial mode (non-destructively locked under Caps Lock toggle with Issue #41 hint), OpenCC simplified output, sole owner of associated phrases (`Cantonese` / `Written`, opt-in `AssociatedPhraseSpacePages`, custom import/reset) and global English-to-Cantonese/Traditional translation (`EnableEnglishTranslation` + custom `CustomEnglishTranslation.txt` import/reset with gated buttons and `.txt/.tsv/.csv` hint), reverse lookup including custom `.cin`, opt-in `Shift+Space` (`ToggleFullWidthWithShiftSpace`), `Ctrl+\`, Traditional/Simplified shortcut, repeat-last shortcut (with inline collision warning), One-Key `` ` ``.

Ubuntu: present. Primary IM lists only enabled methods, refuses unchecking the last method, and uses the Preferences names, including `混合輸入（倉頡＋粵語＋英譯）` / `Mixed (Cangjie + Cantonese + EN)`, `新耶魯（單字碼表）` / `NewYale (Single-Char Table)`, and `好打注音` / `Smart Phonetic`. Custom `.cin` names follow the UI language as soon as it changes, including `示範` / `示范` / `Demo`. Custom associated-phrase and custom English translation imports are staged until Apply/OK and reloaded on Cancel. Changing the UI language keeps module checkboxes and other drafts, marks Apply dirty, and saves on OK. A clean window reloads when the live input method changes, and Apply keeps that live method unless the user picked another one.

### Smart Cantonese
Renamed heading (`智慧粵語設定` / `智慧粤语设置` / `Smart Cantonese Settings`), scheme order with Jyutping last, extra fuzzy lazy sounds (`FuzzyLazySounds` default ON), initial abbreviations (`EnablePhonologicalAbbreviations` default ON), mixed abbreviations (`EnableMixedPhonologicalAbbreviations` default ON), numeric tones (with dynamic hint when overlapping digit selection keys), space behavior (default Next Page), selection keys, humanized buffer size and cursor options, punctuation style, dynamic frequency, opt-in inline LSHK Jyutping + tone candidate annotations (`ShowCantonesePronunciation`), Esc clears, Shift uppercase, and power-shortcut tip.

Ubuntu: present.

### Mixed & Tables
Single authoritative master-detail list unifying `#2 BlendedMixed`, Cantonese `.cin` tables (`NewYale`, `RelaxHK`), Cangjie/Quick Gen 3 & Gen 5, 5-Stroke (`UIOJKL` & G6 numpad), and custom `.cin` tables (import/remove), showing only contextual controls per selected table kind, two-way compose mode radio choice, independent `BlendedMixed` `UseSpaceAsFirstCandidateSelectionKey` (default Next Page), and lossless per-table `.plist` persistence.

Ubuntu: present. `.cin` open-with is registered. Built-in tables have no `內建` badge, custom tables show a muted `自訂` badge, `移除` is disabled for built-in tables, and custom/partial Cangjie wildcards (`MatchOneChar`/`MatchZeroOrMoreChar`) are preserved across unrelated edits unless explicitly toggled or restored to defaults.

### Pinyin / Phonetic
Top 3-engine segmented switcher (`漢語拼音 | 好打注音 | 傳統注音`), Hanyu Pinyin independent Space behavior (default Next Page), selection keys, punctuation, character set defaulting to all Unicode, numeric tones, dynamic frequency, Esc, Shift uppercase; Smart and Traditional layouts (Standard, ETen, Hsu, ETen26, HanyuPinyin), independent Traditional Phonetic selection keys, buffer size, space shows candidates, Esc, Shift uppercase, move cursor, Bopomofo correction, Traditional non-Big5.

Ubuntu: present. The tab title is `拼音／注音` / `Pinyin / Phonetic`.

### Appearance
Orientation, theme Auto/Light/Dark/Classic, font size 10–32, named color presets plus hex, live candidate preview, floating bar, transparent bar, floating buffer, punctuation follows cursor, 750 ms toast, error sound, live typing sandbox.

Ubuntu: present. Orientation uses a joined segmented control. Candidate font size is clamped to `11...32`. The vertical live preview highlight row uses `max(180, fontSize * 7.5)` width. Appearance copy uses distro-neutral Linux names: `跟隨 Linux 系統主題` and `橫式候選窗 (現代 Linux)`. `Auto` (`跟隨 Linux 系統主題`) tracks XDG Desktop Portal `org.freedesktop.appearance` `color-scheme` and GNOME `GSettings` `org.gnome.desktop.interface` `color-scheme` live via `GIO` (Issue #1), syncing both Cairo IME panels and GTK 3 chrome (`gtk-application-prefer-dark-theme`) across Fedora Workstation, Ubuntu GNOME, KDE Plasma, and XFCE. The sandbox is a normal text field. When settings are dirty, the Apply Now bar appears above the sandbox with the orange info icon. When KeyKey is the active IBus input source, typing goes through KeyKey: the sandbox committed `唔該` from `mgoi`. Apply normalizes candidate colors and removes legacy `BackgroundColor` / `TextColor`. A custom highlight, background, or text hex updates the preset combo to the `自訂 (#RRGGBB)` row. Apply writes the canonical color value back into the hex field. Choosing `跟隨主題預設` clears the hex field and restores the theme fallback swatch. Changing the UI language keeps the sandbox text. Apply while a composition is open refreshes the candidate panel, floating buffer, and inline preedit.

### Phrases
Filter, Cantonese/Pinyin/Phonetic reading mode, autofill from lexicon (`@CANTO_SCHEME:scheme:char` in Cantonese mode, `@PINYIN:char` in Pinyin mode), add with scheme-prefix or `pinyin:` normalization, reject retired `粵簡:` / `ca:`, edit selected reading, delete, import, export, exclusions restore.

Ubuntu: present. Phrase names use medium weight and readings use secondary color. The reading-mode combo is 240 px wide and includes `漢語拼音`. Reading mode defaults from the primary input method, and the Cantonese label tracks the current romanization scheme. The edit sheet shows the headline `編輯詞彙讀音：` plus the phrase above the reading field, and the reading placeholder keeps the `拼:` prefix. Gear-menu reverse lookup maps `漢語拼音` to `ReverseLookup-Mandarin-bpmf-cin-HanyuPinyin`, so committing `香港` shows `xiāng · gǎng`. The exclusions sheet shows the headline `已排除的候選詞彙`, then phrase, reading, and a per-row `恢復` button. Custom associated-phrase import and reset stay staged until Apply or OK; Cancel reloads the file from disk. Phrase add/update failures use the shared error copy, and editing a reading inserts the new row before deleting the old one. Pinyin add keeps an explicit `拼調:` reading, and a toned update such as `diao4 yin1 ci2` stores `拼調:diao4,yin1,ci2`. Return in the edit sheet saves. Changing the UI language keeps the phrase filter, reading mode, and in-progress add fields.

### Symbols
Built-in categories, custom category add/delete, item add/delete/reorder, button-grid toggle.

Ubuntu: present. Custom categories appear above built-in categories, built-in rows show a separate `內建` badge, and built-in categories hide the add/delete/reorder row. Built-in and custom lists are unbounded, including hiragana, katakana, and kaomoji. Custom category names survive Apply and reload. Symbol item rows show the full glyph, including CJK punctuation such as `，` `。` `、`. Changing the UI language keeps the selected category, selected item, and in-progress add fields.

### About
Version, diagnostics (lexicon version, mmap, unigram/bigram counts, paths), manual update check, SHA-256 verified download against `SHA256SUMS.txt`, GitHub HTTPS allowlist, license and notices.

Ubuntu / Fedora: present. Check and SHA-256 download are implemented for both `.deb` (`amd64`/`arm64`) and Fedora `.rpm` (`x86_64`/`aarch64`) selected automatically via `/etc/os-release` (verified via `--updater-selftest`); a live GitHub release is required to exercise the download path. Checking shows Cancel, idle status is empty, diagnostics use the `Lexicon:` line plus `User Data:`, and every failed check or verify path uses `檢查或驗證失敗：`. The About header and update check use the shared `1.2.2` version. The GitHub releases link is a leading caption link under the author row. Changing the UI language keeps the current update status and retranslates it. About notices load `LICENSE.txt` from the data directory first, and the View Notices button shares one horizontal row with the notices copy. A release that is not newer reports `目前已是最新版本`. Preferences load and save the `KeyboardFormShouldFollowCursor` key and drop the legacy `ShouldKeyboardFollowCursor` key. Save failures show the red banner with the locale error text.

Window chrome: Restore Defaults... / Sandbox toggle (with inline `Typing Pad...` button) / `Setup Wizard...` / Cancel / Apply / OK, Apply only when dirty with `✓ Applied` pulse, Cancel reloads, Escape cancels, Return confirms OK unless focus is on an interactive control (`GtkEntry`/`GtkTextView`/`GtkSpinButton`/`GtkButton`/`GtkComboBox`/`GtkTreeView`, excluding OK), unsaved close confirmation dialog, `--tab`, `--import-cin`, `--help`. A divider sits under the eight-tab strip and above the footer. Save failures show the red banner above the footer. Stepper labels include the live value once, including `候選字體大小： N pt`. Scrolling a Preferences page leaves combo values unchanged. Single visible GNOME app-grid launcher (`keykey-preferences.desktop` with `Actions=setup;pad;`; `NoDisplay=true` on `keykey-pad.desktop` and `keykey-setup.desktop`).

## 5. Install, privacy, packaging

| Feature | Ubuntu |
| :--- | :--- |
| Desktop `.deb` (Ubuntu LTS Tier-1) & `.rpm` (Fedora Workstation GNOME + IBus) install, first-run setup, `mgoi` → `唔該` | present: Start KeyKey follows `zh-HK`, `zh-CN`, and English; desktop launchers, the `.cin` MIME comment, and IBus component descriptions include `zh_HK`, `zh_TW`, and `zh_CN` |
| Uninstall keeps user data unless purged | present |
| IME process stays offline | present |
| Shared `.plist` and `SmartMandarinUserData.db` user data | present |
| MIT license in package | present |
| Third-party notices in package | present |
| SHA-256 verified update download | present |
| CLI `--help` for Preferences, setup, pad, IBus engine, and `keykey-cli` | present |

## 6. Implementation order

1. Keep this inventory as the checklist.
2. Preferences: One-Key `` ` ``, associated-phrase modes, color presets, Cancel/Apply/OK order, independent Cangjie toggles, live input-method reload.
3. IME chrome: punctuation map, 8-column symbol table, named candidate colors, gear menu.
4. Packaging: notices, `.cin` open-with.
5. Linux chrome is drawn with Cairo and GTK. Shortcuts, setup, and packaging follow Ubuntu. Preferences reloads a clean window when the live input method changes, and Apply keeps that live method unless the user picked another one.

## 7. Verification

- `./Tools/smoke-linux.sh` still commits `mgoi` → `唔該`.
- Smoke also commits Cangjie 3, Quick 3, Quick 5, 5-Stroke, Hanyu Pinyin, Smart Phonetic, and Traditional Phonetic.
- Smoke commits Hanyu Pinyin `dao` + Tab + Space as `刀`.
- Preferences `--dump-ux` reports nine tabs, the four IME windows, and `ssot=KeyKey`.
- Preferences, setup, pad, the IBus engine, and `keykey-cli` print usage for `--help` without opening a window.
- Preferences `--prefs-sync-selftest` does not emit GTK CSS theme-parsing errors.
- `--prefs-sync-selftest` reloads a live input-method change and keeps that method on Apply.
- `--parity-selftest` cycles with Ctrl+\ while composing and while associated phrases are open, Ctrl+9 commits `3`, and `kk_linux_list_reverse_lookups` emits Off + all 11 canonical `ReverseLookup-*` options plus custom `.cin` tables in filename order with zero duplicates or `simplex`/`BlendedMixed` rows.
- Live headless `weston --xwayland` + `ibus-daemon` e2e verifies `IBus.PanelService` GNOME Shell 46 one-shot `register-properties` + `update-property` parity (including `Shift+Space` -> `KeyKey.Mode.FullWidth` roundtrip), `property_activate` Floating Bar restore (`ShouldShowFloatingBar` false -> true), canonical `ReverseLookup-Cantonese-Jyutping` selection, and sub-IM switching (`Generic-cj5-hk-cin` committing `日`) with `PROP_STATE_UNCHECKED` radio deselection guard.
- Custom associated-phrase parser accepts `唔 該,該晒` and rejects empty, oversized, and control-character files.
- Pad checks: candidate select, punctuation map, symbol table remaining open on Escape, phrase edit.

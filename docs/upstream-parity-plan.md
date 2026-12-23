# KeyKey Ubuntu upstream parity plan

KeyKeyMac and KeyKeyWin are the user-experience source of truth. This plan lists every upstream user-facing function and feature, the Ubuntu counterpart, and the remaining work. Platform plumbing with no Ubuntu equivalent is mapped to IBus, GTK, or the `.deb` journey.

Status values: `present`, `partial`, `missing`, `platform`.

## 1. Built-in input methods and tables

| Feature | Mac | Win | Ubuntu |
| :--- | :---: | :---: | :--- |
| Smart Cantonese (`智慧粵語`, badge `粵`) | yes | yes | present, engine |
| NewYale default, then Yale, Sidney Lau, EduHK, Jyutping last | yes | yes | present, Cantonese prefs |
| RelaxHK (`鬆馳粵拼`, `鬆`) | yes | yes | present, engine |
| NewYale table (`新耶魯`, `耶`) | yes | yes | present, engine |
| Quick 5 HK / Cangjie 5 HK (`速` / `倉`) | yes | yes | present, engine |
| Quick 3 / Cangjie 3 | yes | yes | present, engine |
| 5-Stroke (`筆`): `hspnz`, `wsadz`, `jklui`, G6 numpad, UIOJKL | yes | yes | present |
| Smart Phonetic / Traditional Phonetic (`注`) | yes | yes | present |
| Custom `.cin` import UTF-8 / UTF-16 / Big5 | yes | yes | present: Preferences import and `.cin` open-with |
| Unlimited user tables, HKSCS Plane-2 | yes | yes | present, engine |

## 2. Everyday typing behavior

| Feature | Shortcut / rule | Ubuntu |
| :--- | :--- | :--- |
| Switch OS input source to KeyKey | Mac Ctrl+Space / Win+Space | platform: Super+Space |
| Shift tap Chinese/English, 300 ms, opt-in, off by default | both | present |
| Caps Lock Chinese/English, opt-in | both | present: Caps Lock key flushes residue and follows lock state |
| Cycle enabled methods | Ctrl+\ | present |
| Half / full width | Shift+Space | present |
| Direct candidate select | 1–9, 0 | present |
| Space commits first/highlighted or pages | Cantonese prefs | present |
| Inline Cantonese phrase save | Ctrl+2..6 or Shift+arrows + Enter | present if engine receives the key |
| Manual syllable split | Tab | present |
| Symbol picker | Ctrl+Alt+. / Ctrl+Opt+. | present |
| Punctuation keyboard | Ctrl+Alt+, / Ctrl+Opt+, | present: Windows and macOS maps, switchable |
| Traditional/Simplified toggle | Ctrl+Alt+S, opt-in | present |
| Repeat last commit | Ctrl+Alt+G, opt-in, idle only | present |
| Inline evaluator | Ctrl+9 | present if engine receives the key |
| One-Key menu | `` ` `` or `~`, opt-in | present |
| Associated phrases after commit | Shift+1..9 | present, engine |
| Reverse lookup tooltip, 10 s | after commit | present: 10 s hold, next key, and click dismiss |
| Flush residue on focus loss / IM cycle / mode toggle | both | present |
| Command/Super shortcuts pass through | both | present |
| Password / PIN field bypass | Win secure mode | present: IBus password and PIN purpose |
| Caps Lock case inversion while locked | both | present |

## 3. IME windows

| Window | Required behavior | Ubuntu |
| :--- | :--- | :--- |
| Floating bar | IM name, 中/英, 半/全, 繁/簡, symbols, keyboard, gear menu, drag, saved `FloatingBarPosX/Y`, stays while KeyKey is selected, hide 中/英 when Caps Lock drives mode, mini mode keeps 半/全 | present |
| Candidate panel | vertical/horizontal, header preedit, paging, click select, `⇧1`–`⇧9`, `␣`, locked vs live highlight, clamp to monitor | present: Cairo-drawn panel |
| Inline preedit | single underline, double underline for highlight and reading ranges | present |
| Floating input buffer | used when `ShouldUseFloatingInputBuffer` | present: drawn text, underline, and caret |
| Reverse-lookup tooltip | 10 s, dismiss on next key or click | present |
| Mode toast | 750 ms, only if `ShouldUseNotifyWindow` | present |
| Symbol table | 18 categories, last page remembered, grid or list | present |
| Symbol keyboard | arrows, Tab/Shift+Tab, Enter/Space, Page, Home/End, Escape, F4 / Alt+Down | present |
| Mac punctuation keyboard | 4×13 QWERTY glyphs from `PunctuationKeyboardPanel.swift` | present |
| Windows 46-key punctuation keyboard | 13/12/11/10 classic map, direct key intercept | present |
| Gear menu | methods, mode, width, simplified, symbols, keyboard, reverse lookup, floating bar, updates, preferences | present |

## 4. Preferences: nine tabs

### General
Enabled modules, primary IM, initial mode, UI language (`zh-HK` / `zh-CN` / `en`), OpenCC simplified output, associated phrases, associated-phrase mode, custom associated-phrase import/reset with 4 MiB parser and head/tail counts, reverse lookup including custom `.cin`, Shift/Caps/Ctrl+\, Traditional/Simplified shortcut, repeat-last shortcut, One-Key `` ` `` / `~`.

Ubuntu: present.

### Cantonese
Scheme order with Jyutping last, extra fuzzy lazy sounds, initial abbreviations, mixed abbreviations, numeric tones, space behavior, selection keys, buffer size, punctuation style, dynamic frequency, Esc clears, Shift uppercase, move cursor after selection.

Ubuntu: present.

### Phonetic
Smart and Traditional layouts (Standard, ETen, Hsu, ETen26, HanyuPinyin), selection keys, buffer size, space shows candidates, Esc, Shift uppercase, move cursor, Bopomofo correction, Traditional non-Big5.

Ubuntu: present.

### Cangjie / Quick
Generation 3 vs 5, commit at max, dynamic frequency, compose while typing, clear on error, mutual exclusion of those two flags, wildcards, Shift uppercase, punctuation, character set, Quick space-as-first.

Ubuntu: present.

### Generic
Module list, import/remove `.cin`, max radical length, punctuation, typing flags, wildcards, 5-Stroke UIOJKL and numpad.

Ubuntu: present. `.cin` open-with is registered.

### Appearance
Orientation, theme Auto/Light/Dark/Classic, font size, custom colors, live candidate preview, floating bar, transparent bar, floating buffer, punctuation follows cursor, 750 ms toast, error sound, live typing sandbox, mini mode.

Ubuntu: present. The sandbox is a plain text field; it uses KeyKey only after KeyKey is the active input source.

### Phrases
Filter, Cantonese/Phonetic reading mode, autofill from lexicon (`@CANTO_SCHEME:scheme:char` in Cantonese mode), add with scheme-prefix normalization, reject retired `粵簡:` / `ca:`, edit selected reading, delete, import, export, exclusions restore.

Ubuntu: present.

### Symbols
Built-in categories, custom category add/delete, item add/delete/reorder, button-grid toggle.

Ubuntu: present.

### About
Version, diagnostics (lexicon version, mmap, unigram/bigram counts, paths), manual update check, SHA-256 verified download against `SHA256SUMS.txt`, GitHub HTTPS allowlist, license and notices.

Ubuntu: present. Check and SHA-256 download are implemented; a live GitHub release is required to exercise the download path.

Window chrome: OK / Cancel / Apply, Apply only when dirty, Cancel reloads, `--tab`, `--import-cin`.

## 5. Install, privacy, packaging

| Feature | Ubuntu |
| :--- | :--- |
| Desktop `.deb` install, first-run setup, `mgoi` → `唔該` | present |
| Uninstall keeps user data unless purged | present |
| IME process stays offline | present |
| Shared `.plist` and `SmartMandarinUserData.db` with Mac/Win | present |
| MIT license in package | present |
| Third-party notices in package | present |
| SHA-256 verified update download | present |

## 6. Implementation order

1. Keep this inventory as the checklist.
2. Preferences: phrase mode and scheme-aware autofill, custom associated-phrase parser, reverse lookup for custom `.cin`, One-Key `~`, mini mode, SHA-256 update download.
3. IME chrome: reverse-lookup menu, floating-bar toggle, symbol keyboard navigation, both punctuation layouts, tooltip click dismiss, password/PIN passthrough.
4. Packaging: notices, `.cin` open-with.
5. Remaining honest gaps: input-method names and some combo values still follow the engine locale rather than a full Preferences string table; the appearance sandbox uses KeyKey only after KeyKey is the active input source; Cairo chrome is a Linux drawing of the Mac/Win panels, not AppKit or Direct2D. Do not call the port fully faithful until those remaining gaps are closed.

## 7. Verification

- `./Tools/smoke-linux.sh` still commits `mgoi` → `唔該`.
- Preferences `--dump-ux` still reports nine tabs and the four IME windows.
- Custom associated-phrase parser accepts `唔 該,該晒` and rejects empty, oversized, and control-character files.
- Pad checks: candidate select, both punctuation maps, symbol arrows/Enter/Escape, phrase edit.

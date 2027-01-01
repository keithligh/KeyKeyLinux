# Reasoning Artifact — KeyKeyLinux Native Philosophy Alignment & Defect Remediation (`LinuxPhilosophyAlignment`)

- **Date:** 2027-01-01
- **Repeat-Key:** `problem=linux-frontend-silent-failures-duplication-polling-and-packaging-bandaids · method=linux-native-error-surfacing-ssot-consolidation-and-event-gated-x11-watch`
- **Own-part:** Pre-existing Linux-native frontend and packaging code in `Linux/include/keykey_linux.h`, `Linux/src/{kk_core,custom_assoc,keykey_setup,keykey_pad,ibus_engine,keykey_ui,keykey_prefs}.c`, `Packaging/ubuntu/build-deb.sh`, and `Packaging/fedora/keykey.spec` · **confirmed as the cause** (verified directly by isolated `asga-forensic` trace; zero changes required or permitted in read-only upstream `KeyKeyWin` mirrors `EngineRust/`, `DataTables/`, `Databases/KeyKeyLexicon.klm`, or `Tools/BuildDatabase.py`).
- **Prior Surface Failure Count:** `0` unresolved prior RCAs in `docs/governance/` (verified via directory listing: only `DEFERRED.md`, `DEFERRED_ARCHIVE.md`, `LEARNINGS.md`, and closed `SyncKeyKeyWinV114` artifacts present). Checked `docs/governance/LEARNINGS.md` (upstream `KeyKeyWin` always leads version numbers — version stays `1.1.4`).

---

## 1. The Symptom

A full coding-philosophy audit of `KeyKeyLinux` (`Linux/` and `Packaging/`) against the project's immutable engineering laws (**No Fallback / No Silence**, **Error Transparency**, **SSOT**, **Safe Code Sharing**, **Avoid Over-Engineering**, **No Bandaids**, **Dignity in Craft**) revealed eight concrete Linux-native defects (`P0-1..P0-4`, `P1-1..P1-4`) plus dead packaging workaround code (`P2-2`):

1. **`P0-1` (Fake Counts / Silent Failures in User Phrases):** `keykey-preferences` displays `"Imported 0 phrases"` / `"Exported 0 phrases"` on import/export failure (and always `"1"` on success regardless of actual phrase count) and silently ignores database failures in delete/exclusion-restore.
2. **`P0-2` (Silent Failure, Shell Injection, & Premature Completion in `keykey-setup`):** Clicking `"開始使用"` (`Get Started`) discards `add_input_source()` errors, injects the existing GNOME `sources` string into a double-quoted shell command (`g_spawn_command_line_sync`), checks `strstr(out, "keykey")` loosely, and unconditionally writes `setup-complete` even on `"只試打"` (`Try Typing`) or failed registration.
3. **`P0-3` (Silent Desktop Init Failure):** Missing/corrupt lexicon or runtime initialization failures leave `sess->runtime_error` blank when `kk_resolve_data_dir()` fails, cause `ibus-engine-keykey` to pass through every keystroke silently with no top-bar error indicator, cause `keykey-preferences` GUI startup to exit `1` with zero dialog (and `--dump-ux` to exit `0` with truncated output), and omit `sess.runtime_error` from `keykey-pad`'s error dialog.
4. **`P0-4` (Unchecked `.plist` Writes, Fake `"Success"` Banner, & Full-Width Truncation):** Multiple `kk_linux_plist_write()` and `kk_linux_seed_generic_plist()` calls discard their return values, `save_all()` formats stale C `errno` via `g_strerror(errno)` after Rust FFI calls (often displaying `"Failed to save preferences: Success"`), and `kk_core.c` converts full-width committed text into fixed stack buffers (`fw[1024]` / `fw[4096]`).
5. **`P1-1` (Always-On 1,000 Hz Idle X11 Polling, Data Race, & Duplicated X11 Helpers):** `ibus_engine.c`'s `press_poll_thread` runs `usleep(1000)` permanently (even while idle, disabled, unfocused, or under Wayland), reads `g_watch_win`/`g_watch_top` without synchronization, leaks stale pointers across `focus_out`/`disable`/`finalize`, and duplicates `x_toplevel_window`/`x_window_pid` as `thread_toplevel`/`window_pid_on`.
6. **`P1-2` (Snippets XML Corruption, Fragile `fgets` `.plist` Scanners, & `custom_assoc.c` Drift):** `save_snips()` XML-escapes `&`/`<`/`>` while `load_snips()` uses 1,024-byte `fgets` lines without entity unescaping (double-escaping `R&D -> R&amp;D -> R&amp;amp;D` and dropping multiline or `>1024`-byte snippets silently); `keykey_pad.c` and `keykey_setup.c` duplicate 45-line `fgets` `.plist` scanners that fail on single-line `<key>UiLanguage</key><string>en</string>`; `custom_assoc.c` caps `CUSTOM_EN_MAX_CANDS` at `24` (vs upstream `EngineRust` `36`), uses `O(N^2)` `strcat` + blank-line-skewing `strtok_r`, and `keykey_prefs.c` leaves `localize_assoc_error` as a `(void)app;` stub (and leaks `g_markup_escape_text` in `set_assoc_error_label`).
7. **`P1-3` (Duplicated UI-Language Selectors & Built-In IM Display Tables):** Seven separate UI-language pickers (`pad`/`setup` missing `zh-SG`) and four separate built-in IM name tables exist across `Linux/src/`.
8. **`P1-4` (Cross-Session Global State Pollution):** Process-global `g_shared_mode_*` leaks `alphanumeric`/`full_width` across distinct `user_dir` profiles, and `kk_linux_session_open` resets global `g_keycode_evdev = -1` for all sibling sessions.
9. **`P2-2` (Dead Packaging Bandaid):** `Packaging/ubuntu/build-deb.sh` and `Packaging/fedora/keykey.spec` still run `sed -i 's/^Icon=.*/Icon=keykey/'` even though both `.desktop` files already declare `Icon=keykey`.

---

## 2. The Root Cause

1. **FFI Boolean-vs-Count and `errno` Impedance Mismatch (`P0-1`, `P0-4`):** `EngineRust/src/ffi.rs` (`kk_phrase_import_file`, `kk_phrase_export_file`, `kk_phrase_delete_row`, `kk_phrase_remove_exclusion`, `kk_plist_write`) returns `i32` booleans (`1` = success, `0` = failure) and does not populate C `errno`. Linux callers treated `0|1` as counts, ignored return values, or read stale `errno` after `kk_plist_destroy`.
2. **Ad-Hoc Shell & Line-Scanner Shortcuts (`P0-2`, `P1-2`):** Instead of reusing GLib's built-in `g_spawn_sync` (`argv[]`), `GVariant` parser/builder, `GMarkupParser`, and the already-linked `EngineRust` `kk_plist_open` XML parser, earlier code assembled shell strings and line-based `fgets` / `strstr` parsers.
3. **Missing Linux-Layer SSOT Helpers & Unscoped Globals (`P1-3`, `P1-4`):** `kk_core.c` kept `pick_ui_lang` private, returned `fallback` early in `kk_linux_localize_im_name`, and stored `g_shared_*` / `g_keycode_evdev` as unguarded process-global scalars rather than per-`user_dir` / per-session state.
4. **Un-Gated Background Polling Thread (`P1-1`):** `press_poll_thread` was written as an unconditional `while (1) { ... usleep(1000); }` loop with raw global window handles rather than a condition-variable-gated helper that only runs while actively composing inside an X11 client window.

---

## 3. The Evidence

Verified directly from source by isolated `asga-forensic` and `asga-architect`:
- `EngineRust/src/ffi.rs:857, 885-907, 956` & `EngineRust/src/user_db.rs:2365, 2447, 2470, 2699` (all return `bool as i32`).
- `Linux/src/keykey_prefs.c:481-531` (`write_generic_draft`, `write_cj_drafts` `void`), `:1810-1901` (`load_snips`/`save_snips`), `:2403-2469` (`save_all` unchecked writes & `g_strerror(errno)`), `:3345-3444` (`on_phrase_del`, `on_excl_restore`, `on_phrase_import`, `on_phrase_export`, `localize_assoc_error`), `:3520-3522` (`set_assoc_error_label` leak), `:6722-6848` (`dump_pick`, `dump_prefs_im_name`, `dump_ux`), `:7181` (silent GUI startup exit).
- `Linux/src/keykey_setup.c:23-75` (`setup_t`, `load_setup_language`), `:126-149` (`engine_visible`, `source_enabled`, `mark_setup_complete`), `:170-256` (`add_input_source`, `on_try`, `on_start`).
- `Linux/src/keykey_pad.c:22-72` (`pad_pick`, `pad_boot_language`), `:421-435` (static dialog omitting `app.sess.runtime_error`).
- `Linux/src/ibus_engine.c:258-317` vs `:636-695` (duplicate X11 helpers), `:739-793` (`press_poll_thread` 1,000 Hz loop & unsynchronized globals), `:1397-1402` & `:1681-1701` (silent `!engine->ready`), `:1831-1848` (unchecked `kk_linux_plist_write`).
- `Linux/src/keykey_ui.c:1027-1037, 1111-1122, 1141-1147, 1998-2013` (unchecked writes + duplicate `ui_t`).
- `Linux/src/kk_core.c:71, 581-619, 1032-1037, 1278-1284, 1322-1416, 2338-2430, 3398-3417`.
- `Linux/src/custom_assoc.c:167, 267-281, 302` (`strtok_r`, `strcat`, `CUSTOM_EN_MAX_CANDS 24` vs `EngineRust/src/engine.rs:342` `36`).
- `Linux/data/keykey-{pad,preferences}.desktop:12` (`Icon=keykey`) vs `Packaging/ubuntu/build-deb.sh:70-73` & `Packaging/fedora/keykey.spec:74-76`.

---

## 4. The Resolution

Eliminate every root cause strictly within Linux-native owners (`Linux/` and `Packaging/`) while keeping upstream mirrors (`EngineRust/`, `DataTables/`, `Databases/`, `Tools/BuildDatabase.py`) and version `1.1.4` 100% untouched:
1. Centralize UI-language normalization/picking/boot-loading (`kk_linux_normalize_ui_lang`, `kk_linux_pick_ui_lang`, `kk_linux_boot_ui_language`), Preferences IM display naming (`kk_linux_prefs_im_name`), per-`user_dir` mutex-guarded shared mode state, per-session `keycode_evdev`, heap-allocated full-width conversion, `int`-returning `kk_linux_seed_generic_plist`, and non-empty `runtime_error` on missing `data_dir` in `Linux/src/kk_core.c` (`Linux/include/keykey_linux.h`).
2. Fix `Linux/src/keykey_prefs.c` to report honest phrase import/export/delete/restore outcomes, check every `.plist`/config write with target-specific error banners, show a localized GTK error dialog on GUI startup failure, parse/serialize `UserCannedMessages.plist` losslessly with GLib `GMarkupParser` + `g_markup_escape_text`, localize custom-table import errors cleanly in the GUI, and fix the `set_assoc_error_label` leak.
3. Fix `Linux/src/keykey_setup.c` to use shell-free `g_spawn_sync` (`argv[]`) + `GVariant` `a(ss)` parsing/building for exact `('ibus', 'keykey')` tuple handling, surface `add_input_source` failures in `on_start`, and gate `mark_setup_complete()`.
4. Fix `Linux/src/ibus_engine.c`, `Linux/src/keykey_ui.c`, and `Linux/src/keykey_pad.c` to surface init and `.plist` write failures transparently, add `G_FILE_MONITOR_WATCH_MOVES`, deduplicate X11 helpers, and guard/park `press_poll_thread` on `g_watch_lock` + `g_watch_cond` (0 wakeups when idle or on Wayland).
5. Align `Linux/src/custom_assoc.c` (`CUSTOM_EN_MAX_CANDS = 36`, `O(N)` serialization, exact `strchr` line counting) and remove dead `sed -i` icon patches from `Packaging/ubuntu/build-deb.sh` and `Packaging/fedora/keykey.spec`.

---

## 5. Knowledge Preservation

- Existing `docs/SYSTEM_KNOWLEDGE.md` already documents GTK/IBus/Wayland/portal traps; the new FFI boolean-vs-count/non-`errno` and English CLI parser error contracts are enforced directly via new regression assertions in `Linux/src/keykey_cli.c`, `Linux/src/keykey_prefs.c`, and `Tools/smoke-linux.sh`.

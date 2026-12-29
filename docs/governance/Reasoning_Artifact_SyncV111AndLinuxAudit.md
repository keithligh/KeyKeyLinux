# Reasoning Artifact — `KeyKeyWin@v1.1.1` Sync & Native Linux IBus / Atomic Persistence Audit

**Date:** 2026-12-29
**Repeat-Key:** problem=linux-v111-candidate-continuity-password-lockout-and-atomic-persistence · method=sync-enginerust-v111-defer-composing-reloads-scrub-ibus-password-state-and-unify-kk-linux-write-atomic
**Own-part:** Audited v1.1.0 (`7630609` / `4fb1b85`) Linux C frontend and `EngineRust` bridge first · confirmed 6 Linux-native defects alongside the missing upstream `KeyKeyWin@v1.1.1` (`970009f`) `EngineRust` fixes

---

## 1. The Symptom

1. **Upstream `EngineRust` (`v1.1.0` -> `v1.1.1`) Gaps:** `KeyKeyLinux` `v1.1.0` (`7630609`) still runs `KeyKeyWin@v1.1.0` (`8325d52`) `EngineRust`, which lacks `OVIMGeneric` `ComposeWhileTyping` prefix-gap candidate continuity (`cheu`/`cheun` -> `cheung`, `jeu`/`jeun` -> `jeung`), in-place dead-key `beep = true` rejection keeping candidate windows open (`i`/`q`/`r`/`v`/`z` idle and `ngo` + `q` mid-word), `BlendedMixed` unfiltered `adjacent_prev_raw_text` under TC2SC + passthrough/digit-context resets, `user_db` coalesce-before-evict dirty queues + `!wal_exists && !journal_exists` immutable reads (`SqliteDb::open_readonly_immutable`), `EngineRust/src/atomic_io.rs` SSOT, and `kk_session_activate` reload deferral (`activate_with_reload(rt, false)`).
2. **Native Linux IBus / GTK / C Frontend Defects Found in Audit:**
   - Focusing an input context or receiving `.keykey_reload_gen` via `GFileMonitor` can call `kk_runtime_check_reload` while a tracked session is actively composing or displaying candidates.
   - `engine->secure` in `Linux/src/ibus_engine.c` is never reset on `focus_out` or `disable`, causing stale password-purpose lockouts on subsequent legacy X11/Wayland clients that never emit `SetContentType`; switching into `IBUS_INPUT_PURPOSE_PASSWORD`/`PIN` mid-composition does not scrub `EngineSession` or hide IBus preedit/lookup tables; and switching back from `PASSWORD` to `FREE_FORM` in a single-`IBusInputContext` app (Chromium/Electron) leaves `ui->focused == 0` until a key press.
   - `keykey_ui.c` (`kk_ui_set_caret` / `place_near_caret`) clobbers `last_caret_x/y` with `(0, 0)` on Wayland origin-zero rects `(0, 0, 0, h)` and treats valid negative secondary-monitor coordinates as unpositioned.
   - `flush_residue_and_clear` in `kk_core.c` clears candidate-only state without setting `out->state_changed = 1`, and alphanumeric passthrough misses Numpad digit/decimal tracking (`XK_KP_0..XK_KP_9`, `XK_KP_DECIMAL`).
   - Multiple C durable writes (`kk_linux_import_cin`, `kk_linux_signal_config_reload`, `save_snips` for `UserCannedMessages.plist`, `mark_setup_complete`, and missing `fsync`/dir-`fsync` in `save_custom_assoc_if_dirty`, `save_custom_english_if_dirty`, and `copy_file_atomic_0644`/`stage_deb_atomic_0644`) use non-atomic truncation or skip crash-durable sync.
   - `on_plist_changed` in `keykey_prefs.c` ignores `GFile *other` on `G_FILE_MONITOR_EVENT_RENAMED`, missing instant atomic-rename notifications whose source is `.tmp`.

## 2. The Root Cause

1. **`EngineRust` & Platform FFI Parity:** `KeyKeyLinux` defines `pub use linux_ffi as win_ffi;` in `EngineRust/src/lib.rs`, so syncing `EngineRust@v1.1.1` requires porting `SQLITE_OPEN_URI` and `SqliteDb::open_readonly_immutable` into `linux_ffi.rs` (plus `win_ffi.rs` and `macos_ffi.rs` for cross-target compile cleanliness) while preserving `KeyKeyLinux`'s `kk_plist_*` FFI/plist helpers and `load_appearance` clamps.
2. **Untracked Sibling Sessions & Eager Reloads:** `kk_core.c` did not maintain a process-wide registry of open `KkLinuxSession`s, and `kk_linux_check_config_reload` advanced `sess->reload_gen` without checking whether any tracked session had `kk_session_is_composing != 0 || kk_session_is_candidate_visible != 0`.
3. **Shared IBus Engine Password Lifecycle:** Because `ibus-engine-keykey` reuses a `KeyKeyEngine` across clients and single-context browsers mutate `set_content_type` in place without `FocusOut`/`FocusIn`, `engine->secure` must scrub composition/preedit on entry, restore focus on `secure -> normal` transitions, and clear `engine->secure` on real `focus_out` and `disable`.
4. **Fragmented C File Writes:** C frontends wrote directly with `fopen(..., "w"/"wb")` or omitted `fsync(fd)` and parent-directory `fsync(dfd)` instead of routing through one shared POSIX atomic persistence helper.

## 3. The Evidence

- Upstream `KeyKeyWin@v1.1.1` (`970009fe500d91618866d8aa2b09dc27b4b66c17`): `docs/CROSS_PLATFORM_SYNC.md` (`v1.1.1` entry), `EngineRust/src/{atomic_io.rs, lib.rs, win_ffi.rs, plist.rs, klm.rs, user_db.rs, engine.rs, ffi.rs, bin/cooker.rs}`, `Tools/BuildDatabase.py`.
- `Linux/src/kk_core.c`: `handle_key_ex_inner` (`L780`), `flush_residue_and_clear` (`L1058`), `find_cin_in_dir` (`L1688`), `kk_linux_import_cin` (`L2118` raw `fopen(dest, "wb")`), `kk_linux_signal_config_reload` (`L2294` raw `fopen(path, "w")`), `kk_linux_check_config_reload` (`L2303` no busy-session deferral).
- `Linux/src/ibus_engine.c`: `keykey_engine_enable` (`L1376`), `keykey_engine_disable` (`L1388`), `keykey_engine_focus_in` (`L1405`), `keykey_engine_focus_out` (`L1449`), `keykey_engine_reset` (`L1503`), `on_reload_marker` (`L1566`), `keykey_engine_set_content_type` (`L1645`).
- `Linux/src/keykey_ui.c`: `place_near_caret` (`L624`), `kk_ui_set_caret` (`L2146`, `L2153`).
- `Linux/src/keykey_prefs.c`: `save_snips` (`L1894` raw `fopen(path, "w")`), `save_custom_assoc_if_dirty` (`L3455`), `save_custom_english_if_dirty` (`L3654`), `copy_file_atomic_0644`/`stage_deb_atomic_0644` (`L5242`), `on_plist_changed` (`L6017` `(void)other`).
- `Linux/src/keykey_setup.c`: `mark_setup_complete` (`L127` raw `fopen(path, "w")`).
- `Linux/Makefile`: `$(ENGINE_LIB)` (`L31`) missing `$(ENGINE)/src/atomic_io.rs`.

## 4. The Resolution

1. Sync `EngineRust/` (`atomic_io.rs`, `lib.rs`, `plist.rs`, `klm.rs`, `user_db.rs`, `engine.rs`, `ffi.rs`, `bin/cooker.rs`, `Cargo.{toml,lock}`) and `Tools/BuildDatabase.py` from `KeyKeyWin@v1.1.1`, porting `SQLITE_OPEN_URI` + `SqliteDb::open_readonly_immutable` into `linux_ffi.rs`, `win_ffi.rs`, and `macos_ffi.rs` while preserving every Linux shim (`linux_ffi.rs`, `macos_ffi.rs`, `build.rs`, `linux_text.c`, `PlistValue::remove_key`, `kk_plist_*` array/remove exports, `load_appearance` clamps).
2. Add process-wide tracked session registry + `kk_linux_any_session_busy()` in `kk_core.c` and defer `kk_linux_check_config_reload` before advancing `sess->reload_gen` whenever any tracked session is composing or showing candidates; defer `on_reload_marker`/`on_pad_reload` and flush immediately upon composition completion.
3. Cure `IBUS_INPUT_PURPOSE_PASSWORD`/`PIN` entry scrubbing, single-context `PASSWORD -> FREE_FORM` focus restoration, `focus_out`/`disable` `engine->secure` reset, `g_engine_lock` symmetry in `reset`/`disable`, and multi-monitor/origin-zero caret positioning in `keykey_ui.c`.
4. Introduce one C atomic persistence SSOT (`kk_linux_write_atomic` + `kk_linux_sync_parent_dir` in `kk_core.c`, using `.tmp`-suffixed sibling temp files, `O_EXCL`, `fsync(fd)`, `rename`, and parent-dir `fsync`), route every durable C write through it, and check `other` in `on_plist_changed`.
5. Pre-bump all `KeyKeyLinux` version owners to `1.1.1` (leaving `DataTables/Relaxhk.cin` and `Databases/KeyKeyLexicon.klm` untouched), add unit/selftest/Wayland+IBus e2e regression tests, run CodeRabbit + `asga-poet`, and stage locally on `main`.

## 5. Knowledge Preservation

- Added Section 5 to `docs/SYSTEM_KNOWLEDGE.md` documenting IBus `set_content_type` single-context & cross-client `IBUS_INPUT_PURPOSE_PASSWORD` lifecycle and GLib `G_FILE_MONITOR_EVENT_RENAMED` `other`-destination reporting on POSIX atomic `rename()`, enforced by `Reader: Tools/smoke-linux.sh`.

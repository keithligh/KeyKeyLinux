# Walkthrough Artifact — Sync `KeyKeyWin@v1.1.1` & Native Linux Audit (`SyncV111AndLinuxAudit`)

- **Date:** 2026-12-29
- **Plan & RCAs:**
  - `docs/governance/Reasoning_Artifact_SyncV111AndLinuxAudit.md`
  - `docs/governance/Implementation_Plan_SyncV111AndLinuxAudit.md`
  - `docs/governance/System_Impact_SyncV111AndLinuxAudit.md`
- **Independent Reviewer:** `asga-poet` subagent (`3db75b0f-0da7-4369-bc30-1c121c53c206`)

---

## 1. Mission & Scope

- **Verbatim Request:** Sync `KeyKeyLinux` one-way from upstream `https://github.com/keithligh/KeyKeyWin` tag `v1.1.1` (`970009fe500d91618866d8aa2b09dc27b4b66c17`), read upstream `docs/CROSS_PLATFORM_SYNC.md` (`v1.1.1` entry), audit the native Linux Fcitx5 / IBus + Preferences layers for any platform-equivalent candidate-popup disappearance or non-atomic write issues, pre-bump to `1.1.1`, run full verification + CodeRabbit, and commit locally on `main` for review before pushing.
- **Repository Product Truth:** `KeyKeyLinux` is exclusively an **IBus + GTK 3 + `Linux/Makefile` + `Packaging/ubuntu/`** native Ubuntu IME repository (no Fcitx5 or `CMakeLists.txt` layer exists). All Section 2/3 requirements were mapped to the actual IBus/GTK/C/Makefile/Ubuntu `.deb` owners.
- **Explicit Exclusions:**
  - `DataTables/Relaxhk.cin`, `Databases/KeyKeyLexicon.klm`, and `include/keykey_engine_ffi.h` were kept 100% untouched (`Recook KeyKeyLexicon.klm: NO`).
  - No `git tag`, no `git push`, and no GitHub Release publish until explicit Human Architect approval.

---

## 2. What Changed

### Shared Rust Core & Tooling (`KeyKeyWin@v1.1.1` Sync)
- **`EngineRust/src/atomic_io.rs` (new) & `EngineRust/src/lib.rs`:** Added shared Rust atomic persistence SSOT (`write_bytes_atomic_ext` / `write_bytes_atomic_with_retry`) with sibling temp files, `sync_data()`, POSIX `#[cfg(not(windows))]` parent-directory `sync_all()` after `fs::rename`, RAII cleanup armed strictly after `create_new` succeeds, Unix `0o600` temp creation + existing target mode preservation (`test_v111_atomic_io_unix_preserves_0600_permissions`), and static guard `test_v111_no_direct_fs_write_in_production_rust_sources`.
- **`EngineRust/src/{plist.rs, klm.rs, user_db.rs, engine.rs, ffi.rs, bin/cooker.rs}`, `EngineRust/Cargo.{toml,lock}`, `Tools/BuildDatabase.py`:** Synced `v1.1.0..v1.1.1` (`kk_session_activate` -> `activate_with_reload(rt, false)`, `OVIMGeneric` RelaxHK prefix-gap continuity & idle/mid-composition dead-key beep keeping panel open, `BlendedMixed` `TC2SC` + passthrough bigram & digit-context reset, `user_db` dirty-queue coalescing + immutable read-only opens when `!wal_exists && !journal_exists`, version `1.1.1`). Preserved all `KeyKeyLinux` shims (`linux_ffi.rs`, `macos_ffi.rs`, `build.rs`, `linux_text.c`, `PlistValue::remove_key`, `kk_plist_*`, `sz.clamp(11, 32)`, `ShouldKeyboardFollowCursor` fallback).
- **`EngineRust/src/{linux_ffi.rs, macos_ffi.rs, win_ffi.rs}`:** Ported `SQLITE_OPEN_URI` + `SqliteDb::open_readonly_immutable(path: &Path)` (`file://{encoded}?immutable=1` with POSIX `%5C` literal backslash encoding in `linux_ffi.rs`/`macos_ffi.rs` and Windows `\\?\` `.get(..8)` UTF-8-safe handling in `win_ffi.rs`), plus `test_linux_sqlite_open_readonly_immutable_uri_and_multibyte` (including literal backslash filename coverage).

### Native Linux IBus / GTK / Core / Preferences / Pad / Setup Hardening
- **`Linux/Makefile`:** Added `$(ENGINE)/src/atomic_io.rs` to `$(ENGINE_LIB)` dependencies.
- **`Linux/include/keykey_linux.h` & `Linux/src/kk_core.c`:** Added `kk_linux_sync_parent_dir`, `kk_linux_write_atomic` (short same-dir `.kk.<pid>.<seq>.tmp` basename preventing 255-byte `ENAMETOOLONG`, `0600` temp creation + `fchmod` mode preservation, `fsync`, `rename`, parent-dir `fsync`), and mutex-guarded live session registry `kk_linux_any_session_busy()`. Guarded `kk_linux_check_config_reload` before advancing `sess->reload_gen`; routed `kk_linux_import_cin` and monotonic `kk_linux_signal_config_reload` through `kk_linux_write_atomic`; added parent-dir `fsync` on `kk_linux_remove_cin`; removed `.tmp.` substring exclusion from `find_cin_in_dir` (temp files end in `.tmp`, not `.cin`); set `out->state_changed = 1` in `flush_residue_and_clear`; tracked Numpad digits/decimal in alphanumeric passthrough.
- **`Linux/src/ibus_engine.c`:** Wired `reload_deferred` in `on_reload_marker` / `process_key_event` and guarded `kk_linux_check_config_reload(&engine->sess, 0)` on `enable`/`focus_in`; added `ibus_purpose_is_secure` (querying `ibus_engine_get_content_type`) and shared `scrub_secure_session` helper called from `set_content_type`, `enable`, and `focus_in` so single-context `PASSWORD -> FREE_FORM`, same-context `PASSWORD -> focus_out -> focus_in` (where IBus 1.5.29 suppresses duplicate `SetContentType` signals), and cross-context `ctx(PASSWORD) -> focus_out -> ctx2(default)` all work cleanly; held `g_engine_lock` and skipped commits under `engine->secure` in `disable`/`focus_out`/`reset`.
- **`Linux/src/keykey_ui.c`:** Updated `kk_ui_set_caret` and `place_near_caret` to support both negative multi-monitor coordinates and valid `(0, 0, w>0, h>0)` caret rects while treating `(0, 0, <=0, <=0)` as unpositioned.
- **`Linux/src/keykey_pad.c`:** Added `reload_deferred` deferral/flush in `on_pad_reload`, `on_key`, and `on_pad_focus` (`event->in`).
- **`Linux/src/keykey_prefs.c` & `Linux/src/keykey_setup.c`:** Routed `save_snips`, `save_custom_assoc_if_dirty`, `save_custom_english_if_dirty`, `updater-selftest` fixtures, and `mark_setup_complete` through `kk_linux_write_atomic`; added `kk_linux_sync_parent_dir` to `copy_file_atomic_0644` and `stage_deb_atomic_0644`; updated `on_plist_changed` to inspect both `file` and `other` basenames on `G_FILE_MONITOR_EVENT_RENAMED`; bumped `KEYKEY_APP_VERSION` to `"1.1.1"`.

### Version Pre-Bump (`1.1.1`), Tests & Governance
- Bumped `Linux/data/keykey.xml.in`, `Packaging/ubuntu/{debian/control, build-deb.sh}`, `Tools/asga-deb-gate.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `README.md`, `README.en.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `docs/governance/DEFERRED.md`.
- Added `changes/plan-2026-12-29-keykey-111.json` and hash-bound `receipts/keykey-1.1.1.{benchmark,assurance}.json`.
- Added `v1.1.1` & Linux audit regression tests in `Linux/src/keykey_cli.c` (`--parity-selftest`) and `Tools/smoke-linux.sh` (RelaxHK `cheu`/`cheun`/`jeu`/`jeun`, static zero-raw-`fopen("w")` check, and live `weston` + `ibus-daemon` 1.5.29-2 single-context, same-context re-focus, and cross-context password lifecycle tests).
- Recorded Hidden Truths in `docs/SYSTEM_KNOWLEDGE.md` §5 (`Reader: Tools/smoke-linux.sh`).

---

## 3. Why This Is the Most Elegant Path

- **Single Source of Truth:** Rust durable persistence flows through `EngineRust/src/atomic_io.rs`; Linux C durable persistence flows through `kk_linux_write_atomic` + `kk_linux_sync_parent_dir`; IBus password scrubbing flows through `scrub_secure_session` + `ibus_purpose_is_secure` rather than duplicating logic across `enable`, `focus_in`, and `set_content_type`.
- **Zero Drift from Upstream:** `EngineRust/src/engine.rs` stays aligned with `KeyKeyWin@v1.1.1` while cleanly preserving every Linux platform shim and untouched linguistic corpus (`Relaxhk.cin` and `KeyKeyLexicon.klm`).
- **Independent Review:** Audited by isolated read-only `asga-poet` subagent (`3db75b0f-0da7-4369-bc30-1c121c53c206`) with zero blockers.

---

## 4. Verification Performed

- **Rust Unit Suite:** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` -> **112 passed; 0 failed** (post-final-edit `cargo test --lib --offline test_v111` -> **5 passed; 0 failed**).
- **Linux Native Build & Ubuntu `.deb` Packaging:** `./Tools/build-linux.sh` & `./Packaging/ubuntu/build-deb.sh` -> built `dist/keykey_1.1.1_amd64.deb` (`30,841,274` bytes, SHA-256 `0fc26378f535f946d9444d62e12b077eb40758f0c99ba62372dd91192857d26f`), `sha256sum -c dist/SHA256SUMS.txt` -> `OK`, installed via `dpkg -i` in both `keykey-ubuntu-dev` and `keykey-ubuntu-gui`.
- **Native Selftests & Headless Wayland/IBus E2E Smoke Suite:**
  - `./build/keykey-cli --parity-selftest` -> `parity-selftest OK`
  - `./build/keykey-preferences --updater-selftest` -> `updater-selftest OK`
  - `./Tools/smoke-linux.sh` -> `SMOKE OK` (exit `0`, including live `weston` + `ibus-daemon` 1.5.29-2 single-context `PASSWORD -> FREE_FORM`, same-context `PASSWORD -> focus_out -> focus_in`, and cross-context `ctx -> ctx2` assertions).
- **Receipts & Line-Ending / Invariant Checks:**
  - `receipts/keykey-1.1.1.benchmark.json` SHA-256 `6a85a26f3e0152c835d7634f7c16f42eaa473d24208227b45f0f697bae6fd206` bound in `receipts/keykey-1.1.1.assurance.json`.
  - `git diff --stat -- DataTables/ Databases/ include/keykey_engine_ffi.h` -> empty (0 bytes changed).
  - Pure PowerShell CRLF scan -> `CRLF_COUNT=0`.
- **Local CodeRabbit CLI Review (`coderabbit.exe review --agent --uncommitted --include-untracked`):**
  - Pass 1 (`task-1896`, 15 findings): resolved all 6 valid categories (IBus `ibus_engine_get_content_type` sync, `kk_linux_write_atomic` short temp path + permission preservation + `find_cin_in_dir`, `(0, 0, w>0, h>0)` caret rect, `keykey_pad.c` focus-in reload, POSIX `%5C` URI encoding, `atomic_io.rs` guard ordering + Unix `0o600`/mode preservation).
  - Pass 2 (`task-2024`, 2 findings across 10 files): verified `kk_core.c` `mkdir_p` forward declaration already exists at line 128; fixed `ibus_engine.c` secure-session clearing on `enable`/`focus_in` via `scrub_secure_session`.
- **Visual Verification Status:** `keykey-ubuntu-gui` was upgraded to `keykey 1.1.1` and booted cleanly (`start-ubuntu-gui.sh` -> `IBus global engine set to keykey`, `GUI_STARTED_OK`). The `browser` subagent (`38302a85-c136-4d68-8666-22f9caceaaec`) was invoked against `http://127.0.0.1:6080/vnc.html?autoconnect=true&resize=scale`, but the host AUIT webview bridge timed out (`BROWSER_HOST_FACTS`: `visited_origins: none`, `latest_screenshot: none`). **I cannot verify visually. Please check.**
- **Enforcement Log Accounting (`.antigravity/asga-enforcement.log`):** Two mid-mission blocks occurred on `2026-12-29` (`16:43:50` read-only `python -c` probe blocked by `asga-shell-guard.cjs` and not run; `16:47:00` premature stop while `task-1975` was still running in background blocked by `asga-stop-check.cjs`). Both were cleanly resolved with zero unaddressed errors.

---

## 5. Deferred Items

- Existing open row in `docs/governance/DEFERRED.md` targeting `Tools/asga-deb-gate.sh` (external `ASGA_ROOT` `python3 -m asga check-release` not bundled in repo) was updated to record `1.1.1` hash-bound receipts refreshed and awaiting human release approval. No new deferrals introduced.

---

## 6. Verdict

VERDICT: APPROVE

# Implementation Plan — Sync `KeyKeyLinux` with `KeyKeyWin@v1.1.1` & Native Linux Audit (`v1.1.1`)

## 1. Verbatim Human Architect Request & Scope Check

> Sync `KeyKeyLinux` one-way from upstream `https://github.com/keithligh/KeyKeyWin` tag `v1.1.1` (`970009fe500d91618866d8aa2b09dc27b4b66c17`), read upstream `docs/CROSS_PLATFORM_SYNC.md` (`v1.1.1` entry), audit the native Linux Fcitx5 / IBus + Preferences layers for any platform-equivalent candidate-popup disappearance or non-atomic write issues, pre-bump to `1.1.1`, run full verification + CodeRabbit, and commit locally on `main` for my review before pushing.
>
> ### 1. Upstream `EngineRust/` & Shared Files to Sync (`v1.1.0..v1.1.1`)
> - Pull/merge from `KeyKeyWin@v1.1.1`:
>   - `EngineRust/src/atomic_io.rs` (NEW shared Rust atomic persistence SSOT: sibling temp file, `sync_data()`, POSIX `#[cfg(not(windows))]` parent-directory `sync_all()` after `fs::rename`, RAII cleanup, and `test_v111_no_direct_fs_write_in_production_rust_sources`)
>   - `EngineRust/src/lib.rs` (registers `pub mod atomic_io;`)
>   - `EngineRust/src/plist.rs`, `EngineRust/src/klm.rs`, `EngineRust/src/user_db.rs`, `EngineRust/src/engine.rs`, `EngineRust/src/ffi.rs`, `EngineRust/src/bin/cooker.rs`
>   - `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock`, `Tools/BuildDatabase.py`
> - **IMPORTANT for `EngineRust/src/win_ffi.rs`:** Preserve Linux's `#[link(name = "sqlite3")] extern "C"` and POSIX `mmap` / file-stamp bindings; port ONLY `pub const SQLITE_OPEN_URI: c_int = 0x0000_0040;` and `SqliteDb::open_readonly_immutable(path: &Path)` (including the UTF-8-safe `.get(..8)` check and `file://{encoded}?immutable=1` POSIX URI formatting) into `KeyKeyLinux`'s SQLite wrapper.
> - **`DataTables/Relaxhk.cin`:** Keep 100% untouched. No linguistic corpus delta (`Recook KeyKeyLexicon.klm: NO`, unless your Linux build/package gate checks the `1.1.1` metadata version string).
>
> ### 2. Critical FFI & Native Linux Bridge Checks (Fcitx5 / IBus / Preferences)
> 1. **`kk_session_activate` reload-deferral contract (`EngineRust/src/ffi.rs`):**
>    - In `v1.1.1`, `kk_session_activate` calls `activate_with_reload(rt, false)` so focusing InputContext B cannot reload shared `module_plists` / `user_cins` mid-composition while sibling InputContext A is actively composing or showing candidates.
>    - Audit `KeyKeyLinux`'s Fcitx5 (`activate` / `focusIn`) and IBus (`focus_in` / `enable`) runtime wrappers: ensure `kk_runtime_check_reload` is called on focus-in ONLY when no tracked sibling session has `kk_session_is_composing != 0 || kk_session_is_candidate_visible != 0`, matching `KeyKeyWin`'s `KeyKeyEngineRuntime::checkAndReloadConfigIfNeeded(false)`.
> 2. **Native Linux Candidate Popup, Password Hints & Atomic Persistence Audit:**
>    - Audit Fcitx5 (`InputPanel` / `CandidateList` / `CapabilityFlag::Password`) and IBus (`LookupTable` / `IBUS_INPUT_PURPOSE_PASSWORD`) for any Linux-equivalent candidate disappearance or stale password-purpose lockouts (e.g., Wayland/X11 focus-in/focus-out symmetry, Chromium single-context password-to-normal field switches, passthrough digit tracking via `kk_session_note_passthrough_key`, and flushing pending commit text on `reset` / `focusOut`).
>    - Enforce SSOT Atomic Persistence across all Linux Preferences / helper durable writes (`*.plist`, imported `.cin` tables in `DataTables/Generic/`, reload markers, custom English/associated files), using `.tmp`-suffixed sibling temp files for `.cin` imports (never `.cin`-suffixed temp files) + `fsync` + atomic rename + parent-dir `fsync`.
> 3. **Version Bump to `1.1.1`:**
>    - Pre-bump all Linux version owners (`CMakeLists.txt`, `Cargo.toml`, Fcitx5 `.conf` / Addon metadata, IBus component XML, Preferences UI, packaging scripts, release notes, badges) to `1.1.1`.
>
> ### 3. Verification Required Before Stopping
> - Run `cargo test` (`0` failures, covering `OVIMGeneric` `Generic-Relaxhk-cin` `cheu`/`cheun` -> `cheung` & `jeu`/`jeun` -> `jeung` prefix-gap continuity, idle `i`/`q`/`r`/`v`/`z` & `ngo`+`q` dead-key in-place beep keeping panel open, `BlendedMixed` `TC2SC` + passthrough bigram context & digit-context reset, `user_db` dirty-queue coalescing + `!wal_exists && !journal_exists` immutable reads, and POSIX `atomic_io` parent-dir sync).
> - Build and run all Linux native Fcitx5 / IBus / Preferences test suites (`ctest` / package checks, `0` failures).
> - Run local CodeRabbit CLI review on uncommitted changes and fix all valid findings.
> - Commit locally on `main` (NO `git push` until approved).

- **Scope Check:** `KeyKeyLinux` is exclusively an **IBus + GTK 3 + `Linux/Makefile` + Ubuntu `.deb`** repository (zero Fcitx5 or `CMakeLists.txt` layers exist). All requested sync, audit, hardening, atomic persistence, version bump (`1.1.1`), verification, CodeRabbit review, and local-only `main` commit requirements apply directly to those actual Linux owners without adding unrequested Fcitx5/CMake scaffolding. `DataTables/Relaxhk.cin` and `Databases/KeyKeyLexicon.klm` remain untouched (`Recook KeyKeyLexicon.klm: NO`).

---

## 2. Objective & Forensic Link

- **Objective:** Bring `KeyKeyLinux` to full `KeyKeyWin@v1.1.1` (`970009f`) engine and reliability parity, fix all 6 native Linux IBus/GTK/atomic-persistence defects uncovered in the audit, pre-bump to `1.1.1`, verify across Rust + Ubuntu `.deb` + headless Wayland/IBus + CodeRabbit + `asga-poet`, and stage cleanly as a local commit on `main`.
- **Forensic RCA:** `docs/governance/Reasoning_Artifact_SyncV111AndLinuxAudit.md`

---

## 3. SSOT Map

- **Product Truth:** Upstream `KeyKeyWin@v1.1.1` (`970009fe500d91618866d8aa2b09dc27b4b66c17`) `docs/CROSS_PLATFORM_SYNC.md` + `asga.policy.json` + Human Architect request above.
- **Plan:** `docs/governance/Implementation_Plan_SyncV111AndLinuxAudit.md` & `docs/governance/System_Impact_SyncV111AndLinuxAudit.md`.
- **Owners:**
  - Rust atomic persistence SSOT: `EngineRust/src/atomic_io.rs`
  - Linux SQLite URI immutable reader & POSIX shims: `EngineRust/src/linux_ffi.rs` (aliased as `win_ffi` on Linux in `EngineRust/src/lib.rs`)
  - Shared linguistic engine & SQLite cache: `EngineRust/src/{engine.rs, user_db.rs, plist.rs, klm.rs, ffi.rs, bin/cooker.rs}`
  - C atomic persistence SSOT & tracked-session reload deferral: `Linux/src/kk_core.c` (`kk_linux_write_atomic`, `kk_linux_sync_parent_dir`, `kk_linux_any_session_busy`, `kk_linux_check_config_reload`) declared in `Linux/include/keykey_linux.h`
  - IBus password-purpose lifecycle, reload deferral & focus/reset/disable symmetry: `Linux/src/ibus_engine.c`
  - Multi-monitor / origin-zero caret anchoring: `Linux/src/keykey_ui.c`
  - Preferences atomic writes & `GFileMonitor` rename destination watch: `Linux/src/keykey_prefs.c`
  - Setup / Pad atomic write & deferred reload consumers: `Linux/src/keykey_setup.c`, `Linux/src/keykey_pad.c`
  - Version & release metadata: `EngineRust/Cargo.{toml,lock}`, `EngineRust/src/{klm.rs, bin/cooker.rs}`, `Tools/BuildDatabase.py`, `Linux/data/keykey.xml.in`, `Linux/src/keykey_prefs.c`, `Packaging/ubuntu/{build-deb.sh, debian/control}`, `Tools/asga-deb-gate.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-29-keykey-111.json`, `receipts/keykey-1.1.1.{benchmark,assurance}.json`, `README.md`, `README.en.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `docs/governance/DEFERRED.md`.
- **Mirrors:** `EngineRust/src/{win_ffi.rs, macos_ffi.rs}` mirror `SQLITE_OPEN_URI` + `SqliteDb::open_readonly_immutable` for cross-target compile parity; `Linux/Makefile` mirrors `EngineRust/src/atomic_io.rs` in `$(ENGINE_LIB)` prerequisites.
- **Retirement:** Retire direct non-atomic `fopen(..., "w"/"wb")` writes in `kk_linux_import_cin`, `kk_linux_signal_config_reload`, `save_snips`, `save_custom_assoc_if_dirty`, `save_custom_english_if_dirty`, and `mark_setup_complete`, and remove temporary `refs/remotes/upstream_kkw/*` Git refs after extraction. Preserve shipped `1.1.0` `changes/plan-2026-12-28-keykey-110.json` and `receipts/keykey-1.1.0.{benchmark,assurance}.json`.

---

## 4. Planned Changes per File

- **Create:**
  - `docs/governance/Reasoning_Artifact_SyncV111AndLinuxAudit.md`
  - `docs/governance/Implementation_Plan_SyncV111AndLinuxAudit.md`
  - `docs/governance/System_Impact_SyncV111AndLinuxAudit.md`
  - `EngineRust/src/atomic_io.rs`
  - `changes/plan-2026-12-29-keykey-111.json`
  - `receipts/keykey-1.1.1.benchmark.json`
  - `receipts/keykey-1.1.1.assurance.json`
- **Modify:**
  - `docs/SYSTEM_KNOWLEDGE.md`
  - `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock`, `EngineRust/src/{lib.rs, linux_ffi.rs, win_ffi.rs, macos_ffi.rs, plist.rs, klm.rs, user_db.rs, engine.rs, ffi.rs, bin/cooker.rs}`, `Tools/BuildDatabase.py`
  - `Linux/Makefile`, `Linux/include/keykey_linux.h`, `Linux/src/{kk_core.c, ibus_engine.c, keykey_ui.c, keykey_pad.c, keykey_prefs.c, keykey_setup.c, keykey_cli.c}`, `Linux/data/keykey.xml.in`
  - `Tools/smoke-linux.sh`, `Tools/asga-deb-gate.sh`, `Packaging/ubuntu/{build-deb.sh, debian/control}`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `README.md`, `README.en.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `docs/governance/DEFERRED.md`
- **Untouched:** `DataTables/Relaxhk.cin`, `Databases/KeyKeyLexicon.klm`, `include/keykey_engine_ffi.h` (zero FFI signature delta).

---

## 5. Anti-Overengineering Justification, Risks & Rollback

- **Justification:** Every edit maps 1:1 to either an upstream `KeyKeyWin@v1.1.1` `EngineRust` fix or a verified Linux-native defect (reloading mid-composition, password lockout, origin-zero/negative caret, non-atomic durable writes, `GFileMonitor` rename destination). Centralizing C durable writes into `kk_linux_write_atomic` + `kk_linux_sync_parent_dir` avoids per-caller duplication across all 5 Linux binaries.
- **Risks & Mitigations:**
  - *Risk:* Overwriting Linux `EngineRust` shims (`kk_plist_remove`, `PlistValue::remove_key`, `sz.clamp(11, 32)`, `ShouldKeyboardFollowCursor`, `linux_ffi.rs`). *Mitigation:* Merge selectively and verify all 5 binaries compile + pass `--parity-selftest` & `--prefs-sync-selftest`.
  - *Risk:* Advancing `sess->reload_gen` before busy-session deferral would silently drop reload events. *Mitigation:* Guard `if (kk_linux_any_session_busy()) return 0;` before reading `.keykey_reload_gen`, verified by sibling-session deferral selftest.
- **Rollback:** `git reset --hard 7630609` restores the exact `v1.1.0` baseline cleanly.

---

## 6. Verification Plan

1. `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` inside `keykey-ubuntu-dev` (`0` failures; exercises `test_v111_*` and `test_linux_sqlite_open_readonly_immutable_uri_and_multibyte`).
2. `./Tools/build-linux.sh` and `./Packaging/ubuntu/build-deb.sh` inside `keykey-ubuntu-dev` (`dist/keykey_1.1.1_amd64.deb` + bare-filename `dist/SHA256SUMS.txt`), clean `apt-get install -y --reinstall`, and `./Tools/smoke-linux.sh` (`SMOKE OK`, exit `0`, including new `v1.1.1` RelaxHK/BlendedMixed/sibling-reload-deferral/atomic-write/IBus-password-purpose tests).
3. Refresh hash-bound `receipts/keykey-1.1.1.{benchmark,assurance}.json`, check `CRLF_COUNT=0`, and run local CodeRabbit CLI review (`review --agent --include-untracked`), fixing all valid findings and re-verifying.
4. Upgrade `keykey-ubuntu-gui` to `keykey_1.1.1_amd64.deb` and run live desktop visual check via `browser` subagent (`Model: "flash"`, cross-checked against `BROWSER_HOST_FACTS`).
5. **Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony**, record `docs/governance/Walkthrough_Artifact_SyncV111AndLinuxAudit.md` (`VERDICT: APPROVE`), and commit locally on `main` (no tag, no push).

# System Impact — `KeyKeyWin@v1.1.1` Sync & Native Linux IBus / Atomic Persistence Hardening

## Surfaces Touched
- **Rust Linguistic Engine (`EngineRust/`):** New `atomic_io.rs` SSOT; updated `lib.rs`, `linux_ffi.rs`, `win_ffi.rs`, `macos_ffi.rs`, `plist.rs`, `klm.rs`, `user_db.rs`, `engine.rs`, `ffi.rs`, `bin/cooker.rs`, `Cargo.{toml,lock}`; `Tools/BuildDatabase.py`.
- **Shared Linux C Core & Build (`Linux/`):** `Linux/Makefile`, `Linux/include/keykey_linux.h`, `Linux/src/kk_core.c` (`kk_linux_write_atomic`, `kk_linux_sync_parent_dir`, `kk_linux_any_session_busy`, reload deferral, Numpad passthrough digits, `flush_residue_and_clear`).
- **IBus Daemon, GTK Chrome & Desktop Apps (`Linux/src/`):** `ibus_engine.c` (password-purpose scrubbing/recovery/reset, sibling-session reload deferral, `g_engine_lock` symmetry), `keykey_ui.c` (multi-monitor & origin-zero caret anchoring), `keykey_pad.c` (reload deferral), `keykey_prefs.c` (`1.1.1` + atomic writes + `GFileMonitor` `other` basename), `keykey_setup.c` (atomic `setup-complete`), `keykey_cli.c` (`--parity-selftest` `v1.1.1` coverage).
- **Packaging, Policy, Receipts & Docs:** `Linux/data/keykey.xml.in`, `Packaging/ubuntu/{build-deb.sh, debian/control}`, `Tools/{smoke-linux.sh, asga-deb-gate.sh}`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-29-keykey-111.json`, `receipts/keykey-1.1.1.{benchmark,assurance}.json`, `README.md`, `README.en.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `docs/SYSTEM_KNOWLEDGE.md`, `docs/governance/DEFERRED.md`.

## Consumers Traced
- **`kk_core.o` consumers:** `keykey-cli`, `keykey-pad`, `keykey-preferences`, `keykey-setup`, `ibus-engine-keykey` (all 5 targets in `Linux/Makefile` link `kk_core.o` and `libkeykey_engine.a`).
- **`kk_session_activate` callers:** `kk_core.c` (`kk_linux_session_open`), `ibus_engine.c` (`keykey_engine_focus_in`, `keykey_engine_set_content_type`), `keykey_pad.c` (`on_pad_focus`), `keykey_cli.c` (`--parity-selftest`). Since `v1.1.1` `kk_session_activate` calls `activate_with_reload(rt, false)`, explicit guarded `kk_linux_check_config_reload` owns focus-in reload checks.
- **`kk_plist_*` & `PlistValue::remove_key` consumers:** `kk_core.c` -> `keykey_prefs.c` / `ibus_engine.c` / `keykey_ui.c` — preserved intact across the `EngineRust` sync.
- **`GFileMonitor` watchers:** `keykey_prefs.c` (`on_plist_changed` directory monitor with `G_FILE_MONITOR_WATCH_MOVES`) now handles both `file` and `other` basenames for atomic `.tmp -> target` renames; `ibus_engine.c` and `keykey_pad.c` watch `.keykey_reload_gen` and defer reloads while any tracked session is busy.

## Cascade Risks
- **Stale `.tmp` files discovered as `.cin`:** Prevented by `.tmp`-suffixed temp names (`.kk.<pid>.<seq>.tmp`) in `kk_linux_write_atomic` (already excluded by the `.cin` suffix check in `kk_core.c:find_cin_in_dir`) plus `.tmp.` filtering in `EngineRust/src/engine.rs`.
- **Lost deferred reload signals:** Prevented by checking `kk_linux_any_session_busy()` before advancing `sess->reload_gen`, plus explicit `reload_deferred` flush upon composition exit in `ibus_engine.c` and `keykey_pad.c`.
- **Stale password lockout across clients or lost secure state on re-focus:** Prevented by syncing `engine->secure` from `ibus_engine_get_content_type` via `ibus_purpose_is_secure` on `focus_in`/`enable`, scrubbing via `scrub_secure_session`, clearing `engine->secure = 0` on real `focus_out`/`disable`, and preserving `PASSWORD -> FREE_FORM` single-context focus restore in `set_content_type`.
- **Shipped `1.1.0` audit history:** Preserved `changes/plan-2026-12-28-keykey-110.json` and `receipts/keykey-1.1.0.{benchmark,assurance}.json`; added `1.1.1` counterparts alongside.

## Verification Evidence
- Recorded after build/test/CodeRabbit/Poet in `docs/governance/Walkthrough_Artifact_SyncV111AndLinuxAudit.md` and `receipts/keykey-1.1.1.{benchmark,assurance}.json`.

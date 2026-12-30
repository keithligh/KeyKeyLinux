# System Impact: Sync KeyKeyWin v1.1.3 & Linux Issue #41 Parity

- **Plan:** `docs/governance/Implementation_Plan_SyncKeyKeyWinV113.md`
- **Date:** 2026-12-30

## 1. Surfaces Touched

- **Shared Linguistic Engine (`EngineRust/`):** `EngineRust/src/engine.rs` (`BlendedMixed` `collect_blended_cangjie_prefix_hits`, Layer 3.5 post-exact 3–4-key Cangjie prefix tail, Step 5 `rank_end_idx` bigram guard, unit test `test_v113_blended_mixed_post_exact_cangjie_prefix_tail`), `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock`, `EngineRust/src/klm.rs`, `EngineRust/src/bin/cooker.rs`, `Tools/BuildDatabase.py`.
- **Native Linux IME Core & UI (`Linux/src/`):** `keykey_prefs.c` (Issue #41 non-destructive `InitialInputMode` disable + trilingual wrapping hint + `KEYKEY_APP_VERSION "1.1.3"` + `--prefs-sync-selftest` assertions), `kk_core.c` (`kk_linux_session_open` guard), `keykey_ui.c` (`kk_ui_refresh_appearance` and `on_keymap_state_changed` idle Caps Lock sync), `keykey_cli.c` (`--parity-selftest` `v1.1.3` assertions).
- **Packaging, CI Release & Governance Metadata:** `Packaging/ReleaseNotes.md`, `.github/workflows/ci-release.yml`, `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/fedora/keykey.spec`, `docs/assets/badge-release.svg`, `README.md`, `README.en.md`, `docs/upstream-parity-plan.md`, `docs/SYSTEM_KNOWLEDGE.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `Tools/asga-deb-gate.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-30-keykey-113.json`, `receipts/keykey-1.1.3.{benchmark,assurance}.json`, `docs/governance/DEFERRED.md`.

## 2. Consumers Traced

- **`EngineRust` C FFI (`include/keykey_engine_ffi.h`, `EngineRust/src/ffi.rs`):** Zero signature or appearance payload changes (`FFI & Plist/SQLite Contract Delta: NONE`); `BlendedMixed` candidates flow through existing `kk_session_snapshot` encoding.
- **Linux Candidate Panel (`Linux/src/keykey_ui.c`):** Existing `kk_ui_format_candidate_annotation` already compacts `rrrd (+木) · 倉` to `+木·倉` in horizontal mode and preserves full annotation in vertical mode (verified by `--prefs-sync-selftest`).
- **Linux Preferences UI (`Linux/src/keykey_prefs.c`):** `on_caps_lock_toggle`, `on_shift_toggle`, `on_commit_raw_ascii`, `load_all`, `restore_live_prefs` (live `UI Language` switch), and `save_all` all preserve `InitialInputMode` in `.plist` while toggling sensitivity and hint visibility via `refresh_initial_mode_control_state`.
- **IBus Engine & Floating Bar (`Linux/src/ibus_engine.c`, `Linux/src/keykey_ui.c`, `Linux/src/kk_core.c`):** `enable`, `focus_in`, `on_keymap_state_changed`, and `kk_linux_session_open` keep `sess->alphanumeric` aligned with hardware Caps Lock when `caps_lock_alphanumeric == 1` while preserving shared input mode behavior in headless `--parity-selftest`.
- **GitHub Releases & Preferences Updater (`.github/workflows/ci-release.yml`, `Packaging/ReleaseNotes.md`, `keykey_prefs.c` `notes_btn`):** `publish-release` checks out `Packaging/ReleaseNotes.md` and supplies `--notes-file Packaging/ReleaseNotes.md` so GitHub Releases and the Preferences "Release Notes" link display bilingual `v1.1.3` notes.

## 3. Cascade Risks & Mitigations

- **Risk 1 (Overwriting Linux-specific `engine.rs` / `Cargo.toml` lines):** Mitigated by applying only the `v1.1.2..v1.1.3` delta via `edit_file` and verifying `git diff refs/remotes/keykeywin/v1.1.3^{} -- EngineRust/src/engine.rs` shows only the 10 pre-existing Linux lines (`clamp(11, 32)` and `ShouldKeyboardFollowCursor` fallback).
- **Risk 2 (`InitialInputMode` stuck disabled after unchecking Caps Lock or enabling Shift toggle):** Mitigated by invoking `refresh_initial_mode_control_state(app)` at the top of `on_caps_lock_toggle` before `suppress`/`g_syncing_mode_toggles`/`get_active` early returns, plus in `load_all` and `restore_live_prefs`.
- **Risk 3 (Breaking headless `keykey_cli` shared-mode selftest):** Mitigated by keeping `kk_linux_adopt_shared_input_mode` intact in `kk_core.c` and testing fresh `InitialInputMode = "English"` + `EnablesCapsLockAsAlphanumericModeToggle = 1` at the top of `--parity-selftest` before `g_shared_mode_valid` is populated.

## 4. Verification Evidence

- Recorded upon completion in `docs/governance/Walkthrough_Artifact_SyncKeyKeyWinV113.md` and `receipts/keykey-1.1.3.{benchmark,assurance}.json`.

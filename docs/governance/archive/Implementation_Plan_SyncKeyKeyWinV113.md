# Implementation Plan: Sync KeyKeyWin v1.1.3 & Linux Issue #41 Parity

## 1. Verbatim Request & Scope Check

> Sync KeyKeyLinux to upstream KeyKeyWin tag v1.1.3 (commit d83420c / engine commit 2e30c18), read KeyKeyWin's docs/CROSS_PLATFORM_SYNC.md (v1.1.3 entry), and prepare KeyKeyLinux v1.1.3 locally on main (do NOT git push or tag without my explicit approval).
>
> Shared Core Delta (v1.1.2 -> v1.1.3):
> - Pull the 6 updated shared files from KeyKeyWin v1.1.3:
>   - EngineRust/src/engine.rs (single-owner `collect_blended_cangjie_prefix_hits` reused by Layer 1b `cj_exact_count == 0` cap 6 and new Layer 3.5 `cj_exact_count > 0 && pat.len() in 3..=4` cap 12 appended after Cantonese `粵` & English `英譯` and before trailing `EN`, with `cj_prefix_tail_start` excluding Layer 3.5 from Step 5 `#2+` bigram reordering, plus `test_v113_blended_mixed_post_exact_cangjie_prefix_tail`)
>   - EngineRust/Cargo.toml, EngineRust/Cargo.lock, EngineRust/src/klm.rs, EngineRust/src/bin/cooker.rs, Tools/BuildDatabase.py (version string 1.1.3 only)
> - Recook KeyKeyLexicon.klm: NO (zero linguistic corpus delta; never touch DataTables/Relaxhk.cin).
> - FFI / .plist / SQLite contract delta: NONE (keep `BlendedMixedConfig::default().use_encoding = "BIG5-HKSCS"` and standalone `倉頡三代 / 五代` untouched).
>
> Linux Native Check & Verification:
> 1. Check whether KeyKeyLinux's Preferences UI exposes both `InitialInputMode` and `EnablesCapsLockAsAlphanumericModeToggle` (Issue #41 parity): if both exist and Caps Lock toggle overrides startup mode via hardware Caps Lock state, non-destructively disable the Initial Input Mode selector (`Enabled = false`, preserving saved `InitialInputMode` in `.plist`) and show a localized explanation hint whenever Caps Lock toggle is enabled. If KeyKeyLinux does not expose that conflicting pair, skip UI changes.
> 2. Bump KeyKeyLinux version owners and bilingual ReleaseNotes to 1.1.3.
> 3. Run `cargo test` in EngineRust/ (verifying `test_v113_blended_mixed_post_exact_cangjie_prefix_tail`, including the post-`香` bigram guard for `tlw`, plus `rrr`/`but`/`abc`) and run all Linux native build/frontend tests.
> 4. Commit verified v1.1.3 changes locally on main and stage for local testing; wait for my explicit approval before pushing or tagging.

- **Scope Check:** Exact 1:1 match to the request — 6 shared upstream files (`v1.1.2 -> v1.1.3`), native Linux Issue #41 parity (`Linux/src/keykey_prefs.c`, `Linux/src/kk_core.c`, `Linux/src/keykey_ui.c`, `Linux/src/keykey_cli.c`), bilingual `Packaging/ReleaseNotes.md` + CI release-notes wiring in `.github/workflows/ci-release.yml`, version owners/manifests/docs/receipts bumped to `1.1.3`, and local-only commit on `main` (no `git tag`, no `git push`).

## 2. Objective & Forensic Link

- **Objective:** Align `KeyKeyLinux` with upstream `KeyKeyWin v1.1.3` (`d83420c` / `2e30c18`) by adding `BlendedMixed` Layer 3.5 post-exact 3–4-key Cangjie prefix completions (single-owner `collect_blended_cangjie_prefix_hits` + Step 5 bigram guard), eliminating the `InitialInputMode` vs. `EnablesCapsLockAsAlphanumericModeToggle` conflict in GTK 3 Preferences and startup/UI sync (Issue #41), adding canonical bilingual `Packaging/ReleaseNotes.md`, and verifying across Rust, Ubuntu 24.04 `.deb`, Fedora 41 `.rpm`, and live Ubuntu desktop GUI.
- **Forensic Link:** New feature / upstream sync — no RCA required. Checked `docs/governance/LEARNINGS.md` (upstream `KeyKeyWin` leads version `v1.1.3`; `KeyKeyLinux` strictly follows `1.1.3`).

## 3. SSOT Map

| Role | Canonical Owner / Artifacts |
| :--- | :--- |
| **Product Truth** | Upstream `https://github.com/keithligh/KeyKeyWin` tag `v1.1.3` (`d83420c` / `docs/CROSS_PLATFORM_SYNC.md` `v1.1.3` entry) + `asga.policy.json` |
| **Plan** | `docs/governance/Implementation_Plan_SyncKeyKeyWinV113.md` + `docs/governance/System_Impact_SyncKeyKeyWinV113.md` |
| **Owners** | `EngineRust/src/engine.rs` (`collect_blended_cangjie_prefix_hits` + Layer 3.5), `Linux/src/keykey_prefs.c` (`refresh_initial_mode_control_state` + `KEYKEY_APP_VERSION`), `Linux/src/kk_core.c` & `Linux/src/keykey_ui.c` (Caps Lock startup/UI alignment), `Packaging/ReleaseNotes.md` (bilingual release notes), `EngineRust/Cargo.toml`, `Packaging/ubuntu/debian/control`, `Packaging/fedora/keykey.spec`, `Linux/data/keykey.xml.in` |
| **Mirrors** | `EngineRust/Cargo.lock`, `EngineRust/src/klm.rs`, `EngineRust/src/bin/cooker.rs`, `Tools/BuildDatabase.py`, `.github/workflows/ci-release.yml`, `README.md`, `README.en.md`, `docs/assets/badge-release.svg`, `docs/upstream-parity-plan.md`, `docs/SYSTEM_KNOWLEDGE.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `Tools/asga-deb-gate.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-30-keykey-113.json`, `receipts/keykey-1.1.3.{benchmark,assurance}.json`, `docs/governance/DEFERRED.md` |
| **Retirement** | Inline duplicated Layer 1b prefix collector inside `EngineSession::refresh_blended_mixed_candidates` (replaced by single-owner `collect_blended_cangjie_prefix_hits`); bare `--generate-notes` release body in `.github/workflows/ci-release.yml` (superseded by `--notes-file Packaging/ReleaseNotes.md`) |

## 4. Planned Changes per File

- **Modify (Shared Core):**
  - `EngineRust/src/engine.rs` (apply `v1.1.2..v1.1.3` diff only, preserving Linux `candidate_font_size` `11..=32` clamp and `ShouldKeyboardFollowCursor` fallback)
  - `EngineRust/Cargo.toml` (`version = "1.1.3"`, preserving Linux crate description)
  - `EngineRust/Cargo.lock` (`keykey_engine` `1.1.3`)
  - `EngineRust/src/klm.rs` (`"1.1.3-win11"`)
  - `EngineRust/src/bin/cooker.rs` (`"1.1.3-win11-2026"`)
  - `Tools/BuildDatabase.py` (`"1.1.3-win11-2026"`)
- **Modify (Native Linux Parity & Tests):**
  - `Linux/src/keykey_prefs.c` (`KEYKEY_APP_VERSION "1.1.3"`, `initial_mode_caps_hint`, `refresh_initial_mode_control_state`, Issue #41 checks in `run_prefs_sync_selftest`)
  - `Linux/src/kk_core.c` (guard `InitialInputMode == "English"` startup seed with `!appearance.caps_lock_alphanumeric`)
  - `Linux/src/keykey_ui.c` (sync `sess->alphanumeric` to `caps_lock_on` in `kk_ui_refresh_appearance` and `on_keymap_state_changed` when `caps_lock_alphanumeric` is active and session is idle)
  - `Linux/src/keykey_cli.c` (add `v1.1.3` `BlendedMixed` `rrr`/`tlw`/`abc`/`but` and fresh `InitialInputMode` + `EnablesCapsLockAsAlphanumericModeToggle` parity checks in `--parity-selftest`)
- **Create / Modify (Release Notes, Version Owners & Policy Receipts):**
  - **Create** `Packaging/ReleaseNotes.md` (bilingual `zh-HK` + `en` `v1.1.3` release notes)
  - **Modify** `.github/workflows/ci-release.yml` (checkout + `--notes-file Packaging/ReleaseNotes.md` in `publish-release`)
  - **Modify** `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/fedora/keykey.spec`, `docs/assets/badge-release.svg`, `README.md`, `README.en.md`, `docs/upstream-parity-plan.md`, `docs/SYSTEM_KNOWLEDGE.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `Tools/asga-deb-gate.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `docs/governance/DEFERRED.md`
  - **Create** `changes/plan-2026-12-30-keykey-113.json`, `receipts/keykey-1.1.3.benchmark.json`, `receipts/keykey-1.1.3.assurance.json`
- **Strictly Untouched:** `DataTables/Relaxhk.cin`, `Databases/KeyKeyLexicon.klm`, `include/keykey_engine_ffi.h`, `EngineRust/src/ffi.rs`, `EngineRust/src/linux_ffi.rs`, `EngineRust/src/linux_text.c`, `EngineRust/build.rs`, `THIRD_PARTY_NOTICES.md`.

## 5. Anti-Overengineering Justification & Rollback

- Reuses one `collect_blended_cangjie_prefix_hits` helper across Layer 1b and Layer 3.5 with zero FFI/plist/KLM schema changes.
- Reuses one `refresh_initial_mode_control_state` helper in `keykey_prefs.c` (no duplicate signal logic) and minimal idle hardware-LED sync in `kk_core.c` / `keykey_ui.c`.
- **Rollback:** Local commit only on `main`; `git reset --hard d66c3c0` cleanly reverts the entire `v1.1.3` change set prior to any push or tag.

## 6. Verification Plan

1. `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` inside `keykey-ubuntu-dev` (verify `test_v113_blended_mixed_post_exact_cangjie_prefix_tail` and all existing unit tests pass with `0` failures).
2. Ubuntu 24.04 (`keykey-ubuntu-dev`): `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `dpkg -i dist/keykey_1.1.3_amd64.deb`, `./build/keykey-cli --parity-selftest`, `xvfb-run -a ./build/keykey-preferences --prefs-sync-selftest`, `./build/keykey-preferences --updater-selftest`, and `./Tools/smoke-linux.sh` (`SMOKE OK`).
3. Fedora 41 (`keykey-fedora-dev`): `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh`, `dnf upgrade -y` / `reinstall`, and `./Tools/smoke-linux.sh` (`SMOKE OK`).
4. Unified `dist/SHA256SUMS.txt` check (`sha256sum -c SHA256SUMS.txt`) and hash-bound `receipts/keykey-1.1.3.{benchmark,assurance}.json`.
5. Live Ubuntu XFCE visual verification via `browser` subagent (`Model: "flash"`) on `keykey-ubuntu-gui` (`http://127.0.0.1:6080/vnc.html?autoconnect=true`) verifying General tab `InitialInputMode` lock + wrapping hint when Caps Lock toggle is checked, and About tab `1.1.3`.
6. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.

# Walkthrough Artifact: Sync KeyKeyWin v1.1.3 & Linux Issue #41 Parity

- **Mission Slug:** `SyncKeyKeyWinV113`
- **Plan:** `docs/governance/Implementation_Plan_SyncKeyKeyWinV113.md`
- **System Impact:** `docs/governance/System_Impact_SyncKeyKeyWinV113.md`
- **Independent Poet Subagent:** `asga-poet` (`33f823f4-5a45-4130-9824-c2011c0a5ebb`)
- **Date:** 2026-12-30

## 1. Mission & Scope

Synced `KeyKeyLinux` one-way from upstream `KeyKeyWin` tag **`v1.1.3`** (`d83420cecfd311a9c37d25d1de03665013eae2b3`, engine commit `2e30c18`), reading upstream `docs/CROSS_PLATFORM_SYNC.md` (`v1.1.3` entry), implementing native Linux Issue #41 parity (`InitialInputMode` lock & localized hint under `EnablesCapsLockAsAlphanumericModeToggle` plus startup/UI hardware Caps Lock alignment), adding canonical bilingual `Packaging/ReleaseNotes.md` wired into `.github/workflows/ci-release.yml`, bumping all version owners and policy receipts to `1.1.3`, and staging locally on `main` (no `git tag`, no `git push`).

- **Strictly Untouched:** `DataTables/Relaxhk.cin`, `Databases/KeyKeyLexicon.klm` (`Recook KeyKeyLexicon.klm: NO`), `include/keykey_engine_ffi.h`, `EngineRust/src/ffi.rs`, `EngineRust/src/linux_ffi.rs`, `EngineRust/src/linux_text.c`, `EngineRust/build.rs`, `THIRD_PARTY_NOTICES.md`.

## 2. What Changed

- **Shared Core Delta (`KeyKeyWin v1.1.2 -> v1.1.3`, 6 files):**
  - `EngineRust/src/engine.rs`: Extracted single-owner `EngineSession::collect_blended_cangjie_prefix_hits` reused by Layer 1b (`cj_exact_count == 0`, cap `6`) and new Layer 3.5 (`cj_exact_count > 0 && pat.len() in 3..=4`, cap `12`, appended after Cantonese `粵` & English `英譯` and before trailing `EN`); wired `cj_prefix_tail_start` into Step 5 `rank_end_idx` to exclude Layer 3.5 from `#2+` bigram reordering; added `test_v113_blended_mixed_post_exact_cangjie_prefix_tail`; preserved Linux's `candidate_font_size` `11..=32` clamp and `ShouldKeyboardFollowCursor` fallback.
  - `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock`, `EngineRust/src/klm.rs`, `EngineRust/src/bin/cooker.rs`, `Tools/BuildDatabase.py`: Updated version strings to `1.1.3` / `1.1.3-win11` / `1.1.3-win11-2026` (preserving Linux crate metadata in `Cargo.toml`).
- **Linux Native Issue #41 Parity & Tests (4 files):**
  - `Linux/src/keykey_prefs.c`: Bumped `KEYKEY_APP_VERSION` to `"1.1.3"`; added trilingual wrapping `initial_mode_caps_hint` (`no_show_all = TRUE`) under `Initial Input Mode`; added single-owner `refresh_initial_mode_control_state(app)` called at the top of `on_caps_lock_toggle` (before early returns so Shift mutual-exclusion always unlocks cleanly), `load_all`, and `restore_live_prefs` (live UI language switch); extended `--prefs-sync-selftest` to verify non-destructive `InitialInputMode` `.plist` preservation and lock/unlock transitions.
  - `Linux/src/kk_core.c` & `Linux/src/keykey_ui.c`: Guarded `InitialInputMode == "English"` startup seed with `!appearance.caps_lock_alphanumeric` in `kk_linux_session_open`, and synced `sess->alphanumeric` to `caps_lock_on` when idle in `kk_ui_refresh_appearance` and `on_keymap_state_changed`.
  - `Linux/src/keykey_cli.c`: Added `v1.1.3` `--parity-selftest` assertions covering fresh `InitialInputMode` vs. Caps Lock startup guard and real-lexicon `BlendedMixed` `rrr` (all 9 `BIG5-HKSCS` completions + `rrrd (+木) · 倉` + `Enter`/`Space`), `tlw` post-`香` bigram guard, `tmb` Layer 1b 6-item cap, and `but` (`但係` at `#7` after 6 Layer 1b hits).
- **Bilingual Release Notes, CI, Version Owners & Policy Receipts:**
  - Created `Packaging/ReleaseNotes.md` (bilingual `zh-HK` + `en` `v1.1.3` notes referencing `~/.local/share/KeyKey`) and wired `.github/workflows/ci-release.yml` (`publish-release`: `actions/checkout@v4` + `--notes-file Packaging/ReleaseNotes.md`).
  - Bumped `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/fedora/keykey.spec`, `docs/assets/badge-release.svg`, `README.md` (`115` tests), `README.en.md` (`115` tests), `docs/upstream-parity-plan.md`, `docs/SYSTEM_KNOWLEDGE.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `Tools/asga-deb-gate.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `docs/governance/DEFERRED.md`.
  - Created `changes/plan-2026-12-30-keykey-113.json`, `receipts/keykey-1.1.3.benchmark.json`, `receipts/keykey-1.1.3.assurance.json`.

## 3. Why This Is the Most Elegant Path

- Single-owner `collect_blended_cangjie_prefix_hits` eliminates duplication between Layer 1b and Layer 3.5 with zero FFI/plist/KLM schema churn.
- Single-owner `refresh_initial_mode_control_state` in `keykey_prefs.c` guarantees consistent lock/unlock/hint transitions across load, toggle, Shift mutual-exclusion, and live UI language rebuilds without destroying saved `InitialInputMode`.
- Independent `asga-poet` (`33f823f4-5a45-4130-9824-c2011c0a5ebb`) caught two Documentation Truth issues (`~/.local/share/KeyKey` casing in `Packaging/ReleaseNotes.md` and `114 -> 115` test count in `README*.md`), which were fixed and re-verified to `VERDICT: APPROVE`.

## 4. Verification Performed

- **Rust Unit Tests (`keykey-ubuntu-dev`):** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` -> **`115 passed; 0 failed`** (`test_v113_blended_mixed_post_exact_cangjie_prefix_tail ... ok`).
- **Ubuntu 24.04 (`keykey-ubuntu-dev`):** `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh` -> `dist/keykey_1.1.3_amd64.deb` (`30,687,276` bytes, SHA-256 `5b71d866a124ef1bac2a174516db98cf0d585b12da84e787dd2f1d9fabdeff5e`), `dpkg -i`, `./build/keykey-cli --parity-selftest` -> **`parity-selftest OK`**, `xvfb-run -a ./build/keykey-preferences --prefs-sync-selftest` -> **`prefs-sync-selftest OK`**, `./build/keykey-preferences --updater-selftest` -> **`updater-selftest OK (host_pkg=deb)`**, `./Tools/smoke-linux.sh` -> **`SMOKE OK`**.
- **Fedora 41 (`keykey-fedora-dev`):** `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh` -> `dist/keykey-1.1.3-1.x86_64.rpm` (`15,518,263` bytes, SHA-256 `8f52ea2b01ababb20807206f61e1da4ed60e1a306141840634fe3c33bded4f6c`), `dnf upgrade -y`, `./Tools/smoke-linux.sh` -> **`SMOKE OK`**.
- **Checksums & Hash-Bound Receipts:** `(cd dist && sha256sum -c SHA256SUMS.txt)` -> both `.deb` and `.rpm` **`OK`**; `receipts/keykey-1.1.3.assurance.json` `report_sha256` (`2f16ad06c0c5c71d279910273eac94b7ca8ba584fbbbeea92cce1fe0cbb021ec`) matches `receipts/keykey-1.1.3.benchmark.json`.
- **Live Desktop Visual Proof (`BROWSER_HOST_FACTS`):** `browser` subagent (`b533bc17-053d-4eae-97e6-142cfd461132`) on `http://127.0.0.1:6080` (`blocked_origins: none`, screenshot `final_step_44.png` directly inspected) verified disabled `"啟動預設模式："` combo (`中文` preserved) with non-clipped muted wrapping explanation hint underneath and `KeyKey 1.1.3` on the About tab.
- **Enforcement Log:** `.antigravity/asga-enforcement.log` verified clean with zero `ERROR` or `BLOCKED` entries since the prior commit.

## 5. Deferred Items

- Preserves the single pre-existing open row in `docs/governance/DEFERRED.md` targeting `Tools/asga-deb-gate.sh` (updated to record `1.1.3` receipts refreshed; remains open solely because the external `ASGA_ROOT` Python package is not bundled in the repository).

## 6. Verdict

VERDICT: APPROVE

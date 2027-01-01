# Walkthrough Artifact — Sync `KeyKeyLinux` to Upstream `KeyKeyWin` `v1.1.4` (`SyncKeyKeyWinV114`)

**Date:** 2026-12-31
**Architect Blueprint:** `asga-architect` (`4d904170-c998-49be-be38-2fdc1f94920d`, `ARCHITECT-BLUEPRINT: READY`)
**Plan:** `docs/governance/Implementation_Plan_SyncKeyKeyWinV114.md`
**System Impact:** `docs/governance/System_Impact_SyncKeyKeyWinV114.md`
**Poet Auditor:** `asga-poet` (`32410fe2-f468-400b-9554-8f8d0f585ffc`)

## 1. Mission & Scope

- **Human Request:** Sync `KeyKeyLinux` one-way from upstream `keithligh/KeyKeyWin` tag `v1.1.4` (commit `6cf2f3b`), wire native Linux GTK Preferences UI and IBus candidate panel parity for `ShowCantonesePronunciation` (`Ref: keithligh/KeyKeyLinux#1`, `Suggested-by: @elias-thorn`) and `AssociatedPhraseSpacePages` (`Ref: keithligh/KeyKeyMac#7`, `Suggested-by: @SklyC`), bump `KeyKeyLinux` to `1.1.4` with clean bilingual `Packaging/ReleaseNotes.md` (zero em-dash, zero prose `--`), build and test locally on Ubuntu and Fedora, and commit locally on `main` without pushing, tagging, or commenting/closing GitHub issues.
- **Explicit Exclusions:** Zero `KeyKeyLexicon.klm` recook, zero `DataTables/` edits (`DataTables/Relaxhk.cin` untouched), zero `EngineRust/src/ffi.rs` changes, zero `git push`, zero `git tag`, zero remote GitHub issue actions.

## 2. What Changed

- **One-Way Shared Core Sync (`EngineRust/Cargo.{toml,lock}`, `EngineRust/src/{cantonese.rs,engine.rs,klm.rs,bin/cooker.rs}`, `Tools/BuildDatabase.py`):** Applied `KeyKeyWin@v1.1.3..v1.1.4` cleanly while preserving Linux shims (`sz.clamp(11, 32)`, `ShouldKeyboardFollowCursor` fallback, `#[cfg(windows)]` test guards, Ubuntu `Cargo.toml` description).
- **GTK 3 Candidate Panel (`Linux/src/keykey_ui.c`):** Introduced `#define KK_CAND_ANN_MAX 160` across all 5 candidate annotation buffer sites (`struct KkUiHost.cand_ann`, `layout_candidates` horizontal/vertical, `on_cand_draw`, `ensure_candidate_cap`) so long multi-syllable Cantonese Jyutping + tone annotations never truncate while `kk_ui_format_candidate_annotation()` preserves plain space-separated Jyutping verbatim in both horizontal and vertical modes alongside `· 英譯` and `BlendedMixed` `(+rad) · 倉`.
- **GTK 3 Preferences (`Linux/src/keykey_prefs.c`):** Bumped `KEYKEY_APP_VERSION` to `"1.1.4"`; added trilingual `ShowCantonesePronunciation` checkbox under SmartCantonese and two-way mirrored `AssociatedPhraseSpacePages` checkboxes under General and Cangjie/Quick (non-destructively sensitivity-gated by master `assoc`); wired `LivePrefs` stash/restore, `load_all`, `save_all`, and extended `--prefs-sync-selftest`.
- **CLI & Live IBus Smoke Tests (`Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh`):** Added isolated `v1.1.4` `--parity-selftest` assertions (`ShowCantonesePronunciation` default `false`, `香港 -> hoeng1 gong2` + clean commit, `阿爸阿媽 -> aa3 baa4 aa3 maa1`, homograph `行` `haang4` vs `hong4`, `extra_en` coexistence across all pages; `AssociatedPhraseSpacePages` `false`, `true` multi-page wrap, `true` single-page passthrough) and live `ibus-daemon` D-Bus `ProcessKeyEvent` tests in `Tools/smoke-linux.sh` verifying multi-page `Space` advances to Page 2 (`報`, returning `True`), single-page `Space` dismisses and passes through (`曰`, returning `False`), and `hoenggong` commits clean `香港` while CLI emits `hoeng1 gong2`.
- **Version Owners, Release Notes, Receipts & Docs:** Updated `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/fedora/keykey.spec`, `Packaging/ReleaseNotes.md` (clean separate Traditional Chinese and English sections, zero em-dash, zero prose `--`, crediting `@SklyC` and `@elias-thorn`), `docs/assets/badge-release.svg`, `README.md`, `README.en.md` (`118` Rust tests), `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`, `changes/plan-2026-12-31-keykey-114.json`, `receipts/keykey-1.1.4.{benchmark,assurance}.json`, `docs/upstream-parity-plan.md`, `CHANGELOG.md`, `RUN_NOTES.md`, and `docs/governance/DEFERRED.md`.

## 3. Why This Is the Most Elegant Path

- Zero C FFI / wire-format changes and zero edits needed to `kk_core.c` or `ibus_engine.c` because the existing Linux runtime already propagates `candidate_annotations` and delegates bare `Space` during `CandidateState::Associated` directly to `EngineRust`.
- Retires 5 duplicated `96`-byte annotation buffer literals into one `#define KK_CAND_ANN_MAX 160` SSOT constant and reuses `keykey_prefs.c`'s established two-way mirror and non-destructive sensitivity patterns.
- Independent read-only audit by `asga-poet` (`32410fe2-f468-400b-9554-8f8d0f585ffc`) verified all outcomes and ledgers with zero blockers.

## 4. Verification Performed

- **Rust Unit Tests (`keykey-ubuntu-dev`):** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` -> **`118 passed; 0 failed`** in `25.61s` (including `test_v114_format_cantonese_candidate_jyutping_homographs_pinjam_and_guards`, `test_v114_cantonese_inline_jyutping_annotations_extra_en_and_delete`, `test_v114_associated_phrase_space_pages_and_single_page_passthrough`, and Linux GLib NFC test).
- **Hygiene & Parity Check (`validate_v114_hygiene.py`):** `V114 HYGIENE OK: ReleaseNotes zero em-dash/--, all 5 version owners=1.1.4, policy tokens valid, DataTables/Databases untouched.`
- **Ubuntu 24.04 (`keykey-ubuntu-dev`):** Built & installed `dist/keykey_1.1.4_amd64.deb` (`30,861,016` bytes, SHA-256 `37cd8f710e9c9aa411cd37e57a82cacbbecab9a963d95226f6076eba6838291f`); `parity-selftest OK`; `prefs-sync-selftest OK`; `updater-selftest OK (host_pkg=deb)`; `./Tools/smoke-linux.sh` -> **`SMOKE OK`**.
- **Fedora 41 (`keykey-fedora-dev`):** Built & upgraded `dist/keykey-1.1.4-1.x86_64.rpm` (`15,509,470` bytes, SHA-256 `5b2bf54dafdc8c86322fffad2a4bde0347dfe81dbf4488415f0f60fc4b9e8783`); `./Tools/smoke-linux.sh` -> **`SMOKE OK`**.
- **Checksums & Receipts:** Unified `dist/SHA256SUMS.txt` verified for both `.deb` and `.rpm`; `receipts/keykey-1.1.4.assurance.json` `report_sha256` (`d884d66c7762831515498cea0b06e3b17b2e1a27d4e55ccd6473df5386c55774`) matches `receipts/keykey-1.1.4.benchmark.json`.
- **Live Desktop Visual Proof (`BROWSER_HOST_FACTS`):** `browser` subagent `6dfcbab2-1f13-40c5-92f6-7cd75e74a437` (`visited_origins: http://127.0.0.1:6080`, `blocked_origins: none`, inspected `final_step_3.png`): confirmed `KeyKey — 偏好設定` Cantonese tab renders `候選字詞旁顯示粵拼與聲調（如 hoeng1 gong2）` cleanly unchecked by default below `動態學習詞頻與常用字排序`, alongside the floating status bar and `KeyKey 打字練習`.
- **Enforcement Log:** Only post-edit entry in `.antigravity/asga-enforcement.log` was the expected `stop-check BLOCKED` before `asga-poet` ran, resolved by this independent audit.

## 5. Deferred Items

Pre-existing open row in `docs/governance/DEFERRED.md` targeting `Tools/asga-deb-gate.sh` updated to record `1.1.4` receipts refreshed (remains open solely because external `ASGA_ROOT` Python package is not bundled in repo).

VERDICT: APPROVE

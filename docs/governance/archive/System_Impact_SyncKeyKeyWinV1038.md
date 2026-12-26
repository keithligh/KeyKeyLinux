# System Impact — Sync KeyKeyLinux to Upstream KeyKeyWin v1.0.38 (1.0.77 Local Stage)

## 1. Surfaces Touched

- **Shared Rust Core & DB Tooling (5 files):** `EngineRust/src/{engine.rs, ffi.rs, klm.rs, bin/cooker.rs}`, `Tools/BuildDatabase.py`
- **C FFI & Linux Frontend (8 files):** `include/keykey_engine_ffi.h`, `Linux/include/keykey_ui.h`, `Linux/src/{kk_core.c, ibus_engine.c, keykey_pad.c, keykey_ui.c, keykey_prefs.c, keykey_cli.c}`
- **Tests, Docs, Packaging & Governance (14 files):** `Tools/smoke-linux.sh`, `Tools/asga-deb-gate.sh`, `docs/upstream-parity-plan.md`, `README.md`, `README.en.md`, `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/ubuntu/build-deb.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-26-keykey-1077.json`, `receipts/keykey-1.0.77.{benchmark,assurance}.json`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/governance/DEFERRED.md`

## 2. Consumers Traced

- **All 5 Linux Binaries (`ibus-engine-keykey`, `keykey-preferences`, `keykey-pad`, `keykey-setup`, `keykey-cli`):** Link `libkeykey_engine.a` and include `include/keykey_engine_ffi.h` (`64` `extern "C" fn` exports reconciled 1:1).
- **Candidate Panel Renderer (`Linux/src/keykey_ui.c` + `keykey-preferences --prefs-sync-selftest`):** Consumes `kk_ui_format_candidate_annotation` for vertical full annotations and horizontal compact `+<rad>·倉` / `譯·粵` tags.
- **Pass-Through Key & Focus Context (`kk_core.c`, `ibus_engine.c`, `keykey_pad.c`, `keykey_cli.c`):** Consumes `kk_session_note_passthrough_key` across all short-circuit and focus/click/reset/secure-field exits so post-digit `.`/`,`/`:` pass-through never leaks across Space, navigation, or focus changes.
- **Packaging & Release Gates (`Packaging/ubuntu/build-deb.sh`, `.github/workflows/ci-release.yml`, `asga.policy.json`, `Tools/asga-deb-gate.sh`):** Synchronized at `1.0.77` locally (`await_human_release_approval`).

## 3. Cascade Risks

- **Accidental mutation of Linux-only Rust shims, `DataTables/Relaxhk.cin`, `THIRD_PARTY_NOTICES.md`, or `Databases/KeyKeyLexicon.klm`:** Mitigated by applying only the 5-file `v1.0.37..v1.0.38` diff and verifying `git status --short`.
- **Short-circuit pass-through digit-context leak on Linux:** Mitigated by wiring `kk_session_note_passthrough_key` on every early return in `kk_core.c`, `ibus_engine.c`, and `keykey_pad.c`, plus testing `12:30`, `3.14`, `3 . -> 。`, shifted `:`, and focus-out reset.
- **Accidental tag or push before local testing:** Mitigated by committing strictly locally on `main` and verifying `git tag -l` remains `v1.0.75`, `v1.0.76`.

## 4. Verification Evidence

- **Line-ending check:** `CRLF_COUNT=0` (pure LF across all modified/created files).
- **Local tags check (`git tag -l`):** `v1.0.75`, `v1.0.76` (zero local tag pollution from upstream `KeyKeyWin`).
- **FFI reconciliation (`EngineRust/src/ffi.rs` vs `include/keykey_engine_ffi.h`):** `FFI_RUST_COUNT=64 FFI_HDR_COUNT=64 FFI_DIFF_COUNT=0`.
- **Platform shims & invariants preserved:**
  - `EngineRust/src/engine.rs:2204`: `app.candidate_font_size = sz.clamp(11, 32);`
  - `EngineRust/src/engine.rs:2287`: `root.get_bool("ShouldKeyboardFollowCursor", true)`
  - `EngineRust/src/ffi.rs:618`: `kk_session_note_passthrough_key`, `:1103` `kk_plist_get_string_array`, `:1125` `kk_plist_set_string_array`, `:1143` `kk_plist_remove`
  - `EngineRust/src/klm.rs:1939`: `#[cfg(windows)]` preserved
  - `Databases/KeyKeyLexicon.klm`, `DataTables/`, `THIRD_PARTY_NOTICES.md`, `EngineRust/Cargo.{toml,lock}`, `EngineRust/src/{lib.rs,linux_ffi.rs,linux_text.c,macos_ffi.rs,plist.rs}`: untouched (`Recook KeyKeyLexicon.klm: NO`).
- **Rust unit tests (`cargo test --manifest-path EngineRust/Cargo.toml --lib --offline`):**
  - `test result: ok. 106 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 30.45s` (includes `test_v1038_blended_mixed_cj3_cj5_dual_code_alphanum_url_radical_hint_and_bigram`).
- **Build, local `.deb` stage & upgrade install (`./Tools/build-linux.sh` && `./Packaging/ubuntu/build-deb.sh`):**
  - Built all 5 Linux binaries + `dist/keykey_1.0.77_amd64.deb` (`30398172` bytes, SHA-256 `d15b9887c6f37837b056030d9f1f8e7badd59eaf9ca18e047d689ad865f29a98`) + bare-filename `dist/SHA256SUMS.txt`.
  - Upgraded cleanly over `1.0.76` (`dpkg -s keykey` -> `Status: install ok installed`, `Version: 1.0.77`).
- **Smoke & Wayland/IBus suite (`./Tools/smoke-linux.sh`):**
  - `SMOKE OK` and `SUBSHELL_OUT=SMOKE OK` (verifies `v1.0.38` `BlendedMixed` `igp`/`iogp`, `dlwv`/`dllv`, `grmb` `grmbc (+金) · 倉`, `tklau315@gmail.com`, `www.gov.hk`, `12:30`, `3.14`, `3 . -> 。`, `zero`, `--parity-selftest` `dllmi (+戈) · 倉` + shifted `:` + focus-out reset, `--prefs-sync-selftest` `kk_ui_format_candidate_annotation` `+金·倉` / `譯·粵` / `译·粤`, plus live `weston --xwayland` + `ibus-daemon` + `xwininfo` e2e).
- **Local `./Tools/asga-deb-gate.sh` run:** Printed `Set ASGA_ROOT to a checkout of the ASGA plugin.` (`exit 1`) because external `python3 -m asga` is unbundled in the repo/container (tracked in `docs/governance/DEFERRED.md`).
- **Receipts bound (`await_human_release_approval`):**
  - `receipts/keykey-1.0.77.benchmark.json` (SHA-256 `11ca164ef7c07d47e3fa69d3762e42ea728dd1f6df7d96537f6ac4fd11a8ded0`) bound to `deb_bytes: 30398172` & `deb_sha256: d15b9887c6f37837b056030d9f1f8e7badd59eaf9ca18e047d689ad865f29a98`.
  - `receipts/keykey-1.0.77.assurance.json` bound to `report_sha256: 11ca164ef7c07d47e3fa69d3762e42ea728dd1f6df7d96537f6ac4fd11a8ded0`.
- **Enforcement log (`.antigravity/asga-enforcement.log`):** Zero `ERROR` or `BLOCKED` entries since `91c623f`.

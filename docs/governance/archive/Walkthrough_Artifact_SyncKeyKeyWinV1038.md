# Walkthrough Artifact — Sync KeyKeyLinux to Upstream KeyKeyWin v1.0.38 (1.0.77 Local Stage)

- **Plan & RCAs:** `docs/governance/Implementation_Plan_SyncKeyKeyWinV1038.md`, `docs/governance/Reasoning_Artifact_SyncKeyKeyWinV1038.md`, `docs/governance/System_Impact_SyncKeyKeyWinV1038.md`
- **Poet Auditor:** `asga-poet` (`conversationId: bd9f9c35-1abb-4385-89d6-1cbb50520f80`)

## 1. Mission & Scope

- **Verbatim Human Architect request:** Sync downstream `KeyKeyLinux` up to the latest release tag on upstream `https://github.com/keithligh/KeyKeyWin` (`v1.0.38`) using upstream `docs/CROSS_PLATFORM_SYNC.md` as SSOT — preserving Linux shims and `#[cfg]` guards, reconciling `include/keykey_engine_ffi.h`, leaving `Databases/KeyKeyLexicon.klm` untouched (`Recook: NO`), applying native Linux C/IBus/GTK parity, pre-bumping `KeyKeyLinux` once (`1.0.76 -> 1.0.77`), verifying with Rust + Linux test/smoke/staging suites, and committing locally on `main` before `git tag` or `git push`.
- **In-scope deliverables:**
  1. Platform detection (`KeyKeyLinux`, `Linux/` C + IBus/GTK) and `--no-tags` upstream fetch of `KeyKeyWin` `v1.0.38` (`d3585e40360c02638fc542a67825baf3d4467f0b`, zero local tag pollution).
  2. Shared core sync (`EngineRust/src/{engine.rs, ffi.rs, klm.rs, bin/cooker.rs}`, `Tools/BuildDatabase.py`) preserving Linux `engine.rs` adaptations (`sz.clamp(11, 32)`, `ShouldKeyboardFollowCursor`), Linux `ffi.rs` plist helpers, `klm.rs` `#[cfg(windows)]`, `DataTables/`, `THIRD_PARTY_NOTICES.md`, `EngineRust/Cargo.{toml,lock}`, and `Databases/KeyKeyLexicon.klm`.
  3. 1:1 C FFI reconciliation in `include/keykey_engine_ffi.h` (`kk_session_note_passthrough_key`, `64/64` exports matched).
  4. Native Linux parity (`Linux/src/{kk_core.c, ibus_engine.c, keykey_pad.c, keykey_ui.c, keykey_prefs.c, keykey_cli.c}`, `Linux/include/keykey_ui.h`, `Tools/smoke-linux.sh`, `docs/upstream-parity-plan.md`) and `1.0.77` local staging (`dist/keykey_1.0.77_amd64.deb`, `receipts/keykey-1.0.77.{benchmark,assurance}.json`, `changes/plan-2026-12-26-keykey-1077.json`, `releases.json`, `releases/keykey-deb.json`, `asga.policy.json`, `Tools/asga-deb-gate.sh`, `README.md`, `README.en.md`, `CHANGELOG.md`, `RUN_NOTES.md`).
- **Explicit exclusions:** No `git tag`, no `git push`, no `Databases/KeyKeyLexicon.klm` recook (`Recook KeyKeyLexicon.klm: NO`), no `Co-Authored-By` trailers.

## 2. What Changed

- **Shared Rust core & DB builder (`EngineRust/src/{engine.rs, ffi.rs, klm.rs, bin/cooker.rs}`, `Tools/BuildDatabase.py`):** Applied `KeyKeyWin` `v1.0.37..v1.0.38` diff cleanly — `BlendedMixed` dual-code `CJ3 + CJ5 HK`, `BLENDED_TOKEN_MAX_LEN = 64` ASCII Token Mode + idle post-digit half-width `.`/`,`/`:` pass-through (`kk_session_note_passthrough_key`), dynamic remaining-radical hints (`grmbc (+金) · 倉`), `zx*`-only `z`-prefix rule, and zero-alloc `#2+` bigram boost (`KlmView::collect_bigram_scores_after_prev`).
- **C FFI & Linux pass-through context (`include/keykey_engine_ffi.h`, `Linux/src/{kk_core.c, ibus_engine.c, keykey_pad.c}`):** Declared `kk_session_note_passthrough_key` and wired it across all short-circuit exits (`should_pass_through_when_idle`, `Super`, `alphanumeric`, full-width space, unmapped keys), focus-out, global click, composition commit, secure password fields, and typing pad Ctrl shortcuts / Clear button.
- **Candidate UI & Preferences (`Linux/include/keykey_ui.h`, `Linux/src/{keykey_ui.c, keykey_prefs.c}`):** Exposed and upgraded `kk_ui_format_candidate_annotation` (`+<rad>·倉`, `譯·粵` / `译·粤` in horizontal mode; verbatim in vertical mode), updated `app->blended_cj_gen` labels across `zh-HK`/`zh-CN`/`en` to note dual-code CJ3+CJ5 priority, bumped `KEYKEY_APP_VERSION` to `1.0.77`, and added deterministic annotation unit checks in `run_prefs_sync_selftest`.
- **Regression tests, docs & `1.0.77` local staging (`Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh`, `docs/upstream-parity-plan.md`, `README.md`, `README.en.md`, `Linux/data/keykey.xml.in`, `Packaging/ubuntu/{debian/control,build-deb.sh}`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-26-keykey-1077.json`, `Tools/asga-deb-gate.sh`, `CHANGELOG.md`, `RUN_NOTES.md`, `receipts/keykey-1.0.77.{benchmark,assurance}.json`, `docs/governance/DEFERRED.md`):** Added end-to-end `v1.0.38` checks and staged `1.0.77` locally (`await_human_release_approval`).

## 3. Why This Is the Most Elegant Path

- Applying only the exact 5-file upstream `v1.0.37..v1.0.38` diff preserves every Linux-specific shim, localized `DataTables/Relaxhk.cin`, `THIRD_PARTY_NOTICES.md` header, and offline `Cargo.toml`/`Cargo.lock`.
- Wiring `kk_session_note_passthrough_key` into `kk_core.c`'s short-circuit exits closes a real Linux-only discrepancy where idle `Space` or navigation keys would otherwise leave `last_context_was_ascii_digit` stuck on.
- Exposing `kk_ui_format_candidate_annotation` in `keykey_ui.h` lets `keykey_prefs.c`'s `--prefs-sync-selftest` directly unit-test the exact horizontal compact formatter with zero code duplication.
- Independent read-only audit by `asga-poet` (`bd9f9c35-1abb-4385-89d6-1cbb50520f80`) confirmed zero blockers, 64/64 FFI reconciliation, intact product invariants (`NewYale` default, `Jyutping` last), and clean governance/enforcement ledgers.

## 4. Verification Performed

- **Line endings & local tags:** `CRLF_COUNT=0` (pure LF); `git tag -l` shows only `v1.0.75`, `v1.0.76`.
- **FFI reconciliation:** `FFI_RUST_COUNT=64 FFI_HDR_COUNT=64 FFI_DIFF_COUNT=0`.
- **Rust unit tests (`cargo test --manifest-path EngineRust/Cargo.toml --lib --offline`):** `test result: ok. 106 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 30.45s` (includes `test_v1038_blended_mixed_cj3_cj5_dual_code_alphanum_url_radical_hint_and_bigram`).
- **Linux build, `.deb` stage & upgrade install:** `./Tools/build-linux.sh` && `./Packaging/ubuntu/build-deb.sh` built all 5 binaries and `dist/keykey_1.0.77_amd64.deb` (`30398172` bytes, SHA-256 `d15b9887c6f37837b056030d9f1f8e7badd59eaf9ca18e047d689ad865f29a98`) + bare-filename `dist/SHA256SUMS.txt`; `apt-get install -y /workspace/dist/keykey_1.0.77_amd64.deb` upgraded cleanly over `1.0.76` (`dpkg -s keykey` -> `Version: 1.0.77`).
- **Smoke & Wayland/IBus suite (`./Tools/smoke-linux.sh`):** `SMOKE OK` and `SUBSHELL_OUT=SMOKE OK` (includes all `v1.0.38` `BlendedMixed` checks, `--parity-selftest` `dllmi (+戈) · 倉` + shifted `:` + focus-out reset, `--prefs-sync-selftest` `+金·倉`/`譯·粵`/`译·粤` checks, and headless `weston --xwayland` + `ibus-daemon` + `xwininfo` e2e).
- **`./Tools/asga-deb-gate.sh`:** Executed inside `ubuntu-dev` and exited `1` (`Set ASGA_ROOT to a checkout of the ASGA plugin.`) because external `python3 -m asga` is unbundled in the repo/container (tracked in `docs/governance/DEFERRED.md`).
- **Receipts:** `receipts/keykey-1.0.77.benchmark.json` (SHA-256 `11ca164ef7c07d47e3fa69d3762e42ea728dd1f6df7d96537f6ac4fd11a8ded0`) and `receipts/keykey-1.0.77.assurance.json` (`recommendation: "await_human_release_approval"`, `report_sha256` matched).
- **Enforcement log (`.antigravity/asga-enforcement.log`):** Zero `ERROR` or `BLOCKED` entries since `91c623f`.
- **Visual check disclosure:** Although layout geometry did not change, Preferences combo labels (`app->blended_cj_gen`) and horizontal compact annotation formatting (`+<rad>·倉`, `譯·粵`) changed user-visible strings and no live desktop screenshot was captured in this pass. I cannot verify visually. Please check during local Ubuntu desktop testing.

## 5. Deferred Items

- Existing open row in `docs/governance/DEFERRED.md` targeting `Tools/asga-deb-gate.sh` remains `open` solely because external `ASGA_ROOT` (`python3 -m asga`) is not bundled in this repository; `1.0.77` hash-bound receipts have been generated and local staging awaits user testing and explicit human release approval.

## 6. Verdict

VERDICT: APPROVE

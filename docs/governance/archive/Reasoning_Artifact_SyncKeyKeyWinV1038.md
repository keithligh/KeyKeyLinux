# Reasoning Artifact — Sync KeyKeyWin v1.0.38 BlendedMixed Formula & Linux Parity (1.0.77)

**Date:** 2026-12-26
**Repeat-Key:** problem=upstream-keykeywin-v1038-blendedmixed-formula-and-linux-passthrough-annotation-parity · method=git-apply-v1037-v1038-shared-rust-plus-ffi-kkcore-passthrough-ui-annotations-prefs-and-1077-local-stage
**Own-part:** Prior commit `91c623f` synced `KeyKeyWin` `v1.0.37`; upstream `KeyKeyWin` subsequently tagged `v1.0.38` (`d3585e4`) and Linux `kk_core.c` short-circuits idle Space/navigation keys before `kk_session_handle_key` · ruled out as prior regression — new upstream `v1.0.38` contract requires wiring `kk_session_note_passthrough_key` and `+<rad>·倉` compact annotations.

## 0. Failure-Count & Repeat Gate

- Checked `docs/governance/LEARNINGS.md`: not present in this repository.
- Checked active `docs/governance/Reasoning_Artifact_*.md`: only `Reasoning_Artifact_SyncV1037AndStorefrontV1076.md` (paired with `Walkthrough_Artifact_SyncV1037AndStorefrontV1076.md` `VERDICT: APPROVE` at `91c623f`). Zero prior failed RCAs exist on this surface.
- Checked `docs/governance/DEFERRED.md`: one open row targeting `Tools/asga-deb-gate.sh` (external `ASGA_ROOT` `python3 -m asga` CLI unbundled in this repo).

## 1. The Symptom

1. Upstream `KeyKeyWin` released `v1.0.38` (`a3487d3`, `d3585e4`) with a major `BlendedMixed` upgrade (dual-code `CJ3 + CJ5 HK`, `BLENDED_TOKEN_MAX_LEN = 64` ASCII Token Mode, idle post-digit half-width `.`/`,`/`:` pass-through, dynamic remaining-radical hints `grmbc (+金) · 倉`, `zx*`-only `z`-prefix rule, and `#2+` bigram boost via `KlmView::collect_bigram_scores_after_prev`) plus new additive C FFI export `kk_session_note_passthrough_key`.
2. On `KeyKeyLinux`, `Linux/src/kk_core.c:handle_key_ex_inner` short-circuits idle `Space`, navigation/edit keys (`Backspace`, `Return`, `Tab`, `Esc`, `Delete`, arrows, `F1..F20`), `Super` chords, `alphanumeric` mode, and unmapped keys *before* `kk_session_handle_key`; without wiring `kk_session_note_passthrough_key` into those short-circuit and focus/click/reset/secure-field boundaries, typing `"3 ."` (digit + idle Space + `.`) or switching windows after a digit would leave `last_context_was_ascii_digit == true` stuck on instead of resetting to Chinese `。`.
3. `Linux/src/keykey_ui.c:format_candidate_annotation` only compresses `"英譯"` -> `"譯"` and drops `"(+<rad>)"` remaining-radical hints and `"英譯·粵"` -> `"譯·粵"` in horizontal mode.
4. `Linux/src/keykey_prefs.c` `app->blended_cj_gen` labels still describe CJ3 and CJ5 as mutually exclusive instead of CJ3-priority vs CJ5-priority dual-code `CJ3 + CJ5`.

## 2. The Root Cause

- `KeyKeyWin` develops first and records every cross-platform contract delta in `docs/CROSS_PLATFORM_SYNC.md`. `v1.0.38` introduced the additive `kk_session_note_passthrough_key` export and horizontal `+<rad>·倉` / `譯·粵` annotation rules after `KeyKeyLinux` `v1.0.76` (`91c623f`) was published.

## 3. The Evidence

- Upstream `KeyKeyWin` `v1.0.37..v1.0.38` (`16a74cdee1d0683d0515301da920925a46136e2b..d3585e40360c02638fc542a67825baf3d4467f0b`):
  - `a3487d3` `engine: upgrade BlendedMixed formula with CJ3+CJ5 dual-code, ASCII tokens, radical hints, and #2+ bigrams (v1.0.38)`
  - `d3585e4` `engine: rank shorter 4-key Cangjie prefix completions before 12-entry cap in BlendedMixed (v1.0.38)`
- Upstream `docs/CROSS_PLATFORM_SYNC.md` (`v1.0.38`): specifies `EngineRust/src/{klm.rs, engine.rs, ffi.rs, bin/cooker.rs}` + `Tools/BuildDatabase.py`, `Recook KeyKeyLexicon.klm: NO`, additive `kk_session_note_passthrough_key`, horizontal `+<rad>·倉` / `譯·粵` compact annotations, and dual-code `CangjieGeneration` picker labels.
- Read-only `git apply --check --verbose` inside `ubuntu-dev` succeeded with zero conflicts across all 5 shared files while preserving Linux's `engine.rs` adaptations, `ffi.rs` plist helpers, and `klm.rs` `#[cfg(windows)]` guard.
- Direct inspection of `Linux/src/kk_core.c:714-818` confirmed early returns bypassing `kk_session_handle_key` on idle `Space`, navigation/edit keys, `Super`, `alphanumeric`, and unmapped keys.

## 4. The Resolution

1. Apply the exact `KeyKeyWin` `v1.0.37..v1.0.38` diff across `EngineRust/src/{engine.rs, ffi.rs, klm.rs, bin/cooker.rs}` and `Tools/BuildDatabase.py` while keeping Linux shims, `DataTables/`, `THIRD_PARTY_NOTICES.md`, `EngineRust/Cargo.{toml,lock}`, and `Databases/KeyKeyLexicon.klm` intact.
2. Declare `kk_session_note_passthrough_key` in `include/keykey_engine_ffi.h` so all 64 `extern "C" fn` exports match 1:1.
3. Wire `kk_session_note_passthrough_key` across all short-circuit and focus/click/reset/secure-field boundaries in `Linux/src/{kk_core.c, ibus_engine.c, keykey_pad.c}`, upgrade & expose `kk_ui_format_candidate_annotation` in `Linux/include/keykey_ui.h` + `Linux/src/keykey_ui.c`, update `app->blended_cj_gen` labels + add annotation unit assertions in `Linux/src/keykey_prefs.c`, add `v1.0.38` regression tests in `Linux/src/keykey_cli.c` + `Tools/smoke-linux.sh`, update `docs/upstream-parity-plan.md`, and pre-bump `KeyKeyLinux` once to `1.0.77` locally (committing on `main` without `git tag` or `git push`).

## 5. Knowledge Preservation

- All `v1.0.38` invariants (dual-code `CJ3+CJ5`, `grmb -> 頡 (+金) · 倉`, horizontal `+金·倉` / `譯·粵`, continuous email/URL tokens, post-digit `12:30`/`3.14` vs Space/focus-out `。` reset) are enforced directly by `EngineRust` unit tests, `keykey-preferences --prefs-sync-selftest`, `keykey-cli --parity-selftest`, and `Tools/smoke-linux.sh`.

# Implementation Plan — Sync `KeyKeyWin` v1.0.35 + v1.0.36 (`BlendedMixed`, Global English Translation & SQLite Reliability)

## 1. Verbatim Request & Scope Check

> WE HAVE A UPSTREAM REPO THAT WE ALWAYS FOLLOW。 THE UPSTREAM KEYKEYWIN DEVELOP FIRST， AND THEN MAC AND Linux follow.
>
> study the upstream and look for the cross platfrom syn instructions and report to me. read only:
>
> https://github.com/keithligh/KeyKeyWin

Followed by Human Architect approval of the proposed sync:

> go

**Scope size:** Large cross-stack sync (`EngineRust/` + `Tools/BuildDatabase.py` + recooked `Databases/KeyKeyLexicon.klm` + `Linux/include/` + `Linux/src/` + `Tools/smoke-linux.sh` + `docs/upstream-parity-plan.md`).
- Strictly follows upstream `KeyKeyWin` `docs/CROSS_PLATFORM_SYNC.md` (`v1.0.35` + `v1.0.36`, tag `v1.0.36` @ `a1ef7c7`) and mirrors the reference UI/copy/test parity from `KeyKeyMac` (`1823a8d`).
- Preserves all Linux-specific `EngineRust/` exports/patches (`lib.rs`, `linux_ffi.rs`, `linux_text.c`, `macos_ffi.rs`, `build.rs`, `ffi.rs` Linux plist array/remove helpers, `engine.rs` `11..=32` font clamp + `KeyboardFormShouldFollowCursor` fallback, `plist.rs` `remove_key`).
- Does **not** push to GitHub, does **not** touch protected release files (`releases.json`, `releases/*.json`, `asga.policy.json`, `AGENTS.md`, `.cursor/rules/asga.mdc`), and keeps `SmartCantonese` (`NewYale`) default and Jyutping last.

## 2. Objective & Forensic Link

- **Objective:** Bring `KeyKeyLinux` to full 1:1 feature, lexicon, FFI, UI, Preferences, and SQLite/plist reliability parity with upstream `KeyKeyWin` `v1.0.36` (and `KeyKeyMac` `1823a8d`), verified end-to-end inside `keykey-ubuntu-dev`.
- **Forensic Link:** New feature / upstream sync — no RCA required.

## 3. SSOT Map

- **Product Truth:** Upstream `KeyKeyWin` `docs/CROSS_PLATFORM_SYNC.md` (`v1.0.35` + `v1.0.36`), `KeyKeyWin` tag `v1.0.36` (`a1ef7c7`), and `KeyKeyMac` reference sync (`1823a8d`).
- **Plan:** `docs/governance/Implementation_Plan_SyncKeyKeyWinV1036.md` + `docs/governance/System_Impact_SyncKeyKeyWinV1036.md`.
- **Owners:**
  - `EngineRust/` — shared pure-Rust linguistic engine, KLM v2 reader/cooker (`english_lexicon.rs`), SQLite user DB, plist store, and C FFI wire encoder (`candidate_annotations`).
  - `Tools/BuildDatabase.py` + `Databases/KeyKeyLexicon.klm` — reproducible 27-source lexicon builder and cooked KLM v2 lexicon (`1.0.36-win11-2026`, including `2,004` `@E:` entries).
  - `Linux/include/keykey_linux.h`, `Linux/src/kk_core.c`, `Linux/src/custom_assoc.c` — wire snapshot decoding (`candidate_annotations`), `BlendedMixed` badge/localization, and `CustomEnglishTranslation.txt` parser/normalizer.
  - `Linux/src/keykey_ui.c` — Cairo candidate panel right-aligned annotation layout & rendering (vertical full / horizontal compact).
  - `Linux/src/keykey_prefs.c` — General tab `EnableEnglishTranslation` + `CustomEnglishTranslation.txt` import/reset, Cangjie/Quick tab `BlendedMixed` `CangjieGeneration` (`3`/`5`) + synchronized toggle, `com.keykeywin.KeyKey.BlendedMixed.plist` persistence, UI-language live-state preservation, and About notices copy.
  - `Linux/src/keykey_cli.c` + `Tools/smoke-linux.sh` — CLI parser check (`--parse-english`) and full `v1.0.35`/`v1.0.36` parity & smoke verification.
  - `docs/upstream-parity-plan.md` — Linux product parity checklist documentation.
- **Mirrors:** None.
- **Retirement:** None.

## 4. Planned Changes per File

- **Create** `EngineRust/src/bin/english_lexicon.rs` — clean-room MIT HK English->Cantonese/Traditional lexicon (`2,004` entries) synced from `KeyKeyWin v1.0.36`.
- **Modify** `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock`, `EngineRust/src/{cantonese.rs, engine.rs, ffi.rs, klm.rs, plist.rs, user_db.rs, viterbi.rs}`, `EngineRust/src/bin/cooker.rs` — sync `KeyKeyWin v1.0.36` shared core (`BlendedMixed`, `EnableEnglishTranslation`, `@E:`, `candidate_annotations`, SQLite `PRAGMA synchronous = NORMAL` + `.epoch` fast-path + 25 ms `busy_timeout` + 512-entry bounded dirty queues, plist/`.cin` transient-read protection, wildcard zero-match closure) while preserving all Linux-specific hunks (`lib.rs`, `ffi.rs` plist helpers, `engine.rs` font clamp + cursor-follow fallback, `plist.rs` `remove_key`).
- **Modify** `Tools/BuildDatabase.py` — sync `KeyKeyWin v1.0.36` 27-source builder (Unihan 16.0.0 + OpenCC HK variants + `1.0.36-win11-2026` version + `@E:` verification).
- **Modify** `Databases/KeyKeyLexicon.klm` — recook deterministically inside `keykey-ubuntu-dev` via `Tools/BuildDatabase.py` + `KeyKeyDbCooker`.
- **Modify** `THIRD_PARTY_NOTICES.md` — sync any new `v1.0.35`/`v1.0.36` notice entries while keeping Ubuntu notices intact.
- **Modify** `Linux/Makefile` — update `ENGINE_LIB` prerequisites to include `cantonese.rs`, `cin.rs`, `hkscs.rs`, `tc2sc.rs`, `viterbi.rs`.
- **Modify** `Linux/include/keykey_linux.h` — add `candidate_annotations` / `candidate_annotation_count` to `KkSnapshot` and declare `kk_linux_parse_custom_english`.
- **Modify** `Linux/src/custom_assoc.c` — implement `kk_linux_parse_custom_english` (strict 1:1 parser/normalizer for `CustomEnglishTranslation.txt` reusing the existing UTF-8/BOM/whitespace helpers).
- **Modify** `Linux/src/kk_core.c` — decode/free `candidate_annotations` in `KkSnapshot`, map `BlendedMixed` badge to `混`, and localize `BlendedMixed` across `zh-HK`/`zh-CN`/`en`.
- **Modify** `Linux/src/keykey_ui.c` — store, format (vertical full / horizontal compact), lay out, and Cairo-draw muted right-aligned `candidate_annotations` in the candidate panel.
- **Modify** `Linux/src/keykey_prefs.c` — add `BlendedMixed` naming in Preferences & `--dump-ux`, General tab `EnableEnglishTranslation` + `CustomEnglishTranslation.txt` import/reset/status/error (staged until Apply/OK), Cangjie/Quick tab `BlendedMixed` GroupBox (`CangjieGeneration` `3`/`5` + synchronized `EnableEnglishTranslation` toggle), `com.keykeywin.KeyKey.BlendedMixed.plist` load/save, `LivePrefs` UI-language preservation, and About notices copy.
- **Modify** `Linux/src/keykey_cli.c` & `Tools/smoke-linux.sh` — add `--parse-english FILE`, `BlendedMixed` + `EnableEnglishTranslation` + `candidate_annotations` + `CustomEnglishTranslation.txt` + `v1.0.36` wildcard zero-match checks.
- **Modify** `docs/upstream-parity-plan.md` — document `BlendedMixed`, `EnableEnglishTranslation`, `candidate_annotations`, `CustomEnglishTranslation.txt`, and `v1.0.36` reliability parity.

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Justification:** Every edit maps 1:1 to `KeyKeyWin/docs/CROSS_PLATFORM_SYNC.md` (`v1.0.35` + `v1.0.36`) and reuses existing Linux C patterns (`custom_assoc.c` parser helpers, `keykey_prefs.c` staged custom-file import/reset lifecycle, `keykey_ui.c` Cairo candidate layout). No new dependencies or schema bumps are introduced.
- **Risks & Mitigations:**
  - *Overwriting Linux-specific `EngineRust/` patches:* Mitigated by applying `KeyKeyWin v1.0.36` sources with explicit re-application/verification of every Linux hunk identified via `v1.0.34 -> local` diff (`engine.rs`, `plist.rs`, `ffi.rs`, `lib.rs`).
  - *Recooking `KeyKeyLexicon.klm` requires downloading 27 SHA-256-pinned permissive corpora:* Executed inside `keykey-ubuntu-dev` with cache in `/tmp/keykey-lexicon-cache` (never polluting workspace) and verified by `verify_cooked_artifacts` + `cargo test` + `smoke-linux.sh`.
  - *GTK 3 CSS or layout regressions in Preferences:* Verified via `xvfb-run` `--prefs-sync-selftest` (which fails on any `Theme parsing error`) and `--dump-ux`.
- **Rollback:** `git checkout -- .` and `git clean -fd` (all changes are local and uncommitted until `asga-poet` approves).

## 6. Verification Plan

1. `docker compose exec -T ubuntu-dev cargo test --manifest-path EngineRust/Cargo.toml --offline` — all Rust unit tests pass (including new `v1.0.35`/`v1.0.36` tests).
2. `docker compose exec -T ubuntu-dev ./Tools/build-linux.sh` — builds all 5 native binaries and 3 `.mo` locale catalogs cleanly.
3. `docker compose exec -T ubuntu-dev ./Tools/smoke-linux.sh` — prints `SMOKE OK`, exercising all existing checks plus `BlendedMixed`, `EnableEnglishTranslation`, `candidate_annotations`, `CustomEnglishTranslation.txt`, `CangjieGeneration=5`, and `v1.0.36` wildcard zero-match closure.
4. `docker compose exec -T ubuntu-dev ./Packaging/ubuntu/build-deb.sh` — builds `dist/keykey_1.0.75_amd64.deb` cleanly with the updated `KeyKeyLexicon.klm` and binaries.
5. Check `asga.policy.json` required tokens and protected paths remain untouched.
6. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.

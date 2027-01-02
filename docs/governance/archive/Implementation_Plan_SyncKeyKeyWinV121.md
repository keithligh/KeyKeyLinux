# Implementation Plan: Sync KeyKeyLinux v1.1.4 -> Upstream KeyKeyWin v1.2.1 (`ed8f796`)

## 1. Verbatim Request & Scope Check

> Catch up KeyKeyLinux from v1.1.4 to upstream keithligh/KeyKeyWin tag v1.2.1 (commit ed8f796), covering v1.1.5 + v1.2.0 (2027 New Year Release) + v1.2.1 in one clean release pre-bumped to v1.2.1.
>
> 1. Read upstream docs/CROSS_PLATFORM_SYNC.md (v1.2.1, v1.2.0, v1.1.5) and Packaging/Windows/ReleaseNotes.md from keithligh/KeyKeyWin@v1.2.1 first so every contract matches 1:1.
> 2. Sync shared upstream layers one-way from keithligh/KeyKeyWin@v1.2.1:
>    - EngineRust/ (Cargo.toml with opt-level="s", Cargo.lock, src/engine.rs, src/cantonese.rs, src/bin/cooker.rs, src/bin/english_lexicon.rs)
>    - Tools/BuildDatabase.py (adds 9 SHA-256 pinned permissive artifacts for HKCanCor, CTCPC, CLDR 49.1, OMW WordNet)
>    - THIRD_PARTY_NOTICES.md
>    - Do NOT modify DataTables/Relaxhk.cin or DataTables/NewYale.cin.
>    - Zero C FFI signature changes, zero encode_appearance changes, zero KLM v2 / SQLite v3 schema version bump.
> 3. Recook KeyKeyLexicon.klm (REQUIRED for v1.2.0 spoken HK Cantonese sentence bigrams + 9.1x expanded 18,281-word @E: English->HK lexicon + @CI: calibration).
> 4. Align native Linux IBus + GTK Preferences & defaults (strictly upgrade-safe via seed-missing-only — NEVER overwrite explicit user-saved plist values on upgrade):
>    - Canonical 12-item built-in IM order everywhere (GTK Preferences list, IBus property menu, Ctrl+\ cycle):
>      #1 SmartCantonese -> #2 BlendedMixed -> #3 Generic-NewYale-cin (labelled 新耶魯（單字碼表） / 新耶鲁（单字码表） / NewYale (Single-Char Table), still default-suppressed when ModulesSuppressedFromUI is absent AND PrimaryInputMethod != Generic-NewYale-cin) -> #4 Generic-Relaxhk-cin -> #5 Generic-simplex-cin -> #6 Generic-cj-cin -> #7 Generic-simplex5-hk-cin -> #8 Generic-cj5-hk-cin -> #9 Generic-stroke5-cin -> #10 HanyuPinyin -> #11 SmartMandarin -> #12 TraditionalMandarin.
>    - Cantonese-first Space Key default: expose independent UseSpaceAsFirstCandidateSelectionKey (NextPage vs SendCandidate) for SmartCantonese, BlendedMixed, and HanyuPinyin, defaulting to false (Next candidate page) when absent (keep classic single-page Space commit on Cangjie 3/5).
>    - SmartCantonese defaults & heading: rename the Cantonese Settings heading to 智慧粵語設定 / 智慧粤语设置 / Smart Cantonese Settings, and default FuzzyLazySounds, EnablePhonologicalAbbreviations, and EnableMixedPhonologicalAbbreviations to true when absent (preserving explicit user-saved false).
>    - Apply Don Norman Preferences UX parity where Linux GTK Preferences (keykey_prefs.c) still has duplicate/confusing options (avoid duplicating Associated Phrases / English Translation outside General, unify Mixed & .cin table settings cleanly, enforce Shift vs Caps Lock toggle constraints, clear read-only/empty guidance banners, and reversible Restore Defaults). Keep exact existing .plist keys.
> 5. Bump version to 1.2.1, update ReleaseNotes / docs (skip README prose blockers), run cargo test + full Linux build & native IBus/GTK tests (verifying Space=NextPage defaults, spoken Cantonese sentences 我覺得/佢話/一個/唔知, @E:gas -> 煤氣, IM order #1..#4, NewYale default suppression, 3 SmartCantonese flags default ON, and collision guards tlw/ngo/gam/hqi/rrr), visually verify GTK Preferences pages if display tooling is available, run independent review, stage local packages, and commit locally on main. Do NOT git push or publish a tag/release until I test and approve.

**Scope Check:** Strictly matches the human request. Also updates two stale onboarding hint lines (`Linux/src/keykey_setup.c:231` and `Linux/src/keykey_pad.c:424`) that previously instructed users to press `Space` to commit `mgoi`, because under `v1.2.0`'s new Cantonese-first default `Space` now pages candidates. Zero edits to `DataTables/Relaxhk.cin` or `DataTables/NewYale.cin`, zero C FFI / `encode_appearance` / KLM v2 / SQLite v3 schema changes, zero `git push` or tag publishing.

## 2. Objective & Forensic Link

- **Objective:** Sync `KeyKeyLinux` one-way from upstream `keithligh/KeyKeyWin@v1.2.1` (`ed8f796936f5c8e056307372b11a5f37896f2f06`), recook `Databases/KeyKeyLexicon.klm`, align native Linux IBus / GTK Preferences defaults, canonical 12-item IM order, and Don Norman 8-tab UX parity, bump all version owners to `1.2.1`, verify across Ubuntu 24.04 + Fedora 41 + live GUI + CodeRabbit + `asga-poet`, stage local `.deb` and `.rpm` packages, and commit locally on `main`.
- **Forensic Link:** New upstream sync & UX parity release — no RCA required. Checked `docs/governance/LEARNINGS.md` (upstream `KeyKeyWin` leads unified version number: `1.2.1 <= KeyKeyWin v1.2.1` satisfied) and `docs/governance/DEFERRED.md`.

## 3. SSOT Map

- **Product Truth:** Upstream `keithligh/KeyKeyWin@v1.2.1` (`ed8f796`) `docs/CROSS_PLATFORM_SYNC.md` (`v1.1.5`, `v1.2.0`, `v1.2.1`) and `Packaging/Windows/ReleaseNotes.md`, plus `docs/governance/LEARNINGS.md` and `docs/SYSTEM_KNOWLEDGE.md`.
- **Plan:** `docs/governance/Implementation_Plan_SyncKeyKeyWinV121.md` and `docs/governance/System_Impact_SyncKeyKeyWinV121.md`.
- **Owners:**
  - Shared Rust engine & cooker: `EngineRust/Cargo.{toml,lock}`, `EngineRust/src/{engine,cantonese}.rs`, `EngineRust/src/bin/{cooker,english_lexicon}.rs`, `Tools/BuildDatabase.py`, `Databases/KeyKeyLexicon.klm`, `THIRD_PARTY_NOTICES.md`.
  - Linux C IM display names & order: `k_builtin_im_names[]` and `kk_linux_list_ims_all()` in `Linux/src/kk_core.c`.
  - Linux GTK 3 Preferences UI & defaults: `Linux/src/keykey_prefs.c` (`KEYKEY_APP_VERSION "1.2.1"`, 8-tab layout, `seed_missing_only` defaults, `!app->mods[i].suppressed` SSOT).
  - Linux onboarding copy: `Linux/src/keykey_setup.c`, `Linux/src/keykey_pad.c`.
  - CI-enforced 5-way version SSOT: `Linux/src/keykey_prefs.c`, `Packaging/ubuntu/debian/control`, `Linux/data/keykey.xml.in`, `EngineRust/Cargo.toml` (+ `Cargo.lock`), `Packaging/fedora/keykey.spec`.
  - Regression & smoke verification: `Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh`.
- **Mirrors:** `Packaging/ReleaseNotes.md`, `docs/assets/badge-release.svg`, `README.md`, `README.en.md` (version/download links only), `docs/upstream-parity-plan.md`, `Tools/build-linux.sh`, `Tools/asga-deb-gate.sh`, `CHANGELOG.md`, `RUN_NOTES.md`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2027-01-02-keykey-121.json`, `receipts/keykey-1.2.1.{benchmark,assurance}.json`.
- **Retirement:** Retire the 9th Preferences tab (separate `build_cangjie()` + `build_generic()` split), duplicate Associated Phrases controls (`sx_assoc*`) and duplicate English Translation checkbox (`cj_enable_english`) outside General, and duplicate two-way `g_cj_drafts` <-> `g_generic_drafts` sync boilerplate (moving `CharacterSet` cleanly into the unified Mixed & Tables `.cin` master-detail editor).

## 4. Planned Changes per File

- **Create** `docs/governance/Implementation_Plan_SyncKeyKeyWinV121.md` — this plan.
- **Create** `docs/governance/System_Impact_SyncKeyKeyWinV121.md` — cross-component impact & verification matrix.
- **Modify** `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock` — bump to `1.2.1`, adopt `[profile.release] opt-level = "s"`, preserve `crate-type = ["staticlib", "rlib"]` and Linux description.
- **Modify** `EngineRust/src/engine.rs`, `EngineRust/src/cantonese.rs`, `EngineRust/src/bin/cooker.rs`, `EngineRust/src/bin/english_lexicon.rs` — sync one-way from `KeyKeyWin@v1.2.1` while strictly preserving Linux shims (`sz.clamp(11, 32)` and `ShouldKeyboardFollowCursor` fallback in `engine.rs`, plus untouched `linux_ffi.rs`, `linux_text.c`, `lib.rs`, `ffi.rs`, `build.rs`, `include/keykey_engine_ffi.h`).
- **Modify** `Tools/BuildDatabase.py`, `THIRD_PARTY_NOTICES.md` — sync 9 new SHA-256 pinned permissive artifacts & notices (36 artifacts across 13 sources; preserve `KeyKeyLinux / KeyKeyMac / KeyKeyWin` header wording).
- **Modify** `Databases/KeyKeyLexicon.klm` — recook fresh KLM v2 lexicon via `Tools/BuildDatabase.py` + Linux `KeyKeyDbCooker`.
- **Modify** `Linux/src/kk_core.c` — reorder `k_builtin_im_names[]` to canonical 12-item order (`#1 SmartCantonese -> #2 BlendedMixed -> #3 Generic-NewYale-cin -> #4 Generic-Relaxhk-cin ...`) and update `Generic-NewYale-cin` label to `新耶魯（單字碼表）` / `新耶鲁（单字码表）` / `NewYale (Single-Char Table)`.
- **Modify** `Linux/src/keykey_prefs.c` — bump `KEYKEY_APP_VERSION` to `"1.2.1"`, fix absent-key `Generic-NewYale-cin` suppression via `!app->mods[i].suppressed`, default `UseSpaceAsFirstCandidateSelectionKey = false` across `SmartCantonese`, `BlendedMixed`, and `HanyuPinyin`, rename Smart Cantonese heading to `智慧粵語設定` / `智慧粤语设置` / `Smart Cantonese Settings` & default 3 SmartCantonese flags to `true` (`seed_missing_only`), consolidate 9->8 Don Norman tabs (`General | Smart Cantonese | Mixed & Tables | Pinyin / Phonetic | Phrases | Snippets | Appearance | About`) with promoted `UiLanguage`, 3-option Chinese/EN toggle dropdown, de-duplicated Assoc/EN, contextual master-detail Mixed & Tables (lossless per-table save), 3-engine Pinyin/Phonetic switcher + Traditional Phonetic selection keys, Snippets/Phrases banners, side-by-side Appearance live preview + 2-widget color rows, reversible `Restore Defaults...`, collapsible footer `Sandbox`, `✓ Applied` pulse, unsaved close confirmation, updated `dump_ux()` (`preferences_tabs=8`, `include_suppressed=1`), and expanded `--prefs-sync-selftest`.
- **Modify** `Linux/src/keykey_setup.c`, `Linux/src/keykey_pad.c` — update `mgoi` hint text from Space to `1` / `Enter` (+ Space flips pages).
- **Modify** `Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh` — update existing Space-commit assumptions and add full `v1.2.1` regression assertions (Space=NextPage + opt-in Space=Commit + Cangjie single-page Space commit, spoken Cantonese sentences `我覺得`/`佢話`/`一個`/`唔知`, `@E:gas -> 煤氣`, canonical IM order `#1..#4`, `Generic-NewYale-cin` suppression & upgrade preservation, 3 SmartCantonese flags default ON + explicit `false` override + `` `y `` isolation, collision guards `tlw`/`ngo`/`gam`/`hqi`/`rrr`, `preferences_tabs=8`).
- **Modify** `Packaging/ubuntu/debian/control`, `Linux/data/keykey.xml.in`, `Packaging/fedora/keykey.spec`, `Packaging/ReleaseNotes.md`, `Tools/build-linux.sh`, `docs/assets/badge-release.svg`, `README.md`, `README.en.md` (download/version links only), `docs/upstream-parity-plan.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`, `docs/governance/DEFERRED.md`.
- **Create** `changes/plan-2027-01-02-keykey-121.json`, `receipts/keykey-1.2.1.benchmark.json`, `receipts/keykey-1.2.1.assurance.json`.

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Minimal Complexity:** Reusing `app->mods[i].suppressed` directly from Rust eliminates any C FFI addition for `ModulesSuppressedFromUI` absent-key handling. Collapsing 9->8 tabs removes duplicate widgets and two-way draft-sync boilerplate instead of layering guards on top.
- **Risks & Mitigations:**
  1. **Clobbering explicit user plist choices on upgrade:** Mitigated by `seed_missing_only` absent-key fallbacks in both Rust and C, explicitly tested in `--parity-selftest` and `--prefs-sync-selftest`.
  2. **Losing Cangjie/Quick `CharacterSet` setting during tab unification:** Mitigated by owning `UseCharactersSupportedByEncoding` inside the unified `.cin` detail pane & `GenericDraft` with lossless per-`TableModuleKind` saves.
  3. **Container `/workspace/build/` contention between Ubuntu & Fedora:** Mitigated by running Ubuntu and Fedora builds/tests sequentially and finishing with Ubuntu build + `.deb` so `SHA256SUMS.txt` covers both packages cleanly.
- **Rollback:** All commits remain local on `main` (no push/tag). A single `git reset --hard d98f1070` cleanly restores pre-sync `v1.1.4`.

## 6. Verification Plan

1. `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` inside `keykey-ubuntu-dev` (0 failures).
2. Recook `Databases/KeyKeyLexicon.klm` via `Tools/BuildDatabase.py` + `KeyKeyDbCooker` inside `keykey-ubuntu-dev` and verify zero untracked `.db` files remain.
3. Ubuntu 24.04 (`keykey-ubuntu-dev`): `./Tools/build-linux.sh`, `./build/keykey-cli --parity-selftest`, `xvfb-run -a ./build/keykey-preferences --prefs-sync-selftest`, `./build/keykey-preferences --updater-selftest`, `./Tools/smoke-linux.sh`, `./Packaging/ubuntu/build-deb.sh`.
4. Fedora 41 (`keykey-fedora-dev`): `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh`, `./Tools/smoke-linux.sh`, followed by Ubuntu `.deb` refresh so `dist/SHA256SUMS.txt` verifies both `.deb` and `.rpm`.
5. Live Ubuntu Desktop GUI (`keykey-ubuntu-gui`): install `dist/keykey_1.2.1_amd64.deb`, launch `keykey-preferences`, and visually verify the 8-tab GTK UI via the `browser` subagent (`Model: "flash"`) against `BROWSER_HOST_FACTS`.
6. Local CodeRabbit CLI review (`coderabbit.exe review --agent --uncommitted`) with all valid findings addressed.
7. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony -> `docs/governance/Walkthrough_Artifact_SyncKeyKeyWinV121.md` (`VERDICT: APPROVE`), then commit locally on `main` (NO `git push`, NO `git tag`).

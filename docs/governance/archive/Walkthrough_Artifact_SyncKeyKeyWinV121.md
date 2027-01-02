# Walkthrough Artifact: Sync KeyKeyLinux v1.1.4 -> Upstream KeyKeyWin v1.2.1 (`ed8f796`)

- **Plan:** [Implementation_Plan_SyncKeyKeyWinV121.md](file:///d:/Projects/Antigravity/KeyKeyLinux/docs/governance/Implementation_Plan_SyncKeyKeyWinV121.md) (designed by `asga-architect` `45611967-4e6a-461f-90f3-f1dd8930e6bf`)
- **System Impact:** [System_Impact_SyncKeyKeyWinV121.md](file:///d:/Projects/Antigravity/KeyKeyLinux/docs/governance/System_Impact_SyncKeyKeyWinV121.md)
- **Independent Poet Auditor:** `asga-poet` (`ac59372d-86ef-4b59-b240-6ca7505a0ee5`)

## 1. Mission & Scope

- **Verbatim Human Architect Request:**
  > Catch up KeyKeyLinux from v1.1.4 to upstream keithligh/KeyKeyWin tag v1.2.1 (commit ed8f796), covering v1.1.5 + v1.2.0 (2027 New Year Release) + v1.2.1 in one clean release pre-bumped to v1.2.1.
  > 1. Read upstream docs/CROSS_PLATFORM_SYNC.md (v1.2.1, v1.2.0, v1.1.5) and Packaging/Windows/ReleaseNotes.md from keithligh/KeyKeyWin@v1.2.1 first so every contract matches 1:1.
  > 2. Sync shared upstream layers one-way from keithligh/KeyKeyWin@v1.2.1 (`EngineRust/`, `Tools/BuildDatabase.py`, `THIRD_PARTY_NOTICES.md`); do NOT modify `DataTables/Relaxhk.cin` or `DataTables/NewYale.cin`; zero C FFI / `encode_appearance` / KLM v2 / SQLite v3 schema changes.
  > 3. Recook `KeyKeyLexicon.klm` (v1.2.0 spoken HK Cantonese sentence bigrams + 18,281-word `@E:` lexicon + `@CI:` calibration).
  > 4. Align native Linux IBus + GTK Preferences & defaults (`seed_missing_only`): canonical 12-item built-in IM order (`#1 SmartCantonese -> #2 BlendedMixed -> #3 Generic-NewYale-cin` labelled `新耶魯（單字碼表）` / `新耶鲁（单字码表）` / `NewYale (Single-Char Table)`, default-suppressed -> `#4 Generic-Relaxhk-cin ...`), Cantonese-first `UseSpaceAsFirstCandidateSelectionKey = false` (NextPage) across `SmartCantonese`/`BlendedMixed`/`HanyuPinyin`, `SmartCantonese` heading rename + 3 flags default ON, and Don Norman Preferences UX parity keeping exact `.plist` keys.
  > 5. Bump version to `1.2.1`, update ReleaseNotes / docs (skip README prose blockers), run `cargo test` + full Linux build & native IBus/GTK tests, visually verify GTK Preferences pages if display tooling is available, run independent review, stage local packages, and commit locally on `main`. Do NOT `git push` or publish a tag/release until I test and approve.
- **Explicit Exclusions:** Zero edits to `DataTables/Relaxhk.cin` or `DataTables/NewYale.cin`, zero C FFI / `encode_appearance` / KLM v2 / SQLite v3 schema changes, zero `git push` / `git tag` / GitHub Release publication, and zero README prose rewrites.

## 2. What Changed

- **Shared Upstream Sync & Lexicon Recook:**
  - `EngineRust/Cargo.toml` (`1.2.1`, `[profile.release] opt-level = "s"`, preserving Linux `crate-type = ["staticlib", "rlib"]` and description), `EngineRust/Cargo.lock`, `EngineRust/src/cantonese.rs`, `EngineRust/src/bin/cooker.rs`, `EngineRust/src/bin/english_lexicon.rs`, `EngineRust/src/engine.rs` (preserving both Linux `refresh_appearance_settings()` shims).
  - `Tools/BuildDatabase.py` (36 SHA-256 pinned permissive artifacts across 13 sources) and `THIRD_PARTY_NOTICES.md` (preserving `KeyKeyLinux / KeyKeyMac / KeyKeyWin` header).
  - `Databases/KeyKeyLexicon.klm` freshly recooked (`45,260,080` bytes, mode `0644`, `798,512` unigrams, `40,211` bigrams, `20,296` spoken HK bigrams, `18,281` `@E:` English->HK keys, `14,865` `@CI:` keys, FNV-1a `0xc16c6425ba4a350c`).
- **Native Linux Core & Onboarding Hints:**
  - `Linux/src/kk_core.c`: Reordered `k_builtin_im_names[]` to the canonical 12-item order and updated `Generic-NewYale-cin` labels (`新耶魯（單字碼表）` / `新耶鲁（单字码表）` / `NewYale (Single-Char Table)`).
  - `Linux/src/keykey_pad.c`, `Linux/src/keykey_setup.c`: Updated `mgoi` onboarding hints to reflect `1` / `Enter` commit and `Space` paging.
- **Native Linux 8-Tab Don Norman GTK 3 Preferences:**
  - `Linux/src/keykey_prefs.c`: Bumped `KEYKEY_APP_VERSION` to `"1.2.1"`; consolidated 9 -> 8 tabs (`General | Smart Cantonese | Mixed & Tables | Pinyin / Phonetic | Phrases | Snippets | Appearance | About`) while preserving legacy `--tab` aliases and exact `.plist` keys; initialized module checkboxes directly from Rust SSOT `!app->mods[i].suppressed` (zero C FFI change); applied upgrade-safe `seed_missing_only` defaults (`UseSpaceAsFirstCandidateSelectionKey = 0` across `SmartCantonese`/`BlendedMixed`/`HanyuPinyin`; `SmartCantonese` heading `智慧粵語設定` + 3 flags default `1`); promoted `UiLanguage`, unified 3-option `alpha_toggle` + Issue #41 `InitialInputMode` lock + shortcut collision warning, sole owner of Associated Phrases & English Translation on General; unified Master-Detail `Mixed & Tables` with contextual `show_no_show_all_pane()` visibility; 3-engine segmented `Pinyin / Phonetic` switcher; sticky side-by-side `Live Preview` (bounded right-column width preventing left-pane clipping); global footer with reversible `Restore Defaults...`, collapsible `Sandbox` drawer, `✓ Applied` pulse, and unsaved close confirmation; expanded `run_prefs_sync_selftest()`.
- **Test Suites, Version Metadata & Packaging:**
  - `Linux/src/keykey_cli.c` & `Tools/smoke-linux.sh`: Updated multi-page `Space` assertions and added `v1.2.1` regression coverage (spoken HK Cantonese sentences `我覺得`/`佢話`/`一個`/`唔知`, `@E:gas -> 煤氣`, canonical 12-item IM order + absent-key NewYale suppression, 3 SmartCantonese flags default ON + explicit `false` preservation, `Space = NextPage` vs single-page `BlendedMixed` `hqi ` / pure Cangjie 3 commit, collision guards `tlw`/`ngo`/`gam`/`hqi`/`rrr`, `preferences_tabs=8`).
  - Bumped 5-way CI version owners (`Linux/src/keykey_prefs.c`, `Packaging/ubuntu/debian/control`, `Linux/data/keykey.xml.in`, `EngineRust/Cargo.toml`, `Packaging/fedora/keykey.spec`) plus `Packaging/ReleaseNotes.md` (bilingual, zero em-dash `—`, zero prose `--`), `Tools/build-linux.sh`, `Tools/asga-deb-gate.sh`, `docs/assets/badge-release.svg`, `README.md`, `README.en.md`, `docs/upstream-parity-plan.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2027-01-02-keykey-121.json`, `receipts/keykey-1.2.1.{benchmark,assurance}.json`, and `docs/governance/DEFERRED.md`.

## 3. Why This Is the Most Elegant Path

- **Zero C FFI Churn & Single Source of Truth:** Initializing Preferences module checkboxes directly from `!app->mods[i].suppressed` keeps Rust's `available_input_methods()` as the sole authority for absent-key NewYale suppression without adding redundant C plist probes. Consolidating duplicate Cangjie/Quick and General controls into the 8-tab layout deleted redundant draft structs and two-way mirror callbacks while preserving every existing `.plist` key and legacy `--tab` CLI alias.
- **Verified by Independent `asga-poet` (`ac59372d-86ef-4b59-b240-6ca7505a0ee5`):** Confirmed zero blockers, zero scope overreach, full upstream parity, and clean craft.

## 4. Verification Performed

- **Rust Unit Tests (`keykey-ubuntu-dev`):** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` -> **121 passed; 0 failed; 0 ignored**.
- **Lexicon Recook (`keykey-ubuntu-dev`):** `Tools/BuildDatabase.py` -> 36/36 SHA-256 artifacts verified; `Databases/KeyKeyLexicon.klm` = `45,260,080` bytes (FNV-1a `0xc16c6425ba4a350c`, `798,512` unigrams, `40,211` bigrams, `20,296` spoken HK bigrams, `18,281` `@E:` keys, `14,865` `@CI:` keys); `git diff --stat DataTables/` empty.
- **Fedora 41 (`keykey-fedora-dev`, post-CodeRabbit-fix clean rebuild):** `make -C Linux clean && ./Tools/build-linux.sh && ./Packaging/fedora/build-rpm.sh && ./Tools/smoke-linux.sh` -> **`SMOKE OK`**, `dist/keykey-1.2.1-1.x86_64.rpm` (SHA-256 `de4d104b3bc0422819f3806961d86894f888d4922b6da89e0603b6dbe0789ef6`, zero `libicu`).
- **Ubuntu 24.04 (`keykey-ubuntu-dev`, post-CodeRabbit-fix clean rebuild):** `make -C Linux clean && ./Tools/build-linux.sh && ./Tools/smoke-linux.sh && ./Packaging/ubuntu/build-deb.sh` -> `parity-selftest OK`, `prefs-sync-selftest OK`, `updater-selftest OK (host_pkg=deb)`, **`SMOKE OK`**, `dist/keykey_1.2.1_amd64.deb` (`30,175,972` bytes, SHA-256 `093d08795338fb0231a5b2775a9329f2b9594a2f4b5259f2ec4963dfe0e11b5e`), hash-bound `receipts/keykey-1.2.1.{benchmark,assurance}.json` (`report_sha256`: `147226a49feee6d6e1a32f5c3ead48058b7fe8fb9dde00c89b54a248445497cd`).
- **Live Ubuntu Desktop GUI (`keykey-ubuntu-gui`, `browser` subagent `10998b76-c9d9-4798-a4d7-d99016197873`, verified against `BROWSER_HOST_FACTS` `visited_origins: http://127.0.0.1:6080`, `blocked_origins: none`):**
  - Inspected all 8 tabs across `final_step_32.png`, `final_step_45.png`, `final_step_65.png`, and `final_step_75.png`: fixed Tab 6 (`外觀與提示`) right-column width clipping and verified Tab 2 (`混合與碼表`) contextual editors + footer `試打區 ▾` -> `試打區 ▴` expanded Sandbox drawer cleanly with zero clipping or overlap.
- **CodeRabbit CLI Review (`coderabbit.exe review --agent --uncommitted`):** 7 findings triaged — 4 in read-only upstream mirrors (`EngineRust/` / `Tools/BuildDatabase.py`, skipped downstream per `AGENTS.md`), 3 valid Linux-native findings (`show_no_show_all_pane()` for Tab 2 & Sandbox drawer in `keykey_prefs.c` + regression checks, and `1` vs `Enter` precision in `Packaging/ReleaseNotes.md`) fixed and re-verified across Fedora 41 and Ubuntu 24.04.
- **Enforcement Log (`.antigravity/asga-enforcement.log`):** 1 expected interim `stop-check BLOCKED` entry (`2027-01-02 08:33:33`) while waiting on background `task-5309` prior to invoking `asga-poet`, now resolved by independent `asga-poet` `VERDICT: APPROVE`.

## 5. Deferred Items

- Open row in [DEFERRED.md](file:///d:/Projects/Antigravity/KeyKeyLinux/docs/governance/DEFERRED.md) targeting `Tools/asga-deb-gate.sh` (`Refresh receipts/... and run python3 -m asga check-release`): `1.2.1` receipts (`receipts/keykey-1.2.1.{benchmark,assurance}.json`) have been refreshed with exact `.deb` and benchmark SHA-256 digests; row remains `open` solely because the external `ASGA_ROOT` Python package (`python3 -m asga`) is not bundled in this repository.

## 6. Verdict

VERDICT: APPROVE

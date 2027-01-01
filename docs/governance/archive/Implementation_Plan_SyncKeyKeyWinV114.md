# Implementation Plan — Sync `KeyKeyLinux` to Upstream `KeyKeyWin` `v1.1.4` (`SyncKeyKeyWinV114`)

**Architect Blueprint:** `asga-architect` (`4d904170-c998-49be-be38-2fdc1f94920d`, `ARCHITECT-BLUEPRINT: READY`)

## 1. Verbatim Request & Scope Check

> Sync `KeyKeyLinux` to upstream `keithligh/KeyKeyWin` tag `v1.1.4` (commit `6cf2f3b`) and bump `KeyKeyLinux` to `v1.1.4` (local build & test first — do NOT run `git push`, `git tag`, or comment/close GitHub issues without my explicit approval).
>
> ### What Changed Upstream in `KeyKeyWin v1.1.4` (Read `docs/CROSS_PLATFORM_SYNC.md` `v1.1.4`)
> 1. **Sync shared core one-way from `keithligh/KeyKeyWin` tag `v1.1.4`:**
>    - Pull `EngineRust/` (`src/cantonese.rs`, `src/engine.rs`, `src/klm.rs`, `src/bin/cooker.rs`, `Cargo.toml`, `Cargo.lock`) and `Tools/BuildDatabase.py`.
>    - **Zero `KeyKeyLexicon.klm` recook needed** (zero linguistic corpus delta; `DataTables/` and `DataTables/Relaxhk.cin` are unchanged).
>    - **Zero C FFI or wire breaking changes** (zero `ffi.rs` / `encode_appearance` delta, zero KLM v2 / SQLite v3 schema changes).
>    - Note: `EngineRust/Cargo.toml` now enables `[profile.test] opt-level = 2` (keeps `debug-assertions=true`, ~6x faster `cargo test`), `klm.rs`/`cooker.rs` derive version from `env!("CARGO_PKG_VERSION")`, and `BuildDatabase.py` falls back cleanly to `EngineRust/Cargo.toml`.
>
> 2. **Wire Native Linux GTK Preferences UI & IBus Candidate Panel Parity for Both New Opt-In `.plist` Keys (both default `false`):**
>    - **`ShowCantonesePronunciation` (`com.keykeywin.KeyKey.SmartCantonese.plist`, `bool`, default `false` — resolves `keithligh/KeyKeyLinux#1` Part 2, `Suggested-by: @elias-thorn`):**
>      - Add opt-in checkbox ("Show Cantonese Jyutping + tone next to candidates (e.g. hoeng1 gong2)" / 「候選字詞旁顯示粵拼與聲調（如 hoeng1 gong2）」) under SmartCantonese in the GTK Preferences app.
>      - Verify the IBus / GTK candidate popup renders `StepSnapshot.candidate_annotations` cleanly for plain space-separated Jyutping + tone strings (`hoeng1 gong2`, `aa3 baa4 aa3 maa1`, `haang4`) in both horizontal and vertical layouts without stripping or corrupting them, alongside `· 英譯` and `BlendedMixed` annotations, while keeping committed text clean.
>    - **`AssociatedPhraseSpacePages` (`com.keykeywin.KeyKey.plist`, `bool`, default `false` — resolves `keithligh/KeyKeyMac#7`, `Suggested-by: @SklyC`):**
>      - Add opt-in checkbox ("Space cycles associated phrase pages (multi-page)" / 「按空白鍵翻頁聯想詞（多頁時翻至下一頁）」) under Associated Phrases in GTK Preferences (non-destructively enabled/disabled with the master Associated Phrases checkbox).
>      - Verify IBus `process_key_event` lets bare `Space` cycle pages when `page_count > 1`, and dismisses + passes `Space` through when `page_count <= 1` or disabled (`false`).
>
> 3. **Version, Credits & Verification:**
>    - Bump `KeyKeyLinux` version to `1.1.4` and update `ReleaseNotes.md` (clean separate Traditional Chinese and English sections, zero em-dash, zero prose `--`), crediting `@elias-thorn` (`keithligh/KeyKeyLinux#1`) and `@SklyC` (`keithligh/KeyKeyMac#7`) under `特別鳴謝` / `Community Credits` and in commit trailers (`Suggested-by:` / `Ref:`, **no `Co-authored-by:`**).
>    - Run `cargo test` + the Linux frontend/integration tests covering `ShowCantonesePronunciation` (`false`, `true` `香港 -> hoeng1 gong2`, `阿爸阿媽 -> aa3 baa4 aa3 maa1`, homograph `行` `haang4` vs `hong4`, `extra_en` coexistence) and `AssociatedPhraseSpacePages` (`false`, `true` multi-page wrap, `true` single-page passthrough).
>    - Build and stage locally for my manual Linux testing first; stop before `git push` or `git tag`.

**Scope Check:**
- **In scope:** 1:1 upstream `v1.1.4` shared-core sync (preserving Linux shims), `KK_CAND_ANN_MAX 160` buffer widening in `Linux/src/keykey_ui.c`, both opt-in GTK Preferences checkboxes (General + Cangjie/Quick mirrored `AssociatedPhraseSpacePages`, SmartCantonese `ShowCantonesePronunciation`), CLI/Preferences/IBus smoke tests, `1.1.4` version/packaging/release-notes/manifests/receipts updates, live GUI verification, `asga-poet` audit, and local commit on `main`.
- **Explicitly excluded:** Zero `KeyKeyLexicon.klm` recook, zero `DataTables/` changes (`DataTables/Relaxhk.cin` untouched), zero `EngineRust/src/ffi.rs` changes, zero `git push`, zero `git tag`, zero remote GitHub Issue comments/closes.

## 2. Objective & Forensic Link

- **Forensic Link:** New feature / upstream sync — no RCA required. Checked `docs/governance/LEARNINGS.md` (upstream `KeyKeyWin` is already tagged `v1.1.4` at `6cf2f3b`, so bumping `KeyKeyLinux` to `1.1.4` obeys `KeyKeyLinux <= KeyKeyWin`).
- **Objective:** Land `KeyKeyWin v1.1.4` parity on `KeyKeyLinux` with zero regressions across Rust unit tests, Ubuntu 24.04 `.deb`, Fedora 41 `.rpm`, and live desktop GTK UI.

## 3. SSOT Map

| Slot | Canonical Owner |
| :--- | :--- |
| **Product Truth** | Upstream `keithligh/KeyKeyWin@v1.1.4` (`6cf2f3b`, `docs/CROSS_PLATFORM_SYNC.md`) + `docs/upstream-parity-plan.md` |
| **Plan** | `docs/governance/Implementation_Plan_SyncKeyKeyWinV114.md` + `docs/governance/System_Impact_SyncKeyKeyWinV114.md` + `changes/plan-2026-12-31-keykey-114.json` |
| **Owners** | `EngineRust/src/{cantonese.rs,engine.rs,klm.rs,bin/cooker.rs}`, `EngineRust/Cargo.{toml,lock}`, `Tools/BuildDatabase.py` (one-way upstream sync preserving Linux shims); `Linux/src/keykey_ui.c` (`#define KK_CAND_ANN_MAX 160` + `kk_ui_format_candidate_annotation`); `Linux/src/keykey_prefs.c` (`KEYKEY_APP_VERSION = "1.1.4"`, Preferences UI & `.plist` persistence); `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/fedora/keykey.spec`, `Packaging/ReleaseNotes.md`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh` |
| **Mirrors** | `docs/assets/badge-release.svg`, `README.md`, `README.en.md`, `docs/upstream-parity-plan.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `receipts/keykey-1.1.4.{benchmark,assurance}.json`, `docs/governance/DEFERRED.md` |
| **Retirement** | 5 duplicated `96`-byte annotation buffer literals in `Linux/src/keykey_ui.c` retired into single `#define KK_CAND_ANN_MAX 160`; active pointers in `releases.json`, `releases/keykey-deb.json`, `asga.policy.json`, and `Tools/asga-deb-gate.sh` advance from `1.1.3` to `1.1.4` (historical `1.1.3` plan/receipts preserved) |

## 4. Planned Changes per File

- **Modify (Upstream Sync):** `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock`, `EngineRust/src/bin/cooker.rs`, `EngineRust/src/klm.rs`, `EngineRust/src/cantonese.rs`, `EngineRust/src/engine.rs`, `Tools/BuildDatabase.py` — apply verified `v1.1.3..v1.1.4` diff preserving Linux `sz.clamp(11, 32)`, `ShouldKeyboardFollowCursor`, `#[cfg(windows)]` guards, and Ubuntu `Cargo.toml` description.
- **Modify:** `Linux/src/keykey_ui.c` — introduce `#define KK_CAND_ANN_MAX 160` and replace all 5 `96`-byte `cand_ann`/`ann` declarations so long multi-syllable Cantonese Jyutping + tone annotations never truncate.
- **Modify:** `Linux/src/keykey_prefs.c` — bump `KEYKEY_APP_VERSION` to `"1.1.4"`, wire `ShowCantonesePronunciation` (SmartCantonese tab) and two-way mirrored `AssociatedPhraseSpacePages` (General + Cangjie/Quick tabs, non-destructively sensitivity-gated by master `assoc`), wire `LivePrefs` stash/restore + `load_all` + `save_all`, and extend `--prefs-sync-selftest`.
- **Modify:** `Linux/src/keykey_cli.c` & `Tools/smoke-linux.sh` — add comprehensive `v1.1.4` tests for `ShowCantonesePronunciation` (`false`/`true`, `香港`, `阿爸阿媽`, homograph `行`, `extra_en` coexistence, clean commit) and `AssociatedPhraseSpacePages` (`false`, `true` multi-page wrap, `true` single-page passthrough), including live `weston + ibus-daemon` D-Bus `process_key_event` checks.
- **Modify / Create (Version, Packaging, Receipts & Docs):** `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/fedora/keykey.spec`, `Packaging/ReleaseNotes.md`, `docs/assets/badge-release.svg`, `README.md`, `README.en.md`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`, `changes/plan-2026-12-31-keykey-114.json`, `receipts/keykey-1.1.4.{benchmark,assurance}.json`, `docs/upstream-parity-plan.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/governance/DEFERRED.md`.

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Fit-for-Purpose:** Zero FFI changes, zero edits to `kk_core.c` or `ibus_engine.c` (disk-verified to already propagate `candidate_annotations` and route bare `Space` cleanly when `CandidateState::Associated` is active), one `#define KK_CAND_ANN_MAX 160` SSOT constant, and direct reuse of `keykey_prefs.c`'s two-way mirror and non-destructive sensitivity patterns.
- **Risks & Mitigations:** Apply `v1.1.3..v1.1.4` patch in Linux bash to avoid PowerShell CRLF/encoding corruption and preserve all Linux shims; mechanically verify zero `DataTables/`/`Databases/` diff and zero em-dash (`—`) / prose `--` in `Packaging/ReleaseNotes.md`.
- **Rollback:** Local `main` commit only (no push/tag); single `git reset --hard HEAD~1` restores prior state cleanly.

## 6. Verification Plan

1. `cargo test --manifest-path EngineRust/Cargo.toml --lib` in `keykey-ubuntu-dev` (`0` failures).
2. Ubuntu 24.04 (`keykey-ubuntu-dev`): `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `dpkg -i`, `--parity-selftest`, `xvfb-run -a --prefs-sync-selftest`, `--updater-selftest`, `./Tools/smoke-linux.sh` (`SMOKE OK`).
3. Fedora 41 (`keykey-fedora-dev`): `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh`, `dnf upgrade -y`, `./Tools/smoke-linux.sh` (`SMOKE OK`), and unified `(cd dist && sha256sum -c SHA256SUMS.txt)`.
4. Hygiene check: zero `—` or `--` in `Packaging/ReleaseNotes.md`, `asga.policy.json` tokens verified, zero diff in `DataTables/` and `Databases/`.
5. Live desktop visual verification on `keykey-ubuntu-gui` (`http://127.0.0.1:6080`) via `browser` subagent (`Model: "flash"`) cross-checked against `BROWSER_HOST_FACTS` and inspected via `read_file`.
6. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.

# Walkthrough Artifact — Sync `KeyKeyWin` v1.0.35 + v1.0.36

## 1. Mission & Scope

- **Verbatim Request:**
  > WE HAVE A UPSTREAM REPO THAT WE ALWAYS FOLLOW。 THE UPSTREAM KEYKEYWIN DEVELOP FIRST， AND THEN MAC AND Linux follow.
  >
  > study the upstream and look for the cross platfrom syn instructions and report to me. read only:
  >
  > https://github.com/keithligh/KeyKeyWin

  Followed by Human Architect approval:
  > go

- **Plan & Impact:** `docs/governance/Implementation_Plan_SyncKeyKeyWinV1036.md`, `docs/governance/System_Impact_SyncKeyKeyWinV1036.md`
- **In-Scope Deliverables:**
  - Synced `EngineRust/` and `Tools/BuildDatabase.py` from upstream `KeyKeyWin` tag `v1.0.36` (`a1ef7c7`) per `KeyKeyWin/docs/CROSS_PLATFORM_SYNC.md` (`v1.0.35` + `v1.0.36`), preserving all Linux-specific `EngineRust/` patches.
  - Recooked `Databases/KeyKeyLexicon.klm` deterministically from all 27 SHA-256-pinned permissive sources (`1.0.36-win11-2026`, `2,004` `@E:` entries).
  - Wired full native Linux GTK 3 / Cairo / IBus / CLI / Preferences parity for `BlendedMixed`, global `EnableEnglishTranslation`, `CustomEnglishTranslation.txt`, right-aligned `candidate_annotations`, `com.keykeywin.KeyKey.BlendedMixed.plist`, and `v1.0.36` reliability fixes.
- **Explicit Exclusions:**
  - No `git push` to GitHub (gated external-facing action awaiting explicit Human Architect approval).
  - Protected release files (`releases.json`, `releases/*.json`, `asga.policy.json`, `AGENTS.md`, `.cursor/rules/asga.mdc`, `README.md`) left untouched.

## 2. What Changed

- **`EngineRust/src/bin/english_lexicon.rs` (Created):** Clean-room MIT HK English->Cantonese/Traditional lexicon (`2,004` cooked `@E:` keys) synced from `KeyKeyWin v1.0.36`.
- **`EngineRust/Cargo.toml`, `EngineRust/src/{cantonese.rs, engine.rs, ffi.rs, klm.rs, plist.rs, user_db.rs, viterbi.rs}`, `EngineRust/src/bin/cooker.rs` (Modified):** Synced `KeyKeyWin v1.0.35` (`BlendedMixed`, `EnableEnglishTranslation`, `@E:`, trailing `candidate_annotations` in `encode_snapshot`, `autobins = false`) and `v1.0.36` (SQLite per-connection `PRAGMA synchronous = NORMAL`, `.epoch` fast-path refresh, 25 ms `busy_timeout`, 512-entry bounded dirty retry queues, `PlistFile::load_failed_on_existing`, `.cin` transient-read resilience, `BlendedMixed` wildcard zero-match `close_candidates()`), while preserving Linux `lib.rs`, `linux_ffi.rs`, `ffi.rs` plist helpers, `engine.rs` `11..=32` font clamp & cursor-follow fallback, and `plist.rs` `remove_key`.
- **`Tools/BuildDatabase.py` & `Databases/KeyKeyLexicon.klm` (Modified):** Synced 27-source builder (Unihan 16.0.0 + OpenCC HK variants) and deterministically recooked `Databases/KeyKeyLexicon.klm` (`47,537,328` bytes, `841,145` unigrams, `20,151` bigrams, `1.0.36-win11-2026`).
- **`Linux/Makefile` (Modified):** Added missing Rust module prerequisites to `$(ENGINE_LIB)`.
- **`Linux/include/keykey_linux.h`, `Linux/src/custom_assoc.c`, `Linux/src/kk_core.c` (Modified):** Added `candidate_annotations` / `candidate_annotation_count` to `KkSnapshot`, strict 1:1 `kk_linux_parse_custom_english` parser/normalizer for `CustomEnglishTranslation.txt`, `BlendedMixed` badge (`混`), and trilingual `BlendedMixed` names.
- **`Linux/src/keykey_ui.c` (Modified):** Added Cairo right-aligned candidate annotation layout and rendering (vertical full `<key> · 倉 / 粵 / 英譯 / EN`; horizontal compact `倉 / 粵 / 譯 / EN`) and excluded `BlendedMixed` from the Floating Bar Gear Menu's Reverse Lookup submenu.
- **`Linux/src/keykey_prefs.c` (Modified):** Added `BlendedMixed` naming in Preferences & `--dump-ux`, General tab `EnableEnglishTranslation` toggle + staged `CustomEnglishTranslation.txt` Import/Reset/status/error, Cangjie/Quick tab `BlendedMixed` GroupBox (`CangjieGeneration` `3`/`5` + synchronized toggle), `com.keykeywin.KeyKey.BlendedMixed.plist` load/save, `LivePrefs` UI-language preservation, inline error clearing on Cancel/reload, and About notices copy.
- **`Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh`, `docs/upstream-parity-plan.md` (Modified):** Added `--parse-english FILE`, `annotations=` CLI output, full `v1.0.35`/`v1.0.36` parity selftests and smoke guards (including Gear Menu reverse-lookup exclusion), and updated Linux parity documentation.

## 3. Why This Is the Most Elegant Path

- Follows upstream `KeyKeyWin`'s canonical one-way sync contract (`docs/CROSS_PLATFORM_SYNC.md`) and matches `KeyKeyMac` (`1823a8d`) 1:1 across FFI wire tails, plist keys, UI copy, and lexicon bytes (`47,537,328` bytes) with zero schema version bumps and zero duplicate SSOT owners.
- Independent `asga-poet` audit (`conversationId: a4356ea9-99d7-49e7-abc4-b09ba8430295`) caught a real Floating Bar Gear Menu Reverse Lookup consumer miss (`ReverseLookup-BlendedMixed`), which was fixed, regression-guarded in `Tools/smoke-linux.sh`, re-verified end-to-end, and approved on re-audit.

## 4. Verification Performed

All checks executed inside `keykey-ubuntu-dev` (`Ubuntu 24.04.5 LTS`, `rustc 1.85.1`, `cargo 1.85.1`) with zero environment overrides:
- **Lexicon recook:** `python3 Tools/BuildDatabase.py --cooker EngineRust/target/release/KeyKeyDbCooker --repo-root /workspace --cache-dir /tmp/keykey-lexicon-cache --output /tmp/keykey-cook.db --klm-output Databases/KeyKeyLexicon.klm` -> exit 0, `47,537,328` bytes (`841,145` unigrams, `20,151` bigrams, `2,004` `@E:` keys, `1.0.36-win11-2026`).
- **Rust unit tests:** `cargo test --manifest-path EngineRust/Cargo.toml --offline` -> exit 0, **`102 passed; 0 failed`**.
- **Native Linux build:** `./Tools/build-linux.sh` -> exit 0, all 5 binaries and 3 `.mo` catalogs built cleanly.
- **Smoke & parity suite:** `./Tools/smoke-linux.sh` -> exit 0, **`SMOKE OK`** (verifying all 12 built-in methods, `BlendedMixed` `tlw`/`dllm`/`but`/`sometimes`/`meeting`+Enter/`CangjieGeneration=5`/wildcard zero-match `visible=0`, `candidate_annotations`, global `EnableEnglishTranslation` across Quick 3 / SmartCantonese / 5-Stroke / HanyuPinyin, `CustomEnglishTranslation.txt` parser & hot-reload, Gear Menu reverse-lookup guard, `xvfb-run` GTK 3 `--prefs-sync-selftest` with zero CSS errors, and `--dump-ux`).
- **Debian package:** `./Packaging/ubuntu/build-deb.sh` -> exit 0, built `dist/keykey_1.0.75_amd64.deb` (`30,296,380` bytes), verified via `dpkg-deb --info`.
- **Visual verification limitation:** Native GTK 3 / Cairo desktop rendering was verified headlessly via `xvfb-run` (`--prefs-sync-selftest`) and automated layout/smoke assertions; interactive Ubuntu desktop visuals were not inspected by the browser tool (*"I cannot verify visually. Please check."*).
- **Enforcement log (`.antigravity/asga-enforcement.log`):** Zero new `ERROR` or `BLOCKED` entries in this mission.

## 5. Deferred Items

None.

## 6. Verdict

VERDICT: APPROVE

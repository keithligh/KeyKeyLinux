# System Impact — Sync `KeyKeyWin` v1.0.35 + v1.0.36

## Surfaces Touched

- **Pure-Rust Linguistic Engine (`EngineRust/`):** Syncs `KeyKeyWin v1.0.35 + v1.0.36` (`BlendedMixed`, `EnableEnglishTranslation`, `@E:` English-to-Cantonese/Traditional lookup, `candidate_annotations` wire tail, SQLite `PRAGMA synchronous = NORMAL` + `.epoch` sidecar fast-path + 25 ms `busy_timeout` + 512-entry bounded dirty queues, plist/`.cin` transient-read protection, wildcard zero-match closure). Preserves Linux `lib.rs`, `linux_ffi.rs`, `linux_text.c`, `macos_ffi.rs`, `build.rs`, `ffi.rs` plist helpers, `engine.rs` font clamp + cursor-follow fallback, and `plist.rs` `remove_key`.
- **Lexicon Build & Artifact (`Tools/BuildDatabase.py`, `Databases/KeyKeyLexicon.klm`):** Upgrades to 27 SHA-256-pinned permissive sources (`Unihan 16.0.0`, `OpenCC HKVariants*`) and recooks `Databases/KeyKeyLexicon.klm` (`1.0.36-win11-2026`) with `2,004` disjoint `@E:` entries inside existing KLM v2 format. (`THIRD_PARTY_NOTICES.md` already contained the 27-source / Unihan 16.0.0 notices and needed no edit.)
- **Linux Core & Wire Layer (`Linux/include/keykey_linux.h`, `Linux/src/kk_core.c`, `Linux/src/custom_assoc.c`, `Linux/Makefile`):** Decodes optional trailing `candidate_annotations`, localizes/badges `BlendedMixed` (`混`), and adds strict `CustomEnglishTranslation.txt` parser/normalizer (`kk_linux_parse_custom_english`).
- **GTK/Cairo Candidate Panel & Gear Menu (`Linux/src/keykey_ui.c`):** Renders muted right-aligned annotations (vertical `<key> · 倉 / 粵 / 英譯 / EN`; horizontal compact `倉 / 粵 / 譯 / EN`) and skips `BlendedMixed` in the Floating Bar Gear Menu's Reverse Lookup submenu so it never writes a non-functional `ReverseLookup-BlendedMixed` filter.
- **GTK Preferences (`Linux/src/keykey_prefs.c`):** Adds `EnableEnglishTranslation` + `CustomEnglishTranslation.txt` staged import/reset in General tab, `BlendedMixed` `CangjieGeneration` (`3`/`5`) + synchronized toggle in Cangjie/Quick tab, `com.keykeywin.KeyKey.BlendedMixed.plist` persistence, `LivePrefs` UI-language preservation, and About notices update.
- **CLI & Smoke Suite (`Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh`, `docs/upstream-parity-plan.md`):** Adds `--parse-english` CLI check, `v1.0.35`/`v1.0.36` parity selftests and smoke assertions, and updates parity docs.

## Consumers Traced

- `Linux/src/ibus_engine.c` & `Linux/src/keykey_pad.c` — consume `KkSnapshot` via `kk_snapshot_decode` and pass snapshots directly to `kk_ui_apply_snapshot`; both automatically receive `candidate_annotations` and `BlendedMixed` (`混` badge / localized name) via `kk_core.c` and `keykey_ui.c` with zero breaking API changes.
- `Linux/src/keykey_setup.c` — opens `KkLinuxSession` and reads lexicon/IM list; unaffected by backward-compatible `KkSnapshot` tail and KLM v2 disjoint `@E:` keys.
- `Packaging/ubuntu/build-deb.sh` — packages all 5 binaries and `Databases/KeyKeyLexicon.klm` directly from `build/` and `Databases/`; no packaging script path changes required.
- `asga.policy.json`, `releases.json`, `AGENTS.md`, `.cursor/rules/asga.mdc`, `README.md` — untouched; all required governance tokens remain intact.

## Cascade Risks

- **Trailing FFI wire field (`candidate_annotations`):** Placed strictly at the tail of `encode_snapshot()` after `candidate_header`, so all existing fields keep identical byte offsets. `kk_snapshot_decode` guards EOF cleanly so older/truncated payloads decode safely with 0 annotations.
- **Existing user profiles:** `EnableEnglishTranslation` defaults to `false` and `com.keykeywin.KeyKey.BlendedMixed.plist` defaults `CangjieGeneration` to `"3"`; `SmartCantonese` (`NewYale`) remains the default IM and Jyutping remains last.
- **Preferences UI-language hot-rebuild:** `LivePrefs` must stash/restore `enable_english_translation` and `blended_cj_gen` (while `custom_english_*` lives on `PrefsApp` just like `custom_assoc_*`), preventing unsaved draft loss when toggling `UiLanguage`.

## Verification Evidence

- **Lexicon recook:** `python3 Tools/BuildDatabase.py --cooker EngineRust/target/release/KeyKeyDbCooker --repo-root /workspace --cache-dir /tmp/keykey-lexicon-cache --output /tmp/keykey-cook.db --klm-output Databases/KeyKeyLexicon.klm` inside `keykey-ubuntu-dev` verified all 27 SHA-256-pinned permissive sources and wrote `Databases/KeyKeyLexicon.klm` (`47,537,328` bytes, `841,145` unigrams, `20,151` bigrams, `2,004` `@E:` keys, version `1.0.36-win11-2026`).
- **Rust unit tests:** `docker compose exec -T ubuntu-dev cargo test --manifest-path EngineRust/Cargo.toml --offline` passed **`102 passed; 0 failed`** (including `test_v1035_blended_mixed_and_global_english_translation`, `test_v1035_coderabbit_hardening_and_unknown_im_preserve`, `test_v1036_sqlite_synchronous_normal_epoch_fast_path_and_dirty_cap`, `test_v1036_existing_unreadable_plist_sets_load_failed_and_recovers`, and `test_find_unigrams_by_prefix_english_namespace`).
- **Native Linux build:** `docker compose exec -T ubuntu-dev ./Tools/build-linux.sh` built all 5 binaries (`keykey-cli`, `keykey-pad`, `keykey-preferences`, `keykey-setup`, `ibus-engine-keykey`) and `zh_HK`/`zh_TW`/`zh_CN` `.mo` catalogs with zero errors and zero new warnings.
- **Smoke & parity suite:** `docker compose exec -T ubuntu-dev ./Tools/smoke-linux.sh` exited 0 (`SMOKE OK`), verifying all 12 built-in methods (including `BlendedMixed` right after `Generic-cj5-hk-cin`, badge `混`, `tlw` -> `苖` `tlw · 倉` + `銅鑼灣` `tlw · 粵`, `dllm` -> `蜤` `dllmi · 倉` + `dllm · 粵`, `but` -> `但係` `but · 英譯`, `sometimes` -> `有時`, `meeting` + Enter -> `meeting`, `CangjieGeneration=5`, `v1.0.36` wildcard zero-match `visible=0`), global `EnableEnglishTranslation` across Quick 3 / SmartCantonese / 5-Stroke / HanyuPinyin, `CustomEnglishTranslation.txt` parser & hot-reload, GTK3 `xvfb-run` `--prefs-sync-selftest` (zero CSS errors), and `--dump-ux`.
- **Debian package:** `docker compose exec -T ubuntu-dev ./Packaging/ubuntu/build-deb.sh` built `dist/keykey_1.0.75_amd64.deb` (`30,388,422` bytes), verified via `dpkg-deb --info`.

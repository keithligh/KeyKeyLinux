# System Impact — Sync `KeyKeyLinux` to Upstream `KeyKeyWin` `v1.1.4` (`SyncKeyKeyWinV114`)

## Surfaces Touched

| Surface | Path(s) | Change |
| :--- | :--- | :--- |
| Shared Rust Core & Lexicon Driver | `EngineRust/src/{cantonese.rs,engine.rs,klm.rs,bin/cooker.rs}`, `EngineRust/Cargo.{toml,lock}`, `Tools/BuildDatabase.py` | One-way sync from `KeyKeyWin@v1.1.4` (`6cf2f3b`), preserving Linux shims |
| GTK 3 Candidate Panel UI | `Linux/src/keykey_ui.c` | Widen all 5 candidate annotation buffers from `96` to `#define KK_CAND_ANN_MAX 160` |
| GTK 3 Preferences App | `Linux/src/keykey_prefs.c` | Bump `KEYKEY_APP_VERSION` to `1.1.4`; add `ShowCantonesePronunciation` & mirrored `AssociatedPhraseSpacePages` checkboxes, `LivePrefs`, persistence, and `--prefs-sync-selftest` |
| CLI & Smoke Verification | `Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh` | Add `v1.1.4` parity and live `weston + ibus-daemon` D-Bus `ProcessKeyEvent` tests |
| Packaging, Release Notes & Manifests | `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/fedora/keykey.spec`, `Packaging/ReleaseNotes.md`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`, `changes/plan-2026-12-31-keykey-114.json`, `receipts/keykey-1.1.4.*.json` | Align all active version metadata, credits, and hash-bound receipts to `1.1.4` |
| Storefront & Tracking Docs | `docs/assets/badge-release.svg`, `README.md`, `README.en.md`, `docs/upstream-parity-plan.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/governance/DEFERRED.md` | Reflect `v1.1.4` features, test counts, and download links |

## Consumers Traced

1. **C FFI & Snapshot Decoder (`EngineRust/src/ffi.rs`, `Linux/src/kk_core.c`):** Zero FFI or wire-format delta in `KeyKeyWin@v1.1.4`; `kk_snapshot_decode()` already decodes arbitrary-length `candidate_annotations`, and `kk_linux_handle_key_ex()` already forwards bare `Space` to `kk_session_handle_key()` when `CandidateState::Associated` is open (`composing == 1`).
2. **IBus Engine & Typing Pad (`Linux/src/ibus_engine.c`, `Linux/src/keykey_pad.c`):** Both call `apply_snapshot()` whenever `snap.handled || snap.state_changed` and return `snap.handled ? TRUE : FALSE`, automatically cycling multi-page Associated popups (`TRUE`) and dismissing + passing `Space` through on single-page or disabled popups (`FALSE`).
3. **Candidate Panel Layout & Drawing (`Linux/src/keykey_ui.c`):** `kk_ui_format_candidate_annotation()` preserves `" · "`-free Jyutping + tone strings verbatim in both horizontal and vertical layouts while compacting `"hong · 英譯"` -> `"譯"` and `"rrrd (+木) · 倉"` -> `"+木·倉"` in horizontal mode. Widening `cand_ann` to `KK_CAND_ANN_MAX` (`160`) prevents truncation on long phrases.
4. **CI Version Gate & Packaging Scripts (`.github/workflows/ci-release.yml`, `Packaging/ubuntu/build-deb.sh`, `Packaging/fedora/build-rpm.sh`, `Tools/asga-deb-gate.sh`):** All 5 version owners (`keykey_prefs.c`, `debian/control`, `keykey.xml.in`, `EngineRust/Cargo.toml`, `keykey.spec`) remain synchronized at `1.1.4` (`<=` upstream `KeyKeyWin` `v1.1.4`).

## Cascade Risks

- **Linux shim loss during upstream sync:** Mitigated by applying the clean `v1.1.3..v1.1.4` patch in Linux bash and verifying `sz.clamp(11, 32)`, `ShouldKeyboardFollowCursor`, `#[cfg(windows)]` guards, and `Cargo.toml` description remain intact.
- **Unsaved checkbox loss on live UI language switch:** Mitigated by wiring both `assoc_space_pages` and `canto_show_pron` through `LivePrefs` (`stash_live_prefs` / `restore_live_prefs`) and asserting in `--prefs-sync-selftest`.
- **Destructive clearing of `AssociatedPhraseSpacePages` when master `assoc` is toggled off:** Mitigated by gating only widget sensitivity in `refresh_assoc_controls()` and persisting `app->assoc_space_pages` directly in `save_all()`.

## Verification Evidence

- Rust unit suite (`cargo test --manifest-path EngineRust/Cargo.toml --lib`)
- Ubuntu 24.04 `.deb` & Fedora 41 `.rpm` full build + install + `./Tools/smoke-linux.sh` (`SMOKE OK`) + unified `SHA256SUMS.txt`
- Live desktop GUI screenshot verified via `browser` subagent + `BROWSER_HOST_FACTS`
- Independent read-only `asga-poet` audit

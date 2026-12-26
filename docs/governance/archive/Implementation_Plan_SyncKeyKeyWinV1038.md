# Implementation Plan — Sync KeyKeyLinux to Upstream KeyKeyWin v1.0.38 (1.0.77 Local Stage)

## 1. Verbatim Request & Scope Check

> Sync this downstream KeyKey repository up to the latest release tag on upstream `https://github.com/keithligh/KeyKeyWin` using upstream `docs/CROSS_PLATFORM_SYNC.md` as the Single Source of Truth.
>
> 1. Detect Platform & Sync Baseline
> - Detect which downstream repository this is (`MacOS/` Swift + InputMethodKit vs. `Linux/` C + IBus/GTK).
> - Fetch `https://github.com/keithligh/KeyKeyWin` tags without polluting local `refs/tags/*`, resolve the latest upstream `v*` release tag, and inspect local `git log` to find the last synced `KeyKeyWin` tag (`vX.Y.Z`).
> - Read every missed version entry (`vX.Y.(Z+1)` .. latest `v*`) in upstream `docs/CROSS_PLATFORM_SYNC.md`.
>
> 2. Sync Shared Core Without Breaking Platform Shims
> - Sync `EngineRust/`, `DataTables/`, and `Tools/BuildDatabase.py` from the target `KeyKeyWin` tag (`KeyKeyMac` may run `./Tools/sync-from-keykeywin.sh`, or sync via staged `git archive`).
> - Strictly preserve this repository's OS-specific Rust FFI shim and `#[cfg]` guards (`EngineRust/src/macos_ffi.rs` on macOS; `EngineRust/src/linux_ffi.rs` on Linux; `#[cfg(windows)]` on Win32-only sharing-violation tests in `klm.rs`).
> - Reconcile `include/keykey_engine_ffi.h` so every `extern "C" fn` in `EngineRust/src/ffi.rs` is declared.
> - Check `THIRD_PARTY_NOTICES.md` for upstream dataset/license additions while keeping this platform's product header intact.
> - Recook `Databases/KeyKeyLexicon.klm` ONLY if at least one missed entry in `docs/CROSS_PLATFORM_SYNC.md` specifies `Recook KeyKeyLexicon.klm: YES`; if all missed entries say `NO`, keep the existing `.klm` untouched.
>
> 3. Apply Contract & Native Frontend Parity (Bullet 4 & Bullet 5)
> - Translate every shared FFI, `.plist`, SQLite, IME behavior, Candidate UI, Preferences UI, and localization item in `docs/CROSS_PLATFORM_SYNC.md` to this platform's native frontend:
>   - On `KeyKeyMac`: `MacOS/IME/`, `MacOS/Preferences/`, `MacOS/Shared/`, and `MacOS/Tests/KeyKeyMacTests.swift` (aligning version to upstream `KeyKeyWin`).
>   - On `KeyKeyLinux`: `Linux/src/{ibus_engine.c, kk_core.c, keykey_ui.c, keykey_prefs.c, keykey_pad.c}`, `Linux/include/`, `Linux/po/`, and `docs/upstream-parity-plan.md` (pre-bumping `KeyKeyLinux`'s own release version series once rather than overwriting it with `KeyKeyWin`'s version number).
> - Preserve KeyKey product invariants: `SmartCantonese` (`NewYale`) remains default, `Jyutping` stays last, and no foreign governance files or `Co-Authored-By` trailers are added.
>
> 4. Verify & Stage Locally First
> - Run `cargo test --manifest-path EngineRust/Cargo.toml --lib` plus the full native platform test, smoke, and local package staging suite (`./Tools/build-macos.sh --package` on macOS; `./Tools/build-linux.sh`, `./Tools/smoke-linux.sh`, and `./Tools/asga-deb-gate.sh` on Linux), adding regression tests for the newly synced upstream behaviors.
> - Commit verified work locally on `main` and stop for local user testing before `git tag` or `git push`.

- **Scope Check:** Exact 1:1 execution of all 4 items for `KeyKeyLinux`, syncing missed upstream `KeyKeyWin` `v1.0.38` (`v1.0.37` already synced at `91c623f`), pre-bumping `KeyKeyLinux` once (`1.0.76` -> `1.0.77`), committing locally on `main` only (no `git tag`, no `git push`).

## 2. Objective & Forensic Link

- **Objective:** Achieve full `KeyKeyWin` `v1.0.38` core + Linux C/IBus/GTK parity, verify Rust unit tests + Ubuntu `.deb` build + smoke/Wayland tests + `Tools/asga-deb-gate.sh` status + `1.0.77` hash-bound receipts, and commit locally on `main` for user testing.
- **Forensic RCA:** [`Reasoning_Artifact_SyncKeyKeyWinV1038.md`](Reasoning_Artifact_SyncKeyKeyWinV1038.md).

## 3. SSOT Map

- **Product Truth:** Upstream `KeyKeyWin` `v1.0.38` (`d3585e40360c02638fc542a67825baf3d4467f0b`) `docs/CROSS_PLATFORM_SYNC.md`; `asga.policy.json` for Ubuntu `.deb` gates.
- **Plan:** `docs/governance/Implementation_Plan_SyncKeyKeyWinV1038.md` + `docs/governance/System_Impact_SyncKeyKeyWinV1038.md`.
- **Owners:**
  - Shared Rust core & DB builder: `EngineRust/src/{engine.rs, ffi.rs, klm.rs, bin/cooker.rs}`, `Tools/BuildDatabase.py`.
  - C FFI contract: `include/keykey_engine_ffi.h`.
  - Linux frontend & UI: `Linux/include/keykey_ui.h`, `Linux/src/{kk_core.c, ibus_engine.c, keykey_pad.c, keykey_ui.c, keykey_prefs.c, keykey_cli.c}`.
  - Tests, docs & local `1.0.77` staging: `Tools/smoke-linux.sh`, `Tools/asga-deb-gate.sh`, `docs/upstream-parity-plan.md`, `README.md`, `README.en.md`, `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/ubuntu/build-deb.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-26-keykey-1077.json`, `receipts/keykey-1.0.77.{benchmark,assurance}.json`, `CHANGELOG.md`, `RUN_NOTES.md`.
- **Mirrors:** `README.en.md` mirrors `README.md`; `include/keykey_engine_ffi.h` mirrors `EngineRust/src/ffi.rs` exports.
- **Retirement:** Historical `1.0.76` plan/receipt files remain archived as prior release records while active local-stage pointers advance to `1.0.77` (`await_human_release_approval`).

## 4. Planned Changes per File

- `Create` `docs/governance/{Reasoning_Artifact,Implementation_Plan,System_Impact,Walkthrough_Artifact}_SyncKeyKeyWinV1038.md`
- `Modify` `EngineRust/src/{engine.rs, ffi.rs, klm.rs, bin/cooker.rs}`, `Tools/BuildDatabase.py` — apply `KeyKeyWin v1.0.37..v1.0.38` diff cleanly.
- `Modify` `include/keykey_engine_ffi.h` — declare `kk_session_note_passthrough_key`.
- `Modify` `Linux/src/{kk_core.c, ibus_engine.c, keykey_pad.c}` — wire `kk_session_note_passthrough_key` across all short-circuit, focus-out, click, reset, clear, and secure-field paths.
- `Modify` `Linux/include/keykey_ui.h`, `Linux/src/keykey_ui.c` — expose & upgrade `kk_ui_format_candidate_annotation` (`+<rad>·倉`, `譯·粵` / `译·粤`).
- `Modify` `Linux/src/keykey_prefs.c` — bump `KEYKEY_APP_VERSION` to `1.0.77`, update `app->blended_cj_gen` dual-code CJ3+CJ5 labels, and add `kk_ui_format_candidate_annotation` assertions in `run_prefs_sync_selftest`.
- `Modify` `Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh` — add `v1.0.38` regression tests (`igp`/`iogp`, `dlwv`/`dllv`, `grmb`, `tklau315@gmail.com`, `www.gov.hk`, `12:30`/`3.14`, `3 . -> 。`, shifted `:` + focus-out reset, `zero`).
- `Modify` `docs/upstream-parity-plan.md`, `README.md`, `README.en.md`, `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/ubuntu/build-deb.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/governance/DEFERRED.md`.
- `Create` `changes/plan-2026-12-26-keykey-1077.json`, `receipts/keykey-1.0.77.{benchmark,assurance}.json`.

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Justification:** Applying the exact 5-file upstream `v1.0.37..v1.0.38` diff keeps shared core clean without touching `DataTables/`, `THIRD_PARTY_NOTICES.md`, or `Databases/KeyKeyLexicon.klm`. Wiring `kk_session_note_passthrough_key` into `kk_core.c`'s short-circuit exits prevents subtle Linux-only digit-context leaks on idle `Space`/navigation keys.
- **Risks & Mitigations:**
  1. Dropping Linux `engine.rs` adaptations (`sz.clamp(11, 32)`, `ShouldKeyboardFollowCursor`), `ffi.rs` plist helpers, or `klm.rs` `#[cfg(windows)]` -> verify explicitly right after `git apply`.
  2. Breaking `Linux/po/*.po` `gettext` smoke check -> preserve existing `keykey.xml.in` description and `.po` catalogs untouched.
  3. Rollback: `git reset --hard 91c623f` (local only; nothing pushed or tagged).

## 6. Verification Plan

1. Verify `CRLF_COUNT=0` (pure LF) across all modified/created files and verify `git tag -l` remains `v1.0.75`, `v1.0.76`.
2. Run `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` inside `ubuntu-dev`.
3. Run `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `apt-get install -y /workspace/dist/keykey_1.0.77_amd64.deb`, `dpkg -s keykey`, `./Tools/smoke-linux.sh` (plus subshell capture), and `./Tools/asga-deb-gate.sh || true` (reporting exact output transparently).
4. Bind `receipts/keykey-1.0.77.{benchmark,assurance}.json` to exact `dist/keykey_1.0.77_amd64.deb` bytes & SHA-256.
5. **Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.**

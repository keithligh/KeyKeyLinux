# Reasoning Artifact — Sync KeyKeyWin v1.0.37 Shared Core & Storefront Polish (v1.0.76)

**Date:** 2026-12-26
**Repeat-Key:** problem=upstream-keykeywin-v1037-enginerust-parity-and-public-storefront-gaps · method=3way-git-apply-win-v1036-v1037-shared-rust-plus-readme-github-metadata-and-v1076-release
**Own-part:** Prior commit `af44ef6` synced `KeyKeyWin` `v1.0.36` and `v1.0.75` launched publicly at `779f44c` while intentionally deferring 5 shared `EngineRust/` findings until upstream `KeyKeyWin` landed `v1.0.37` · ruled out as local defect — upstream `v1.0.37` landed on `2026-12-26` at `16a74cd` (tag object `851515d85b4d5fe074996c590bd5ab8694fd0d94`).

## 0. Failure-Count & Repeat Gate

- Checked `docs/governance/LEARNINGS.md`: not present in this repository.
- Checked active `docs/governance/Reasoning_Artifact_*.md`: only `Reasoning_Artifact_WaylandFocusAndLaunch.md` (paired with `Walkthrough_Artifact_WaylandFocusAndLaunch.md` `VERDICT: APPROVE` at `779f44c`). Zero prior failed RCAs exist on this surface.
- Checked `docs/governance/DEFERRED.md`: one open row targeting `Tools/asga-deb-gate.sh` (unbundled external `ASGA_ROOT` Python package).

## 1. The Symptom

1. **Shared `EngineRust/` parity lag behind `KeyKeyWin` `v1.0.37`:**
   - Generic `.cin` tables had inconsistent English translation gating (`EnableEnglishTranslation`), Quick Backspace edge cases, 5-Stroke `'o'` wildcard hijacking English words like `"go"` when English translation is active, unnecessary SQLite writes on unchanged records, and missing external SQLite stamp guards.
   - `EngineRust/src/klm.rs`, `EngineRust/src/bin/cooker.rs`, and `Tools/BuildDatabase.py` each have a 1-line upstream `v1.0.37` synchronization fix.
2. **Public GitHub storefront & documentation gaps after launching `v1.0.75`:**
   - `https://github.com/keithligh/KeyKeyLinux` currently has empty `description`, empty `homepage`, and empty `topics` (`[]`), limiting discoverability for Ubuntu desktop users.
   - `README.md` and `README.en.md` still reference `keykey_1.0.75_amd64.deb` without a direct `/releases/latest` link, omit `arm64` `.deb` support, omit `混合輸入（倉頡＋粵語＋英譯）` (`BlendedMixed`) and offline English translation in the overview and try-it table, and omit cross-links to `KeyKeyWin`, `KeyKeyMac`, and `NewYale`.
   - `Tools/smoke-linux.sh` does not yet exercise the `v1.0.37` Stroke5 `'o'` English-vs-wildcard behavior or Generic `.cin` English translation gating (`Generic-simplex-cin` `"but"` -> `"但係"`).

## 2. The Root Cause

- `KeyKeyWin` is the upstream development-first SSOT for shared `EngineRust/` logic and `Tools/BuildDatabase.py`. During the `v1.0.75` release-hardening mission, `KeyKeyLinux` synced `v1.0.36` (`af44ef6`) and waited for upstream `v1.0.37` rather than diverging locally in `EngineRust/`.
- Upstream `KeyKeyWin` subsequently tagged `v1.0.37` (`832a262`, `4d17aa7`, `16a74cd`), touching 5 shared files (`+772/-53`) with zero `KeyKeyLexicon.klm` schema change (`Recook KeyKeyLexicon.klm: NO`) and zero FFI/plist/SQLite contract break.
- The GitHub repository was switched from private to public during the `v1.0.75` launch without populating GitHub repository metadata or updating `README.md`/`README.en.md` for `BlendedMixed`, `arm64`, and direct release downloads.

## 3. The Evidence

- Upstream `KeyKeyWin` commit log `accc83758aee60bacdef7fd479520a4e266f9681..851515d85b4d5fe074996c590bd5ab8694fd0d94` on shared files:
  - `832a262` `fix(v1.0.37): align generic .cin English gating, skip dead SQLite writes, and cache CandidateWindow DirectWrite metrics`
  - `4d17aa7` `tsf,engine: fail-open unconfirmed InputScope, fix Quick Backspace, Stroke5 EN 'o', and SQLite external stamp guard (v1.0.37)`
  - `16a74cd` `tsf,tests: probe InputScope via OnEndEdit ecReadOnly and cover default/UIOJKL Stroke5 wildcards (v1.0.37)`
- Diff stat on shared files:
  - `EngineRust/src/engine.rs` (`+608/-34`), `EngineRust/src/user_db.rs` (`+161/-16`), `EngineRust/src/klm.rs` (`+1/-1`), `EngineRust/src/bin/cooker.rs` (`+1/-1`), `Tools/BuildDatabase.py` (`+1/-1`).
- Read-only `git apply --check --verbose` inside `ubuntu-dev` exited `0` with zero conflicts across all 5 shared files while preserving Linux's two `EngineRust/src/engine.rs` adaptations (`sz.clamp(11, 32)` and `ShouldKeyboardFollowCursor` legacy fallback).
- GitHub API audit confirmed `keithligh/KeyKeyLinux` has `description=""`, `homepage=""`, `topics=[]`, `visibility="public"`.

## 4. The Resolution

1. Apply the exact `KeyKeyWin` `v1.0.36..v1.0.37` shared diff cleanly via `git apply` inside `ubuntu-dev` across the 5 shared files, verifying both Linux `engine.rs` adaptations and all Linux-specific `EngineRust/` files (`lib.rs`, `linux_ffi.rs`, `linux_text.c`, `macos_ffi.rs`, `build.rs`, `Cargo.toml`, `Cargo.lock`) remain intact.
2. Add end-to-end `v1.0.37` regression assertions to `Tools/smoke-linux.sh` covering `Generic-stroke5-cin` `"go"` vs `"ho"` and `Generic-simplex-cin` `"but"` under `EnableEnglishTranslation=true`.
3. Polish `README.md` (preserving `asga.policy.json` required tokens `keykey_1.0.76_amd64.deb`, `浮動狀態列`, `九個分頁`) and `README.en.md`, and populate GitHub `description`, `homepage`, and `topics`.
4. Bump the package/UI/manifest/receipt version atomically from `1.0.75` to `1.0.76`, run `cargo test --offline`, `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `.deb` install, and `./Tools/smoke-linux.sh`, verify via `asga-poet`, push `main` + tag `v1.0.76`, and verify the live GitHub Release `v1.0.76` (`amd64` + `arm64` + `SHA256SUMS.txt`) and live unauthenticated download/checksum path.

## 5. Knowledge Preservation

- Existing platform invariants (`PowerShell 5.1` CRLF/BOM pipe hazard -> run `git diff | git apply` inside `ubuntu-dev`; preserve Linux's 2 `engine.rs` adaptations and Linux-only `EngineRust/` files; keep `README.md` aligned with `asga.policy.json` `required_doc_tokens`) are directly enforced by `Tools/smoke-linux.sh`, `asga.policy.json`, and `.github/workflows/ci-release.yml`. No separate `docs/SYSTEM_KNOWLEDGE.md` entry is needed.

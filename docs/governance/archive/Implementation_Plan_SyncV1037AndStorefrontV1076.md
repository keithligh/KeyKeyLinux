# Implementation Plan — Sync KeyKeyWin v1.0.37, Storefront Polish & Ship v1.0.76

## 1. Verbatim Request & Scope Check

- **Verbatim Human Architect request (preceded by `"what is next"` and our proposed `v1.0.76` scope):**
  > `go`
- **Explicitly authorized scope:** Sync upstream `KeyKeyWin` `v1.0.37` shared `EngineRust/` + `Tools/BuildDatabase.py` with Rust unit tests and Linux smoke checks; polish `README.md` and `README.en.md` plus `keithligh/KeyKeyLinux` GitHub `description`, `homepage`, and `topics`; bump version and protected release manifests (`releases.json`, `releases/keykey-deb.json`, `asga.policy.json`), `CHANGELOG.md`, `RUN_NOTES.md`, `changes/plan-2026-12-26-keykey-1076.json`, `Tools/asga-deb-gate.sh`, and `receipts/keykey-1.0.76.{benchmark,assurance}.json` to `1.0.76`; publish GitHub Release `v1.0.76` (`amd64` + `arm64` + `SHA256SUMS.txt`) and verify the live hosted release and checksum/updater path.
- **Decisions API trace:** `next_mission_in_keykeylinux = sync_win_v1037_and_polish_storefront` (`p=0.88`, `c=0.88`, `id=gen_01MAS5CD00K71QQ6K0ZECP33Q9`, `google/gemini-decision-2`, `zdr=confirmed`); `include_v1076_version_bump = undecided` (`p=0.69`), explicitly resolved and authorized by Human Architect `"go"`.

## 2. Objective & Forensic Link

- **Objective:** Bring `KeyKeyLinux` to full `KeyKeyWin` `v1.0.37` shared-engine parity, upgrade the public GitHub storefront (`README.md`, `README.en.md`, repo metadata), and release verified Ubuntu `1.0.76` `.deb` packages (`amd64` + `arm64` + `SHA256SUMS.txt`).
- **Forensic RCA:** [`Reasoning_Artifact_SyncV1037AndStorefrontV1076.md`](Reasoning_Artifact_SyncV1037AndStorefrontV1076.md).

## 3. SSOT Map

- **Product Truth:** Upstream `KeyKeyWin` `v1.0.37` (`851515d85b4d5fe074996c590bd5ab8694fd0d94`) for shared Rust core + `Tools/BuildDatabase.py`; `asga.policy.json` for Ubuntu `.deb` release gates; Human Architect `"go"` authorization for `v1.0.76` release.
- **Plan:** `docs/governance/Implementation_Plan_SyncV1037AndStorefrontV1076.md` + `docs/governance/System_Impact_SyncV1037AndStorefrontV1076.md`.
- **Owners:**
  - Shared Rust engine & database builder: `EngineRust/src/engine.rs`, `EngineRust/src/user_db.rs`, `EngineRust/src/klm.rs`, `EngineRust/src/bin/cooker.rs`, `Tools/BuildDatabase.py`.
  - Version & packaging metadata: `Linux/src/keykey_prefs.c` (`KEYKEY_APP_VERSION`), `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/ubuntu/build-deb.sh`.
  - Release governance & receipts: `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-26-keykey-1076.json`, `receipts/keykey-1.0.76.{benchmark,assurance}.json`, `Tools/asga-deb-gate.sh`, `CHANGELOG.md`, `RUN_NOTES.md`.
  - Public storefront & verification: `README.md`, `README.en.md`, `docs/upstream-parity-plan.md`, `Tools/smoke-linux.sh`, and remote GitHub repo metadata (`keithligh/KeyKeyLinux`).
- **Mirrors:** `README.en.md` mirrors `README.md`; GitHub Release `v1.0.76` (`amd64` + `arm64` + `SHA256SUMS.txt`) mirrors the tagged repo build.
- **Retirement:** `changes/plan-2026-12-24-keykey-1075.json` and `receipts/keykey-1.0.75.{benchmark,assurance}.json` are retained as historical `v1.0.75` records while active release pointers (`releases.json`, `releases/keykey-deb.json`, `asga.policy.json`, `Tools/asga-deb-gate.sh`) advance to `1.0.76`.

## 4. Planned Changes per File

- `Create` `docs/governance/Reasoning_Artifact_SyncV1037AndStorefrontV1076.md`
- `Create` `docs/governance/Implementation_Plan_SyncV1037AndStorefrontV1076.md`
- `Create` `docs/governance/System_Impact_SyncV1037AndStorefrontV1076.md`
- `Modify` `EngineRust/src/engine.rs` — apply `KeyKeyWin v1.0.36..v1.0.37` diff while preserving `sz.clamp(11, 32)` and `ShouldKeyboardFollowCursor`.
- `Modify` `EngineRust/src/user_db.rs` — apply `KeyKeyWin v1.0.36..v1.0.37` diff (skip dead SQLite writes + external SQLite stamp guard + unit tests).
- `Modify` `EngineRust/src/klm.rs` — apply `KeyKeyWin v1.0.36..v1.0.37` 1-line diff.
- `Modify` `EngineRust/src/bin/cooker.rs` — apply `KeyKeyWin v1.0.36..v1.0.37` 1-line diff.
- `Modify` `Tools/BuildDatabase.py` — apply `KeyKeyWin v1.0.36..v1.0.37` 1-line diff.
- `Modify` `Tools/smoke-linux.sh` — add isolated `EnableEnglishTranslation=true` checks for `Generic-stroke5-cin` (`"go"` -> `@E:`, `"ho"` -> stroke wildcard) and `Generic-simplex-cin` (`"but"` -> `"但係"`).
- `Modify` `README.md` & `README.en.md` — add `/releases/latest` direct download link, `arm64` `.deb` support, `BlendedMixed` + offline English translation overview & try-it examples (`tlw`, `but`, `meeting`+Enter), cross-links (`KeyKeyWin`, `KeyKeyMac`, `NewYale`), and `1.0.76` filenames (preserving `asga.policy.json` required tokens).
- `Modify` `Linux/src/keykey_prefs.c`, `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/ubuntu/build-deb.sh`, `docs/upstream-parity-plan.md`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`, `CHANGELOG.md`, `RUN_NOTES.md` — atomic `1.0.75` -> `1.0.76` bump.
- `Create` `changes/plan-2026-12-26-keykey-1076.json` — prospective plan matching `asga.policy.json`.
- `Create` `receipts/keykey-1.0.76.benchmark.json` & `receipts/keykey-1.0.76.assurance.json` — hash-bound to built `dist/keykey_1.0.76_amd64.deb`.
- `Create` `docs/governance/Walkthrough_Artifact_SyncV1037AndStorefrontV1076.md` — after `asga-poet` audit.
- Remote GitHub metadata update (`PATCH /repos/keithligh/KeyKeyLinux`, `PUT /repos/keithligh/KeyKeyLinux/topics`) and push `main` + tag `v1.0.76`.

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Justification:** Pure 3-way `git apply` of the upstream `v1.0.36..v1.0.37` shared diff avoids manual transcription mistakes, keeps Linux-only Rust/C glue completely untouched, and leaves `Databases/KeyKeyLexicon.klm` untouched (no schema change).
- **Risks & Mitigations:**
  1. Accidentally dropping Linux's two `engine.rs` adaptations -> explicitly grep/verify `sz.clamp(11, 32)` and `ShouldKeyboardFollowCursor` immediately after `git apply`.
  2. CI version-consistency check failure -> verify all 4 runtime/packaging files (`keykey_prefs.c`, `keykey.xml.in`, `debian/control`, `build-deb.sh`) plus tag `v1.0.76` match identically.
  3. `asga.policy.json` `required_doc_tokens` mismatch -> keep `"keykey_1.0.76_amd64.deb"`, `"浮動狀態列"`, and `"九個分頁"` verbatim in `README.md`.
  4. Rollback: local `git reset --hard 779f44c` prior to push; after push, revert commit and delete/supersede tag if CI ever fails.

## 6. Verification Plan

1. Pure LF check across all created/modified files (`hasCR=False`).
2. `cargo test --manifest-path EngineRust/Cargo.toml --offline` inside `ubuntu-dev` (all Rust unit tests pass, including new `v1.0.37` tests).
3. `./Tools/build-linux.sh` (zero errors, zero new warnings) and `./Packaging/ubuntu/build-deb.sh` (`dist/keykey_1.0.76_amd64.deb` + `dist/SHA256SUMS.txt`).
4. `apt-get install -y /workspace/dist/keykey_1.0.76_amd64.deb` + `dpkg -s keykey` (`Version: 1.0.76`).
5. `./Tools/smoke-linux.sh` (`SMOKE OK`, including new `v1.0.37` Stroke5 & Generic `.cin` English tests and Wayland + IBus e2e check) + subshell capture check.
6. Verify receipt SHA-256 bindings (`receipts/keykey-1.0.76.{benchmark,assurance}.json`) against `dist/keykey_1.0.76_amd64.deb`.
7. Live GitHub Actions `CI & Ubuntu Release` for `v1.0.76` (`build-amd64`, `build-arm64`, `publish-release` all green) and live unauthenticated `curl` + `sha256sum -c` verification against hosted `v1.0.76` assets.
8. **Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.**

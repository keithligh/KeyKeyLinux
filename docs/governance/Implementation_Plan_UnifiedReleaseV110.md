# Implementation Plan — Unified Cross-Platform Milestone Release `v1.1.0` (`KeyKeyLinux`)

## 1. Verbatim Human Architect Request & Scope Check

> **Verbatim Requests:**
> - `I have all 3 versions ready to commit. I want to sync the versions so I propose bumping up to ver 1.1`
> - `no. don't mess with mac. let mac staay in the mac. we need a real mac for testing you can't install macos on docker. do you unserstand?`
> - `go` *(approving: bump, build, test, and stage `KeyKeyWin 1.1.0` and `KeyKeyLinux 1.1.0` locally on `main` on this PC, leaving `KeyKeyMac` untouched on the real Mac, zero `git push`)*

- **Scope Size:** Re-target the unpushed `KeyKeyLinux` `1.0.78` staging round (`a95c294` + `4fb1b85`) to unified 3-part SemVer `1.1.0`, rebuild and verify `dist/keykey_1.1.0_amd64.deb` inside `keykey-ubuntu-dev` (`cargo test`, `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `.deb` install, `./Tools/smoke-linux.sh`, `sha256sum -c`), refresh hash-bound `receipts/keykey-1.1.0.{benchmark,assurance}.json`, and commit locally on `main` (zero `git push`).

## 2. Objective & Forensic Link

- **Objective:** Align `KeyKeyLinux` with `KeyKeyWin 1.1.0` and `KeyKeyMac 1.1.0` (`dpkg --compare-versions 1.1.0 gt 1.0.77` upgrades cleanly without an epoch) while preserving LF line endings (`CRLF_COUNT=0`) and all verified IBus/ReverseLookup functionality from `4fb1b85`.
- **Forensic Link:** New milestone version alignment — no Forensic RCA required.

## 3. SSOT Map

- **Product Truth:** User approval for unified 3-part `1.1.0` milestone release (`asga_decisions` `id=gen_01MAWZ5F2PTC5VN7SXR71CHKMB`).
- **Plan:** `docs/governance/Implementation_Plan_UnifiedReleaseV110.md` + `docs/governance/System_Impact_UnifiedReleaseV110.md`.
- **Owners:** `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock`, `EngineRust/src/bin/cooker.rs`, `EngineRust/src/klm.rs`, `Tools/BuildDatabase.py`, `Packaging/ubuntu/debian/control`, `Packaging/ubuntu/build-deb.sh`, `Linux/data/keykey.xml.in`, `Linux/src/keykey_prefs.c`, `Tools/asga-deb-gate.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-28-keykey-110.json`.
- **Mirrors:** `README.md`, `README.en.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `receipts/keykey-1.1.0.{benchmark,assurance}.json`.
- **Retirement:** Replace unshipped `changes/plan-2026-12-28-keykey-1078.json` and `receipts/keykey-1.0.78.{benchmark,assurance}.json` with their `1.1.0` counterparts.

## 4. Planned Changes per File

- **Modify:** `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock`, `EngineRust/src/bin/cooker.rs`, `EngineRust/src/klm.rs`, `Tools/BuildDatabase.py`
- **Modify:** `Packaging/ubuntu/debian/control`, `Packaging/ubuntu/build-deb.sh`, `Linux/data/keykey.xml.in`, `Linux/src/keykey_prefs.c`
- **Modify:** `Tools/asga-deb-gate.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`
- **Modify:** `README.md`, `README.en.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`
- **Rename/Modify:** `changes/plan-2026-12-28-keykey-1078.json` -> `changes/plan-2026-12-28-keykey-110.json`
- **Delete/Create:** Remove `receipts/keykey-1.0.78.{benchmark,assurance}.json`; create hash-bound `receipts/keykey-1.1.0.{benchmark,assurance}.json`

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Justification:** Pure version-alignment update preserving the exact verified `4fb1b85` GNOME Shell 46 IBus + `ReverseLookup-*` implementation.
- **Risks & Rollback:** Risk of CRLF injection from Windows edits is prevented by explicit `CRLF_COUNT=0` verification before build/commit. Rollback is `git checkout -- .` before commit or `git reset --soft HEAD~1`.

## 6. Verification Plan

1. Verify `CRLF_COUNT=0` across all modified files in `D:\Projects\Antigravity\KeyKeyLinux`.
2. Inside `keykey-ubuntu-dev`: `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline`, `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`.
3. Install `dist/keykey_1.1.0_amd64.deb`, verify `dpkg -s keykey` reports `Version: 1.1.0`, run `./Tools/smoke-linux.sh` (`SMOKE OK`), and verify `(cd dist && sha256sum -c SHA256SUMS.txt)`.
4. Write hash-bound `receipts/keykey-1.1.0.{benchmark,assurance}.json` matching the staged `.deb` SHA-256 and byte length.
5. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.

# Walkthrough Artifact — Unified Cross-Platform Milestone Release `v1.1.0` (`KeyKeyLinux`)

## 1. Mission & Scope
- **Verbatim Human Architect Requests:**
  - `I have all 3 versions ready to commit. I want to sync the versions so I propose bumping up to ver 1.1`
  - `no. don't mess with mac. let mac staay in the mac. we need a real mac for testing you can't install macos on docker. do you unserstand?`
  - `go`
- **Plan & Impact:** `docs/governance/Implementation_Plan_UnifiedReleaseV110.md`, `docs/governance/System_Impact_UnifiedReleaseV110.md`
- **In Scope:** Align the unpushed `KeyKeyLinux` `1.0.78` staging round (`a95c294` + `4fb1b85`) onto unified 3-part SemVer `1.1.0`, rebuild and verify `dist/keykey_1.1.0_amd64.deb` inside `keykey-ubuntu-dev` (`CRLF_COUNT=0`), refresh hash-bound `receipts/keykey-1.1.0.{benchmark,assurance}.json`, update `docs/governance/DEFERRED.md` for `1.1.0`, and commit locally on `main`.
- **Exclusions:** `KeyKeyMac` completely untouched; zero `git push` or GitHub Release publication until explicit user approval.

## 2. What Changed
- **Engine & Cooker Metadata:** Updated `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock`, `EngineRust/src/bin/cooker.rs`, `EngineRust/src/klm.rs`, and `Tools/BuildDatabase.py` to `1.1.0` (`1.1.0-win11-2026` / `1.1.0-win11`).
- **Ubuntu Packaging & Frontend Metadata:** Updated `Packaging/ubuntu/debian/control`, `Packaging/ubuntu/build-deb.sh`, `Linux/data/keykey.xml.in`, and `Linux/src/keykey_prefs.c` (`KEYKEY_APP_VERSION "1.1.0"`).
- **Policy, Manifests, Receipts & Docs:** Updated `Tools/asga-deb-gate.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `CHANGELOG.md`, `RUN_NOTES.md`, `README.md`, `README.en.md`, `docs/upstream-parity-plan.md`, and `docs/governance/DEFERRED.md`; renamed `changes/plan-2026-12-28-keykey-1078.json` -> `changes/plan-2026-12-28-keykey-110.json`; replaced unshipped `receipts/keykey-1.0.78.{benchmark,assurance}.json` with hash-bound `receipts/keykey-1.1.0.{benchmark,assurance}.json`.

## 3. Why This Is the Most Elegant Path
- Debian `dpkg --compare-versions 1.1.0 gt 1.0.77` upgrades existing installs monotonically with zero epoch while keeping all verified `4fb1b85` GNOME Shell 46 `IBusPropList` + `ReverseLookup-*` SSOT behavior intact.
- Independently audited by isolated read-only `asga-poet` subagent (`65793309-0c4f-4688-bd23-122f68097c81`), which verified `DEFERRED.md` and post-edit `exit 0` Docker smoke checks and returned `VERDICT: APPROVE`.

## 4. Verification Performed
- `KeyKeyLinux_CRLF_COUNT=0` across all modified and newly created files.
- `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline`: `106 passed; 0 failed`
- `./Tools/build-linux.sh` & `./Packaging/ubuntu/build-deb.sh`: built `dist/keykey_1.1.0_amd64.deb` (`30,617,564` bytes, SHA-256 `29f56397907f8093b4fd4b6f5f0eeee8970607080e144fc86cc5a35f8a2a7f18`) and bare-filename `dist/SHA256SUMS.txt`.
- `apt-get install -y --reinstall ./dist/keykey_1.1.0_amd64.deb`: upgraded cleanly `1.0.78 -> 1.1.0`; `dpkg-query -W -f='${Version}' keykey` -> `1.1.0`.
- Post-edit clean `docker.exe exec` run (`task-23775`, `exit 0`): `dpkg_version=1.1.0`, `./Tools/smoke-linux.sh` -> `SMOKE OK`, `(cd dist && sha256sum -c SHA256SUMS.txt)` -> `keykey_1.1.0_amd64.deb: OK`.
- Hash-bound receipts: `receipts/keykey-1.1.0.benchmark.json` (SHA-256 `65588340e9b382f66bc80ee29abe522c7cc5f3be05bea5397ff54abca8b2831c`) matched in `receipts/keykey-1.1.0.assurance.json`.

## 5. Deferred Items
- Existing `open` row in `docs/governance/DEFERRED.md` targeting `Tools/asga-deb-gate.sh` updated for `1.1.0` (`1.0.78` unshipped receipts retired; remains `open` solely because external `ASGA_ROOT` `python3 -m asga` is not bundled in this repository; `1.1.0` staged locally awaiting user testing & explicit human release approval).

## 6. Verdict
VERDICT: APPROVE

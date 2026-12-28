# System Impact — Unified Cross-Platform Milestone Release `v1.1.0` (`KeyKeyLinux`)

## Surfaces Touched
- **Engine & Cooker Metadata:** `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock`, `EngineRust/src/bin/cooker.rs`, `EngineRust/src/klm.rs`, `Tools/BuildDatabase.py`.
- **Ubuntu Packaging & Desktop UI Metadata:** `Packaging/ubuntu/debian/control`, `Packaging/ubuntu/build-deb.sh`, `Linux/data/keykey.xml.in`, `Linux/src/keykey_prefs.c`.
- **Policy, Manifests, Receipts & Docs:** `Tools/asga-deb-gate.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-28-keykey-110.json`, `receipts/keykey-1.1.0.{benchmark,assurance}.json`, `README.md`, `README.en.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`.

## Consumers Traced
- **Debian / `apt` Upgrade Path:** `dpkg --compare-versions 1.1.0 gt 1.0.77` evaluates true without an epoch.
- **In-App Update Checker (`Linux/src/keykey_prefs.c`):** `KEYKEY_APP_VERSION` (`"1.1.0"`) and bare-filename `dist/SHA256SUMS.txt` (`keykey_1.1.0_amd64.deb`) preserve `finish_verified_download_ex()` contract.
- **Governance & Smoke Gates (`asga.policy.json`, `Tools/smoke-linux.sh`, `Tools/asga-deb-gate.sh`):** Updated consistently to `1.1.0` and `keykey_1.1.0_amd64.deb`.

## Cascade Risks
- **Low:** Version-only alignment on top of already-verified `4fb1b85`; verified end-to-end inside `keykey-ubuntu-dev` including headless `weston --xwayland` + `ibus-daemon` smoke suite and `CRLF_COUNT=0`.

## Verification Evidence
- Populated after Docker build, `.deb` install, smoke test, and `asga-poet` audit in `docs/governance/Walkthrough_Artifact_UnifiedReleaseV110.md`.

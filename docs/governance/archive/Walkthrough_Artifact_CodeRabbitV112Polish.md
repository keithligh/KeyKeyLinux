# Walkthrough Artifact: CodeRabbit v1.1.2 Polish

- **Mission Slug:** `CodeRabbitV112Polish`
- **RCA:** `docs/governance/Reasoning_Artifact_CodeRabbitV112Polish.md`
- **Plan:** `docs/governance/Implementation_Plan_CodeRabbitV112Polish.md`
- **Independent Poet Subagent:** `asga-poet` (`8aa3694e-24d8-4b54-a36a-374352e44800`)
- **Date:** 2026-12-30

## 1. Summary of Verified Changes

All three localized findings from the CodeRabbit CLI review (`1f0a390..2bed98c`) were implemented, rebuilt across both supported Linux distributions, verified, and audited:

1. **Multi-monitor unfocused Floating Bar tooltip clamping (`Linux/src/keykey_ui.c`):**
   - Forward-declared `bar_monitor_geo()` and invoked `bar_monitor_geo(ui, bx, by, &geo)` inside the `!ui->focused` Floating Bar tooltip branch of `place_near_caret()`, so unfocused tooltips clamp to the Floating Bar's monitor workarea rather than the last caret's monitor.
2. **Isolated fresh-default check & `--user-dir` idempotency (`Linux/src/keykey_cli.c`):**
   - Verified the fresh-default `ToggleFullWidthWithShiftSpace == false` invariant inside a temporary `mkdtemp("/tmp/keykey-v112-def-XXXXXX")` profile (closed and cleaned up immediately).
   - Saved any pre-existing `ToggleFullWidthWithShiftSpace` value on `sess`, tested both disabled (`0`) and opt-in (`1`) paths, and restored (or removed) the key before exit so repeated `--user-dir <dir> --parity-selftest` invocations remain idempotent.
3. **Explicit `Shift_L` press/release chords in IBus smoke suite (`Tools/smoke-linux.sh`):**
   - Updated `step6b` and `step6b3` to dispatch realistic 3-event chords (`Shift_L` press -> `Space` with `SHIFT_MASK` -> `Shift_L` release) instead of single synthetic `SHIFT_MASK` `Space` events.

## 2. Verification & Receipts

- **Ubuntu 24.04 (`keykey-ubuntu-dev`):**
  - `./Tools/build-linux.sh` & `./Packaging/ubuntu/build-deb.sh` -> `dist/keykey_1.1.2_amd64.deb` (`30,865,684` bytes, SHA-256 `534234c9f0207f7a37f298675119807e5e99e288a4da0bffb922a1b560307246`).
  - Installed `.deb` via `dpkg -i` and ran `./Tools/smoke-linux.sh` -> `SMOKE OK`.
  - Ran `./build/keykey-cli --user-dir /tmp/kk-idemp-test --parity-selftest` twice consecutively against the same explicit user directory -> `parity-selftest OK` on both runs.
- **Fedora 41 (`keykey-fedora-dev`):**
  - `./Tools/build-linux.sh` & `./Packaging/fedora/build-rpm.sh` -> `dist/keykey-1.1.2-1.x86_64.rpm` (`15,367,495` bytes, SHA-256 `0c3b78201a6f994d4fdda2d1afc3a096a334d6b711769c7616261da3479b227e`).
  - Reinstalled `.rpm` via `dnf reinstall -y` and ran `./Tools/smoke-linux.sh` -> `SMOKE OK`.
- **Hash-Bound Receipts & Checksums:**
  - Verified `dist/SHA256SUMS.txt` (`OK` for both `.deb` and `.rpm`).
  - Refreshed `receipts/keykey-1.1.2.benchmark.json` and `receipts/keykey-1.1.2.assurance.json` (`report_sha256: 53e42f5c697885aed937d860ed703162b822e4edc471883514ff926bf408acdc`).
- **Evidence Limit:** Single-display headless Weston/Xwayland smoke tests verified runtime stability (`SMOKE OK`), while physical dual-monitor tooltip placement was verified via monitor-workarea math and code inspection rather than live dual-monitor display capture.

## 3. Independent Poet Audit & Ledgers

- **`asga-poet` (`8aa3694e-24d8-4b54-a36a-374352e44800`):** Verified all 4 derived outcomes (`PASS`), 0 blockers, zero duplicate SSOT owners, zero stubs/skipped tests, and clean `.antigravity/asga-enforcement.log`.
- **`docs/governance/DEFERRED.md`:** Preserves the 1 pre-existing open row targeting `Tools/asga-deb-gate.sh` (awaiting external `ASGA_ROOT` Python package for final public release sign-off).
- **Release Boundary:** Local commit on `main` only (no `git tag`, no `git push`).

VERDICT: APPROVE

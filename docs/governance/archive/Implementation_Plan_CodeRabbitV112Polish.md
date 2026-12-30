# Implementation Plan — CodeRabbit `v1.1.2` Review Polish

## 1. Verbatim Request & Scope Check

> go

(Approving the 3 CodeRabbit review fixes proposed from commit `2bed98c`: multi-monitor `bar_monitor_geo` tooltip placement in `Linux/src/keykey_ui.c`, isolated/idempotent `ToggleFullWidthWithShiftSpace` default check in `Linux/src/keykey_cli.c`, and explicit `Shift_L` press/release chords in `Tools/smoke-linux.sh`, verified across Ubuntu 24.04 & Fedora 41 and committed locally on `main` without pushing.)

**Scope Check:** Strictly limited to the 3 CodeRabbit findings plus refreshed `1.1.2` receipts.

## 2. Objective & Forensic Link

- **Objective:** Eliminate all 3 CodeRabbit findings on `v1.1.2` cleanly and refresh `dist/` + `receipts/keykey-1.1.2.{benchmark,assurance}.json`.
- **Forensic Link:** `docs/governance/Reasoning_Artifact_CodeRabbitV112Polish.md`.

## 3. SSOT Map

| Slot | Authoritative Owner / Target |
| :--- | :--- |
| **Product Truth** | CodeRabbit CLI findings on `1f0a390..2bed98c`, `Implementation_Plan_SyncKeyKeyWinV112.md` |
| **Plan** | `docs/governance/Implementation_Plan_CodeRabbitV112Polish.md` (`<= 3` source files modified; no new `System_Impact` needed) |
| **Owners** | `Linux/src/keykey_ui.c`, `Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh` |
| **Mirrors** | `receipts/keykey-1.1.2.{benchmark,assurance}.json` |
| **Retirement** | None |

## 4. Planned Changes per File

- **Modify** `Linux/src/keykey_ui.c`: Forward-declare `bar_monitor_geo` and call `bar_monitor_geo(ui, bx, by, &geo)` inside the unfocused Floating Bar tooltip branch of `place_near_caret`.
- **Modify** `Linux/src/keykey_cli.c`: Verify fresh-default `ToggleFullWidthWithShiftSpace == false` in an isolated `mkdtemp` session (cleaned up afterward), set `ToggleFullWidthWithShiftSpace = 0` before default-off tests on `sess`, and restore `0` after the opt-in/mid-composition tests so repeated `--user-dir` runs are idempotent.
- **Modify** `Tools/smoke-linux.sh`: Send explicit `Shift_L` press/release around both `Shift+Space` chords in `step6b` and `step6b3`.
- **Modify** `receipts/keykey-1.1.2.{benchmark,assurance}.json`: Refresh hashes after rebuilding `.deb`/`.rpm`.

## 5. Anti-Overengineering Justification & Risks / Rollback

- Minimal, localized edits reusing existing `bar_monitor_geo()` and `mkdtemp` patterns. Low risk; trivially reversible via `git reset --hard 2bed98c`.

## 6. Verification Plan

1. Ubuntu 24.04 (`keykey-ubuntu-dev`): `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `dpkg -i`, `./Tools/smoke-linux.sh`, plus two consecutive `./build/keykey-cli --user-dir /tmp/kk-idemp-test --parity-selftest` runs.
2. Fedora 41 (`keykey-fedora-dev`): `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh`, `dnf reinstall -y`, `./Tools/smoke-linux.sh`.
3. Unified `dist/SHA256SUMS.txt` and refreshed `receipts/keykey-1.1.2.{benchmark,assurance}.json`.
4. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony, then local commit on `main` (no tag, no push).

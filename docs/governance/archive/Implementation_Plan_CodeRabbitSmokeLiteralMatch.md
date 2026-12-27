# Implementation Plan — Harden BlendedMixed Email & URL Smoke Assertions

## 1. Verbatim Request & Scope Check

- **Verbatim Human Architect request (approving the 2-line `Tools/smoke-linux.sh` CodeRabbit fix):**
  > `go`
- **Scope:** Update lines 83 and 86 of `Tools/smoke-linux.sh` to exact fixed-string whole-line matches (`grep -Fxq`), keep shared `EngineRust/` untouched, re-run `./Tools/smoke-linux.sh`, and commit locally on `main` (no `git tag`, no `git push`).

## 2. Objective & Forensic Link

- **Objective:** Ensure `BlendedMixed` email (`tklau315@gmail.com`) and URL (`www.gov.hk`) smoke assertions require exact whole-line literal commits.
- **Forensic RCA:** [`Reasoning_Artifact_CodeRabbitSmokeLiteralMatch.md`](Reasoning_Artifact_CodeRabbitSmokeLiteralMatch.md).

## 3. SSOT Map

- **Product Truth:** CodeRabbit finding #3 on commit `79a48a7` + Human Architect `"go"`.
- **Plan:** `docs/governance/Implementation_Plan_CodeRabbitSmokeLiteralMatch.md`.
- **Owners:** `Tools/smoke-linux.sh`.
- **Mirrors:** None.
- **Retirement:** None.

## 4. Planned Changes per File

- `Create` `docs/governance/{Reasoning_Artifact,Implementation_Plan,Walkthrough_Artifact}_CodeRabbitSmokeLiteralMatch.md`
- `Modify` `Tools/smoke-linux.sh` — switch lines 83 and 86 from `has` to `grep -Fxq -- "committed=..." <<< "$out"`.

## 5. Anti-Overengineering Justification & Risks / Rollback

- Minimal 2-line surgical fix preserving `has()` for all existing regex checks. Rollback: `git reset --hard 79a48a7`.

## 6. Verification Plan

1. Verify `CRLF_COUNT=0` across dirty files.
2. Run `./Tools/smoke-linux.sh` inside `keykey-ubuntu-dev` (`SMOKE OK`) and confirm `dist/keykey_1.0.77_amd64.deb` SHA-256 remains unchanged (`d15b9887c6f37837b056030d9f1f8e7badd59eaf9ca18e047d689ad865f29a98`).
3. **Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.**

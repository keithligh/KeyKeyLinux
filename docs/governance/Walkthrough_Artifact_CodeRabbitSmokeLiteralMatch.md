# Walkthrough Artifact — Harden BlendedMixed Email & URL Smoke Assertions

- **Plan & RCAs:** `docs/governance/Implementation_Plan_CodeRabbitSmokeLiteralMatch.md`, `docs/governance/Reasoning_Artifact_CodeRabbitSmokeLiteralMatch.md`
- **Poet Auditor:** `asga-poet` (`conversationId: a6c676be-0192-4478-b35b-3e47f6608e38`)

## 1. Mission & Scope

- **Verbatim Human Architect request (approving the 2-line `Tools/smoke-linux.sh` CodeRabbit fix):**
  > `go`
- **In-scope deliverables:** Switch lines 83 and 86 of `Tools/smoke-linux.sh` from regex `has()` to exact fixed-string whole-line `grep -Fxq`, re-verify `./Tools/smoke-linux.sh`, and commit locally on `main`.
- **Explicit exclusions:** Shared `EngineRust/` kept strictly untouched (aligned with upstream `KeyKeyWin`); no `git tag`, no `git push`, no `Co-Authored-By`.

## 2. What Changed

- **`Tools/smoke-linux.sh` (lines 83, 86):** Replaced `has "committed=tklau315@gmail.com" "$out"` and `has "committed=www.gov.hk" "$out"` with `grep -Fxq -- "committed=tklau315@gmail.com" <<< "$out"` and `grep -Fxq -- "committed=www.gov.hk" <<< "$out"`, leaving `has()` unchanged for regex assertions.

## 3. Why This Is the Most Elegant Path

- Surgical 2-line fix preserves `pipefail`-safe here-strings (`<<< "$out"`) and eliminates regex `.` wildcard and suffix false positives without altering `has()` or touching `EngineRust/`.
- Verified by independent `asga-poet` (`a6c676be-0192-4478-b35b-3e47f6608e38`) with zero blockers.

## 4. Verification Performed

- **Line endings:** `CRLF_COUNT=0` (pure LF).
- **Smoke suite (`./Tools/smoke-linux.sh` inside `keykey-ubuntu-dev`):** `SMOKE OK`.
- **Staged `.deb` integrity:** `dist/keykey_1.0.77_amd64.deb` SHA-256 unchanged (`d15b9887c6f37837b056030d9f1f8e7badd59eaf9ca18e047d689ad865f29a98`), matching `receipts/keykey-1.0.77.benchmark.json`.
- **Enforcement log (`.antigravity/asga-enforcement.log`):** Zero `ERROR` or `BLOCKED` entries since `79a48a7`.
- **Visual check:** N/A (test script only, zero UI changes).

## 5. Deferred Items

None (the unrelated open row in `docs/governance/DEFERRED.md` targets `Tools/asga-deb-gate.sh`, untouched here).

## 6. Verdict

VERDICT: APPROVE

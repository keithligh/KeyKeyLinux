# Reasoning Artifact — Enforce Exact Literal Line Match for BlendedMixed Email & URL Smoke Assertions

**Date:** 2026-12-27
**Repeat-Key:** problem=smoke-linux-regex-dot-in-verbatim-email-url-commit-assertions · method=grep-Fxq-fixed-string-whole-line-match
**Own-part:** Commit `79a48a7` used regex helper `has()` on `committed=tklau315@gmail.com` and `committed=www.gov.hk` · confirmed as the cause (`Tools/smoke-linux.sh:83,86`).

## 0. Failure-Count & Repeat Gate

- Checked `docs/governance/LEARNINGS.md`: not present.
- Checked active `docs/governance/Reasoning_Artifact_*.md`: zero prior failed RCAs on `Tools/smoke-linux.sh` literal-match assertions.

## 1. The Symptom

CodeRabbit CLI review (`91c623f..79a48a7`) flagged a valid `minor` test weakness in `Tools/smoke-linux.sh:83,86`: `has "committed=tklau315@gmail.com" "$out"` and `has "committed=www.gov.hk" "$out"` use regex substring matching (`grep -q -- "$1" <<< "$2"`), so unescaped `.` matches any character and trailing suffixes would pass.

## 2. The Root Cause

`has()` in `Tools/smoke-linux.sh:12` is intentionally a regex matcher used by anchored/pattern assertions elsewhere in the script, and was reused directly for two verbatim dot-containing literal token checks (`tklau315@gmail.com` and `www.gov.hk`).

## 3. The Evidence

- `Tools/smoke-linux.sh:12`: `has() { grep -q -- "$1" <<< "$2"; }`
- `Tools/smoke-linux.sh:83`: `has "committed=tklau315@gmail.com" "$out"`
- `Tools/smoke-linux.sh:86`: `has "committed=www.gov.hk" "$out"`

## 4. The Resolution

Replace those two assertions with `grep -Fxq -- "committed=tklau315@gmail.com" <<< "$out"` and `grep -Fxq -- "committed=www.gov.hk" <<< "$out"` while leaving `has()` unchanged for regex assertions.

## 5. Knowledge Preservation

Self-enforced directly in `Tools/smoke-linux.sh:83,86`; no separate `docs/SYSTEM_KNOWLEDGE.md` entry required.

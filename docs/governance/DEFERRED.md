# Deferred Items

| Date | Source | Target | Item | Proposed resolution | Priority | Notes | Status |
|---|---|---|---|---|---|---|---|
| 2026-12-26 | `Walkthrough_Artifact_ReleaseHardening.md §5` | `Tools/asga-deb-gate.sh` | Refresh `receipts/keykey-1.0.75.{benchmark,assurance}.json` and run `python3 -m asga check-release` for final public release sign-off | Supply external `ASGA_ROOT` Python package (or cut final release manifest with explicit human approval) and regenerate hash-bound receipts for the final `.deb` | High | `1.0.75`–`1.0.77` & `1.1.0` receipts refreshed (unshipped `1.0.78` receipts retired); remains open solely because external `ASGA_ROOT` (`python3 -m asga`) is not bundled in repo (`1.1.0` staged locally awaiting user testing & release approval) | `open` |

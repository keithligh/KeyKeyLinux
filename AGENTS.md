# Agent Governance Instructions (ASGA)

> One canonical source of truth. Everything else is a pointer.

- Canonical machine-checked policy lives in [asga.policy.json](asga.policy.json).
- A Ubuntu `.deb` is not releasable just because smoke tests printed `SMOKE OK`.
- KeyKeyMac and KeyKeyWin are the user-experience SSOT. A faithful Ubuntu port must ship the floating status bar, candidate panel, symbol table, punctuation keyboard, and the nine preference tabs.
- Prospective plans must declare `ux.ssot`, `ux.preferences_tabs`, and the other `ux.*` fields in `asga.policy.json`.
- Persist hash-bound verification receipts in `receipts/`. Do not rely on `/tmp` output.
- External review is `advisory_only: true` and never overrides a failing deterministic gate.
- Run `python3 -m asga check-release --manifest releases.json --policy asga.policy.json` and require explicit human approval before treating a package as a user-facing release.

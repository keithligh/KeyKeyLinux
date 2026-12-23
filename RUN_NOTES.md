# Engineering Run Notes

## KKU-2026-12-23-V1030 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; RelaxHK, NewYale, and Cangjie 5 checks also passed.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Decision:** Not approved for a user-facing GitHub Release until a human sets release authorization.

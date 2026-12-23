# Engineering Run Notes

## KKU-2026-12-23-V1030 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; RelaxHK, NewYale, and Cangjie 5 checks also passed.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Decision:** Not approved for a user-facing GitHub Release until a human sets release authorization.

## KKU-2026-12-23-UX — Faithful KeyKeyMac user experience

- **Hypothesis:** The Ubuntu port is only faithful when the floating bar, candidate panel, symbol table, punctuation keyboard, and nine preference tabs match KeyKeyMac.
- **Preflight:** Prospective UX fields in `asga.policy.json` refuse a plan that omits those surfaces or names any SSOT other than KeyKeyMac.
- **Smoke:** Existing Cantonese / RelaxHK / NewYale / Cangjie commits, plus `keykey-preferences --dump-ux`.
- **This round:** Mac primary-IM filtering, phrase reading-mode defaults, selection-key placeholders, Generic import errors, reverse-lookup tooltip dismiss, Mac 5-Stroke / theme copy, and Preferences CinHelper / English method names.
- **Decision:** Still awaiting explicit human release approval.

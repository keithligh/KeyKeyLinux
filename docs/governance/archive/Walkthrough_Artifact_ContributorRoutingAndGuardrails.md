# Walkthrough Artifact — Downstream Contributor & Coding-Agent Routing Docs and GitHub Guardrails (`ContributorRoutingAndGuardrails`)

**Date:** 2026-12-31
**Plan:** `docs/governance/Implementation_Plan_ContributorRoutingAndGuardrails.md`
**System Impact:** `docs/governance/System_Impact_ContributorRoutingAndGuardrails.md`
**Poet Auditor:** `asga-poet` (`04444588-fd3d-43d3-b600-1bece0738545`)
**Decisions API Trace:** `id=gen_01MB4NRZKEDN3G5GBGP87P61Q0` (`asga_policy_agents_tokens: update_asga_policy_tokens .80`, `linux_packaging_scope_wording: deb_and_fedora_rpm .89`, `pr_template_urls: strict_keykeywin_urls_only .73`)

## 1. Mission & Scope

- **Verbatim Ask:** Add downstream contributor & coding-agent routing docs, README links, and GitHub Issue/PR guardrails to `KeyKeyLinux` (committed locally on `main`; NO `git push`, NO version bumps), enforcing clean single-language Traditional Chinese and English files without inline `zh / en` slash mixing.
- **In-Scope Deliverables:** Public architecture-only `AGENTS.md` (27 lines), single-language `CONTRIBUTING.md` and `CONTRIBUTING.en.md`, `README.md` / `README.en.md` contributing sections, `.github/ISSUE_TEMPLATE/{config,linux_bug,linux_feature}.yml`, `.github/PULL_REQUEST_TEMPLATE.md`, hardened non-blocking `.github/workflows/upstream-core-guard.yml`, plus 3-line downstream consumer alignment in `asga.policy.json`.
- **Explicit Exclusions:** Zero version bumps (`1.1.3` preserved across all manifests/code), zero `EngineRust/` / `Linux/` / `DataTables/` / `Packaging/` code edits, zero `git push`, zero `git tag`.

## 2. What Changed

- **`AGENTS.md`:** Replaced legacy internal governance pointer with a 27-line clean English public architecture guide declaring `EngineRust/`, `DataTables/`, and `Tools/BuildDatabase.py` as read-only one-way mirrors from `keithligh/KeyKeyWin` release tags, directing agents to stop immediately on shared-core edits and route contributors to `keithligh/KeyKeyWin`, protecting `DataTables/Relaxhk.cin`, forbidding version bumps in contributor PRs, and documenting `./Tools/build-linux.sh` and `./Tools/smoke-linux.sh`.
- **`asga.policy.json`:** Reconciled `required_doc_tokens["AGENTS.md"]` to `["KeyKeyWin", "EngineRust/", "CONTRIBUTING.en.md"]` so downstream consumer `Tools/asga-deb-gate.sh` (`asga check-governance`) remains consistent.
- **`CONTRIBUTING.md` & `CONTRIBUTING.en.md`:** Created clean single-language Traditional Chinese and English contributor guides matching `keithligh/KeyKeyWin` (3-repo SSOT table, respectful Discuss First policy without `覺得` / `做白工` / `白花心血`, AI coding agent instructions, verbatim Chinese Section 4 opening and clean English counterpart without `Co-authored-by:`, Linux build/test quickstart, and live absolute links for security and conduct).
- **`README.md` & `README.en.md`:** Added top navigation anchors and concise single-language `## 參與貢獻` / `## Contributing` sections linking `CONTRIBUTING.md` / `CONTRIBUTING.en.md` and `AGENTS.md` while preserving all governed `README.md` tokens.
- **`.github/ISSUE_TEMPLATE/{config,linux_bug,linux_feature}.yml`:** Disabled blank issues (`blank_issues_enabled: false`), added prominent top `contact_links` routing all shared-core/dictionary/cross-platform proposals to `https://github.com/keithligh/KeyKeyWin/issues/new/choose`, and added clean Traditional Chinese Linux-only bug and feature forms.
- **`.github/PULL_REQUEST_TEMPLATE.md`:** Added clean Traditional Chinese PR template with `[English]` link, top shared-core warning callout, strictly live absolute `keithligh/KeyKeyWin` URLs, `Fixes <!-- #123 或 keithligh/KeyKeyWin#44 -->`, Linux build/smoke checklist, and Contributor Credit & References section (no `Co-authored-by:`).
- **`.github/workflows/upstream-core-guard.yml`:** Added hardened non-blocking `pull_request_target` (`opened`, `reopened`) workflow with zero `actions/checkout`, zero shell steps, zero `${{ ... }}` interpolation, top-level `contents: read`, job-level `pull-requests: write`, SHA-pinned `actions/github-script@60a0d83039c74a4aee543508d2ffcb1c3799cdea`, paginated `pulls.listFiles` + `issues.listComments`, `<!-- keykey-upstream-ssot-guard -->` idempotency, and a warm comment split cleanly into Traditional Chinese and English sections across a `---` divider.

## 3. Why This Is the Most Elegant Path

- Uses native GitHub Issue Forms, PR template, and a single zero-checkout `actions/github-script` step with zero external dependencies or CI blockers.
- Avoids broken local links by routing `SECURITY.md`, `CODE_OF_CONDUCT.md`, and `docs/CROSS_PLATFORM_SYNC.md` to live upstream `keithligh/KeyKeyWin` URLs.
- Independent read-only audit by `asga-poet` (`04444588-fd3d-43d3-b600-1bece0738545`) verified all 7 requirements, craft/SSOT alignment, and ledgers with zero blockers.

## 4. Verification Performed

- **Python `yaml.safe_load` + Policy/Style/Leakage Check (`validate_contributor_guardrails.py`, Python 3.12.4 + PyYAML 6.0.3):**
  `VALIDATION OK: 5 YAML files parsed with yaml.safe_load, AGENTS.md=27 lines, policy tokens verified, zero leakage/emails/banned words, extracted guard script (3240 chars).`
- **Live Node.js Execution Proof (`test_upstream_guard.mjs`):**
  `GUARD SCRIPT TEST OK: 4/4 scenarios passed (linux-only, EngineRust, DataTables+BuildDatabase, idempotent reopen).`
- **Enforcement Log & Ledgers:** `.antigravity/asga-enforcement.log` had zero `ERROR` or `BLOCKED` entries in this mission; `docs/governance/DEFERRED.md` open row (`Tools/asga-deb-gate.sh`) does not target any file modified here; `docs/governance/LEARNINGS.md` upstream version ceiling (`1.1.3`) strictly honored.
- **Visual Check:** Not applicable (no UI/GUI code modified).

## 5. Deferred Items

None.

VERDICT: APPROVE

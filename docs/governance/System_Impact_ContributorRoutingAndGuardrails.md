# System Impact — Downstream Contributor & Coding-Agent Routing Docs and GitHub Guardrails (`ContributorRoutingAndGuardrails`)

## Surfaces Touched

| Surface | Path(s) | Change |
| :--- | :--- | :--- |
| Public Coding-Agent Guide | `AGENTS.md` | Replace legacy internal ASGA pointer with concise public architecture-only guide (26–29 lines) |
| Local Governance Policy | `asga.policy.json` | Reconcile `required_doc_tokens["AGENTS.md"]` with public `AGENTS.md` |
| Contributor Guides | `CONTRIBUTING.md`, `CONTRIBUTING.en.md` | Add clean single-language Traditional Chinese and English guides |
| Storefront READMEs | `README.md`, `README.en.md` | Add `參與貢獻` / `Contributing` nav link and section |
| GitHub Issue Chooser & Forms | `.github/ISSUE_TEMPLATE/{config,linux_bug,linux_feature}.yml` | Disable blank issues; route shared-core issues to `KeyKeyWin`; add Linux-only forms |
| GitHub PR Template | `.github/PULL_REQUEST_TEMPLATE.md` | Add downstream warning callout, absolute upstream URLs, checklist, and credits block |
| GitHub Actions Guard | `.github/workflows/upstream-core-guard.yml` | Add hardened non-blocking `pull_request_target` shared-core reminder |

## Consumers Traced

1. **`Tools/asga-deb-gate.sh` (`asga check-governance`):** Reads `asga.policy.json` `governed_docs` (`AGENTS.md`, `.cursor/rules/asga.mdc`, `README.md`) and verifies `required_doc_tokens`. Updating `required_doc_tokens["AGENTS.md"]` to `["KeyKeyWin", "EngineRust/", "CONTRIBUTING.en.md"]` and preserving `README.md` tokens (`keykey_1.1.3_amd64.deb`, `浮動狀態列`, `九個分頁`) keeps this gate 100% consistent.
2. **`.cursor/rules/asga.mdc`:** References `AGENTS.md` and `asga.policy.json`; both files remain present and its `required_doc_tokens` (`["AGENTS.md", "asga.policy.json"]`) stay satisfied untouched.
3. **External AI Coding Agents & Contributors:** Read root `AGENTS.md`, `CONTRIBUTING.md`, `CONTRIBUTING.en.md`, `README.md`, `README.en.md`, and GitHub Issue/PR templates directly on GitHub without hitting broken local links (`SECURITY.md`, `CODE_OF_CONDUCT.md`, and `docs/CROSS_PLATFORM_SYNC.md` are linked via absolute `keithligh/KeyKeyWin` URLs because they do not exist locally in `KeyKeyLinux`).
4. **GitHub Actions Fork-PR Security Boundary:** `upstream-core-guard.yml` runs on `pull_request_target` (`opened`, `reopened`) with zero `actions/checkout`, zero `run:` shell commands, zero `${{ ... }}` expression interpolation, SHA-pinned `actions/github-script@60a0d83039c74a4aee543508d2ffcb1c3799cdea`, top-level `contents: read`, and job-level `pull-requests: write`.

## Cascade Risks

- **Broken PR-page links:** Prevented by using strictly live absolute `https://github.com/keithligh/KeyKeyWin/...` URLs in `.github/PULL_REQUEST_TEMPLATE.md` and asserting zero relative markdown links in validation.
- **Duplicate guard comments on PR reopen:** Prevented by paginating `issues.listComments` and skipping comment creation whenever `<!-- keykey-upstream-ssot-guard -->` is already present.
- **Prompt-injection / untrusted filename markdown injection in guard comment:** Mitigated by keeping zero shell execution and safely quoting matched file paths as plain inline-code entries inside the comment.

## Verification Evidence

- Python `yaml.safe_load` + `json.load` + policy-token + style/leakage/link validator (`validate_contributor_guardrails.py`).
- Live Node.js execution harness (`test_upstream_guard.mjs`) running the exact extracted `upstream-core-guard.yml` JavaScript against 4 simulated PR scenarios.
- Independent read-only audit by `asga-poet`.

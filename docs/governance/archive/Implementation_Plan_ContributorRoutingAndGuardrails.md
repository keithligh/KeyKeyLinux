# Implementation Plan — Downstream Contributor & Coding-Agent Routing Docs and GitHub Guardrails (`ContributorRoutingAndGuardrails`)

## 1. Verbatim Request & Scope Check

> Add downstream contributor & coding-agent routing docs, README links, and GitHub Issue/PR guardrails to KeyKeyLinux (committed locally on main; do NOT git push or bump versions without my explicit approval).
>
> IMPORTANT STYLE RULE: Do NOT mix Chinese and English inline on the same sentences/bullets (`zh / en`). Use separate single-language files (`CONTRIBUTING.md` in clean Traditional Chinese with a top link to `CONTRIBUTING.en.md`, and `CONTRIBUTING.en.md` in clean English with a top link to `CONTRIBUTING.md`), matching `README.md` / `README.en.md`. Keep Issue/PR templates clean and readable without cramped inline slashes.
>
> 1. Replace root `AGENTS.md` (which currently contains internal governance rules pointing to `asga.policy.json` and zero mention of upstream `KeyKeyWin`) with a concise public architecture-only `AGENTS.md` (clean English, ~25-30 lines, zero internal maintainer governance rules):
>    - State clearly at the top that `EngineRust/`, `DataTables/`, and `Tools/BuildDatabase.py` are READ-ONLY downstream mirrors synced one-way from upstream `keithligh/KeyKeyWin` release tags (note: do NOT reference `Tools/sync-from-keykeywin.sh`, which does not exist in KeyKeyLinux).
>    - Instruct coding agents: DO NOT edit `EngineRust/`, `DataTables/`, or `Tools/BuildDatabase.py` for a KeyKeyLinux PR — stop immediately and inform the contributor to open a design issue or PR in `keithligh/KeyKeyWin` instead so their effort lands cleanly across all 3 platforms.
>    - Scope KeyKeyLinux changes strictly to Linux-native `Linux/` (`IBus + GTK`, Wayland / X11, `.deb` packaging), never modify `DataTables/Relaxhk.cin`, never bump release versions in contributor PRs, list Linux build/test entry points (`Tools/build-linux.sh`, `Tools/smoke-linux.sh`), and link to `CONTRIBUTING.en.md` (and `CONTRIBUTING.md`).
>
> 2. Create TWO clean single-language guides matching `keithligh/KeyKeyWin`:
>    - `CONTRIBUTING.md` (clean Traditional Chinese, top banner `[English version → CONTRIBUTING.en.md](CONTRIBUTING.en.md)`)
>    - `CONTRIBUTING.en.md` (clean English, top banner `[繁體中文版 → CONTRIBUTING.md](CONTRIBUTING.md)`)
>    - Cover: 3-repo SSOT table (`KeyKeyWin` = upstream SSOT; `KeyKeyMac` = macOS Swift/IMK; `KeyKeyLinux` = Linux `IBus + GTK` synced one-way from `KeyKeyWin` tags), "Discuss First for Major Features" (`重大功能先討論設計`) with respectful wording (avoid `覺得` / `做白工` / `白花心血`), AI coding agent note, and Section 4 Contributor Appreciation & Attribution Policy opening verbatim in Chinese with:
>      `每一份社群回報、構想、原型與 PR 都是珍貴的貢獻。我們絕不私吞他人的構想，亦絕不讓貢獻者努力白費。現階段 KeyKey 仍為單人維護專案（暫未採用 Co-authored-by 機制），我們會以 Contributor（貢獻者）的方式真誠記錄並感謝大家的每一份協助：`
>      (and clean English counterpart in `CONTRIBUTING.en.md`: solo-maintained without `Co-authored-by:` trailers; merged PRs preserve GitHub PR/Contributor history; reports/ideas/prototypes credited via `Reported-by:` / `Suggested-by:` / cross-repo `Ref:` in commits and `特別鳴謝 / Community Credits` in release notes; always ask the original author before building on an unmerged prototype upstream).
>
> 3. Update `README.md` (linking `CONTRIBUTING.md` and `AGENTS.md`) and `README.en.md` (linking `CONTRIBUTING.en.md` and `AGENTS.md`) with a short `參與貢獻` / `Contributing` block stating that `keithligh/KeyKeyWin` is the upstream SSOT for `EngineRust/`, `DataTables/`, and `Tools/BuildDatabase.py`.
>
> 4. Create `.github/ISSUE_TEMPLATE/`:
>    - `config.yml`: set `blank_issues_enabled: false` with a prominent top `contact_links` card routing all shared IME engine / dictionary / typing behavior / cross-platform feature proposals straight to `https://github.com/keithligh/KeyKeyWin/issues/new/choose`.
>    - `linux_bug.yml` and `linux_feature.yml`: clean Traditional Chinese GitHub Issue Forms (no cramped inline `zh / en` slashes) strictly for Linux-native issues (`IBus + GTK`, Wayland / X11, desktop theme, `.deb` packaging), reminding users at the top that shared engine/dictionary issues belong in `KeyKeyWin`.
>
> 5. Create `.github/PULL_REQUEST_TEMPLATE.md` (clean Traditional Chinese with `[English]` link to `https://github.com/keithligh/KeyKeyWin/blob/main/CONTRIBUTING.en.md`):
>    - Open with a clear callout warning contributors NOT to edit `EngineRust/`, `DataTables/`, or `Tools/BuildDatabase.py` here (synced one-way from `KeyKeyWin` release tags).
>    - Use full absolute GitHub URLs (`https://github.com/keithligh/KeyKeyWin/blob/main/CONTRIBUTING.md`) — never relative links that 404 on PR pages — and `Fixes <!-- #123 或 keithligh/KeyKeyWin#44 -->`.
>    - Include a Contributor Credit & References section (no `Co-authored-by:`).
>
> 6. Create hardened, friendly, non-blocking `.github/workflows/upstream-core-guard.yml`:
>    - Trigger: `on: pull_request_target: { types: [opened, reopened] }`.
>    - Mandatory security rules: ZERO `actions/checkout`; top-level `permissions: { contents: read }` and job-level `permissions: { pull-requests: write }`; pin `actions/github-script@60a0d83039c74a4aee543508d2ffcb1c3799cdea` (v7.0.1); ZERO shell interpolation of PR titles/bodies.
>    - Use paginated `github.paginate(github.rest.pulls.listFiles, ...)` to check if any changed filename starts with `EngineRust/`, `DataTables/`, or equals `Tools/BuildDatabase.py`.
>    - If matched and no existing comment contains `<!-- keykey-upstream-ssot-guard -->`, post a warm, polite comment (clean Chinese paragraph followed by a separate clean English paragraph below a divider — NOT inline mixed!) thanking the contributor, explaining the one-way sync from `keithligh/KeyKeyWin`, and inviting them to open a short design issue or PR upstream in `KeyKeyWin` so their work lands across all 3 OSes with full contributor credit (never auto-close or fail CI).
>
> 7. Validate all YAML files with `yaml.safe_load`, confirm zero unverified personal emails or internal governance leakage in public docs, and commit locally on main (do NOT push).

**Scope Check:**
- **In scope:** The 10 public documentation, template, and workflow files explicitly requested above, plus a single 3-line downstream consumer update in `asga.policy.json` (`required_doc_tokens["AGENTS.md"]`), settled via Decisions API (`id=gen_01MB4NRZKEDN3G5GBGP87P61Q0`, `asga_policy_agents_tokens: update_asga_policy_tokens .80`) so `Tools/asga-deb-gate.sh` (`asga check-governance`) does not break after root `AGENTS.md` removes internal governance tokens.
- **Explicitly excluded:** Zero version bumps (`1.1.3` preserved across all manifests/code), zero `EngineRust/` / `Linux/` / `DataTables/` / `Packaging/` edits, zero `git push`, zero `git tag`.

## 2. Objective & Forensic Link

- **Forensic Link:** New feature — no RCA required. Checked `docs/governance/LEARNINGS.md` (honors the upstream `KeyKeyWin` version-lead invariant by keeping `1.1.3` untouched).
- **Objective:** Establish clear, single-language contributor guides, coding-agent architecture routing, GitHub Issue/PR forms, and a security-hardened non-blocking `pull_request_target` guard workflow aligned with upstream `keithligh/KeyKeyWin`.

## 3. SSOT Map

| Slot | Canonical Authority |
| :--- | :--- |
| **Product Truth** | User request above + upstream `keithligh/KeyKeyWin` (`CONTRIBUTING.md`, `CONTRIBUTING.en.md`, `AGENTS.md`, `.github/PULL_REQUEST_TEMPLATE.md`) + Decisions API (`id=gen_01MB4NRZKEDN3G5GBGP87P61Q0`) |
| **Plan** | `docs/governance/Implementation_Plan_ContributorRoutingAndGuardrails.md` + `docs/governance/System_Impact_ContributorRoutingAndGuardrails.md` |
| **Owners** | `AGENTS.md` (public agent routing), `CONTRIBUTING.md` (Traditional Chinese guide), `CONTRIBUTING.en.md` (English guide), `.github/ISSUE_TEMPLATE/{config,linux_bug,linux_feature}.yml`, `.github/PULL_REQUEST_TEMPLATE.md`, `.github/workflows/upstream-core-guard.yml`, `asga.policy.json` (doc-token policy) |
| **Mirrors** | `README.md` (`## 參與貢獻` link block) and `README.en.md` (`## Contributing` link block) pointing to canonical `CONTRIBUTING*.md` and `AGENTS.md` |
| **Retirement** | Internal maintainer ASGA governance rules removed from root `AGENTS.md`, and legacy internal token requirements (`asga.policy.json`, `check-release`, `advisory_only`) retired from `asga.policy.json` `required_doc_tokens["AGENTS.md"]` |

## 4. Planned Changes per File

- **Modify:** `AGENTS.md` — replace legacy internal governance rules with concise public architecture-only guide (26–29 lines, clean English, zero internal governance terms).
- **Modify:** `asga.policy.json` — update `required_doc_tokens["AGENTS.md"]` to `["KeyKeyWin", "EngineRust/", "CONTRIBUTING.en.md"]`.
- **Create:** `CONTRIBUTING.md` — clean Traditional Chinese contributor guide matching `KeyKeyWin` with verbatim Section 4 opening and Linux build/test commands.
- **Create:** `CONTRIBUTING.en.md` — clean English counterpart with zero inline Chinese prose mixing.
- **Modify:** `README.md` — add `參與貢獻` nav anchor and `## 參與貢獻` section linking `CONTRIBUTING.md` and `AGENTS.md` while preserving governed tokens (`keykey_1.1.3_amd64.deb`, `浮動狀態列`, `九個分頁`).
- **Modify:** `README.en.md` — add `Contributing` nav anchor and `## Contributing` section linking `CONTRIBUTING.en.md` and `AGENTS.md`.
- **Create:** `.github/ISSUE_TEMPLATE/config.yml` — `blank_issues_enabled: false` + top `contact_links` routing shared core/dictionary/cross-platform proposals to `keithligh/KeyKeyWin`.
- **Create:** `.github/ISSUE_TEMPLATE/linux_bug.yml` — clean Traditional Chinese Linux-native bug form (`IBus + GTK`, Wayland／X11, theme, `.deb` / `.rpm`).
- **Create:** `.github/ISSUE_TEMPLATE/linux_feature.yml` — clean Traditional Chinese Linux-native feature form with upstream routing notice.
- **Create:** `.github/PULL_REQUEST_TEMPLATE.md` — clean Traditional Chinese PR template with `[English]` link and strictly live absolute `keithligh/KeyKeyWin` URLs (`pr_template_urls: strict_keykeywin_urls_only .73`).
- **Create:** `.github/workflows/upstream-core-guard.yml` — hardened, non-blocking `pull_request_target` guard pinned to `actions/github-script@60a0d83039c74a4aee543508d2ffcb1c3799cdea` with zero checkout and zero shell interpolation.

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Fit-for-Purpose:** Uses native GitHub Issue Forms, PR template, and a single zero-checkout `github-script` step (no custom actions, no bots, no CI blockers).
- **Security & Cascade Risks:** `pull_request_target` runs with base-repo token privileges; mitigated by zero `actions/checkout`, zero shell steps (`run:`), zero `${{ ... }}` interpolation of untrusted PR strings, SHA-pinned `github-script`, top-level `contents: read`, and job-level `pull-requests: write`.
- **Rollback:** All changes are isolated to docs, `.github/`, `AGENTS.md`, and 3 lines in `asga.policy.json`; single `git revert` restores prior state cleanly.

## 6. Verification Plan

1. Parse every `.github/**/*.yml` file with Python `yaml.safe_load` and `asga.policy.json` with `json.load`, verifying all `required_doc_tokens` against disk (`AGENTS.md`, `.cursor/rules/asga.mdc`, `README.md`).
2. Deterministically verify `AGENTS.md` line count (25–30), zero internal governance leakage, exact verbatim Section 4 Chinese opening in `CONTRIBUTING.md`, zero banned words (`覺得`, `做白工`, `白花心血`), zero unverified personal emails, zero relative links in `.github/PULL_REQUEST_TEMPLATE.md`, and all `upstream-core-guard.yml` security invariants.
3. Extract the `script:` body from `.github/workflows/upstream-core-guard.yml` and execute it directly in Node.js against 4 simulated PR payloads (Linux-only PR, `EngineRust/` PR, `DataTables/` + `Tools/BuildDatabase.py` PR, and reopened PR with existing `<!-- keykey-upstream-ssot-guard -->` comment).
4. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.

# Project State Audit — KeyKeyLinux

## Audit — 2027-01-01

### 1. Executive Summary

Triggered automatically by the **2-failure same-method halt** during the active `LinuxPhilosophyAlignment` mission after `task-4412` and `task-4421` both failed on synthetic `fwlong.cin` check #7 in [keykey_cli.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/keykey_cli.c#L2639-L2690) (`--parity-selftest`), while checks #1–#6, `--prefs-sync-selftest`, `--updater-selftest`, and `118/118` Rust tests passed.

- **Root Cause of the 2-Failure Loop (Structural):** Check #7 did **not** fail because of `fwlong.cin` setup in `keykey_cli.c`. It caught a **real production off-by-one bug in [kk_core.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/kk_core.c#L803-L826)**: `to_fullwidth_ascii()` loops while `o + 4 < out_len` (requiring 5 free bytes to write a 3-byte UTF-8 sequence + 1 NUL), whereas the new `alloc_fullwidth_ascii()` allocates the tight `cap = n * 3 + 1`. On **every pure-ASCII string**, the final character reaches `o = 3 * (n - 1) = cap - 4`, making `o + 4 < cap` false (`1201 < 1201` -> `false` for 400 `'x'` chars, yielding `1197` bytes instead of `1200`; and `4 < 4` -> `false` for 1-char ASCII, returning `""`). Because [keykey_cli.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/keykey_cli.c#L2684) omitted observed byte length in its error message, two retries occurred inside `keykey_cli.c` before shifting to `kk_core.c`.
- **Proactive Second Catch (`kk_resolve_data_dir` Silent Fallback):** In [kk_core.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/kk_core.c#L476-L535), `kk_resolve_data_dir()` checks `if (env && env[0] && dir_has_lexicon(env))` and **silently falls back** to `/proc/self/exe/..` and `/usr/share/keykey` when an explicit `KEYKEY_DATA_DIR` / `KEYKEYWIN_DATA_DIR` points to an invalid directory. This violates **No Silent Fallback** and would cause the `P0-3` unready-IBus test in [smoke-linux.sh](file:///d:/Projects/Antigravity/KeyKeyLinux/Tools/smoke-linux.sh#L1094-L1143) to silently resolve the workspace lexicon instead of surfacing `KeyKey.Error.Init`.
- **Required Method Shift Before Attempt #3:** Open a new [Reasoning_Artifact_DirectFullwidthHeapTest.md](Reasoning_Artifact_DirectFullwidthHeapTest.md) targeting `Linux/src/kk_core.c` (`to_fullwidth_ascii` exact per-branch room check + `kk_linux_alloc_fullwidth_ascii` export + `kk_resolve_data_dir` fail-fast on invalid explicit `KEYKEY_DATA_DIR`) and replace the synthetic `fwlong.cin` harness in `keykey_cli.c` with direct `n = 1` & `n = 1500` unit tests of `kk_linux_alloc_fullwidth_ascii` plus a built-in `BlendedMixed` `www.gov.hk` + Return full-width commit check with explicit `got` vs `expected` diagnostics.
- **Sweep & Retirement Check:** Zero leftover failure-chain artifacts to archive in `docs/governance/`; zero `LEARNINGS.md` or `docs/SYSTEM_KNOWLEDGE.md` entries to mark `[RETIRED]`.

---

### 2. Open Deferred Items

| Date | Source | Target | Item | Priority | Status | Audit Age |
|---|---|---|---|---|---|---|
| 2026-12-26 | `Walkthrough_Artifact_ReleaseHardening.md §5` | [Tools/asga-deb-gate.sh](file:///d:/Projects/Antigravity/KeyKeyLinux/Tools/asga-deb-gate.sh) | Refresh receipts and run `python3 -m asga check-release` for final public release sign-off (`1.0.75`–`1.1.4` receipts refreshed; blocked solely because external `ASGA_ROOT` Python package is not bundled in repo) | High | `open` | Section 1 (updated 2026-12-31) |

`ASGA-VERSION: 2.0.42`

---

### 3. Drift Findings

- **Lens 2.1 — Aging & Unanswered Deliveries (`Note` · `Strikes: 1`):**
  - [DEFERRED.md](file:///d:/Projects/Antigravity/KeyKeyLinux/docs/governance/DEFERRED.md) holds 1 open row (`2026-12-26`, targeting `Tools/asga-deb-gate.sh`), actively maintained through `1.1.4` (`2026-12-31`) and open solely because external `ASGA_ROOT` (`python3 -m asga`) is absent from the workspace. [DEFERRED_ARCHIVE.md](file:///d:/Projects/Antigravity/KeyKeyLinux/docs/governance/DEFERRED_ARCHIVE.md) holds 1 properly closed row (`Linux/src/ibus_engine.c`).
- **Lens 2.2 — Governance Against Reality & Expired Premises (`Active Violation` · `Strikes: 1`):**
  - **Active Violation (`Strikes: 1`) — Production Full-Width Off-by-One Truncation:** `to_fullwidth_ascii()` (`o + 4 < out_len`) paired with `alloc_fullwidth_ascii()` (`cap = n * 3 + 1`) in [kk_core.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/kk_core.c#L803-L826) silently drops the final ASCII character on every pure-ASCII full-width commit.
  - **Active Violation (`Strikes: 1`) — Silent Fallback on Invalid Explicit `KEYKEY_DATA_DIR`:** `kk_resolve_data_dir()` in [kk_core.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/kk_core.c#L476-L535) silently ignores an explicit `KEYKEY_DATA_DIR` / `KEYKEYWIN_DATA_DIR` lacking a lexicon and falls back to exe-relative/system paths.
  - **Expired Premise Cleared (Verified):** Dead `sed -i 's/^Icon=.*/Icon=keykey/'` patches removed from [Packaging/ubuntu/build-deb.sh](file:///d:/Projects/Antigravity/KeyKeyLinux/Packaging/ubuntu/build-deb.sh) and [Packaging/fedora/keykey.spec](file:///d:/Projects/Antigravity/KeyKeyLinux/Packaging/fedora/keykey.spec).
  - **Knowledge Registry Hygiene (Verified):** [LEARNINGS.md](file:///d:/Projects/Antigravity/KeyKeyLinux/docs/governance/LEARNINGS.md) (1 entry, live `Encoded owner:` `.github/workflows/ci-release.yml`) and [SYSTEM_KNOWLEDGE.md](file:///d:/Projects/Antigravity/KeyKeyLinux/docs/SYSTEM_KNOWLEDGE.md) (8 entries, all live `Reader:` controls) are within caps with zero `[RETIRED]` entries.
- **Lens 2.3 — Patch Debt & Repeat Approaches (`Active Violation` · `Strikes: 1`):**
  - Two consecutive run-stage failures (`task-4412`, `task-4421`) occurred while iterating on synthetic `fwlong.cin` check #7 in [keykey_cli.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/keykey_cli.c#L2639-L2690) instead of inspecting `to_fullwidth_ascii` / `alloc_fullwidth_ascii` in `kk_core.c`.
- **Lens 2.4 — Anti-Logic Drift (`Drift` · `Strikes: 1`):**
  - [keykey_cli.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/keykey_cli.c#L2684) omitted observed vs expected lengths in its failure diagnostic, masking the `1197 != 1200` truncation signature across both runs.
- **Lens 2.5 — Control Effectiveness (`Note` · `Strikes: 1`):**
  - **Control Audited:** Automatic 2-Failure Same-Method Halt (`asga-post-turn.cjs` / `asga-write-guard.cjs` + mandatory isolated `asga-sentry`).
  - **Enforcement Log Boundary:** Direct reads of `.antigravity/asga-enforcement.log` are denied by `asga-write-guard.cjs`; historical log counts are not directly measurable (`ABSENCE PROVES NOTHING`).
  - **Outcome:** Effective — halted a blind Attempt #3 test tweak and surfaced both the production `to_fullwidth_ascii` off-by-one bug and the latent `kk_resolve_data_dir()` silent fallback.

---

### 4. Workflow Backstop

- **Closed mission in window (`SyncKeyKeyWinV114`, `2026-12-31`):** Verified [Walkthrough_Artifact_SyncKeyKeyWinV114.md](file:///d:/Projects/Antigravity/KeyKeyLinux/docs/governance/archive/Walkthrough_Artifact_SyncKeyKeyWinV114.md) (`VERDICT: APPROVE`) backed by `asga-architect`, `System_Impact`, and `asga-poet`. Compliant.
- **Active mission (`LinuxPhilosophyAlignment`, `2027-01-01`):** Backed by `Reasoning_Artifact_LinuxPhilosophyAlignment.md`, `Implementation_Plan_LinuxPhilosophyAlignment.md`, and `System_Impact_LinuxPhilosophyAlignment.md`; Walkthrough + `asga-poet` approval remain owed upon verification pass.
- **Archive Sweep Required:** None.

---

### 5. Recommended Actions

1. **Unblock Attempt #3 via Method Shift (Immediate):** Write `docs/governance/Reasoning_Artifact_DirectFullwidthHeapTest.md` targeting `Linux/src/kk_core.c` (`to_fullwidth_ascii` exact per-byte room guard + `kk_linux_alloc_fullwidth_ascii` overflow check & export + `kk_resolve_data_dir` fail-fast on explicit invalid `KEYKEY_DATA_DIR`), replace `fwlong.cin` in `Linux/src/keykey_cli.c` with direct `n = 1` / `n = 1500` unit tests + built-in `BlendedMixed` `www.gov.hk` + Return full-width commit test with observed-vs-expected diagnostics, and run the full Ubuntu/Fedora/GUI/Poet verification suite.
2. **External `ASGA_ROOT` Deferred Row (Human Architect Decision, Non-Blocking):** Decide at the next public release whether to supply external `ASGA_ROOT` (`python3 -m asga check-release`) for `Tools/asga-deb-gate.sh` or retire the external Python dependency in favor of native CI gates.

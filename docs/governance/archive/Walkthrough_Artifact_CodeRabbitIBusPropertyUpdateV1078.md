# Walkthrough Artifact — CodeRabbit v1.0.78 Hardening (GNOME Shell 46 `ibus_engine_update_property` & Cached `IBusPropList`)

- **Plan & RCAs:** [Implementation_Plan_CodeRabbitIBusPropertyUpdateV1078.md](Implementation_Plan_CodeRabbitIBusPropertyUpdateV1078.md), [Reasoning_Artifact_CodeRabbitIBusPropertyUpdateV1078.md](Reasoning_Artifact_CodeRabbitIBusPropertyUpdateV1078.md), [System_Impact_CodeRabbitIBusPropertyUpdateV1078.md](System_Impact_CodeRabbitIBusPropertyUpdateV1078.md)

## 1. Mission & Scope

- **Verbatim Human Architect Request:** `go` — approve applying all three verified CodeRabbit CLI review findings on `v1.0.78` (`--base-commit 922d52b`):
  1. `major` (`Linux/src/ibus_engine.c:1074`): Retain `IBusPropList` on `KeyKeyEngine` and emit `ibus_engine_update_property()` for changed leaf properties (including `KeyKey.Rev.*` inside `KeyKey.Menu.ReverseLookup`) so GNOME Shell 46 (which disconnects `register-properties` after the first non-empty list) stays synced on keyboard, Floating Bar, and `property_activate` updates.
  2. `major` (`Linux/src/kk_core.c:2966`): Eliminate repeated custom `.cin` disk reads on `focus_in`, IM switches, mode toggles, and `property_activate` by caching `IBusPropList` and invoking `kk_linux_list_reverse_lookups()` only on initial build, UI language change, or custom `.cin` table set change.
  3. `minor` (`docs/governance/archive/Implementation_Plan_IBusMenuAndReverseLookupV1078.md:60`): Replace `git checkout -- .` with an explicit rollback procedure targeting `922d52b` that preserves unrelated local work.
- **Exclusions Verified:** Zero modifications in `EngineRust/` or `Ctrl+Space` key interception; local commit on `main` only (no `git tag`, no `git push`, no GitHub Release).

## 2. What Changed

- **Unified Built-In Generic `.cin` SSOT (`Linux/include/keykey_linux.h`, `Linux/src/kk_core.c`, `Linux/src/keykey_prefs.c`):** Exported `kk_linux_is_builtin_generic_module()` from `kk_core.c` and retired all duplicate built-in Generic `.cin` lists (`kk_linux_remove_cin` inline array, `keykey_prefs.c:is_builtin_generic`, and `ibus_engine.c`).
- **Cached `IBusPropList` & GNOME Shell 46 `ibus_engine_update_property()` (`Linux/src/ibus_engine.c`):**
  - Retained a `g_object_ref_sink`-owned `IBusPropList *prop_list`, `prop_ui_lang`, `prop_primary_im`, and unbounded heap-allocated `char *prop_custom_sig` (`alloc_custom_im_signature()`) on `KeyKeyEngine`, released cleanly in `keykey_engine_finalize()`.
  - Registered all known IMs (`visible = !suppressed`) and `KeyKey.Mode.Alpha` (`visible = !caps_lock_alphanumeric`), diff-updating changed leaf properties (including `KeyKey.Rev.*` children inside `KeyKey.Menu.ReverseLookup`) via `ibus_engine_update_property()`.
  - Rebuilds `engine->prop_list` whenever `!engine->prop_list` or `prop_custom_sig` changes (no `config_reloaded` gate and no 1024-byte cap), and triggers `sync_engine_properties(engine, 0)` + `kk_linux_signal_config_reload` on `Ctrl+\` IM cycling even when `ShouldUseNotifyWindow = false`.
- **GNOME Shell 46 Regression Coverage & Knowledge Banking (`Tools/smoke-linux.sh`, `docs/SYSTEM_KNOWLEDGE.md`, `docs/upstream-parity-plan.md`, `RUN_NOTES.md`, `changes/plan-2026-12-28-keykey-1078.json`, `docs/governance/archive/Implementation_Plan_IBusMenuAndReverseLookupV1078.md`):**
  - Added `ibus_engine_update_property` static grep and a live GNOME Shell 46 one-shot `register-properties` disconnect + recursive `update-property` simulation in `Tools/smoke-linux.sh` verifying Floating Bar restore, `ReverseLookup-Cantonese-Jyutping`, `Shift+Space` -> `KeyKey.Mode.FullWidth` roundtrip, and `Ctrl+\` IM cycling with `ShouldUseNotifyWindow = false`.
  - Banked Section 4 in `docs/SYSTEM_KNOWLEDGE.md` (`Reader: Tools/smoke-linux.sh`).
  - Refreshed `receipts/keykey-1.0.78.{benchmark,assurance}.json` for the rebuilt `.deb`.

## 3. Why This Is the Most Elegant Path

- Retaining one sunk `IBusPropList` on `KeyKeyEngine` with leaf-only `update_leaf_property()` diff updates solves both GNOME Shell 46 compatibility and `.cin` disk-rescan overhead in one place while keeping full compatibility with `ibus-ui-gtk3`, XFCE, and KDE panels.
- Exporting `kk_linux_is_builtin_generic_module()` consolidates every built-in Generic `.cin` predicate across the repo into one canonical owner.
- Independently audited by isolated read-only `asga-poet` subagent (`conversationId=992e4957-4d62-44e8-85b4-b3526ddc525b`); initial `REJECT` surfaced 3 real blockers (SSOT duplicate, `Ctrl+\` with `ShouldUseNotifyWindow = false`, and `config_reloaded` / 1024-byte `prop_custom_sig` truncation), all 3 were fixed and re-audited to `VERDICT: APPROVE` with zero blockers.

## 4. Verification Performed

- **Linux build & `.deb` staging (`keykey-ubuntu-dev`):** `./Tools/build-linux.sh` (zero warnings in `ibus_engine.c`) and `./Packaging/ubuntu/build-deb.sh` built `dist/keykey_1.0.78_amd64.deb` (`30622880` bytes, SHA-256 `967019ac91ea4471229baf01a9cf3531cf0bbf05937507bd75cb582957e2be7f`) and bare-filename `dist/SHA256SUMS.txt`; reinstalled cleanly (`Version: 1.0.78`).
- **Smoke & GNOME Shell 46 e2e (`keykey-ubuntu-dev`):** `./Tools/smoke-linux.sh` exited `0` (`SMOKE OK`), verifying GNOME Shell 46 one-shot `register-properties` disconnect + `update-property` for `KeyKey.UI.FloatingBar`, `KeyKey.Rev.ReverseLookup-Cantonese-Jyutping`, `KeyKey.IM.Generic-cj5-hk-cin`, `Shift+Space` -> `KeyKey.Mode.FullWidth` (`CHECKED` -> `UNCHECKED`), and `Ctrl+\` under `ShouldUseNotifyWindow = false`.
- **Synchronous post-receipt checks (`keykey-ubuntu-dev`):** `parity-selftest OK`, `updater-selftest OK`, `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline test_v1038_blended_mixed` (`1 passed; 0 failed`), `CRLF_COUNT=0`.
- **Hash-bound receipts:** `receipts/keykey-1.0.78.benchmark.json` (SHA-256 `473c1911f1c7b9df785829d74ee82100cd7dc9603d0e19f39599740600a89051`) and `receipts/keykey-1.0.78.assurance.json` (`advisory_only: true`, `await_human_release_approval`).
- **Live desktop visual verification (`BROWSER_HOST_FACTS`):** Upgraded `keykey-ubuntu-gui` (`pid 3374 /usr/libexec/ibus-engine-keykey --ibus`); `browser` subagent `0bfeee18-9555-4781-a8f2-743db565ba12` verified live on `http://127.0.0.1:6080` (`blocked_origins: none`, `final_step_31.png`) that Mousepad focus + `Shift+Space` cleanly toggles the Floating Bar `半` -> `全`.
- **CodeRabbit CLI re-reviews (`--base-commit 922d52b`):** Pass 1 (`task-1620`) returned `findings: 0`; final pass (`task-1691`) returned 1 verification question on `kk_linux_is_builtin_generic_module` linkage — already confirmed linked via `kk_core.o` in `Linux/Makefile` across all 5 executables (`task-1668`, exit `0`).
- **Enforcement log (`.antigravity/asga-enforcement.log`):** Two `06:39:52` and `06:47:56` `stop-check BLOCKED` entries occurred mid-mission while background tasks / prior `asga-poet` `REJECT` were being resolved; all superseded by fresh passing checks and final `asga-poet` `VERDICT: APPROVE`.

## 5. Deferred Items

- Existing open row in `docs/governance/DEFERRED.md` targeting `Tools/asga-deb-gate.sh` remains `open` solely because external `ASGA_ROOT` (`python3 -m asga`) is not bundled in this repository; `1.0.78` hash-bound receipts are refreshed and staged locally awaiting user testing and explicit human release approval.

## 6. Verdict

VERDICT: APPROVE

# Implementation Plan — CodeRabbit v1.0.78 Hardening (GNOME Shell 46 `ibus_engine_update_property` & Cached `IBusPropList`)

## 1. Verbatim Request & Scope Check

> go

(Human Architect approval following the verified CodeRabbit CLI review of `--base-commit 922d52b` to apply all three confirmed findings: (1) `major` GNOME Shell 46 `ibus_engine_update_property` + cached `IBusPropList` in `Linux/src/ibus_engine.c`, (2) `major` eliminating repeated `.cin` disk reads on `focus_in`/mode toggles by caching `IBusPropList` and refreshing custom `.cin` names only on config/UI-language changes, and (3) `minor` explicit `922d52b` rollback command in `docs/governance/Implementation_Plan_IBusMenuAndReverseLookupV1078.md`, plus matching GNOME Shell 46 `update-property` regression coverage in `Tools/smoke-linux.sh`, `.deb`/receipt refresh, CodeRabbit re-review, and local commit on `main` without pushing or tagging.)

- **Scope Check:** Bounded strictly to the 3 confirmed CodeRabbit findings and their verification/staging receipts. `EngineRust/` and `Ctrl+Space` key interception remain untouched; no `git tag`, `git push`, or GitHub Release.

## 2. Objective & Forensic Link

- **Objective:** Ensure every top-bar property change (IM switch, `中/英`, `Shift+Space` Full-Width, Simplified, Reverse Lookup, Floating Bar visibility, IM suppression, `caps_lock_alphanumeric`, and `UiLanguage`) updates GNOME Shell 46 live via `ibus_engine_update_property()` without re-reading custom `.cin` files on every `focus_in` or mode toggle.
- **Forensic RCA:** [Reasoning_Artifact_CodeRabbitIBusPropertyUpdateV1078.md](Reasoning_Artifact_CodeRabbitIBusPropertyUpdateV1078.md)
- **System Impact:** [System_Impact_CodeRabbitIBusPropertyUpdateV1078.md](System_Impact_CodeRabbitIBusPropertyUpdateV1078.md)

## 3. SSOT Map

- **Product Truth:** CodeRabbit CLI review (`--base-commit 922d52b`), GNOME Shell 46 `js/misc/ibusManager.js` + `js/ui/status/keyboard.js`, `libibus-1.0` `ibus_property_update` semantics, and `asga.policy.json`.
- **Plan:** `docs/governance/Implementation_Plan_CodeRabbitIBusPropertyUpdateV1078.md` + `docs/governance/System_Impact_CodeRabbitIBusPropertyUpdateV1078.md`.
- **Owners:**
  - Built-in Generic `.cin` module predicate SSOT: `Linux/include/keykey_linux.h` + `Linux/src/kk_core.c` (`kk_linux_is_builtin_generic_module`).
  - Cached `IBusPropList` & `ibus_engine_update_property` diff-updater: `Linux/src/ibus_engine.c`.
  - GNOME Shell 46 one-shot `register-properties` + `update-property` e2e verification: `Tools/smoke-linux.sh`.
- **Mirrors:** `docs/upstream-parity-plan.md`, `docs/SYSTEM_KNOWLEDGE.md`, `RUN_NOTES.md`, `changes/plan-2026-12-28-keykey-1078.json`, `receipts/keykey-1.0.78.{benchmark,assurance}.json`.
- **Retirement:**
  - Retire unconditional full `IBusPropList` rebuild + register-only `register_engine_properties()` in `Linux/src/ibus_engine.c` in favor of retained `engine->prop_list` + `sync_engine_properties()` emitting `ibus_engine_update_property()`.
  - Retire duplicated built-in Generic `.cin` module lists in `Linux/src/ibus_engine.c` (`is_builtin_generic_id`), `Linux/src/kk_core.c` (`kk_linux_remove_cin` inline `built_in[]`), and `Linux/src/keykey_prefs.c` (`is_builtin_generic` inline array), all delegated to `kk_linux_is_builtin_generic_module()`.

## 4. Planned Changes per File

- **Modify** `docs/governance/archive/Implementation_Plan_IBusMenuAndReverseLookupV1078.md` (edited before auto-archive): Fix line 60 rollback command to explicitly target `922d52b` without clobbering unrelated work.
- **Modify** `Linux/include/keykey_linux.h`, `Linux/src/kk_core.c`, `Linux/src/keykey_prefs.c`: Export `kk_linux_is_builtin_generic_module()` as the single SSOT owner and retire duplicate built-in Generic `.cin` ID lists in `kk_linux_remove_cin` and `keykey_prefs.c`.
- **Modify** `Linux/src/ibus_engine.c`: Retain `g_object_ref_sink`-owned `IBusPropList *prop_list` + `prop_ui_lang` + `prop_primary_im` + unbounded heap-allocated `char *prop_custom_sig` on `KeyKeyEngine`, free in `keykey_engine_finalize`, register all known IMs (`visible = !suppressed`) and `KeyKey.Mode.Alpha` (`visible = !caps_lock_alphanumeric`), call `kk_linux_is_builtin_generic_module()`, trigger `sync_engine_properties(engine, 0)` on `Ctrl+\` IM changes even when `ShouldUseNotifyWindow = false`, and rebuild whenever the custom `.cin` table set changes without gating on `config_reloaded`.
- **Modify** `Tools/smoke-linux.sh`: Add `ibus_engine_update_property` static grep and a GNOME Shell 46 one-shot `register-properties` disconnect + `update-property` simulation including the `Shift+Space` -> `KeyKey.Mode.FullWidth` `UNCHECKED` roundtrip and `Ctrl+\` IM cycling with `ShouldUseNotifyWindow = false`.
- **Modify** `docs/SYSTEM_KNOWLEDGE.md`, `docs/upstream-parity-plan.md`, `RUN_NOTES.md`, `changes/plan-2026-12-28-keykey-1078.json`, `receipts/keykey-1.0.78.{benchmark,assurance}.json`: Bank GNOME Shell 46 platform Hidden Truth (`Reader: Tools/smoke-linux.sh`), document `update-property` support, and refresh hash-bound `1.0.78` `.deb` receipts.

## 5. Anti-Overengineering Justification & Risks / Rollback

- Caching `engine->prop_list` directly on `KeyKeyEngine` with a minimal leaf diff-updater resolves both `major` findings in one place without modifying `kk_core.c` or adding global caches.
- **Risks:** GObject refcount mismanagement on `engine->prop_list` (mitigated via `g_object_ref_sink` on creation + `g_object_unref` in `finalize` and `rebuild`).
- **Rollback:** Explicitly restore affected paths from `922d52b` (`git restore --source=922d52b -- Linux/src/ibus_engine.c Tools/smoke-linux.sh docs/upstream-parity-plan.md RUN_NOTES.md changes/plan-2026-12-28-keykey-1078.json receipts/keykey-1.0.78.benchmark.json receipts/keykey-1.0.78.assurance.json`) or `git revert HEAD` without clobbering unrelated local work.

## 6. Verification Plan

1. `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, upgrade `.deb` in `keykey-ubuntu-dev` & `keykey-ubuntu-gui`, and run `./Tools/smoke-linux.sh` (`SMOKE OK`).
2. Refresh hash-bound `receipts/keykey-1.0.78.{benchmark,assurance}.json` and verify `CRLF_COUNT=0`.
3. Visual sanity check on live `keykey-ubuntu-gui` (`http://127.0.0.1:6080`) via `browser` subagent (`Model: "flash"`), cross-checked against `BROWSER_HOST_FACTS`.
4. Re-run CodeRabbit CLI review (`--base-commit 922d52b`) to confirm all 3 findings are resolved.
5. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.

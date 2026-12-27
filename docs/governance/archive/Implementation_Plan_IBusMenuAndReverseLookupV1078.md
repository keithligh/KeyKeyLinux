# Implementation Plan — Ubuntu IBus Top-Bar Property Menu & Unified Reverse-Lookup SSOT (v1.0.78)

## 1. Verbatim Request & Scope Check

> KeyKeyLinux v1.0.77 (922d52b) is already synced with KeyKeyWin v1.0.38 in EngineRust/ (no EngineRust sync or Ctrl+Space key interception change needed). Please fix two native Linux menu/UI parity gaps in a clean v1.0.78 round on main:
>
> 1. Wire the Ubuntu GNOME Top-Bar / IBus Property Menu in `Linux/src/ibus_engine.c`:
>    - Right now `keykey_engine_class_init` (`Linux/src/ibus_engine.c` around lines 1271–1286) does not implement `engine_class->property_activate`, and `keykey_engine_focus_in` / `keykey_engine_enable` never calls `ibus_engine_register_properties()`. If a user hides the Floating Bar (`ShouldShowFloatingBar = false`), they cannot switch sub-input methods or re-enable the Floating Bar from the Ubuntu top bar.
>    - Implement a full `IBusPropList` registered on `focus_in` (and refreshed whenever primary IM, mode toggles, reverse lookup, or config reload changes):
>      - Radio items for all unsuppressed enabled input methods (selecting active primary IM via `kk_linux_select_im` + updating Floating Bar & toast).
>      - Toggle/action items for `中/英` alphanumeric mode (when `!caps_lock_alphanumeric`), `全形模式 (Shift+Space)`, `簡體中文輸出`, `符號與罐頭訊息表`, `標點符號鍵盤`, `反查編碼` submenu, `顯示浮動語言列` (persisting `ShouldShowFloatingBar` in `com.keykeywin.KeyKey.plist`, signaling config reload, and immediately showing/hiding the Floating Bar), and `偏好設定...` (`keykey-preferences`).
>    - Implement `engine_class->property_activate` handling `PROP_STATE_CHECKED` cleanly for radio/toggle items (guarding against re-entrant `PROP_STATE_UNCHECKED` firing on radio deselection).
>
> 2. Unify the `反查編碼` (Reverse Lookup) Submenu SSOT across `Linux/src/keykey_ui.c`, `Linux/src/ibus_engine.c`, and `Linux/src/keykey_prefs.c`:
>    - In `Linux/src/keykey_ui.c` (`lines 973–1003`), the Floating Bar gear menu currently builds `反查編碼` from `kk_linux_list_ims_all(...)`, which maps both `SmartCantonese` and `Generic-NewYale-cin` to `ReverseLookup-Generic-NewYale-cin` (double-checking both rows), omits `ReverseLookup-Cantonese-Yale`, `ReverseLookup-Cantonese-SidneyLau`, `ReverseLookup-Cantonese-EduHK`, and `ReverseLookup-Cantonese-Jyutping`, and lists `simplex` / `simplex5-hk` entries not in `keykey_prefs.c`.
>    - Extract one shared C helper (used by `keykey_prefs.c`, `keykey_ui.c`, and `ibus_engine.c`'s `IBusPropList`) returning the exact canonical `ReverseLookup-*` options (`ReverseLookup-Generic-NewYale-cin`, `ReverseLookup-Cantonese-Yale`, `ReverseLookup-Cantonese-SidneyLau`, `ReverseLookup-Cantonese-EduHK`, `ReverseLookup-Generic-Relaxhk-cin`, `ReverseLookup-Generic-cj-cin`, `ReverseLookup-Generic-cj5-hk-cin`, `ReverseLookup-Generic-stroke5-cin`, `ReverseLookup-Mandarin-bpmf-cin`, `ReverseLookup-Mandarin-bpmf-cin-HanyuPinyin`, `ReverseLookup-Cantonese-Jyutping`, plus custom user `.cin` `ReverseLookup-<id>`), matching `EngineRust`'s `compute_reverse_lookup_tooltip`.
>
> 3. Pre-bump `KeyKeyLinux` to `v1.0.78`, add smoke/regression coverage in `Tools/smoke-linux.sh` verifying `property_activate` sub-IM switching + Floating Bar restore + canonical `ReverseLookup-*` selection, build locally, and stage for testing first (do NOT git push or publish release until I approve).

- **Scope Check:** Exact match to the three requested deliverables. `EngineRust/` and `Ctrl+Space` key interception remain untouched; no `git tag`, `git push`, or GitHub Release is performed.

## 2. Objective & Forensic Link

- **Objective:** Give Ubuntu users full top-bar/IBus menu control (including sub-IM switching and Floating Bar recovery when `ShouldShowFloatingBar = false`), unify all three `反查編碼` menus/combos under a single C SSOT helper in `kk_core.c`, and stage verified `KeyKeyLinux` `v1.0.78` locally.
- **Forensic RCA:** [Reasoning_Artifact_IBusMenuAndReverseLookupV1078.md](Reasoning_Artifact_IBusMenuAndReverseLookupV1078.md)
- **System Impact:** [System_Impact_IBusMenuAndReverseLookupV1078.md](System_Impact_IBusMenuAndReverseLookupV1078.md)

## 3. SSOT Map

- **Product Truth:** User request (`v1.0.78` Ubuntu IBus Property Menu + unified `ReverseLookup-*` SSOT), `EngineRust/src/engine.rs` (`compute_reverse_lookup_tooltip`), and `asga.policy.json`.
- **Plan:** `docs/governance/Implementation_Plan_IBusMenuAndReverseLookupV1078.md` + `docs/governance/System_Impact_IBusMenuAndReverseLookupV1078.md` + `changes/plan-2026-12-28-keykey-1078.json`.
- **Owners:**
  - Canonical `ReverseLookup-*` option catalog & matcher: `Linux/include/keykey_linux.h` + `Linux/src/kk_core.c` (`kk_linux_list_reverse_lookups`, `kk_linux_reverse_lookups_free`, `kk_linux_reverse_lookup_matches`).
  - Ubuntu GNOME Top-Bar / IBus `IBusPropList` & `property_activate`: `Linux/src/ibus_engine.c`.
  - Floating Bar gear menu & state-change callback: `Linux/include/keykey_ui.h` + `Linux/src/keykey_ui.c`.
  - Preferences General tab reverse-lookup combo: `Linux/src/keykey_prefs.c`.
  - Regression & e2e verification: `Linux/src/keykey_cli.c` (`--parity-selftest`) and `Tools/smoke-linux.sh`.
- **Mirrors:** `docs/upstream-parity-plan.md`, `README.md`, `README.en.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/ubuntu/build-deb.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`, `receipts/keykey-1.0.78.{benchmark,assurance}.json`, `docs/governance/DEFERRED.md`.
- **Retirement:**
  - Retire the divergent ad-hoc `kk_linux_list_ims_all` reverse-lookup loop in `Linux/src/keykey_ui.c` (`popup_gear_menu`).
  - Retire the duplicated hardcoded built-in `ReverseLookup-*` table in `Linux/src/keykey_prefs.c` (`fill_reverse_combo`).
  - Retire the stale static grep `strcmp(target, "BlendedMixed")` in `Tools/smoke-linux.sh:195` (replaced with checks enforcing the unified `kk_linux_list_reverse_lookups` SSOT across all 3 consumers and `engine_class->property_activate`).

## 4. Planned Changes per File

- **Modify** `Linux/include/keykey_linux.h`: Declare `KkReverseLookupOption`, `kk_linux_list_reverse_lookups`, `kk_linux_reverse_lookups_free`, `kk_linux_reverse_lookup_matches`.
- **Modify** `Linux/src/kk_core.c`: Implement canonical `kk_linux_list_reverse_lookups`, `kk_linux_reverse_lookups_free`, and `kk_linux_reverse_lookup_matches`.
- **Modify** `Linux/include/keykey_ui.h`: Add `void (*state_changed)(void *user);` callback to `KkUiCallbacks`.
- **Modify** `Linux/src/keykey_ui.c`: Consume `kk_linux_list_reverse_lookups` + `kk_linux_reverse_lookup_matches` in `popup_gear_menu`; signal config reload in `on_menu_reverse` and invoke `ui->cb.state_changed` in `on_menu_reverse` and `on_menu_float`.
- **Modify** `Linux/src/keykey_prefs.c`: Refactor `fill_reverse_combo` to consume `kk_linux_list_reverse_lookups`; bump `KEYKEY_APP_VERSION` to `"1.0.78"`.
- **Modify** `Linux/src/ibus_engine.c`: Implement `register_engine_properties()` and `keykey_engine_property_activate()`; wire `engine_class->property_activate`, `ui_state_changed`, and refreshes on `focus_in`, `enable`, IM/mode toggles, reverse lookup, Floating Bar visibility, and config reload.
- **Modify** `Linux/src/keykey_cli.c`: Add `kk_linux_list_reverse_lookups` + `kk_linux_reverse_lookup_matches` unit assertions in `--parity-selftest`.
- **Modify** `Tools/smoke-linux.sh`: Update static SSOT greps and extend live headless `weston` + `ibus-daemon` (`IBus.PanelService` + `ctx.property_activate`) test for Floating Bar restore, canonical `ReverseLookup-*` selection, and sub-IM switching with `PROP_STATE_UNCHECKED` radio-deselection guard.
- **Modify / Create** version & staging manifests: `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/ubuntu/build-deb.sh`, `README.md`, `README.en.md`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`, `changes/plan-2026-12-28-keykey-1078.json`, `docs/upstream-parity-plan.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `receipts/keykey-1.0.78.{benchmark,assurance}.json`, `docs/governance/DEFERRED.md`.

## 5. Anti-Overengineering Justification & Risks / Rollback

- Placing `kk_linux_list_reverse_lookups` in `kk_core.c` (already linked into all 5 Linux binaries) avoids adding new source files or build targets while eliminating three-way drift.
- **Risks:** `libibus-1.0` floating-ref double-free (`GInitiallyUnowned`), non-recursive `g_engine_lock` deadlock if locked inside `register_engine_properties`, and re-entrant `PROP_STATE_UNCHECKED` radio deselection events. All three are structurally prevented by design and tested live under `ibus-daemon`.
- **Rollback:** Explicitly restore `v1.0.78` paths from `922d52b` (`git restore --source=922d52b -- Linux/ Packaging/ Tools/ README.md README.en.md CHANGELOG.md RUN_NOTES.md asga.policy.json releases.json releases/keykey-deb.json docs/upstream-parity-plan.md`, or `git revert a95c294`) so staged/committed changes revert cleanly without clobbering unrelated local work.

## 6. Verification Plan

1. `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` (in `keykey-ubuntu-dev`).
2. `./Tools/build-linux.sh` and `./Packaging/ubuntu/build-deb.sh` (in `keykey-ubuntu-dev`, zero compiler warnings).
3. Upgrade `.deb` in `keykey-ubuntu-dev` (`dpkg -s keykey` -> `Version: 1.0.78`) and run `./Tools/smoke-linux.sh` (`SMOKE OK`).
4. Generate hash-bound `receipts/keykey-1.0.78.{benchmark,assurance}.json`.
5. Upgrade `keykey-ubuntu-gui` (`:6080`) to `dist/keykey_1.0.78_amd64.deb`, restart `ibus-daemon`, and visually verify the live `v1.0.78` UI via Antigravity's `browser` subagent (`Model: "flash"`) cross-checked against `BROWSER_HOST_FACTS`.
6. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.

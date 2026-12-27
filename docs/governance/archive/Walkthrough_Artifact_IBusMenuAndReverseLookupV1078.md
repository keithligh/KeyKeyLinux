# Walkthrough Artifact — Ubuntu IBus Top-Bar Property Menu & Unified Reverse-Lookup SSOT (v1.0.78)

- **Plan & RCAs:** [Implementation_Plan_IBusMenuAndReverseLookupV1078.md](Implementation_Plan_IBusMenuAndReverseLookupV1078.md), [Reasoning_Artifact_IBusMenuAndReverseLookupV1078.md](Reasoning_Artifact_IBusMenuAndReverseLookupV1078.md), [System_Impact_IBusMenuAndReverseLookupV1078.md](System_Impact_IBusMenuAndReverseLookupV1078.md)

## 1. Mission & Scope

- **Verbatim Human Architect Request:** Fix two native Linux menu/UI parity gaps in a clean `v1.0.78` round on `main` (keeping `EngineRust/` synced at `KeyKeyWin v1.0.38` and `Ctrl+Space` key interception untouched):
  1. Wire the Ubuntu GNOME Top-Bar / IBus Property Menu in `Linux/src/ibus_engine.c` (`IBusPropList` registered on `focus_in` and refreshed on primary IM, mode toggles, reverse lookup, Floating Bar visibility, and config reload changes; `engine_class->property_activate` with radio `PROP_STATE_UNCHECKED` deselection guard and `ShouldShowFloatingBar` recovery).
  2. Unify the `反查編碼` (Reverse Lookup) Submenu SSOT across `Linux/src/keykey_ui.c`, `Linux/src/ibus_engine.c`, and `Linux/src/keykey_prefs.c` via one shared C helper returning the exact 11 canonical `ReverseLookup-*` options plus custom user `.cin` `ReverseLookup-<id>` tables matching `EngineRust`'s `compute_reverse_lookup_tooltip`.
  3. Pre-bump `KeyKeyLinux` to `v1.0.78`, add smoke/regression coverage in `Tools/smoke-linux.sh` verifying `property_activate` sub-IM switching + Floating Bar restore + canonical `ReverseLookup-*` selection, build locally, and stage for testing first (no `git tag`, no `git push`, no GitHub Release).
- **Exclusions Verified:** Zero modifications in `EngineRust/` or `Ctrl+Space` key interception; no remote push or tag.

## 2. What Changed

- **Unified Reverse-Lookup SSOT (`Linux/include/keykey_linux.h`, `Linux/src/kk_core.c`):** Added `KkReverseLookupOption`, `kk_linux_list_reverse_lookups`, `kk_linux_reverse_lookups_free`, and `kk_linux_reverse_lookup_matches` returning Off (`""`), the exact 11 canonical `ReverseLookup-*` options (`NewYale` first, `Jyutping` last, matching `EngineRust/src/engine.rs:compute_reverse_lookup_tooltip`), and custom user `.cin` `ReverseLookup-<id>` entries sorted case-insensitively by filename while excluding `BlendedMixed` and built-in `simplex` / `simplex5-hk`.
- **Consumer Refactor (`Linux/src/keykey_prefs.c`, `Linux/include/keykey_ui.h`, `Linux/src/keykey_ui.c`):** Refactored `fill_reverse_combo` (`keykey_prefs.c`) and `popup_gear_menu` (`keykey_ui.c`) to consume `kk_linux_list_reverse_lookups` + `kk_linux_reverse_lookup_matches`, retiring the divergent hardcoded/ad-hoc loops; added `state_changed` callback on `KkUiCallbacks` so gear-menu Reverse Lookup and Floating Bar toggles signal reload and refresh the registered IBus property menu synchronously.
- **Ubuntu GNOME Top-Bar / IBus Property Menu (`Linux/src/ibus_engine.c`):** Implemented `register_engine_properties()` (enabled IM radio items with active badge symbol, `中/英` toggle when `!caps_lock_alphanumeric`, `全形模式 (Shift+Space)`, `簡體中文輸出`, `符號與罐頭訊息表`, `標點符號鍵盤`, canonical `反查編碼` submenu, `顯示浮動語言列` persisting `ShouldShowFloatingBar`, and `偏好設定...`) and `keykey_engine_property_activate()` (wired to `engine_class->property_activate`, ignoring `PROP_STATE_UNCHECKED` on radio deselection and applying idempotent target states for toggles). Refreshed on `focus_in`, `enable`, UI/mode callbacks, keystroke mode/IM/reload transitions, `property_activate`, and `on_reload_marker`.
- **Regression Coverage & `v1.0.78` Local Staging (`Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh`, `Linux/data/keykey.xml.in`, `Packaging/ubuntu/{debian/control,build-deb.sh}`, `README.md`, `README.en.md`, `docs/upstream-parity-plan.md`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`, `changes/plan-2026-12-28-keykey-1078.json`, `CHANGELOG.md`, `RUN_NOTES.md`, `receipts/keykey-1.0.78.{benchmark,assurance}.json`, `docs/governance/DEFERRED.md`):** Added isolated `kk_linux_list_reverse_lookups` unit checks in `--parity-selftest`, updated static SSOT greps, extended live headless `weston --xwayland` + `ibus-daemon` + `IBus.PanelService` e2e assertions, bumped version/manifests to `1.0.78`, and persisted hash-bound `1.0.78` receipts.

## 3. Why This Is the Most Elegant Path

- Centralizing `ReverseLookup-*` options in `kk_core.c` (already linked into all 5 Linux binaries) eliminates three-way drift between Preferences, the Floating Bar gear menu, and the IBus top-bar menu without introducing extra build units or runtime dependencies.
- Registering `IBusPropList` cleanly with `GInitiallyUnowned` floating-ref ownership, non-recursive `g_engine_lock` discipline, and radio `PROP_STATE_UNCHECKED` filtering gives Ubuntu GNOME users reliable top-bar sub-IM switching and Floating Bar recovery.
- Independently audited by isolated read-only `asga-poet` subagent (`conversationId=efd7c088-134d-4b3a-82a5-3e8ce4aa5bfd`), which returned `VERDICT: APPROVE` with zero blockers.

## 4. Verification Performed

- **Rust unit suite (`keykey-ubuntu-dev`):** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` — `106 passed, 0 failed`.
- **Linux build, `.deb` stage & upgrade (`keykey-ubuntu-dev`):** `./Tools/build-linux.sh` && `./Packaging/ubuntu/build-deb.sh` built all 5 binaries and `dist/keykey_1.0.78_amd64.deb` (`30451382` bytes, SHA-256 `04586b71f2c1373677e1c802d0cba6d3adc18d06ab1e8d52a47104c670f3adbc`) + bare-filename `dist/SHA256SUMS.txt`; `apt-get install -y --reinstall /workspace/dist/keykey_1.0.78_amd64.deb` installed `Version: 1.0.78`.
- **Smoke & regression suite (`keykey-ubuntu-dev`):** `./Tools/smoke-linux.sh` exited `0` (`SMOKE OK`), verifying `parity-selftest OK` (14 reverse-lookup entries = Off + 11 canonical + 2 custom `.cin` in filename order), static SSOT checks, and live `weston --xwayland` + `ibus-daemon` + `IBus.PanelService` e2e (`initial_hidden: False` -> `KeyKey.UI.FloatingBar` `CHECKED` -> `after_restore: True` + `ShouldShowFloatingBar = true`, `ReverseLookup-Cantonese-Jyutping` surviving `UNCHECKED` deselection guard, Wayland cursor reposition `(520, 366)`, and `Generic-cj5-hk-cin` sub-IM switch committing `唔該,你好,日`).
- **Hash-bound receipts:** `receipts/keykey-1.0.78.benchmark.json` (SHA-256 `38ba9f133be2f6067ec0794f80120b360aadfc34204cdfcaa5b5586f3f65bbfc`) and `receipts/keykey-1.0.78.assurance.json` (`recommendation: "await_human_release_approval"`, `advisory_only: true`).
- **Line endings:** `CRLF_COUNT=0` across all modified and newly created repo files.
- **Visual verification (`BROWSER_HOST_FACTS`):** `browser` subagent `0bfeee18-9555-4781-a8f2-743db565ba12` visited `http://127.0.0.1:6080` (`blocked_origins: none`, latest screenshot `browser_evidence/0bfeee18-9555-4781-a8f2-743db565ba12/final_step_19.png`). Verified live on upgraded `keykey-ubuntu-gui` (`keykey 1.0.78`) that the Floating Bar gear menu `反查編碼` submenu displays all 12 canonical items (`關閉反查` + 11 canonical `ReverseLookup-*` schemes) with zero duplicate `新耶魯` and zero `速成` rows. Note: the XFCE systray in the Docker companion desktop did not expose an interactive `ibus-ui-gtk3` tray popup on click; the IBus top-bar `IBusPropList` registration and `property_activate` flows are verified live over D-Bus via `IBus.PanelService` in `Tools/smoke-linux.sh`.
- **Enforcement log (`.antigravity/asga-enforcement.log`):** 1 `shell-guard BLOCKED python -c` during plan-mode header probe (replaced with header `grep`) and 2 `stop-check BLOCKED` entries while the background build was running / prior to `asga-poet` audit; all resolved by the passing `SMOKE OK` run and fresh `asga-poet` `VERDICT: APPROVE`.

## 5. Deferred Items

- Existing open row in `docs/governance/DEFERRED.md` targeting `Tools/asga-deb-gate.sh` remains `open` solely because external `ASGA_ROOT` (`python3 -m asga`) is not bundled in this repository; `1.0.78` hash-bound receipts are written and staged locally awaiting user testing and explicit human release approval.

## 6. Verdict

VERDICT: APPROVE

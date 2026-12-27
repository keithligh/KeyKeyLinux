# Reasoning Artifact — GNOME Shell 46 One-Shot `register-properties` & Cached `IBusPropList` Hardening (v1.0.78)

**Date:** 2026-12-28
**Repeat-Key:** problem=gnome-shell-46-one-shot-register-properties-and-cin-rescan · method=cached-ibus-proplist-with-leaf-ibus-engine-update-property
**Own-part:** Commit `a95c294` rebuilt a fresh `IBusPropList` and called only `ibus_engine_register_properties()` on every mode/IM/reverse-lookup/floating-bar refresh · confirmed as the cause (GNOME Shell 46 `js/misc/ibusManager.js` disconnects `register-properties` after the first non-empty list and listens only to `update-property`; rebuilding on every refresh also re-invoked `kk_linux_list_reverse_lookups` -> `kk_linux_custom_cin_localized_name`)

## 1. The Symptom

1. **GNOME Shell 46 ignores subsequent `register-properties` emissions:** After KeyKey registers its initial `IBusPropList`, toggling `Shift+Space` (Full-Width), `Shift` (`中/英`), `Ctrl+\` (sub-IM), `Ctrl+Alt+S` (Simplified), Reverse Lookup, or Floating Bar visibility leaves GNOME Shell 46's top-bar menu stale. Clicking a stale `PROP_TYPE_TOGGLE` switch then sends the already-active state and becomes a no-op.
2. **Repeated custom `.cin` disk reads on every refresh:** Every `focus_in`, IM switch, mode toggle, and `property_activate` rebuilt the entire `IBusPropList` from scratch, calling `kk_linux_list_reverse_lookups()` -> `kk_linux_custom_cin_localized_name()` and reading/decoding every custom `.cin` file from disk.
3. **Imprecise rollback command in prior plan:** `Implementation_Plan_IBusMenuAndReverseLookupV1078.md:60` cited `git checkout -- .`, which restores from the index rather than `922d52b` once staged or committed.

## 2. The Root Cause

1. GNOME Shell 46 (`js/misc/ibusManager.js`) registers a one-shot `'register-properties'` listener per engine switch and disconnects it upon receiving the first non-empty `IBusPropList`, delegating all subsequent property updates to `'update-property'` -> `keyboard.js:_ibusPropertyUpdated` -> `_updateSubProperty` -> `p.update(prop)`.
2. Live verification against Ubuntu 24.04's `libibus-1.0` confirmed `ibus_property_update(menu_prop, new_menu_prop)` updates scalar fields on `PROP_TYPE_MENU` without replacing `sub_props`, so individual leaf `IBusProperty` items (including `KeyKey.Rev.*` children inside `KeyKey.Menu.ReverseLookup`) must be updated via `ibus_engine_update_property()`.
3. `KeyKeyEngine` did not retain a sunk `IBusPropList *prop_list` cache, forcing both full `ibus_engine_register_properties()` re-emissions and repeated `.cin` rescans.

## 3. The Evidence

- CodeRabbit CLI review (`--base-commit 922d52b`) flagged 2 `major` findings (`Linux/src/ibus_engine.c:1074`, `Linux/src/kk_core.c:2966`) and 1 `minor` finding (`docs/governance/Implementation_Plan_IBusMenuAndReverseLookupV1078.md:60`).
- GNOME Shell 46 source (`https://raw.githubusercontent.com/GNOME/gnome-shell/46.0/js/misc/ibusManager.js` and `js/ui/status/keyboard.js`): `_engineChanged` disconnects `_registerPropertiesId` once `props.get(0)` is non-null; `_ibusPropertyUpdated` calls `_updateSubProperty(source.properties, prop)` recursively across `PROP_TYPE_MENU` children and calls `p.update(prop)`.
- Live `libibus-1.0` check in `keykey-ubuntu-dev`: `m1.update(m2)` returned `ok= True label= M2 sub0= A 0 sub1= None`, proving `PROP_TYPE_MENU` sub-property updates must target leaf `KeyKey.Rev.*` properties via `ibus_engine_update_property`.

## 4. The Resolution

1. Retain a `g_object_ref_sink`-owned `IBusPropList *prop_list` on `KeyKeyEngine` (freed in `keykey_engine_finalize`), registering all known IMs (`visible = !suppressed`) and `KeyKey.Mode.Alpha` (`visible = !caps_lock_alphanumeric`) so `ibus_engine_update_property` can toggle visibility, labels, symbols, and checked states live in GNOME Shell 46.
2. Add `sync_engine_properties(engine, force_register, config_reloaded)` to diff-update changed leaf properties in-place via `ibus_engine_update_property` with zero `.cin` disk reads on normal toggles and `focus_in`, calling `kk_linux_list_reverse_lookups` only on initial build, UI language change, or custom `.cin` table set change.
3. Extend `Tools/smoke-linux.sh` to simulate GNOME Shell 46's exact one-shot `register-properties` disconnect + `update-property` recursive updater, including the `Shift+Space` -> `KeyKey.Mode.FullWidth` `UNCHECKED` roundtrip.
4. Fix the rollback command in `Implementation_Plan_IBusMenuAndReverseLookupV1078.md` to explicitly target `922d52b`.

## 5. Knowledge Preservation

Encoded directly into `Tools/smoke-linux.sh`'s GNOME Shell 46 one-shot `register-properties` + `update-property` e2e test so any future regression away from `ibus_engine_update_property` fails CI/smoke immediately.

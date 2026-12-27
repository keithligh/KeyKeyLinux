# Reasoning Artifact — Ubuntu IBus Top-Bar Property Menu & Unified Reverse-Lookup SSOT (v1.0.78)

**Date:** 2026-12-28
**Repeat-Key:** problem=linux-ibus-property-menu-and-reverse-lookup-drift · method=ibus-register-properties-property-activate-and-kk-core-reverse-lookup-ssot
**Own-part:** Prior Linux frontend work wired Floating Bar gear-menu actions and Preferences `fill_reverse_combo` independently without registering an `IBusPropList` / `property_activate` handler in `Linux/src/ibus_engine.c` or sharing a single `ReverseLookup-*` list helper · confirmed as the cause (`ibus_engine.c:1271-1286` lacks `property_activate` and never calls `ibus_engine_register_properties`; `keykey_ui.c:973-1003` builds reverse-lookup rows from `kk_linux_list_ims_all` instead of `EngineRust`'s `compute_reverse_lookup_tooltip` target set)

## 1. The Symptom

1. **Missing Ubuntu GNOME Top-Bar / IBus Property Menu:** When a user hides the Floating Bar (`ShouldShowFloatingBar = false`), there is no Ubuntu GNOME top-bar / IBus panel menu to switch sub-input methods, toggle alphanumeric / full-width / simplified modes, open the Symbol Table / Punctuation Keyboard / Preferences, change Reverse Lookup, or re-enable the Floating Bar.
2. **Drifted & Broken `反查編碼` (Reverse Lookup) Submenu in Floating Bar Gear Menu:** Opening `反查編碼` from the Floating Bar gear menu double-checks both `智慧粵語` and `新耶魯` (both map to `ReverseLookup-Generic-NewYale-cin`), omits `ReverseLookup-Cantonese-Yale`, `ReverseLookup-Cantonese-SidneyLau`, `ReverseLookup-Cantonese-EduHK`, and `ReverseLookup-Cantonese-Jyutping`, and erroneously lists `Generic-simplex-cin` / `Generic-simplex5-hk-cin` entries not present in Preferences.

## 2. The Root Cause

1. `Linux/src/ibus_engine.c` never implemented `IBusEngineClass::property_activate` (`keykey_engine_class_init`, lines 1271–1286) and never built or registered an `IBusPropList` via `ibus_engine_register_properties()` on `focus_in` / `enable` or state transitions.
2. `Linux/src/keykey_ui.c` (`popup_gear_menu`, lines 973–1003) derived reverse-lookup choices by iterating `kk_linux_list_ims_all(ui->sess, 1, &rev_ims)` and rewriting a few module IDs inline, creating a second divergent authority separate from `Linux/src/keykey_prefs.c` (`fill_reverse_combo`, lines 1559–1591) and `EngineRust/src/engine.rs` (`compute_reverse_lookup_tooltip`, lines 2420–2605).

## 3. The Evidence

- `Linux/src/ibus_engine.c:1271-1286`: `keykey_engine_class_init` sets `process_key_event`, `enable`, `disable`, `focus_in`, `focus_out`, `reset`, `candidate_clicked`, `page_up`, `page_down`, `set_cursor_location`, and `set_content_type`, with no `property_activate` handler and zero references to `ibus_engine_register_properties`.
- `Linux/src/keykey_ui.c:973-1003`: `popup_gear_menu` maps `SmartCantonese -> Generic-NewYale-cin` while `Generic-NewYale-cin` is also present in `kk_linux_list_ims_all`, producing two rows with identical `ReverseLookup-Generic-NewYale-cin` keys, zero Cantonese romanization targets (`Yale`, `SidneyLau`, `EduHK`, `Jyutping`), and extraneous `simplex` / `simplex5-hk` rows.
- `Linux/src/keykey_prefs.c:1559-1591`: `fill_reverse_combo` hardcodes the exact 11 canonical `ReverseLookup-*` options + custom `.cin` entries independently of `keykey_ui.c`.
- `EngineRust/src/engine.rs:2420-2605`: `compute_reverse_lookup_tooltip` resolves `"Cantonese-Yale"`, `"Cantonese-Jyutping"`, `"Cantonese-SidneyLau"`, `"Cantonese-EduHK"`, `"Mandarin-bpmf-cin"`, `"Mandarin-bpmf-cin-HanyuPinyin"`, and any `.cin` table via `lookup_cin_table(target)` after stripping `"ReverseLookup-"`.
- `/usr/include/ibus-1.0/ibusproperty.h`: Confirms `PROP_TYPE_NORMAL`, `PROP_TYPE_TOGGLE`, `PROP_TYPE_RADIO`, `PROP_TYPE_MENU`, `PROP_TYPE_SEPARATOR`, `PROP_STATE_UNCHECKED`, `PROP_STATE_CHECKED`, `ibus_property_new`, `ibus_property_set_symbol`, and `GInitiallyUnowned` floating-reference sinking semantics.

## 4. The Resolution

1. Extract one shared C SSOT helper (`kk_linux_list_reverse_lookups`, `kk_linux_reverse_lookups_free`, `kk_linux_reverse_lookup_matches`) in `Linux/include/keykey_linux.h` and `Linux/src/kk_core.c` returning Off (`""`), the exact 11 canonical `ReverseLookup-*` options matching `EngineRust`'s `compute_reverse_lookup_tooltip`, and custom user `.cin` `ReverseLookup-<id>` tables in case-insensitive filename order, and wire all three consumers (`keykey_prefs.c`, `keykey_ui.c`, `ibus_engine.c`) to it.
2. Implement `register_engine_properties()` and `keykey_engine_property_activate()` in `Linux/src/ibus_engine.c`, registering the complete `IBusPropList` on `focus_in` / `enable` and refreshing on primary IM, mode toggle, reverse lookup, Floating Bar visibility, and config reload changes while guarding `PROP_TYPE_RADIO` handlers against re-entrant `PROP_STATE_UNCHECKED` deselection events.
3. Add deterministic unit tests in `keykey-cli --parity-selftest` and live headless `weston` + `ibus-daemon` (`IBus.PanelService` + `ctx.property_activate`) regression tests in `Tools/smoke-linux.sh`, and stage `KeyKeyLinux` `v1.0.78` locally.

## 5. Knowledge Preservation

No new `docs/SYSTEM_KNOWLEDGE.md` entry is needed beyond encoding the `IBusPropList`, `property_activate`, and `kk_linux_list_reverse_lookups` invariants directly as automated checks in `Linux/src/keykey_cli.c` (`--parity-selftest`) and `Tools/smoke-linux.sh`.

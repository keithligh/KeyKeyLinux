# System Impact — Ubuntu IBus Top-Bar Property Menu & Unified Reverse-Lookup SSOT (v1.0.78)

## Surfaces Touched

- **Shared Linux Core:** `Linux/include/keykey_linux.h`, `Linux/src/kk_core.c`
- **IBus Engine:** `Linux/src/ibus_engine.c`
- **Floating Bar & Gear Menu UI:** `Linux/include/keykey_ui.h`, `Linux/src/keykey_ui.c`
- **Preferences UI:** `Linux/src/keykey_prefs.c`
- **CLI Self-Test & Smoke Harness:** `Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh`
- **Version, Packaging, Docs & Staging Receipts:** `Linux/data/keykey.xml.in`, `Packaging/ubuntu/{debian/control,build-deb.sh}`, `README.md`, `README.en.md`, `docs/upstream-parity-plan.md`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`, `changes/plan-2026-12-28-keykey-1078.json`, `CHANGELOG.md`, `RUN_NOTES.md`, `receipts/keykey-1.0.78.{benchmark,assurance}.json`, `docs/governance/DEFERRED.md`

## Consumers Traced

- `kk_core.o` is linked into all 5 binaries (`keykey-cli`, `keykey-pad`, `keykey-preferences`, `keykey-setup`, `ibus-engine-keykey`). Adding `kk_linux_list_reverse_lookups`, `kk_linux_reverse_lookups_free`, and `kk_linux_reverse_lookup_matches` is purely additive on the header and consumed by `keykey_prefs.c`, `keykey_ui.c`, `ibus_engine.c`, and `keykey_cli.c`.
- `KkUiCallbacks` in `Linux/include/keykey_ui.h` is zero-initialized via designated initializers in `ibus_engine.c` and `keykey_pad.c`; adding optional `void (*state_changed)(void *user)` preserves `NULL` safety in `keykey_pad.c` while allowing `ibus_engine.c` to refresh `IBusPropList` synchronously when the Floating Bar gear menu changes Reverse Lookup or `ShouldShowFloatingBar`.
- `Tools/smoke-linux.sh:195` previously grepped `strcmp(target, "BlendedMixed")` in `Linux/src/keykey_ui.c`; updated to enforce the new shared `kk_linux_list_reverse_lookups` SSOT across all three consumers plus `engine_class->property_activate`.

## Cascade Risks

1. **`libibus-1.0` `GInitiallyUnowned` Floating Refs:** Calling `g_object_unref` on floating `IBusText*`, `IBusProperty*`, or `IBusPropList*` objects passed to `ibus_property_new`, `ibus_property_set_symbol`, `ibus_prop_list_append`, or `ibus_engine_register_properties` would trigger `GObject-CRITICAL` double-frees. Mitigated by letting IBus sink all floating refs without extra `g_object_unref`.
2. **Re-entrant `PROP_STATE_UNCHECKED` Radio Deselection Events:** GTK/IBus panels emit `property_activate(old_key, PROP_STATE_UNCHECKED)` alongside `property_activate(new_key, PROP_STATE_CHECKED)` when switching radio items. Mitigated by returning early whenever `prop_state != PROP_STATE_CHECKED` for all `KeyKey.IM.*` and `KeyKey.Rev.*` radio keys, while using idempotent target-state comparisons for `PROP_TYPE_TOGGLE` keys.
3. **Non-Recursive `g_engine_lock` Mutex:** `keykey_engine_process_key_event` holds `g_engine_lock`; `register_engine_properties` must not acquire `g_engine_lock` internally so keyboard-triggered IM/mode toggles cannot deadlock.
4. **D-Bus Churn on Keystrokes:** `register_engine_properties` is called in `keykey_engine_process_key_event` only when `alphanumeric`, `full_width`, `is_sc`, `reload_gen`, or `status_toast` changes, avoiding per-keystroke D-Bus registrations during normal typing.

## Verification Evidence

- Rust core unit tests (`cargo test --lib --offline`)
- Clean native Linux build + `.deb` packaging (`./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`)
- Expanded `keykey-cli --parity-selftest` + live headless `weston` / `ibus-daemon` (`IBus.PanelService` + `ctx.property_activate`) smoke suite (`./Tools/smoke-linux.sh` -> `SMOKE OK`)
- Hash-bound `receipts/keykey-1.0.78.{benchmark,assurance}.json`
- Live noVNC desktop visual check (`browser` subagent cross-checked against `BROWSER_HOST_FACTS`)
- Independent `asga-poet` audit (`Walkthrough_Artifact_IBusMenuAndReverseLookupV1078.md` -> `VERDICT: APPROVE`)

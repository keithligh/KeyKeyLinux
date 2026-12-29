# System Impact — CodeRabbit v1.0.78 Hardening (GNOME Shell 46 `ibus_engine_update_property` & Cached `IBusPropList`)

## Surfaces Touched

- **Shared Core & Preferences:** `Linux/include/keykey_linux.h`, `Linux/src/kk_core.c`, `Linux/src/keykey_prefs.c`
- **IBus Engine:** `Linux/src/ibus_engine.c`
- **Smoke & Regression Harness:** `Tools/smoke-linux.sh`
- **Docs, Plan & Staging Receipts:** `docs/governance/Implementation_Plan_IBusMenuAndReverseLookupV1078.md`, `docs/SYSTEM_KNOWLEDGE.md`, `docs/upstream-parity-plan.md`, `RUN_NOTES.md`, `changes/plan-2026-12-28-keykey-1078.json`, `receipts/keykey-1.0.78.{benchmark,assurance}.json`

## Consumers Traced

- `ibus-engine-keykey` (`Linux/src/ibus_engine.c`) communicates exclusively with `ibus-daemon` over D-Bus; its `IBusPropList` property keys (`KeyKey.IM.*`, `KeyKey.Mode.*`, `KeyKey.Tool.*`, `KeyKey.Menu.ReverseLookup`, `KeyKey.Rev.*`, `KeyKey.UI.FloatingBar`, `KeyKey.Action.Preferences`) remain 100% compatible with both GNOME Shell 46 (`one-shot register-properties` + `update-property`) and non-GNOME panels (`ibus-ui-gtk3`, XFCE, KDE).
- `kk_core.c` (`kk_linux_list_reverse_lookups`) signature and behavior are unchanged; `ibus_engine.c` now invokes it only on initial property list build, UI language change, or custom `.cin` table set change.

## Cascade Risks

1. **GObject Floating Reference Ownership:** `engine->prop_list` is sunk immediately via `g_object_ref_sink` when constructed so `ibus_engine_register_properties` and `ibus_engine_update_property` borrow without consuming KeyKeyEngine's reference, and `keykey_engine_finalize` releases it cleanly.
2. **Dynamic Custom `.cin` Import / Removal:** Detected on config reload via `compute_custom_im_signature` (in-memory `kk_linux_list_ims_all`, zero `.cin` disk reads); rebuilds `engine->prop_list` when the custom table set changes.
3. **`PROP_TYPE_MENU` Sub-Property Updates:** Verified against Ubuntu 24.04 `libibus-1.0` that `ibus_property_update` on a parent `PROP_TYPE_MENU` does not replace `sub_props`; leaf `KeyKey.Rev.*` items are updated individually via `ibus_engine_update_property`, matching GNOME Shell 46 `_updateSubProperty`.

## Verification Evidence

- Clean Linux rebuild & `.deb` staging (`dist/keykey_1.0.78_amd64.deb`)
- `./Tools/smoke-linux.sh` (`SMOKE OK`, including GNOME Shell 46 one-shot `register-properties` + `update-property` & `Shift+Space` -> `KeyKey.Mode.FullWidth` roundtrip)
- Refreshed `receipts/keykey-1.0.78.{benchmark,assurance}.json` + live `keykey-ubuntu-gui` visual verification (`BROWSER_HOST_FACTS`)
- CodeRabbit CLI re-review (`--base-commit 922d52b`) + independent `asga-poet` `VERDICT: APPROVE`

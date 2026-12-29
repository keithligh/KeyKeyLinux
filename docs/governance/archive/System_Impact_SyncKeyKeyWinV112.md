# System Impact — Sync KeyKeyLinux to Upstream KeyKeyWin `v1.1.2` (`6dfd8ce`)

## 1. Surfaces Touched

- **Shared Rust Engine (`EngineRust/` & `Tools/BuildDatabase.py`):**
  - `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock`, `EngineRust/src/{engine.rs, ffi.rs, klm.rs, bin/cooker.rs}`, `Tools/BuildDatabase.py`.
  - `EngineRust/src/linux_ffi.rs`, `EngineRust/src/linux_text.c`, `EngineRust/build.rs`, `include/keykey_engine_ffi.h`, `DataTables/Relaxhk.cin`, and `Databases/KeyKeyLexicon.klm` are **untouched**.
- **Linux Core & Native GTK 3 / IBus Frontend (`Linux/`):**
  - `Linux/include/{keykey_linux.h, keykey_ui.h}`, `Linux/src/{kk_core.c, keykey_ui.c, ibus_engine.c, keykey_prefs.c, keykey_pad.c, keykey_setup.c, keykey_cli.c}`, `Linux/data/keykey.xml.in`.
- **Packaging, Release Gates, Tests & Documentation:**
  - `Packaging/ubuntu/debian/control`, `Packaging/fedora/keykey.spec`, `Tools/{smoke-linux.sh, asga-deb-gate.sh}`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-30-keykey-112.json`, `receipts/keykey-1.1.2.{benchmark,assurance}.json`, `docs/assets/badge-release.svg`, `docs/upstream-parity-plan.md`, `docs/SYSTEM_KNOWLEDGE.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `README.md`, `README.en.md`.

## 2. Consumers Traced

1. **`encode_appearance` wire format (`EngineRust/src/ffi.rs`):**
   - Sole consumer in repo: `kk_linux_get_appearance()` in `Linux/src/kk_core.c` -> consumed by `kk_core.c` (`handle_key_ex_inner`), `keykey_ui.c` (`popup_gear_menu`, `on_bar_draw`, `on_bar_tooltip`), `ibus_engine.c` (`build_engine_prop_list`, `sync_engine_properties`, `keykey_engine_property_activate`), and `keykey_prefs.c` (`run_prefs_sync_selftest`).
2. **`ToggleFullWidthWithShiftSpace` plist key (`com.keykeywin.KeyKey.plist`):**
   - Loaded by `EngineRust/src/engine.rs` (`EngineRuntime`, default `false`) and `Linux/src/keykey_prefs.c` (`load_all`, default `0`).
   - Saved atomically via `kk_linux_plist_write` in `Linux/src/keykey_prefs.c` (`save_all`), preserved across live UI language switches in `LivePrefs`.
3. **Hardware Caps Lock & `[ A ]` indicator state:**
   - Single predicate `kk_linux_is_caps_lock_upper` in `Linux/src/kk_core.c`, driven by `GdkKeymap` (`kk_ui_hw_caps_lock_on` + `"state-changed"` signal) and `ST_LOCK` in `kk_linux_handle_key_ex`.
   - Consumed by Floating Bar (`Linux/src/keykey_ui.c`: neutral `[ A ]` pill + localized `"Caps Lock"` hover tooltip + click hint bubble), GNOME Top-Bar (`Linux/src/ibus_engine.c`: `"A"` symbol + `KeyKey.Mode.Alpha` guard), and Typing Pad (`Linux/src/keykey_pad.c`).
4. **Version `1.1.2` consumers:**
   - `KEYKEY_APP_VERSION` (`Linux/src/keykey_prefs.c`) -> read by `Packaging/ubuntu/build-deb.sh`, `Packaging/fedora/build-rpm.sh`, `Tools/asga-deb-gate.sh`, `.github/workflows/ci-release.yml` (compared against `Packaging/ubuntu/debian/control`, `Linux/data/keykey.xml.in`, `EngineRust/Cargo.toml`, and upstream `KeyKeyWin` latest tag `v1.1.2`).
   - `asga.policy.json` -> enforces `README.md` token `keykey_1.1.2_amd64.deb`.

## 3. Cascade Risks

- **Existing tests assuming `Shift + Space` is enabled by default:** Both `Linux/src/keykey_cli.c` (`--parity-selftest`) and `Tools/smoke-linux.sh` (Weston + IBus e2e) previously sent `Shift + Space` without setting `ToggleFullWidthWithShiftSpace = true`; both are updated to test default-off first and then opted-in `true` + rollover suppression.
- **GNOME Shell 46 `KeyKey.Mode.Alpha` optimistic toggle state:** When Caps Lock is ON and a user clicks `KeyKey.Mode.Alpha` trying to flip `0 -> 1`, `ibus_engine.c` must explicitly emit `ibus_engine_update_property` to snap the GNOME switch back to `PROP_STATE_UNCHECKED`.
- **Shared `/workspace/EngineRust/target` across Ubuntu 24.04 & Fedora 41 containers:** Stashing `/workspace/build` to `/tmp/ubuntu-build-cache` before Fedora build and restoring afterward avoids rebuilding Ubuntu artifacts twice while validating both distros cleanly.

## 4. Verification Evidence

- Recorded upon completion in `docs/governance/Walkthrough_Artifact_SyncKeyKeyWinV112.md` and `receipts/keykey-1.1.2.{benchmark,assurance}.json`.

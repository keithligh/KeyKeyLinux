# Implementation Plan — Sync KeyKeyLinux to Upstream KeyKeyWin `v1.1.2` (`6dfd8ce`)

## 1. Verbatim Request & Scope Check

> Sync KeyKeyLinux to upstream KeyKeyWin tag `v1.1.2` (https://github.com/keithligh/KeyKeyWin, commit `6dfd8ce`) and bump version to `1.1.2`:
>
> 1. Shared Rust Engine & FFI (`EngineRust/`, `Tools/BuildDatabase.py`):
>    - Pull `EngineRust/` (`src/engine.rs`, `src/ffi.rs`, `src/klm.rs`, `src/bin/cooker.rs`, `Cargo.toml`, `Cargo.lock`) and `Tools/BuildDatabase.py` from `KeyKeyWin` tag `v1.1.2`.
>    - Do NOT edit `DataTables/Relaxhk.cin` and no linguistic KLM recook is needed (metadata version string only).
>    - Decode the new 1-byte boolean `toggle_full_width_with_shift_space` (default `false`, plist key `ToggleFullWidthWithShiftSpace`) appended at EOF of `ffi.rs::encode_appearance`.
>
> 2. Linux IBus / Fcitx5 Frontend & Preferences Parity (`v1.1.2`):
>    - Preserve `Caps Lock -> uppercase A-Z` (`MOD_CAPSLOCK`) when `EnablesCapsLockAsAlphanumericModeToggle == false`, and display an honest neutral `[ A ]` indicator (with localized `"Caps Lock"` tooltip) on the floating bar / tray icon whenever hardware Caps Lock is ON in Chinese mode (`!capsLockAlphanumeric && !isAlphanumericMode`), without flipping the IME open/close state. Clicking `[ A ]` clears any underlying English latch without flipping `false -> true`.
>    - Eliminate the `Caps Lock + Shift` 2x2 trap: when `IgnoreShiftAsAlphanumericModeToggleKey == false`, `!capsLockAlphanumeric`, and `capsLockOn == true`, block bare `Shift` tap from flipping `alphanumericMode` `false -> true` underneath Caps Lock (still allowing `true -> false`).
>    - Make `Shift + Space` Full/Half-Width toggling opt-in (`ToggleFullWidthWithShiftSpace`, default `false`): add the General Preferences checkbox (`使用 Shift + 空白鍵切換全形／半形` / `使用 Shift + 空格键切换全角／半角` / `Shift + Space toggles Full / Half Width`), show `(Shift+Space)` in popup menus only when enabled, and track combined Left/Right `Shift` holds (`LShift`/`RShift`) so held-`Shift` typing rollover (e.g. `Shift + I` followed by `Space`, including overlapping L/R Shift holds) never toggles Full-Width even when opted in.
>    - Ensure fresh-install Quick Start / UI text directs users to `[半/全]` rather than disabled-by-default `Shift + Space`.
>
> 3. Verification:
>    - Run `cargo test` (`test_v112_toggle_full_width_with_shift_space_default_and_reload`) and all Linux frontend/preferences tests, update release notes to `1.1.2`, and commit locally on `main` for testing before pushing.

**Scope Check:** Direct 1:1 upstream sync (`KeyKeyWin@v1.1.2`, `6dfd8ce591c9a778b352666ad0cdd8947c012c36`) plus native Linux IBus + GTK 3 + Preferences parity (`KeyKeyLinux` uses IBus + GTK 3; no Fcitx5 module exists in this repository). Local commit on `main` only — no `git tag` and no `git push`.

## 2. Objective & Forensic Link

- **Objective:** Sync `KeyKeyLinux` shared Rust engine and `Tools/BuildDatabase.py` to upstream `KeyKeyWin@v1.1.2`, implement full native Linux IBus / GTK 3 / Preferences parity for `ToggleFullWidthWithShiftSpace`, held-`Shift` rollover suppression, neutral `[ A ]` Caps Lock indicator + tooltip, and `Caps Lock + Shift` 2x2 trap elimination, bump version metadata to `1.1.2`, and verify across Ubuntu 24.04 and Fedora 41.
- **Forensic Link:** New upstream sync feature — no RCA required. Checked `docs/governance/LEARNINGS.md`: upstream `KeyKeyWin` leads the version number and has now tagged `v1.1.2` (`6dfd8ce`), so bumping `KeyKeyLinux` to `1.1.2` strictly obeys the version-ceiling rule.

## 3. SSOT Map

| Slot | Authoritative Owner / Target |
| :--- | :--- |
| **Product Truth** | Upstream `https://github.com/keithligh/KeyKeyWin` tag `v1.1.2` (`6dfd8ce591c9a778b352666ad0cdd8947c012c36`), upstream `docs/CROSS_PLATFORM_SYNC.md` (`v1.1.2` entry), `asga.policy.json`, `AGENTS.md` |
| **Plan** | `docs/governance/Implementation_Plan_SyncKeyKeyWinV112.md`, `docs/governance/System_Impact_SyncKeyKeyWinV112.md` |
| **Owners** | `EngineRust/src/{engine.rs, ffi.rs, klm.rs, bin/cooker.rs}`, `EngineRust/Cargo.{toml,lock}`, `Tools/BuildDatabase.py`, `Linux/include/{keykey_linux.h, keykey_ui.h}`, `Linux/src/{kk_core.c, keykey_ui.c, ibus_engine.c, keykey_prefs.c, keykey_pad.c, keykey_setup.c, keykey_cli.c}`, `Packaging/ubuntu/debian/control`, `Packaging/fedora/keykey.spec`, `Linux/data/keykey.xml.in` |
| **Mirrors** | `Tools/{smoke-linux.sh, asga-deb-gate.sh}`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-30-keykey-112.json`, `receipts/keykey-1.1.2.{benchmark,assurance}.json`, `docs/assets/badge-release.svg`, `docs/upstream-parity-plan.md`, `docs/SYSTEM_KNOWLEDGE.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `README.md`, `README.en.md` |
| **Retirement** | None (all changes are additive or in-place SSOT updates; `DataTables/Relaxhk.cin`, `Databases/KeyKeyLexicon.klm`, and `include/keykey_engine_ffi.h` remain untouched) |

## 4. Planned Changes per File

- **Modify** `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock`: Bump crate version `1.1.1` -> `1.1.2`.
- **Modify** `EngineRust/src/engine.rs`: Add `toggle_full_width_with_shift_space: bool` (default `false`) to `AppearanceSettings`, load `ToggleFullWidthWithShiftSpace` in `EngineRuntime`, and add `test_v112_toggle_full_width_with_shift_space_default_and_reload`.
- **Modify** `EngineRust/src/ffi.rs`: Append trailing 1-byte boolean `a.toggle_full_width_with_shift_space as u8` at EOF of `encode_appearance`.
- **Modify** `EngineRust/src/klm.rs`, `EngineRust/src/bin/cooker.rs`, `Tools/BuildDatabase.py`: Update fallback version strings to `1.1.2-win11` / `1.1.2-win11-2026`.
- **Modify** `Linux/include/keykey_linux.h`, `Linux/include/keykey_ui.h`: Add `toggle_full_width_with_shift_space` to `KkAppearance`, `lshift_held`/`rshift_held`/`shift_used_during_hold`/`caps_lock_on` to `KkLinuxSession`, and declare `kk_linux_reset_shift_hold`, `kk_linux_is_caps_lock_upper`, `kk_linux_click_alpha_indicator`, and `kk_ui_hw_caps_lock_on`.
- **Modify** `Linux/src/kk_core.c`: Decode trailing appearance byte, track L/R Shift holds + rollover guard, enforce `Caps Lock + Shift` 2x2 guard, gate `Shift + Space` on `toggle_full_width_with_shift_space && !shift_used_during_hold`, preserve full-width space on idle `Shift+Space` when full-width is active, track hardware Caps Lock state + `XK_CAPS_LOCK` refresh, and implement `kk_linux_click_alpha_indicator`.
- **Modify** `Linux/src/keykey_ui.c`: Implement `kk_ui_hw_caps_lock_on` + `GdkKeymap::state-changed` listener, draw neutral `[ A ]` pill with localized `"Caps Lock"` hover tooltip when `kk_linux_is_caps_lock_upper`, position unfocused Caps Lock tooltip near Floating Bar, and conditionally append `(Shift+Space)` in gear menu.
- **Modify** `Linux/src/ibus_engine.c`, `Linux/src/keykey_pad.c`, `Linux/src/keykey_setup.c`: Wire `kk_linux_click_alpha_indicator`, `kk_linux_reset_shift_hold`, live Caps Lock sync on focus/enable/key events, GNOME Top-Bar `"A"` symbol + `KeyKey.Mode.Alpha` rejection guard + dynamic `KeyKey.Mode.FullWidth` label, and `[半/全]` Quick Start / Typing Pad guidance.
- **Modify** `Linux/src/keykey_prefs.c`: Bump `KEYKEY_APP_VERSION` to `"1.1.2"`, add General tab `ToggleFullWidthWithShiftSpace` checkbox + `LivePrefs` + `load_all`/`save_all`, and add round-trip assertion in `--prefs-sync-selftest`.
- **Modify** `Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh`: Add full `v1.1.2` regression coverage (`ToggleFullWidthWithShiftSpace` default/opt-in/rollover/overlapping L+R Shift, `Caps Lock` uppercase + `[ A ]` + `Shift` 2x2 guard + `[ A ]` click, GNOME Top-Bar dynamic FullWidth label & `"A"` symbol).
- **Modify / Create** Version & release mirrors: `Packaging/ubuntu/debian/control`, `Packaging/fedora/keykey.spec`, `Linux/data/keykey.xml.in`, `Tools/asga-deb-gate.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-30-keykey-112.json` (Create), `receipts/keykey-1.1.2.{benchmark,assurance}.json` (Create), `docs/assets/badge-release.svg`, `docs/upstream-parity-plan.md`, `docs/SYSTEM_KNOWLEDGE.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `README.md`, `README.en.md`.

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Justification:** Single shared predicate (`kk_linux_is_caps_lock_upper`) and single alpha-click handler (`kk_linux_click_alpha_indicator`) in `kk_core.c` eliminate duplicated Caps Lock logic across `keykey_ui.c`, `ibus_engine.c`, and `keykey_pad.c`. Zero new IPC protocols, zero new files in `Linux/src/`, zero C FFI signature churn.
- **Risks & Mitigations:**
  - *Headless Weston vs XKB Caps Lock sync:* `sess->caps_lock_on` syncs from `GdkKeymap` on focus/enable/state-changed AND from key event `ST_LOCK`, ensuring both real desktop sessions and synthetic D-Bus `IBus.ModifierType.LOCK_MASK` tests work deterministically.
  - *Rollback:* Purely local edits on `main` prior to push; `git reset --hard 1f0a390` cleanly reverts if needed.

## 6. Verification Plan

1. `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` in `keykey-ubuntu-dev` (`114` passed, including `test_v112_toggle_full_width_with_shift_space_default_and_reload`).
2. Ubuntu 24.04 (`keykey-ubuntu-dev`): `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `dpkg -i`, `./Tools/smoke-linux.sh` (`SMOKE OK`).
3. Fedora 41 (`keykey-fedora-dev`): `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh`, `dnf upgrade -y`, `./Tools/smoke-linux.sh` (`SMOKE OK`).
4. Unified `dist/SHA256SUMS.txt` verification, upstream `KeyKeyWin` version-ceiling check (`1.1.2 <= 1.1.2`), and hash-bound `receipts/keykey-1.1.2.{benchmark,assurance}.json`.
5. Desktop visual proof in `keykey-ubuntu-gui` via `browser` subagent (`Model: "flash"`, verified against `BROWSER_HOST_FACTS`).
6. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony, followed by local commit on `main` (no push/tag).

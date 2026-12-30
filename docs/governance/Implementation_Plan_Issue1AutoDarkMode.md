# Implementation Plan: Issue #1 Auto Dark Mode via XDG Portal & GNOME GSettings

## 1. Verbatim Request & Scope Check

> go
*(Following the verified Issue #1 triage proposal to implement the Linux GTK 3 `GIO` XDG Desktop Portal + GNOME `GSettings` `color-scheme` Auto Dark Mode fix locally on `main` at version `1.1.3`, and prepare the ready-to-post reply for `elias-thorn` on Issue #1.)*

- **Scope Check:** Focused strictly on Linux GTK 3 system dark-mode detection, live theme switching, dark-mode CSS legibility across KeyKey's 4 GTK binaries (`ibus-engine-keykey`, `keykey-preferences`, `keykey-pad`, `keykey-setup`), deterministic + live D-Bus Portal regression coverage, refreshed `1.1.3` receipts, and local-only commit on `main`. Zero `EngineRust/` changes, zero `.plist` schema changes, zero version bump above `1.1.3`, and zero remote GitHub push/tag/comment mutations.

## 2. Objective & Forensic Link

- **Objective:** Make `"跟隨 Linux 系統主題"` (`ThemeMode = "Auto"`) and all KeyKey Linux GTK 3 windows automatically detect and live-follow system Dark/Light mode on Fedora Workstation, Ubuntu GNOME, KDE Plasma, and XFCE without breaking GTK 3 Wayland/Xwayland IME popup positioning.
- **Forensic Link:** `docs/governance/Reasoning_Artifact_Issue1AutoDarkMode.md`

## 3. SSOT Map

| Role | Canonical Owner / Artifacts |
| :--- | :--- |
| **Product Truth** | GitHub Issue #1 (`keithligh/KeyKeyLinux#1`) + `docs/SYSTEM_KNOWLEDGE.md` (#1, #7, #8) + `asga.policy.json` |
| **Plan** | `docs/governance/Implementation_Plan_Issue1AutoDarkMode.md` + `docs/governance/System_Impact_Issue1AutoDarkMode.md` |
| **Owners** | `Linux/include/keykey_ui.h` & `Linux/src/keykey_ui.c` (`kk_ui_system_prefers_dark`, `kk_ui_sync_gtk_dark_theme`, `kk_ui_watch_system_theme`, `kk_ui_unwatch_system_theme`, `is_dark_theme`) |
| **Mirrors** | `Linux/src/keykey_prefs.c`, `Linux/src/keykey_setup.c`, `Linux/Makefile`, `Tools/smoke-linux.sh`, `docs/SYSTEM_KNOWLEDGE.md`, `docs/upstream-parity-plan.md`, `Packaging/ReleaseNotes.md`, `Packaging/fedora/keykey.spec`, `CHANGELOG.md`, `RUN_NOTES.md`, `receipts/keykey-1.1.3.{benchmark,assurance}.json` |
| **Retirement** | Duplicated legacy `gtk-theme-name` substring check in `Linux/src/keykey_prefs.c:5848-5860` (retired in favor of `kk_ui_system_prefers_dark()`); light-only hardcoded placeholder/border rgba values in `keykey_prefs.c:6861,6876` |

## 4. Planned Changes per File

- **Modify:** `docs/SYSTEM_KNOWLEDGE.md` (add Hidden Truth #8 with `Reader: Tools/smoke-linux.sh`)
- **Modify:** `Linux/include/keykey_ui.h` (declare theme SSOT helpers)
- **Modify:** `Linux/src/keykey_ui.c` (implement cached `GIO` XDG Desktop Portal `ReadOne`/`Read` + `SettingChanged` monitor, guarded GNOME `GSettings` `color-scheme` monitor, non-latching `GtkSettings` fallback, `kk_ui_sync_gtk_dark_theme`, watcher list, and `KkUiHost` live redraw + GTK dark sync)
- **Modify:** `Linux/src/keykey_prefs.c` (sync GTK dark theme & live watcher, store `about_title`, dark-legible CSS borders/placeholders/status purple, `--prefs-sync-selftest` `Auto` dark/light + non-latching assertions, `--theme-portal-selftest` live D-Bus Portal test hook)
- **Modify:** `Linux/src/keykey_setup.c` & `Linux/Makefile` (link `keykey_ui.o` into `keykey-setup`, dual light/dark CSS synced live to system theme)
- **Modify:** `Tools/smoke-linux.sh` (add live `org.freedesktop.portal.Desktop` mock D-Bus test invoking `keykey-preferences --theme-portal-selftest` across Dark -> Light -> Dark `SettingChanged` signals)
- **Modify:** `Packaging/ReleaseNotes.md`, `Packaging/fedora/keykey.spec`, `docs/upstream-parity-plan.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `receipts/keykey-1.1.3.{benchmark,assurance}.json` (keep version strictly `1.1.3`)

## 5. Anti-Overengineering Justification & Rollback

- Uses `libgio-2.0` (`GDBus` + `GSettings`) already linked by GTK 3; zero new dependencies or libraries, zero per-frame D-Bus traffic, and preserves GTK 3 Xwayland popup positioning.
- **Rollback:** Local commit only on `main`; `git reset --hard dddbed9` restores the exact prior `v1.1.3` state.

## 6. Verification Plan

1. Ubuntu 24.04 (`keykey-ubuntu-dev`): `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `dpkg -i dist/keykey_1.1.3_amd64.deb`, `./build/keykey-cli --parity-selftest`, `xvfb-run -a ./build/keykey-preferences --prefs-sync-selftest`, `./build/keykey-preferences --updater-selftest`, and `./Tools/smoke-linux.sh` (including live D-Bus Portal `Read`/`ReadOne` + `SettingChanged` Dark -> Light -> Dark test -> `SMOKE OK`).
2. Fedora 41 (`keykey-fedora-dev`): `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh`, `dnf reinstall -y ./dist/keykey-1.1.3-1.x86_64.rpm`, and `./Tools/smoke-linux.sh` (`SMOKE OK`).
3. Unified `dist/SHA256SUMS.txt` verification and refreshed `receipts/keykey-1.1.3.{benchmark,assurance}.json`.
4. Live XFCE desktop visual proof on `keykey-ubuntu-gui` (`http://127.0.0.1:6080`) via `browser` subagent (`Model: "flash"`) verifying dark Preferences (`Auto` selected) + dark Floating Bar under `color-scheme = prefer-dark` (`BROWSER_HOST_FACTS` screenshot inspected directly).
5. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.

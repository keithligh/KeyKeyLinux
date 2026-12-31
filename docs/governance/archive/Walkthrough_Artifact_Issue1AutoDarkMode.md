# Walkthrough Artifact — Issue #1 Auto Dark Mode (`KeyKeyLinux` v1.1.3)

**Date:** 2026-12-31
**RCA:** `docs/governance/Reasoning_Artifact_Issue1AutoDarkMode.md`
**Plan:** `docs/governance/Implementation_Plan_Issue1AutoDarkMode.md`
**System Impact:** `docs/governance/System_Impact_Issue1AutoDarkMode.md`
**Poet Auditor:** `asga-poet` (`26f5fa08-7440-4e1e-af9e-5c19b131028a`)
**System Knowledge:** `docs/SYSTEM_KNOWLEDGE.md` (Hidden Truth #8, `Reader: Tools/smoke-linux.sh`)

## 1. Mission & Scope Summary

- **Human Request:** Fix valid bug Part 1A from GitHub Issue #1 (`https://github.com/keithligh/KeyKeyLinux/issues/1`, reported on Fedora Linux 45 Workstation / GNOME Shell 51.2 / IBus 1.5.35) where `"跟隨 Linux 系統主題"` (`ThemeMode = "Auto"`) remained stuck in Light Mode under GNOME Dark Style, while preserving GTK 3 caret-following IME popup positioning (Part 1B) and deferring inline per-candidate toned Jyutping (Part 2) to upstream `KeyKeyWin` (`EngineRust/` SSOT).
- **Strict Version Alignment:** Stays strictly at **`1.1.3`** matching upstream `KeyKeyWin@v1.1.3`; zero `EngineRust/` or `.plist` schema changes.

## 2. Implemented Changes

1. **Unified System Theme SSOT & GTK 3 Dark Chrome Fallback (`Linux/include/keykey_ui.h`, `Linux/src/keykey_ui.c`):**
   - Added `kk_ui_system_prefers_dark()`, `kk_ui_gtk_chrome_is_dark()`, `kk_ui_sync_gtk_dark_theme(int)`, `kk_ui_watch_system_theme(...)`, and `kk_ui_unwatch_system_theme(...)`.
   - Implemented lazy singleton `ensure_system_theme_monitor()`: captures initial `gtk-application-prefer-dark-theme` and `gtk-theme-name` (`g_saved_base_gtk_theme`) before KeyKey mutates `GtkSettings`; queries XDG Desktop Portal `org.freedesktop.portal.Settings` (`ReadOne` with `Read` fallback, `200` ms timeout, nested `GVariant` unwrapping) and subscribes to `SettingChanged` (`sender = NULL`, `/org/freedesktop/portal/desktop`, `arg0 = "org.freedesktop.appearance"`); checks schema/key existence before binding GNOME `GSettings` `org.gnome.desktop.interface` `color-scheme` / `gtk-theme`.
   - Added `kk_ui_gtk_chrome_is_dark()` luminance check (`@theme_bg_color` / `@theme_base_color` `< 0.5`) so `kk_ui_sync_gtk_dark_theme(1)` switches to sibling `<theme>-dark` / `<theme>-Dark` or built-in `Adwaita` (`gtk-dark.css` GResource) when the active GTK 3 theme lacks inline dark CSS (e.g., Fedora `adw-gtk3`, `Greybird`, or missing `Yaru` in minimal Ubuntu `settings.ini`), restoring `g_saved_base_gtk_theme` cleanly on Dark -> Light without self-latching.
   - Wired `KkUiHost` (`kk_ui_create`, `kk_ui_refresh_appearance`, `kk_ui_destroy`, `on_ui_host_system_theme_changed`) so `ibus-engine-keykey` and `keykey-pad` sync GTK dark chrome (Gear Menu, Symbol Table frame) and queue full Cairo redraws live.
2. **Preferences Dark-Mode Wiring & Self-Tests (`Linux/src/keykey_prefs.c`):**
   - Retired the duplicated legacy `gtk-theme-name` check in favor of `kk_ui_system_prefers_dark()`.
   - Synced GTK dark chrome at startup and live via `on_prefs_system_theme_changed()` (updating `about_title` `#c4b5fd`/`#581c87`, update status purple `#c4b5fd`/`#6c3483`, and `refresh_preview()`).
   - Replaced light-only border/placeholder `rgba(60, 60, 67, ...)` CSS rules with `@theme_fg_color`-relative alphas (`0.22` / `0.52`).
   - Added non-latching Dark -> Light + `kk_ui_gtk_chrome_is_dark()` assertions to `--prefs-sync-selftest`, plus `--theme-portal-selftest` live D-Bus Portal verification hook.
3. **Setup Wizard Dark-Mode Wiring (`Linux/src/keykey_setup.c`, `Linux/Makefile`):**
   - Linked `$(BUILD)/keykey_ui.o` into `keykey-setup` and added live `SETUP_CSS_LIGHT` / `SETUP_CSS_DARK` theme watching with balanced `watch`/`unwatch`.
4. **Live D-Bus Portal Smoke Coverage & Docs/Receipts (`Tools/smoke-linux.sh`, `docs/SYSTEM_KNOWLEDGE.md`, `Packaging/ReleaseNotes.md`, `Packaging/fedora/keykey.spec`, `docs/upstream-parity-plan.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `receipts/keykey-1.1.3.*.json`):**
   - Added live mock `org.freedesktop.portal.Desktop` D-Bus service in `Tools/smoke-linux.sh` verifying `ReadOne`/`Read` + `SettingChanged` (`1 -> 2 -> 1`) against `keykey-preferences --theme-portal-selftest`.
   - Banked Hidden Truth #8 in `docs/SYSTEM_KNOWLEDGE.md` and refreshed `1.1.3` release notes and receipts.

## 3. Verification Proof

- **Ubuntu 24.04 (`keykey-ubuntu-dev`):**
  - Built & installed `dist/keykey_1.1.3_amd64.deb` (`31,064,918` bytes, SHA-256 `487ea43f8c31cae2269fec5efde0fef273d013fd6ad24dbc1ddfd6fd4a22f324`).
  - `keykey-cli --parity-selftest` -> `parity-selftest OK`.
  - `keykey-preferences --prefs-sync-selftest` -> `prefs-sync-selftest OK`.
  - `keykey-preferences --updater-selftest` -> `updater-selftest OK (host_pkg=deb)`.
  - `./Tools/smoke-linux.sh` (including live D-Bus Portal `theme-portal-selftest OK` + `kk_ui_gtk_chrome_is_dark()`) -> `SMOKE OK`.
- **Fedora 41 (`keykey-fedora-dev`):**
  - Built & reinstalled `dist/keykey-1.1.3-1.x86_64.rpm` (`15,518,733` bytes, SHA-256 `161b623731a78bbb07f224381fb469a8fb1e4287c754aa972723748a59688b28`).
  - `./Tools/smoke-linux.sh` (including live D-Bus Portal `theme-portal-selftest OK`) -> `SMOKE OK`.
- **Package Checksums & Receipts:**
  - `(cd dist && sha256sum -c SHA256SUMS.txt)` passed for both `.deb` and `.rpm`.
  - `receipts/keykey-1.1.3.assurance.json` `report_sha256` (`bb6d457c3d6017d369960e0462bfb1beb998aa1537e7786cdf8e6410b122e653`) matches `receipts/keykey-1.1.3.benchmark.json`.
- **Live Desktop Visual Verification (`BROWSER_HOST_FACTS`):**
  - Verified on `http://127.0.0.1:6080` (`browser` subagent `a6c32d32-6c72-4f03-adfe-68c1ab41f481`, `blocked_origins: none`, inspected `final_step_31.png`): dark charcoal `KeyKey — 偏好設定` (`Adwaita:dark`) with legible `"預設"` placeholders and borders, `佈景主題：跟隨 Linux 系統主題`, dark `即時預覽` card, dark Floating Bar, and dark `KeyKey 打字練習` on a fresh `Auto` profile.
- **Independent `asga-poet` Audit (`26f5fa08-7440-4e1e-af9e-5c19b131028a`):**
  - All 6 derived outcomes passed with zero blockers; 2 non-blocking polish notes noted (`GtkColorButton` fallback swatches when unset; unused `live->update_color` stash field).

VERDICT: APPROVE

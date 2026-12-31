# Reasoning Artifact: Issue #1 Auto Dark Mode Stuck on Light Under Fedora / GNOME

**Date:** 2026-12-31
**Repeat-Key:** problem=linux_auto_dark_theme_ignores_portal_and_gnome_color_scheme · method=gio_xdg_portal_and_gsettings_color_scheme_monitor_with_gtk3_prefer_dark_sync
**Own-part:** `Linux/src/keykey_ui.c:130-142` and `Linux/src/keykey_prefs.c:5848-5860` authored during the initial GTK 3 port · confirmed as the cause — checked only legacy `GtkSettings` `gtk-theme-name` substring `"dark"` and `gtk-application-prefer-dark-theme`, never querying XDG Desktop Portal `org.freedesktop.appearance` `color-scheme` or GNOME `GSettings` `org.gnome.desktop.interface` `color-scheme`, and never syncing `gtk-application-prefer-dark-theme` for GTK 3 windows.

## 0. Failure-Count & Repeat Gate

- Checked `docs/governance/LEARNINGS.md`: upstream `KeyKeyWin` is at `v1.1.3`; Linux-only bug fixes stay at `1.1.3` without incrementing the version.
- Checked `docs/governance/`: 0 active/unresolved `Reasoning_Artifact_*.md` files on this surface (`0` prior failures).

## 1. The Symptom

Reported in GitHub Issue #1 (`keithligh/KeyKeyLinux#1`, KeyKey v1.1.3 on Fedora Linux 45 Workstation, GNOME Shell 51.2, IBus 1.5.35): when GNOME is switched to System Dark Style, selecting `"跟隨 Linux 系統主題"` (`ThemeMode = "Auto"`) in KeyKey Preferences -> Appearance leaves both the IME windows (Floating Bar, Candidate Panel, Buffer, Symbols, Punctuation) and the GTK 3 Preferences window stuck in Light Mode, failing to switch automatically when the desktop toggles between Light and Dark Mode.

## 2. The Root Cause

1. **Legacy-only GTK 3 dark detection:** Since GNOME 42 (and across Fedora Workstation 40–45, KDE Plasma, COSMIC, etc.), switching the desktop to Dark Style sets:
   - XDG Desktop Portal `org.freedesktop.portal.Desktop` -> `org.freedesktop.portal.Settings` namespace `"org.freedesktop.appearance"`, key `"color-scheme"` = `uint32 1` (`2` = Prefer Light, `0` = No preference), emitting `SettingChanged("org.freedesktop.appearance", "color-scheme", ...)` on live switches.
   - GNOME `GSettings` schema `"org.gnome.desktop.interface"`, key `"color-scheme"` = `"prefer-dark"` (`"default"` / `"prefer-light"` for light).
   Meanwhile, vanilla Fedora GNOME keeps `org.gnome.desktop.interface` `gtk-theme` set to `"Adwaita"` (no `"-dark"` suffix) and leaves GTK 3's `gtk-application-prefer-dark-theme = FALSE`. Because `is_dark_theme()` in `Linux/src/keykey_ui.c:130-142` and `build_about()` in `Linux/src/keykey_prefs.c:5848-5860` inspect only `gtk-theme-name` substring `"dark"` and `gtk-application-prefer-dark-theme`, `Auto` always evaluates to `0` (Light).
2. **Unsynced GTK 3 chrome & light-only CSS literals:** None of the GTK 3 binaries (`ibus-engine-keykey`, `keykey-preferences`, `keykey-pad`, `keykey-setup`) sync `GtkSettings` `"gtk-application-prefer-dark-theme"` to the resolved theme (so `Adwaita:dark` is never activated for Preferences, Gear Menu, Symbol Table frame, Typing Pad, or Setup), and `Linux/src/keykey_prefs.c:6861,6876` uses light-only `rgba(60, 60, 67, ...)` for list borders and entry placeholders while `Linux/src/keykey_setup.c:74-82` hardcodes light `#f6f1ea`/`#ffffff` cards.
3. **Why NOT GTK 4 + Libadwaita (reporter's guess ruled out):** GTK 4 removed `gtk_window_move()` and `GTK_WINDOW_POPUP` global positioning required for caret-following IME popups (`docs/SYSTEM_KNOWLEDGE.md` #1), whereas GTK 3 already ships built-in `Adwaita:dark` and links `libgio-2.0` (`GDBus` + `GSettings`).

## 3. The Evidence

- `Linux/src/keykey_ui.c:130-141`: `is_dark_theme()` reads only `gtk-theme-name` and `gtk-application-prefer-dark-theme`.
- `Linux/src/keykey_prefs.c:5848-5860`: duplicates the same legacy `GtkSettings` check for `about_title` and never watches live desktop theme changes.
- `Linux/src/keykey_prefs.c:6861,6876`: `#kk-bordered-list` border `rgba(60, 60, 67, 0.22)` and `@define-color placeholder_text_color rgba(60, 60, 67, 0.55)` lose contrast on dark `@theme_base_color`.
- `Linux/src/keykey_setup.c:74-82`: hardcoded light `#f6f1ea` window and `#ffffff` cards.

## 4. The Resolution

Centralize Linux desktop dark-mode detection and live monitoring in one SSOT inside `Linux/src/keykey_ui.c` (exported in `Linux/include/keykey_ui.h`):
- Query and cache (zero per-frame D-Bus I/O) XDG Desktop Portal `org.freedesktop.portal.Settings` (`ReadOne` with `Read` fallback, unwrapping nested `GVariant` layers, `200` ms bounded timeout) + subscribe to `SettingChanged` (`sender = NULL`, `/org/freedesktop/portal/desktop`, `arg0 = "org.freedesktop.appearance"`).
- Safely query and watch GNOME `GSettings` `org.gnome.desktop.interface` `color-scheme` (guarded by `g_settings_schema_source_lookup` + `g_settings_schema_has_key` so minimal containers never abort) and `GtkSettings` `notify::gtk-theme-name`.
- Capture initial `gtk-application-prefer-dark-theme` once before KeyKey ever writes it so Dark -> Light transitions never self-latch.
- Sync `gtk-application-prefer-dark-theme` and live redraw callbacks across `KkUiHost` (`ibus-engine-keykey`, `keykey-pad`), `keykey-preferences` (with `@theme_fg_color`-relative borders/placeholders and dark-legible purple accents), and `keykey-setup` (linked with `keykey_ui.o` and dual light/dark CSS).

## 5. Knowledge Preservation

Banked as Hidden Truth #8 in `docs/SYSTEM_KNOWLEDGE.md` (`Reader: Tools/smoke-linux.sh`).

# System Impact: Issue #1 Auto Dark Mode via XDG Portal & GNOME GSettings

- **Plan:** `docs/governance/Implementation_Plan_Issue1AutoDarkMode.md`
- **RCA:** `docs/governance/Reasoning_Artifact_Issue1AutoDarkMode.md`
- **Date:** 2026-12-31

## 1. Surfaces Touched

- **Shared GTK/GIO UI Chrome (`Linux/include/keykey_ui.h`, `Linux/src/keykey_ui.c`):** Single-owner XDG Desktop Portal + GNOME `GSettings` + `GtkSettings` system theme detector/watcher (`kk_ui_system_prefers_dark`, `kk_ui_sync_gtk_dark_theme`, `kk_ui_watch_system_theme`, `kk_ui_unwatch_system_theme`) and `KkUiHost` live redraw + `gtk-application-prefer-dark-theme` sync.
- **Preferences & Setup (`Linux/src/keykey_prefs.c`, `Linux/src/keykey_setup.c`, `Linux/Makefile`):** Live dark/light GTK 3 chrome, `@theme_fg_color`-relative borders/placeholders, dark-legible About/update accent purple, dual light/dark setup CSS, `--prefs-sync-selftest` dark/light non-latching checks, and `--theme-portal-selftest` live D-Bus Portal test hook.
- **Smoke, Docs & Receipts (`Tools/smoke-linux.sh`, `docs/SYSTEM_KNOWLEDGE.md`, `docs/upstream-parity-plan.md`, `Packaging/ReleaseNotes.md`, `Packaging/fedora/keykey.spec`, `CHANGELOG.md`, `RUN_NOTES.md`, `receipts/keykey-1.1.3.{benchmark,assurance}.json`):** Live D-Bus Portal smoke verification on Ubuntu 24.04 & Fedora 41, Hidden Truth #8, and refreshed `1.1.3` receipts (version strictly `1.1.3`).

## 2. Consumers Traced

- **`ibus-engine-keykey` (`Linux/src/ibus_engine.c`):** Consumes `KkUiHost`; inherits live system dark/light palette on Floating Bar, Candidate Panel, Floating Input Buffer, Tooltip, Toast, Symbol Table, Punctuation Keyboard, and GTK Gear Menu automatically without extra IBus plumbing.
- **`keykey-pad` (`Linux/src/keykey_pad.c`):** Consumes `KkUiHost`; inherits `gtk-application-prefer-dark-theme` sync and live Cairo chrome redraws.
- **`keykey-preferences` (`Linux/src/keykey_prefs.c`):** Syncs `GtkSettings` dark mode, About title color, update status accent color, and Live Candidate Preview on startup and live desktop theme switches.
- **`keykey-setup` (`Linux/src/keykey_setup.c`):** Links `keykey_ui.o` (`Linux/Makefile`) and switches light/dark CSS live.
- **Packaging (`Packaging/ubuntu/build-deb.sh`, `Packaging/fedora/keykey.spec`):** Zero new runtime shared library dependencies (`libgio-2.0.so.0` is already a transitive/direct dependency of `libgtk-3` and listed in RPM `Requires`).

## 3. Cascade Risks & Mitigations

- **Risk 1 (GLib abort on containers lacking `org.gnome.desktop.interface` schema):** Mitigated by `g_settings_schema_source_lookup(..., TRUE)` + `g_settings_schema_has_key(..., "color-scheme")` before `g_settings_new_full`.
- **Risk 2 (D-Bus stall or per-frame latency in headless environments):** Mitigated by one-time bounded `200` ms portal call + cached state updated asynchronously via `SettingChanged` signal (`sender = NULL`).
- **Risk 3 (Self-latching Dark Mode via `gtk-application-prefer-dark-theme`):** Mitigated by capturing `g_initial_gtk_prefer_dark` once prior to any KeyKey mutation and ignoring our own `g_object_set` writes during theme resolution.

## 4. Verification Evidence

- Recorded upon completion in `docs/governance/Walkthrough_Artifact_Issue1AutoDarkMode.md` and `receipts/keykey-1.1.3.{benchmark,assurance}.json`.

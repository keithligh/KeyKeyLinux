# KeyKeyLinux System Knowledge (Platform Hidden Truths)

Non-obvious Linux/Ubuntu platform invariants proven empirically in this repository. Every entry names an executable `Reader:` that enforces it.

---

## 1. GTK 3 Parentless Popup Positioning Under Ubuntu 24.04 Wayland

- **Truth:** On Ubuntu 24.04 GNOME Wayland, `GdkWaylandDisplay` refuses to position parentless `GTK_WINDOW_POPUP` windows via `gtk_window_move()` (`Gdk-Message: Window ... is a temporary window without parent, application will not be able to position it on screen`), returns `NULL` for `gdk_get_default_root_window()`, and breaks floating-bar dragging. Meanwhile, `ubuntu-session` carries a hard `Depends: xwayland`. Calling `setenv("GDK_BACKEND", "x11,wayland", 0)` before `gtk_init_check()`/`gtk_init()` in `Linux/src/ibus_engine.c` and `Linux/src/keykey_pad.c` automatically wakes on-demand `/usr/bin/Xwayland`, positions all four custom KeyKey IME windows cleanly, preserves user `GDK_BACKEND` overrides (`overwrite = 0`), and falls back to `wayland` if X11 is absent.
- **Reader:** `Tools/smoke-linux.sh`

## 2. GitHub Releases `SHA256SUMS.txt` Bare-Filename & Cross-Device `.deb` Staging Contract

- **Truth:** `finish_verified_download_ex()` in `Linux/src/keykey_prefs.c` matches the filename column of `SHA256SUMS.txt` strictly against bare `keykey_<ver>_<arch>.deb` (no `dist/` directory prefix). In addition, `mkstemp("/tmp/keykey-update-XXXXXX")` creates a `0600` extensionless temp file on `/tmp`, so a raw `rename()` into `$HOME/Downloads` fails with `EXDEV` on `tmpfs` `/tmp` or fails on localized XDG Downloads folders (`~/下載`), and leaves `0600` permissions unreadable by `_apt` / Ubuntu App Center. Always generate `SHA256SUMS.txt` from inside `dist/`, and stage verified `.deb` downloads atomically with `0644` permissions and a `.deb` suffix via `stage_deb_atomic_0644()`.
- **Reader:** `Tools/smoke-linux.sh`

## 3. Native Wayland Client IBus Focus & Async `SetCursorLocation` Popup Repositioning

- **Truth:** Under Ubuntu 24.04 Wayland + Xwayland, native Wayland clients (Firefox, GNOME Text Editor, GTK 4) never hold Xwayland input focus, so `XGetInputFocus()` returns `PointerRoot` (`0x1`) or `None` (`g_watch_win == 0`). `client_im_window_onscreen()` in `Linux/src/ibus_engine.c` must return `1` when `!g_watch_dpy` or (`!g_watch_win && is_wayland_session()`) — reserving the `!(x < 0 && y < 0)` idle filter for actual X11 windows (`g_watch_win != 0`). In addition, IBus clients often emit `SetCursorLocation` asynchronously after keystroke #1, so `ibus_engine.c` must wire `engine_class->set_cursor_location` into `kk_ui_set_caret()`, which repositions already-visible `ui->buffer`/`ui->cand` popups.
- **Reader:** `Tools/smoke-linux.sh`

## 4. GNOME Shell 46 One-Shot `register-properties` & `libibus` Leaf-Only `PROP_TYPE_MENU` Updates

- **Truth:** GNOME Shell 46 (`js/misc/ibusManager.js` + `js/ui/status/keyboard.js`, shipped on Ubuntu 24.04) disconnects its `register-properties` listener immediately after receiving the first non-empty `IBusPropList` and processes all subsequent top-bar changes exclusively via `update-property` (`ibus_engine_update_property`). Furthermore, `libibus-1.0`'s `ibus_property_update()` on a parent `PROP_TYPE_MENU` updates only scalar fields and does not replace `sub_props`. Therefore, `Linux/src/ibus_engine.c` must retain a `g_object_ref_sink`-owned `IBusPropList` on `KeyKeyEngine`, register all known IMs (`visible = !suppressed`) and `KeyKey.Mode.Alpha` (`visible = !caps_lock_alphanumeric`), and emit `ibus_engine_update_property()` on changed leaf `IBusProperty` items (including `KeyKey.Rev.*` children inside `KeyKey.Menu.ReverseLookup`).
- **Reader:** `Tools/smoke-linux.sh`

## 5. IBus `set_content_type` Password Lifecycle & GLib `G_FILE_MONITOR_EVENT_RENAMED` Atomic Rename Destinations

- **Truth:** On Ubuntu IBus, a single `KeyKeyEngine` instance is shared across desktop clients, and single-context browsers (Chromium/Electron) switch between `<input type="password">` and `<input type="text">` via `set_content_type` without emitting `focus_out`/`focus_in`. Therefore, `keykey_engine_set_content_type` must scrub active composition and hide preedit/lookup UI without committing when entering `IBUS_INPUT_PURPOSE_PASSWORD`/`PIN`, restore session activation and UI focus when leaving `PASSWORD`/`PIN` back to a normal purpose on the same context, and `focus_out`/`disable` must reset `engine->secure = 0` so subsequent clients that never send `SetContentType` are never locked out. In addition, GLib's `g_file_monitor_directory(..., G_FILE_MONITOR_WATCH_MOVES)` delivers atomic `rename(tmp, dest)` as `G_FILE_MONITOR_EVENT_RENAMED` with `file = tmp` and `other = dest`, so `on_plist_changed` in `Linux/src/keykey_prefs.c` must check both `file` and `other` basenames.
- **Reader:** `Tools/smoke-linux.sh`

## 6. GLib `g_utf8_normalize` Over Version-Suffixed `libicu` SONAMEs Across Ubuntu & Fedora

- **Truth:** `libicu` embeds its major release number into both shared library SONAMEs (`libicuuc.so.74` on Ubuntu 24.04 / Fedora 40–41 vs `libicuuc.so.76` on Fedora 42+ and future Ubuntu LTS) and C symbol suffixes, breaking binary `.deb`/`.rpm` portability on every distro release. Because `EngineRust/src/linux_text.c` only needs Unicode NFC normalization (CP950/Big5-HKSCS uses `glibc` `iconv`), linking `libglib-2.0.so.0` (`g_utf8_normalize(..., G_NORMALIZE_NFC)` — already required by GTK 3 and IBus with a stable ABI across all distros) and copying the result into `libc` `malloc()` before calling `g_free()` keeps `kk_linux_free()` allocator-safe and eliminates `libicu` linkage from all 5 Linux binaries.
- **Reader:** `Tools/smoke-linux.sh`

## 7. Upstream `KeyKeyWin` Version Ceiling Invariant — Downstream Never Leads

- **Truth:** `KeyKeyWin` is the sole version leader across the 3-OS KeyKey family (`KeyKeyWin`, `KeyKeyMac`, `KeyKeyLinux`). Downstream repositories (`KeyKeyMac`, `KeyKeyLinux`) must never increment their version number above upstream `https://github.com/keithligh/KeyKeyWin`'s latest `v*` release tag (e.g. `v1.1.3`); Linux-only packaging or bugfix updates stay at the current upstream-aligned version.
- **Reader:** `.github/workflows/ci-release.yml`

## 8. GNOME 42+ / Fedora Workstation `color-scheme` & XDG Desktop Portal Dark-Mode Contract in GTK 3

- **Truth:** On Fedora Workstation and modern GNOME 42+ desktops, switching the system to Dark Style sets XDG Desktop Portal `org.freedesktop.portal.Settings` (`org.freedesktop.appearance` `color-scheme = uint32 1`) and `GSettings` `org.gnome.desktop.interface` `color-scheme = 'prefer-dark'` while leaving `gtk-theme = 'Adwaita'` and GTK 3's `gtk-application-prefer-dark-theme = FALSE`. Checking only `GtkSettings` `gtk-theme-name` substring `"dark"` therefore leaves GTK 3 IME popups and Preferences stuck in Light Mode. Furthermore, when `gtk-theme-name` names a theme that lacks an inline `gtk-dark.css` or is missing on disk (e.g., Fedora `adw-gtk3`, `Greybird`, or minimal Ubuntu `settings.ini` specifying `Yaru` without `yaru-theme-gtk`), GTK 3's `_gtk_css_provider_load_named(name, "dark")` silently falls back to built-in `Adwaita` Light even when `gtk-application-prefer-dark-theme = TRUE`. Meanwhile, `g_settings_new("org.gnome.desktop.interface")` aborts on minimal containers lacking `gsettings-desktop-schemas`, and reading back KeyKey's own `gtk-application-prefer-dark-theme` / `gtk-theme-name` overrides would self-latch Dark Mode on Dark -> Light transitions. `Linux/src/keykey_ui.c` must resolve system dark mode via cached `GIO` Portal (`ReadOne` / `Read` + `SettingChanged` signal) and schema-guarded `GSettings` `color-scheme`, verify resolved `@theme_bg_color` luminance (`kk_ui_gtk_chrome_is_dark()`), fall back to sibling `<theme>-dark` or built-in `Adwaita` (`gtk-dark.css`) when needed, and restore the saved base theme on Light transitions without self-latching.
- **Reader:** `Tools/smoke-linux.sh`

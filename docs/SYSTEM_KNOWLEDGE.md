# KeyKeyLinux System Knowledge (Platform Hidden Truths)

Non-obvious Linux/Ubuntu platform invariants proven empirically in this repository. Every entry names an executable `Reader:` that enforces it.

---

## 1. GTK 3 Parentless Popup Positioning Under Ubuntu 24.04 Wayland

- **Truth:** On Ubuntu 24.04 GNOME Wayland, `GdkWaylandDisplay` refuses to position parentless `GTK_WINDOW_POPUP` windows via `gtk_window_move()` (`Gdk-Message: Window ... is a temporary window without parent, application will not be able to position it on screen`), returns `NULL` for `gdk_get_default_root_window()`, and breaks floating-bar dragging. Meanwhile, `ubuntu-session` carries a hard `Depends: xwayland`. Calling `setenv("GDK_BACKEND", "x11,wayland", 0)` before `gtk_init_check()`/`gtk_init()` in `Linux/src/ibus_engine.c` and `Linux/src/keykey_pad.c` automatically wakes on-demand `/usr/bin/Xwayland`, positions all four custom KeyKey IME windows cleanly, preserves user `GDK_BACKEND` overrides (`overwrite = 0`), and falls back to `wayland` if X11 is absent.
- **Reader:** `Tools/smoke-linux.sh`

## 2. GitHub Releases `SHA256SUMS.txt` Bare-Filename & Cross-Device `.deb` Staging Contract

- **Truth:** `finish_verified_download_ex()` in `Linux/src/keykey_prefs.c` matches the filename column of `SHA256SUMS.txt` strictly against bare `keykey_<ver>_<arch>.deb` (no `dist/` directory prefix). In addition, `mkstemp("/tmp/keykey-update-XXXXXX")` creates a `0600` extensionless temp file on `/tmp`, so a raw `rename()` into `$HOME/Downloads` fails with `EXDEV` on `tmpfs` `/tmp` or fails on localized XDG Downloads folders (`~/下載`), and leaves `0600` permissions unreadable by `_apt` / Ubuntu App Center. Always generate `SHA256SUMS.txt` from inside `dist/`, and stage verified `.deb` downloads atomically with `0644` permissions and a `.deb` suffix via `stage_deb_atomic_0644()`.
- **Reader:** `Tools/smoke-linux.sh`

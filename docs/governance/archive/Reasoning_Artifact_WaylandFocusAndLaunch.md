# Reasoning Artifact — Native Wayland Client Focus, Async Cursor Tracking & 1.0.75 Receipt Refresh

**Date:** 2026-12-26
**Repeat-Key:** problem=wayland-native-client-focus-cursor-tracking-and-stale-1075-receipts · method=wayland-onscreen-focus-guard-ibus-set-cursor-location-live-reposition-and-hash-bound-receipts
**Own-part:** Commit `92cd0bc` added `GDK_BACKEND=x11,wayland` for Xwayland popup mapping without testing native Wayland client `FocusIn` (where `XGetInputFocus` returns `PointerRoot` / `g_watch_win=0`) · confirmed via live `dbus-run-session` + `ibus-daemon` + `weston --xwayland` probe showing `ibus-focus-in watch=0x0 top=0x0 onscreen=0`

---

## 1. The Symptom

When verifying the built `keykey_1.0.75_amd64.deb` end-to-end inside Ubuntu 24.04 under a live Wayland + Xwayland compositor (`weston -B headless --xwayland`) with `dbus-run-session` and `ibus-daemon` driving `/usr/libexec/ibus-engine-keykey --ibus` from a native Wayland client context (`KEYKEY_DEBUG_FOCUS=1`):

1. `ibus-focus-in` logged `watch=0x0 top=0x0 onscreen=0` (with `xfocus=0x1`, i.e., X11 `PointerRoot`), setting `ui->focused = 0` for every native Wayland application (Firefox, GNOME Text Editor, GTK 4). With `ui->focused == 0`, `place_near_caret()` parks the candidate window at hardcoded `(320, 260)`, `ui_can_insert()` blocks clicking symbols and punctuation keys, the floating-bar gear menu omits active editing actions, and mode toasts are suppressed.
2. `keykey_engine_class_init()` did not wire `engine_class->set_cursor_location`, and `kk_ui_set_caret()` only saved coordinates without repositioning already-visible `ui->buffer` / `ui->cand` popups when `SetCursorLocation` arrives asynchronously after keystroke #1.
3. `receipts/keykey-1.0.75.benchmark.json` and `receipts/keykey-1.0.75.assurance.json` still recorded the pre-`v1.0.36` `.deb` size (`17,105,774` bytes) and SHA-256 (`fbeca683...`) instead of the final `1.0.75` `.deb`.

---

## 2. The Root Cause

1. **`client_im_window_onscreen()` assumed every focused client is an X11 window:** In `Linux/src/ibus_engine.c:331-345`, `!g_watch_dpy || !g_watch_win` unconditionally returned `0`. That guard was designed for X11's `ibus-x11` `(-1, -1)` `InputOnly` desktop dummy window (`g_watch_win != 0` with `x < 0 && y < 0`), not for Wayland sessions where native Wayland clients never hold Xwayland input focus (`XGetInputFocus` returns `PointerRoot`/`None`, leaving `g_watch_win = 0`).
2. **Missing `set_cursor_location` live repositioning:** `IBusEngine` updates `ibus->cursor_area` asynchronously when clients render preedit and call `SetCursorLocation`. Because `keykey_engine_class_init()` left `engine_class->set_cursor_location` at its default handler and `kk_ui_set_caret()` did not call `place_near_caret()` on visible popups, keystroke #1 rendered popups at stale/fallback coordinates until keystroke #2 arrived.
3. **Pre-sync receipts:** Receipts were not regenerated after the `KeyKeyWin` `v1.0.36` lexicon sync and release-hardening commits.

---

## 3. The Evidence

- Live Ubuntu 24.04 `weston -B headless --xwayland` + `dbus-run-session` + `ibus-daemon` probe (`/tmp/keykey-focus.log`):
  ```text
  ibus-focus-in watch=0x0 top=0x0 onscreen=0
  ibus-focus-out watch=0x0 top=0x0 xfocus=0x1 composing=1 gear=0
  ```
- `Linux/src/ibus_engine.c:331-345` (`client_im_window_onscreen`), `1040` (`kk_ui_set_focused(engine->ui, client_im_window_onscreen())`), `1235-1253` (`keykey_engine_class_init` missing `set_cursor_location`).
- `Linux/src/keykey_ui.c:580` (`if (!ui->focused) { x = 320; y = 260; }`), `1093` (`ui_can_insert`), `1966-1978` (`kk_ui_set_caret`).
- `receipts/keykey-1.0.75.benchmark.json` (`deb_bytes: 17105774`) vs current `dist/keykey_1.0.75_amd64.deb` (`~30.5 MB`).

---

## 4. The Resolution

1. In `Linux/src/ibus_engine.c`: add `is_wayland_session()`, update `client_im_window_onscreen()` to return `1` when `!g_watch_dpy` or (`!g_watch_win && is_wayland_session()`) while preserving the X11 `(-1, -1)` dummy check when `g_watch_win != 0`; mark `ui->focused = 1` on non-secure key events in `keykey_engine_process_key_event()`; wire `engine_class->set_cursor_location` to forward live coordinates to `kk_ui_set_caret()`.
2. In `Linux/include/keykey_ui.h` and `Linux/src/keykey_ui.c`: expose `kk_ui_is_focused()` and have `kk_ui_set_caret()` reposition visible `ui->buffer` and `ui->cand` popups when live cursor coordinates arrive while focused.
3. Add a live `weston --xwayland` + `dbus-run-session` + `ibus-daemon` + `xwininfo` end-to-end regression test to `Tools/smoke-linux.sh` (plus `x11-utils`, `python3-gi`, `gir1.2-ibus-1.0` in `docker/ubuntu-dev.Dockerfile` and `.github/workflows/ci-release.yml`), capture and visually inspect desktop screenshots, and refresh `receipts/keykey-1.0.75.{benchmark,assurance}.json` with the exact final `.deb` byte count and SHA-256.

---

## 5. Knowledge Preservation

Record Hidden Truth #3 (`Native Wayland Client IBus Focus & Async SetCursorLocation Popup Repositioning`) in `docs/SYSTEM_KNOWLEDGE.md` with `Reader: Tools/smoke-linux.sh`.

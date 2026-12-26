# Deferred Archive

| Date | Source | Target | Item | Proposed resolution | Priority | Notes | Status |
|---|---|---|---|---|---|---|---|
| 2026-12-26 | `Walkthrough_Artifact_ReleaseHardening.md §5` | `Linux/src/ibus_engine.c` | Live Ubuntu 24.04 GNOME Wayland desktop verification of native Wayland client (GTK4 / Firefox) focus-loss preedit commit | Test `IBUS_ENGINE_PREEDIT_COMMIT`/`CLEAR` on a real Ubuntu 24.04 GNOME Wayland desktop where `XOpenDisplay`/`XI2` raw focus watcher cannot observe native Wayland windows | Medium | Resolved in `WaylandFocusAndLaunch`: fixed Wayland `onscreen=1` focus detection & async `set_cursor_location` popup tracking, automated in `Tools/smoke-linux.sh` (`weston --xwayland` + `ibus-daemon` + `xwininfo`) | `resolved` |

# Deferred Items

| Date | Source | Target | Item | Proposed resolution | Priority | Notes | Status |
|---|---|---|---|---|---|---|---|
| 2026-12-26 | `Walkthrough_Artifact_ReleaseHardening.md §5` | `Tools/asga-deb-gate.sh` | Refresh `receipts/keykey-1.0.75.{benchmark,assurance}.json` and run `python3 -m asga check-release` for final public release sign-off | Supply external `ASGA_ROOT` Python package (or cut final release manifest with explicit human approval) and regenerate hash-bound receipts for the final `.deb` | High | `python3 -m asga` not bundled in repo; `releases.json` is protected | `open` |
| 2026-12-26 | `Walkthrough_Artifact_ReleaseHardening.md §5` | `Linux/src/ibus_engine.c` | Live Ubuntu 24.04 GNOME Wayland desktop verification of native Wayland client (GTK4 / Firefox) focus-loss preedit commit | Test `IBUS_ENGINE_PREEDIT_COMMIT`/`CLEAR` on a real Ubuntu 24.04 GNOME Wayland desktop where `XOpenDisplay`/`XI2` raw focus watcher cannot observe native Wayland windows | Medium | Headless `weston --xwayland` popup positioning is already automated in `Tools/smoke-linux.sh` | `open` |

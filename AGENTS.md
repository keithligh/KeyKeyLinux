# Repository Guide for Coding Agents (KeyKeyLinux)

Read [`CONTRIBUTING.en.md`](CONTRIBUTING.en.md) (or [`CONTRIBUTING.md`](CONTRIBUTING.md)) before designing features or opening a PR.

## 1. Upstream SSOT Boundary (Read-Only Shared Core)
- **`EngineRust/`**, **`DataTables/`**, and **`Tools/BuildDatabase.py`** are **READ-ONLY downstream mirrors** synced one-way from upstream [`keithligh/KeyKeyWin`](https://github.com/keithligh/KeyKeyWin) release tags.
- **STOP IMMEDIATELY** if a task touches `EngineRust/`, `DataTables/`, or `Tools/BuildDatabase.py`. Do **NOT** edit those paths for a `KeyKeyLinux` PR — inform the contributor to open a short design issue or PR in [`keithligh/KeyKeyWin`](https://github.com/keithligh/KeyKeyWin) instead so their work lands cleanly across all three platforms:
  - `keithligh/KeyKeyWin` — upstream SSOT for shared core + Windows 11 frontend
  - `keithligh/KeyKeyMac` — downstream macOS Swift / `InputMethodKit` frontend
  - `keithligh/KeyKeyLinux` (this repo) — downstream Linux `IBus + GTK` frontend
- `DataTables/Relaxhk.cin` is a protected personal table — never modify it.

## 2. Linux-Native Scope & Guardrails
- Scope all `KeyKeyLinux` changes strictly to Linux-native `Linux/` and `Packaging/` (`IBus + GTK`, Wayland / X11, desktop theme integration, Ubuntu `.deb`, and Fedora Workstation `.rpm` packaging).
- For major UX or packaging changes, confirm an aligned design issue exists before writing code.
- Do **NOT** bump release version numbers (`Linux/src/keykey_prefs.c`, `Packaging/ubuntu/debian/control`, `Packaging/fedora/keykey.spec`, `Linux/data/keykey.xml.in`, `EngineRust/Cargo.toml`, `Packaging/ReleaseNotes.md`) in contributor PRs.

## 3. Linux Build & Verification Commands
- Build native Linux binaries and GTK UI:
  - `./Tools/build-linux.sh`
- Run the full Linux smoke and integration suite (X11 / Wayland / IBus):
  - `./Tools/smoke-linux.sh`
- Optional read-only check of the mirrored Rust engine tests:
  - `cargo test --manifest-path EngineRust/Cargo.toml --lib`

## 4. Attribution
When referencing a human contributor's issue, prototype, or suggestion, follow [`CONTRIBUTING.en.md`](CONTRIBUTING.en.md#4-contributor-appreciation--attribution-policy).

# Contributing to KeyKeyLinux

> **[繁體中文版 → CONTRIBUTING.md](CONTRIBUTING.md)**

Thank you for your interest in the **KeyKey** open-source IME family! To keep all three platforms in sync, help every contribution land smoothly, and ensure every contributor receives clear recognition, please take two minutes to read this guide before opening an Issue or Pull Request.

---

## 1. 3-OS Repository Topology (Upstream SSOT)

KeyKey spans three repositories, with **`keithligh/KeyKeyWin`** serving as the **single upstream Source of Truth (SSOT)** for the shared IME engine and lexicon pipeline:

| Repository | Role | Owned Paths | Submit Issues and PRs Here For |
| :--- | :--- | :--- | :--- |
| **[`keithligh/KeyKeyWin`](https://github.com/keithligh/KeyKeyWin)** *(Upstream SSOT)* | Shared Core + Windows 11 | `EngineRust/`, `DataTables/`, `Tools/BuildDatabase.py`, `docs/CROSS_PLATFORM_SYNC.md`, `WindowsModern/`, `Packaging/Windows/` | All shared IME engine logic (Smart Cantonese, BlendedMixed, Cangjie, Quick, Stroke 5, Bopomofo, Hanyu Pinyin, Associated Phrases, English Translation, SQLite user DB, KLM lexicon), table changes, cross-platform feature proposals, and Windows 11 native UI and installer |
| **[`keithligh/KeyKeyMac`](https://github.com/keithligh/KeyKeyMac)** *(Downstream macOS)* | macOS Native Frontend | `MacOS/` (Swift `InputMethodKit`, macOS Preferences, `.pkg` and `.dmg`) | macOS-native UI, `InputMethodKit` integration, macOS shortcuts, and macOS installer only *(shared core synced one-way from `KeyKeyWin` release tags)* |
| **[`keithligh/KeyKeyLinux`](https://github.com/keithligh/KeyKeyLinux)** *(This Repo, Downstream Linux)* | Linux Native Frontend | `Linux/` (`IBus + GTK`, Linux UI, desktop theme integration) and `Packaging/` (Ubuntu `.deb` and Fedora Workstation `.rpm`) | Linux-native UI, `IBus + GTK`, Wayland and X11 integration, desktop dark-mode theming, and `.deb` / `.rpm` packaging only *(shared core synced one-way from `KeyKeyWin` release tags)* |

> **Why must shared-core changes land in `KeyKeyWin` first?**
> `EngineRust/`, `DataTables/`, and `Tools/BuildDatabase.py` in `KeyKeyLinux` are read-only downstream mirrors overwritten one-way from `KeyKeyWin` release tags (see upstream [`docs/CROSS_PLATFORM_SYNC.md`](https://github.com/keithligh/KeyKeyWin/blob/main/docs/CROSS_PLATFORM_SYNC.md)). Direct edits to `EngineRust/` in `KeyKeyLinux` cannot be safely merged because the next upstream sync would overwrite them or cause cross-platform divergence.

---

## 2. Discuss First for Major Features

- **Small Linux-native bug fixes, tests, and docs:** Direct Pull Requests touching `Linux/`, `Packaging/`, or documentation are welcome right here in `KeyKeyLinux`.
- **Shared-core and cross-platform features:** For new input modes, new `.plist` or FFI keys, candidate display or ranking changes, default-key adjustments, or lexicon structure changes, please open a short design issue in [`keithligh/KeyKeyWin`](https://github.com/keithligh/KeyKeyWin/issues/new/choose) first so we can align cross-platform UX and architecture before writing code.
- **Major Linux desktop or packaging changes:** For architectural windowing changes, new desktop integrations, or new distro packaging formats, please open a brief issue in `KeyKeyLinux` first to align scope.
- **Protected file:** `DataTables/Relaxhk.cin` is the author's personal table; please do not modify it in PRs.
- **Release versions:** Contributor PRs do not need to bump version numbers (`Linux/src/keykey_prefs.c`, `Packaging/ubuntu/debian/control`, `Packaging/fedora/keykey.spec`, `Linux/data/keykey.xml.in`, `EngineRust/Cargo.toml`, `Packaging/ReleaseNotes.md`, etc.); versions follow upstream `KeyKeyWin` and are updated by the maintainer at release time.

---

## 3. Note for AI Coding Agents

AI-assisted contributions (Claude Code, Codex, Cursor, Copilot, Windsurf, Antigravity, etc.) are welcome, provided:

1. Your agent reads root [`AGENTS.md`](AGENTS.md) and this guide before editing code.
2. You personally understand and test all submitted code and tests.
3. If a task in `KeyKeyLinux` touches `EngineRust/`, `DataTables/`, or `Tools/BuildDatabase.py`, stop immediately and open the design issue or PR in `keithligh/KeyKeyWin` instead so the improvement lands cleanly across Windows, macOS, and Linux.

---

## 4. Contributor Appreciation & Attribution Policy

Every community report, idea, prototype, and Pull Request is a valued contribution. We never take someone else's ideas without credit, and we never let a contributor's effort go to waste. While KeyKey is solo-maintained for now (without `Co-authored-by:` trailers), we warmly recognize everyone's help as valued **Contributors**:

1. **Merged Pull Requests:** PRs that fit the Linux architecture and pass tests are merged directly, preserving full GitHub PR and Contributor history.
2. **Credits in Commits & Release Notes:** Changes inspired by community reports, suggestions, or prototypes explicitly credit `@handle` and link the originating cross-repo issue or PR in commits (`Reported-by:`, `Suggested-by:`, `Ref:`), and thank contributors under **Community Credits** in `Packaging/ReleaseNotes.md`.
3. **Respect for Unmerged Prototypes:** If a downstream or out-of-scope PR cannot be merged as-is due to cross-platform architecture or default UX fit, we explain why thoughtfully, and we always ask the original author before building on their idea upstream — with full public credit in commits and release notes.

---

## 5. Local Build & Test Quickstart

- **Build native Linux binaries and GTK UI:**
  ```bash
  ./Tools/build-linux.sh
  ```
- **Run the full Linux smoke and integration suite (X11, Wayland, and IBus):**
  ```bash
  ./Tools/smoke-linux.sh
  ```
- **Optional packaging scripts:**
  - Ubuntu `.deb`: `./Packaging/ubuntu/build-deb.sh`
  - Fedora Workstation `.rpm`: `./Packaging/fedora/build-rpm.sh`
- **Optional read-only check of the mirrored Rust engine tests:**
  ```bash
  cargo test --manifest-path EngineRust/Cargo.toml --lib
  ```

For private vulnerability disclosures, use [GitHub Security Advisories](https://github.com/keithligh/KeyKeyLinux/security/advisories/new) (see upstream [Security Policy](https://github.com/keithligh/KeyKeyWin/blob/main/SECURITY.md)). For community standards, see the upstream [Code of Conduct](https://github.com/keithligh/KeyKeyWin/blob/main/CODE_OF_CONDUCT.md).

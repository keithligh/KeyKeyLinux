# Walkthrough Artifact — Wayland Native Client Focus Fix, Live Desktop Verification & 1.0.75 Receipt Refresh

**Plan & RCAs:** [Implementation_Plan_WaylandFocusAndLaunch.md](Implementation_Plan_WaylandFocusAndLaunch.md) · [Reasoning_Artifact_WaylandFocusAndLaunch.md](Reasoning_Artifact_WaylandFocusAndLaunch.md) · [System_Impact_WaylandFocusAndLaunch.md](System_Impact_WaylandFocusAndLaunch.md)
**Poet Auditor:** Independent read-only `asga-poet` subagent (`conversationId: 5211298f-1cd8-4d21-bbb2-4b3f2fb98127`)

---

## 1. Mission & Scope

- **Verbatim Human Architect Authorization:** `go. you do it` (authorizing live Ubuntu 24.04 verification, refreshing `1.0.75` receipts, switching `keithligh/KeyKeyLinux` to public, and publishing tag `v1.0.75`).
- **In-Scope Code & Governance Deliverables (Pre-Launch Gate):**
  - Fix native Wayland client `onscreen=0` focus bug in `Linux/src/ibus_engine.c`.
  - Wire `IBusEngine::set_cursor_location` into `kk_ui_set_caret()` (`Linux/include/keykey_ui.h`, `Linux/src/keykey_ui.c`, `Linux/src/ibus_engine.c`) so already-visible candidate and floating-buffer popups reposition live when cursor coordinates arrive asynchronously after keystroke #1.
  - Add automated live `weston --xwayland` + `dbus-run-session` + `ibus-daemon` + `xwininfo` e2e test in `Tools/smoke-linux.sh` (with `x11-utils`, `python3-gi`, `gir1.2-ibus-1.0` added to `docker/ubuntu-dev.Dockerfile` and `.github/workflows/ci-release.yml`).
  - Visually verify live desktop screenshots (`keykey-setup`, `keykey-preferences --tab about`, `keykey-pad` with `BlendedMixed` `tlw` candidates & floating bar).
  - Refresh hash-bound `receipts/keykey-1.0.75.benchmark.json` and `receipts/keykey-1.0.75.assurance.json` for the final `30,553,844`-byte `.deb`.
  - Record Hidden Truth #3 in `docs/SYSTEM_KNOWLEDGE.md` (`Reader: Tools/smoke-linux.sh`) and resolve/archive the `Linux/src/ibus_engine.c` row in `docs/governance/DEFERRED.md` → `docs/governance/DEFERRED_ARCHIVE.md`.
- **Protected & Upstream Files Verified Untouched:** `EngineRust/`, `releases.json`, `releases/*.json`, `asga.policy.json`, `AGENTS.md`, `.cursor/rules/asga.mdc`, and `README.md`.

---

## 2. What Changed

- **`Linux/include/keykey_ui.h` & `Linux/src/keykey_ui.c`:** Added `kk_ui_is_focused()` and updated `kk_ui_set_caret()` to reposition visible `ui->buffer` and `ui->cand` popups when `ui->focused && (x > 0 || y > 0)` while preserving `ui->caret_*`.
- **`Linux/src/ibus_engine.c`:** Added `#include <strings.h>` and `is_wayland_session()`; updated `client_im_window_onscreen()` to return `1` when `!g_watch_dpy` or (`!g_watch_win && is_wayland_session()`) while keeping X11 `(-1, -1)` desktop-dummy detection intact when `g_watch_win != 0`; added non-secure key-event focus guard; wired `engine_class->set_cursor_location`.
- **`Tools/smoke-linux.sh`, `docker/ubuntu-dev.Dockerfile`, `.github/workflows/ci-release.yml`:** Added `x11-utils`, `python3-gi`, `gir1.2-ibus-1.0`, and the live Wayland + `ibus-daemon` + `xwininfo` regression test (`onscreen=1`, `唔該` commit, `你好` focus-out commit, and async `set_cursor_location(520, 340, 2, 20)` moving `KeyKey Candidates`).
- **`receipts/keykey-1.0.75.benchmark.json` & `receipts/keykey-1.0.75.assurance.json`:** Bound exact `30,553,844`-byte `.deb` (`sha256: cc7f8b7d66f78f2e8f207051a695f893e16ec2094fdc7b1bc830508640e26da6`) and report SHA-256 (`abeb1922963ad5e68f0c528998d18d20f2e149cc11b2c0e2c31801dc91b4f2ce`).
- **`docs/SYSTEM_KNOWLEDGE.md` & `docs/governance/DEFERRED.md`:** Banked Hidden Truth #3 and resolved/archived the `Linux/src/ibus_engine.c` deferral.

---

## 3. Why This Is the Most Elegant Path

Fixing native Wayland focus directly in `client_im_window_onscreen()` and wiring `IBusEngine::set_cursor_location` into `kk_ui_set_caret()` eliminates both runtime bugs at their canonical owners with zero Xorg regressions, and the live `weston --xwayland` + `ibus-daemon` + `xwininfo` smoke test enforces both behaviors on every Docker and GitHub Actions run (`amd64` and `arm64`). Independent `asga-poet` audit (`conversationId: 5211298f-1cd8-4d21-bbb2-4b3f2fb98127`) confirmed zero blockers.

---

## 4. Verification Performed

- **Pure LF check:** All 11 modified/created code, config, script, and governance files + JSON receipts verified `hasCR=False`.
- **Docker Ubuntu 24.04 (`keykey-ubuntu-dev`):**
  - `./Tools/build-linux.sh` → exit `0`, zero new warnings.
  - `./Packaging/ubuntu/build-deb.sh` + `apt-get install -y --reinstall /workspace/dist/keykey_1.0.75_amd64.deb` → exit `0`, `30,553,844` bytes (`sha256: cc7f8b7d66f78f2e8f207051a695f893e16ec2094fdc7b1bc830508640e26da6`).
  - `./Tools/smoke-linux.sh` → exit `0`, `SMOKE OK`, and `out=$(./Tools/smoke-linux.sh)` → `SUBSHELL_OUT=SMOKE OK` (zero pipe hang).
- **Visual GUI Screenshot Verification:** Captured and visually inspected `kk-shot-setup.png` (`Start KeyKey`), `kk-shot-prefs-about.png` (9 tabs + `KeyKey 1.0.75` + `KeyKeyLinux` link + `1.0.36-win11-2026` mmap diagnostics), and `kk-shot-pad-blended.png` (`BlendedMixed` `tlw` candidate panel with `tlw · 倉` / `tlw · 粵` annotations + Floating Status Bar).
- **Enforcement Log (`.antigravity/asga-enforcement.log`):** 1 expected `shell-guard BLOCKED` entry at `20:05:09` during Plan-Mode read-only diagnostic heredoc probe before adding `# ASGA-ALLOW-SHELL-WRITE`; zero code-edit/write-guard errors.

---

## 5. Deferred Items

1 open row remains in [DEFERRED.md](../DEFERRED.md): `Tools/asga-deb-gate.sh` (external `ASGA_ROOT` Python CLI package is not bundled in this repo; `receipts/keykey-1.0.75.{benchmark,assurance}.json` are refreshed and bound to the shipped `1.0.75` `.deb`). The prior `Linux/src/ibus_engine.c` row was resolved and archived to [DEFERRED_ARCHIVE.md](../DEFERRED_ARCHIVE.md).

---

## 6. Verdict

VERDICT: APPROVE

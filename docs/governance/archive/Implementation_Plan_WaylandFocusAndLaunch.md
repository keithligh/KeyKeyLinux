# Implementation Plan — Wayland Native Client Focus Fix, Live Desktop Verification & Public `v1.0.75` Launch

## 1. Verbatim Request & Scope Check

**Previous Recommendation:**
> **Recommended next step:** Test `dist/keykey_1.0.75_amd64.deb` briefly on a live Ubuntu 24.04 desktop/VM first; once you confirm it looks good (or if you want to launch right now), give explicit approval to refresh the `1.0.75` receipts, make `keithligh/KeyKeyLinux` public, and push tag `v1.0.75`.

**Verbatim Human Architect Request:**
> `go. you do it`

**Scope Check:** Fix the 2 concrete runtime defects discovered during our live Ubuntu 24.04 Wayland + `ibus-daemon` verification (`client_im_window_onscreen()` returning `0` for native Wayland clients, and async `SetCursorLocation` not repositioning visible popups), add end-to-end Wayland + `ibus-daemon` + `xwininfo` regression coverage to `Tools/smoke-linux.sh`, capture and inspect live desktop screenshots, refresh `receipts/keykey-1.0.75.{benchmark,assurance}.json`, audit with `asga-poet` + CodeRabbit, push `main`, flip `keithligh/KeyKeyLinux` to public, push tag `v1.0.75`, and verify the live public GitHub Release (`amd64` + `arm64` + `SHA256SUMS.txt`) and live `HTTP 200` updater endpoint. Protected files (`releases.json`, `releases/*.json`, `asga.policy.json`, `AGENTS.md`, `.cursor/rules/asga.mdc`, `README.md`) and `EngineRust/` remain untouched.

---

## 2. Objective & Forensic Link

- **Objective:** Ensure KeyKey works reliably in native Wayland apps on Ubuntu 24.04 GNOME Wayland (focused UI state, live cursor-following candidate window, focus-loss residue commit), visually verify desktop chrome, bind `1.0.75` receipts to the final `.deb`, and complete the authorized public `v1.0.75` launch on GitHub.
- **Forensic RCA:** [Reasoning_Artifact_WaylandFocusAndLaunch.md](Reasoning_Artifact_WaylandFocusAndLaunch.md)

---

## 3. SSOT Map

- **Product Truth:** User authorization (`go. you do it`), `asga.policy.json`, `docs/upstream-parity-plan.md`.
- **Plan:** `docs/governance/Implementation_Plan_WaylandFocusAndLaunch.md` and `docs/governance/System_Impact_WaylandFocusAndLaunch.md`.
- **Owners:**
  - IBus focus, key, and cursor location bridging: `Linux/src/ibus_engine.c`
  - GTK popup focus getter & caret repositioning: `Linux/include/keykey_ui.h`, `Linux/src/keykey_ui.c`
  - Live Wayland + IBus end-to-end smoke check: `Tools/smoke-linux.sh`
  - Dev container & CI packages: `docker/ubuntu-dev.Dockerfile`, `.github/workflows/ci-release.yml`
  - Hash-bound verification receipts: `receipts/keykey-1.0.75.benchmark.json`, `receipts/keykey-1.0.75.assurance.json`
- **Mirrors:** `docs/SYSTEM_KNOWLEDGE.md` (`Reader: Tools/smoke-linux.sh`), `docs/governance/DEFERRED.md`.
- **Retirement:** Resolve open `Linux/src/ibus_engine.c` deferral in `docs/governance/DEFERRED.md`.

---

## 4. Planned Changes per File

- **Modify** `Linux/include/keykey_ui.h`: Declare `int kk_ui_is_focused(const KkUiHost *ui);`.
- **Modify** `Linux/src/keykey_ui.c`: Implement `kk_ui_is_focused()` and reposition visible `ui->buffer` / `ui->cand` inside `kk_ui_set_caret()` when `ui->focused && (x > 0 || y > 0)`.
- **Modify** `Linux/src/ibus_engine.c`: Add `#include <strings.h>` and `is_wayland_session()`, fix `client_im_window_onscreen()` for native Wayland clients (`!g_watch_dpy` or `!g_watch_win && is_wayland_session()`), ensure non-secure key events mark `ui->focused = 1`, and wire `engine_class->set_cursor_location`.
- **Modify** `docker/ubuntu-dev.Dockerfile` & `.github/workflows/ci-release.yml`: Add `x11-utils`, `python3-gi`, and `gir1.2-ibus-1.0`.
- **Modify** `Tools/smoke-linux.sh`: Add live `weston --xwayland` + `dbus-run-session` + `ibus-daemon` + `xwininfo` test verifying `onscreen=1`, `"唔該"` commit, focus-out `"你好"` commit, and `"KeyKey Candidates"` X coordinate tracking async `set_cursor_location(520, 340, 2, 20)`.
- **Modify** `receipts/keykey-1.0.75.benchmark.json` & `receipts/keykey-1.0.75.assurance.json`: Bind exact final `dist/keykey_1.0.75_amd64.deb` byte count & SHA-256 and report SHA-256.
- **Modify** `docs/SYSTEM_KNOWLEDGE.md` & `docs/governance/DEFERRED.md`.

---

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Justification:** Minimal, targeted C fixes inside the exact IBus/UI owners; preserves all X11 behavior unchanged (`!g_watch_win` still returns `0` on pure Xorg) while fixing native Wayland clients cleanly.
- **Risks & Rollback:** Code changes are self-contained and revertible via `git revert`; GitHub repository visibility can be toggled back if needed; tag `v1.0.75` is only pushed after `asga-poet` `VERDICT: APPROVE`, visual screenshot verification, and CodeRabbit CLI pass.

---

## 6. Verification Plan

1. Pure LF check on all modified/created files.
2. Inside `keykey-ubuntu-dev`: `./Tools/build-linux.sh` (zero new warnings), `./Packaging/ubuntu/build-deb.sh`, `apt-get install -y --reinstall /workspace/dist/keykey_1.0.75_amd64.deb`, `./Tools/smoke-linux.sh` (including live Wayland + IBus + `xwininfo` coordinate assertion and subshell pipe-hang check).
3. Capture and visually inspect real PNG screenshots (`keykey-setup`, `keykey-preferences --tab about`, and `keykey-pad` with Floating Bar + Candidate Panel + Symbol Table / Punctuation Keyboard) via `read_file`.
4. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.
5. Local commit + CodeRabbit CLI review (`--base-commit ceeda33`).
6. Push `main`, switch `keithligh/KeyKeyLinux` to public, push tag `v1.0.75`, verify live GitHub Actions `build-amd64` + `build-arm64` + `publish-release` green, and verify unauthenticated `HTTP 200` from `https://api.github.com/repos/keithligh/KeyKeyLinux/releases/latest`.

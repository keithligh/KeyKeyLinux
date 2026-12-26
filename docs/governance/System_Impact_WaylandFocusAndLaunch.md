# System Impact — Wayland Native Client Focus, Async Cursor Tracking & 1.0.75 Launch

## Surfaces Touched

| File | Action | Surface |
| :--- | :---: | :--- |
| `Linux/include/keykey_ui.h` | Modify | Public `kk_ui_is_focused()` getter declaration |
| `Linux/src/keykey_ui.c` | Modify | `kk_ui_is_focused()` implementation + live popup repositioning inside `kk_ui_set_caret()` |
| `Linux/src/ibus_engine.c` | Modify | Wayland `client_im_window_onscreen()` guard, key-event focus guard, `set_cursor_location` handler |
| `docker/ubuntu-dev.Dockerfile` | Modify | Add `x11-utils`, `python3-gi`, `gir1.2-ibus-1.0` for Wayland + IBus e2e test |
| `.github/workflows/ci-release.yml` | Modify | Add `x11-utils`, `python3-gi`, `gir1.2-ibus-1.0` to `amd64` and `arm64` jobs |
| `Tools/smoke-linux.sh` | Modify | Live `weston --xwayland` + `dbus-run-session` + `ibus-daemon` + `xwininfo` e2e test |
| `receipts/keykey-1.0.75.benchmark.json` | Modify | Refresh `.deb` byte count & SHA-256 for final `1.0.75` package |
| `receipts/keykey-1.0.75.assurance.json` | Modify | Refresh `report_sha256` bound to refreshed benchmark report |
| `docs/SYSTEM_KNOWLEDGE.md` | Modify | Bank Hidden Truth #3 (`Reader: Tools/smoke-linux.sh`) |
| `docs/governance/DEFERRED.md` | Modify | Mark `Linux/src/ibus_engine.c` Wayland row `resolved` |

---

## Consumers Traced

- **`kk_ui_set_caret()` callers:**
  - `Linux/src/ibus_engine.c:120` (`apply_snapshot`) and new `keykey_engine_set_cursor_location()`
  - `Linux/src/keykey_pad.c:178, 183` (`update_caret`) — called immediately before `kk_ui_apply_snapshot`; repositioning visible popups is idempotent and safe.
- **`kk_ui_is_focused()` callers:** `Linux/src/ibus_engine.c` (`keykey_engine_process_key_event`).
- **Protected & upstream boundaries verified untouched:** `EngineRust/`, `releases.json`, `releases/*.json`, `asga.policy.json`, `AGENTS.md`, `.cursor/rules/asga.mdc`, `README.md`.

---

## Cascade Risks

- **X11 desktop-click dummy window behavior preserved:** When `g_watch_win != 0` (every X11 / Xwayland client window, including `ibus-x11`'s `(-1, -1)` dummy window), `client_im_window_onscreen()` executes the exact existing `XGetWindowAttributes` + `XTranslateCoordinates` `!(x < 0 && y < 0)` check.
- **No recursive popup move loops:** `kk_ui_set_caret()` saves and restores `ui->caret_x/y/w/h` around `place_near_caret()` and never emits `SetCursorLocation` back to IBus.

---

## Verification Evidence

- **LF line endings:** All 11 modified/created code, config, script, and governance files + refreshed JSON receipts verified `hasCR=False`.
- **`./Tools/build-linux.sh` (`keykey-ubuntu-dev`):** Exit `0`; all 5 Linux binaries built cleanly with zero new compiler warnings.
- **`./Packaging/ubuntu/build-deb.sh` + `apt-get install -y --reinstall`:** Exit `0`; built `dist/keykey_1.0.75_amd64.deb` (`30,553,844` bytes, `sha256: cc7f8b7d66f78f2e8f207051a695f893e16ec2094fdc7b1bc830508640e26da6`) and bare-filename `dist/SHA256SUMS.txt`; reinstalled cleanly via `apt-get`.
- **`./Tools/smoke-linux.sh` + subshell check (`keykey-ubuntu-dev`):** Exit `0`, `SMOKE OK` and `SUBSHELL_OUT=SMOKE OK` (zero pipe hang). Live headless `weston 13.0.0 -B headless --xwayland --width=1280 --height=900` + `dbus-run-session` + `ibus-daemon` + `xwininfo` verified:
  - `ibus-focus-in watch=0x0 top=0x0 onscreen=1` for native Wayland client context,
  - `"唔該"` committed on Space and `"你好"` committed on `focus_out()`,
  - `"KeyKey Candidates"` repositioned dynamically to match async `set_cursor_location(520, 340, 2, 20)` (`x >= 480, y >= 300`).
- **Visual GUI Screenshot Verification (captured inside `keykey-ubuntu-dev` and visually inspected via `read_file`):**
  - `kk-shot-setup.png`: `Start KeyKey` warm-cream card layout, crisp `唔該` CJK rendering, all 5 action buttons clean.
  - `kk-shot-prefs-about.png`: 9 single-line tabs, `KeyKey 1.0.75`, `KeyKeyLinux 由 Keith Li 創作`, left-aligned `github.com/keithligh/KeyKeyLinux/releases` link, `Lexicon: 1.0.36-win11-2026 (Zero-Copy mmap Active) | Unigrams: 841145 | Bigrams: 20151 | SQLite: 3.45.1`.
  - `kk-shot-pad-blended.png`: `KeyKey 打字練習` composing `tlw` (`廿中田`) in `BlendedMixed` with Candidate Panel directly below caret (`1 苖 tlw · 倉`, `2 銅鑼灣 tlw · 粵`, ..., `1/4` pager) and Floating Status Bar docked bottom-right (`混合輸入（倉頡＋粵語＋英譯）`, `中`, `半`, `繁`, `☺`, `⌨`, `⚙`).
- **Hash-Bound Receipts:** `receipts/keykey-1.0.75.benchmark.json` (`deb_bytes: 30553844`, `deb_sha256: cc7f8b7d66f78f2e8f207051a695f893e16ec2094fdc7b1bc830508640e26da6`) and `receipts/keykey-1.0.75.assurance.json` (`report_sha256: abeb1922963ad5e68f0c528998d18d20f2e149cc11b2c0e2c31801dc91b4f2ce`).
- **Enforcement Log (`.antigravity/asga-enforcement.log`):** 1 expected `shell-guard BLOCKED` entry at `20:05:09` during Plan-Mode read-only diagnostic heredoc probe before adding `# ASGA-ALLOW-SHELL-WRITE`; zero code-edit/write-guard errors.

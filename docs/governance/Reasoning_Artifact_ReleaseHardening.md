# Reasoning Artifact — KeyKeyLinux Public Release Hardening

**Date:** 2026-12-26
**Repeat-Key:** problem=linux-public-release-updater-wayland-packaging-ci-gaps · method=keykeylinux-url-atomic-0644-download-gdk-x11-wayland-fallback-noble-control-ci-sha256sums
**Own-part:** Prior commits `7693c1b`, `af44ef6`, and `085d23f` added Docker dev setup, KeyKeyWin `v1.0.36` sync, and `custom_assoc.c`/`keykey_prefs.c` fixes without auditing pre-existing `KeyKeyUbuntu` release wiring · ruled out as regression source — pre-existing `KeyKeyUbuntu` URLs, `mkstemp`/`rename` updater staging, unset `GDK_BACKEND`, `debian/control` dependencies, and missing CI/`SHA256SUMS.txt` predated `7693c1b`

---

## 1. The Symptom

Before cutting a public Ubuntu 24.04 `.deb` release on `https://github.com/keithligh/KeyKeyLinux`, empirical validation against the live Ubuntu 24.04 container, ELF metadata, Ubuntu `noble` desktop package seeds, a live headless Wayland compositor (`weston --xwayland`), and the GitHub Releases API exposed four concrete release-blocking defect clusters:

1. **Broken Self-Updater & Stale `KeyKeyUbuntu` Wiring:** Clicking "Check for Updates" queries `https://api.github.com/repos/keithligh/KeyKeyUbuntu/releases/latest` (private repo, 0 releases → `HTTP 404`). In addition, `finish_verified_download()` moves `/tmp/keykey-update-XXXXXX` (`0600`, no `.deb` suffix) with a single `rename()` into `$HOME/Downloads/<asset>`, which fails on cross-device `/tmp` (`tmpfs` → `/home`, `EXDEV`) or localized XDG Downloads directories (`~/下載`), falling back to `xdg-open '/tmp/keykey-update-XXXXXX'` without a `.deb` suffix and with `0600` permissions unreadable by `_apt` / Ubuntu App Center. `set_update_status()` also leaks `g_markup_escape_text()`.
2. **Broken GTK 3 Popup Positioning Under Default Ubuntu 24.04 Wayland Sessions:** Running `keykey-pad` (which shares `KkUiHost` in `Linux/src/keykey_ui.c` with `ibus-engine-keykey`) under a live Wayland compositor (`weston 13.0.0 -B headless --xwayland`) with `GDK_BACKEND` unset emitted `Gdk-CRITICAL: gdk_seat_get_keyboard: assertion 'GDK_IS_SEAT (seat)' failed` and `Gdk-Message: Window ... is a temporary window without parent, application will not be able to position it on screen.`
3. **Inaccurate `.deb` Dependencies & ABI Floor:** `Packaging/ubuntu/debian/control` omits `curl`, `ca-certificates`, `xdg-utils`, and `libc6 (>= 2.39)`, while advertising invalid pre-24.04 fallbacks (`| libgtk-3-0`, `| libicu72`) that cannot load the Ubuntu 24.04 ELF binary (`GLIBC_2.39` + `libicuuc.so.74`).
4. **Missing Release Integrity Artifact & CI Workflow:** `Packaging/ubuntu/build-deb.sh` does not emit `dist/SHA256SUMS.txt` (required by `finish_verified_download()` in `keykey_prefs.c`), installs `keykey-preferences.desktop` twice, and the repository has no `.github/workflows/ci-release.yml`.

---

## 2. The Root Cause

1. **Origin-repo migration & POSIX temp-file assumptions:** `KeyKeyLinux` was forked from `KeyKeyUbuntu` without updating the 9 hardcoded `KeyKeyUbuntu` strings in `Linux/src/keykey_prefs.c` and `Packaging/ubuntu/debian/control` (or the header in `THIRD_PARTY_NOTICES.md`). `finish_verified_download()` assumed `/tmp` and `$HOME/Downloads` always share a mount point, assumed the English folder name `~/Downloads`, left `mkstemp`'s `0600` mode untouched, and interpolated paths/URLs into `/bin/sh -c` single quotes.
2. **Wayland protocol surface rules vs GTK 3 parentless `GTK_WINDOW_POPUP`:** Under `GdkWaylandDisplay`, GTK 3 cannot map parentless `GTK_WINDOW_POPUP` windows as `xdg_popup` surfaces and Wayland compositors forbid global `gtk_window_move()` coordinates; `gdk_get_default_root_window()` also returns `NULL`. Neither `ibus_engine.c` nor `keykey_pad.c` selected `GDK_BACKEND=x11,wayland` before `gtk_init_check()`/`gtk_init()`, even though Ubuntu 24.04 `ubuntu-session` has a hard `Depends: xwayland`.
3. **Unverified manual `debian/control` list:** `Packaging/ubuntu/debian/control` was hand-maintained without verifying against Ubuntu 24.04 `ubuntu-desktop(-minimal)` seeds (`curl` is absent) or `objdump -p` ELF versioned symbols (`GLIBC_2.39`, `NEEDED libicuuc.so.74`).
4. **Missing automated release pipeline:** Unlike `KeyKeyWin` and `KeyKeyMac` (both shipping via `.github/workflows/ci-release.yml` with bare-filename `SHA256SUMS.txt`), `KeyKeyLinux` lacked both `SHA256SUMS.txt` emission in `build-deb.sh` and a GitHub Actions build/test/release workflow.

---

## 3. The Evidence

- **Live HTTP probes (Ubuntu 24.04 container):**
  - `https://api.github.com/repos/keithligh/KeyKeyUbuntu/releases/latest` → `HTTP 404`
  - `https://api.github.com/repos/keithligh/KeyKeyLinux/releases/latest` → `HTTP 404` (private, 0 releases)
  - `https://api.github.com/repos/keithligh/KeyKeyMac/releases/latest` → `HTTP 200` (`v1.0.36`, `SHA256SUMS.txt` bare filenames)
- **Code & metadata audit:**
  - `Linux/src/keykey_prefs.c:5181-5190` (`set_update_status` leaks `g_markup_escape_text`), `5233-5293` (`finish_verified_download` `rename()`/`0600`/shell `sha256sum`/`xdg-open`), `5295-5318` (`apply_release_json` unvalidated `tag_name`), `5460-5510` (shell-interpolated `curl` + `KeyKeyUbuntu`), `5652-5738` (`KeyKeyUbuntu` UI links).
  - `Linux/src/ibus_engine.c:924, 1257` and `Linux/src/keykey_pad.c:398`: `gtk_init_check` / `gtk_init` called without `setenv("GDK_BACKEND", "x11,wayland", 0)`.
  - Live headless `weston 13.0.0 -B headless --xwayland` probe:
    - Default (`GDK_BACKEND` unset): `Gdk-CRITICAL **: gdk_seat_get_keyboard: assertion 'GDK_IS_SEAT (seat)' failed` and `Gdk-Message: Window 0x5f0094dff580 is a temporary window without parent, application will not be able to position it on screen.`
    - With `GDK_BACKEND=x11,wayland`: automatically launched on-demand `/usr/bin/Xwayland`, created root window, and mapped `keykey-pad` + floating bar with zero `Gdk-CRITICAL` or positioning warnings.
  - `apt-cache depends ubuntu-session` → `Depends: xwayland`.
  - `apt-cache depends ubuntu-desktop-minimal` and `ubuntu-desktop` → `curl` absent from both `Depends` and `Recommends`; `xdg-utils` only in `Recommends`.
  - `objdump -p build/ibus-engine-keykey` → `NEEDED libicuuc.so.74` and `GLIBC_2.39`.
  - `Packaging/ubuntu/build-deb.sh:50, 57` → duplicate install of `keykey-preferences.desktop`; no `SHA256SUMS.txt` generation.
- **Settled via Decisions API (`id=gen_01MARWVSETG2PPH9K8KP2XDRTC`, `google/gemini-decision-2`, `zdr=confirmed`):**
  - `wayland_strategy = gdk_x11_fallback` (`p=0.97`, `c=0.97`)
  - `deb_target_floor = pin_ubuntu_2404_noble` (`p=0.98`, `c=0.98`)
  - `updater_exdev_perm_fix = yes` (`p=0.97`)

---

## 4. The Resolution

1. Harden `Linux/src/keykey_prefs.c`: update all 8 `KeyKeyUbuntu` refs to `KeyKeyLinux`, free `g_markup_escape_text()`, validate release semver tags and `.deb` asset names, replace shell-interpolated `curl`/`sha256sum`/`xdg-open` with positional args / argument-vector `g_spawn_*`, stage verified `.deb` files atomically via `stage_deb_atomic_0644()` into XDG Downloads → `$HOME/Downloads` → `/tmp/<asset_name>` with `0644` permissions and guaranteed `.deb` extension, and add `--updater-selftest`.
2. Set `setenv("GDK_BACKEND", "x11,wayland", 0)` before `gtk_init_check()`/`gtk_init()` in `Linux/src/ibus_engine.c` and `Linux/src/keykey_pad.c`.
3. Update `Packaging/ubuntu/debian/control` to accurate Ubuntu 24.04 dependencies (`libc6 (>= 2.39)`, `libgtk-3-0t64`, `libicu74`, `curl`, `ca-certificates`, `xdg-utils`, etc.) and `Homepage: https://github.com/keithligh/KeyKeyLinux`.
4. Emit and self-verify bare-filename `dist/SHA256SUMS.txt` in `Packaging/ubuntu/build-deb.sh` (removing the duplicate desktop install), update `THIRD_PARTY_NOTICES.md` (pure LF), add `xdg-utils`/`weston`/`xwayland` to `docker/ubuntu-dev.Dockerfile`, add `.github/workflows/ci-release.yml`, and enforce all contracts in `Tools/smoke-linux.sh` (including `--updater-selftest` and live headless `weston --xwayland` popup verification).

---

## 5. Knowledge Preservation

Two proven platform Hidden Truths are recorded in `docs/SYSTEM_KNOWLEDGE.md` with `Reader: Tools/smoke-linux.sh`:
1. GTK 3 parentless `GTK_WINDOW_POPUP` positioning under Ubuntu 24.04 Wayland (`GDK_BACKEND=x11,wayland` wakes on-demand `Xwayland`).
2. GitHub Releases bare-filename `SHA256SUMS.txt` and cross-device `0644` `.deb` staging contract.

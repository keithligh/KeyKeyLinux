# Walkthrough Artifact — KeyKeyLinux Public Release Hardening

**Plan & RCAs:** [Implementation_Plan_ReleaseHardening.md](Implementation_Plan_ReleaseHardening.md) · [Reasoning_Artifact_ReleaseHardening.md](Reasoning_Artifact_ReleaseHardening.md) · [System_Impact_ReleaseHardening.md](System_Impact_ReleaseHardening.md)
**Poet Auditor:** Independent read-only `asga-poet` subagent (`conversationId: 95a8f906-eeb9-45ef-9585-73cdc472875e`)

---

## 1. Mission & Scope

- **Verbatim Human Architect Approval:** `go` in response to the recommended next step:
  > Execute one release-hardening commit addressing Findings **1–4** (`KeyKeyLinux` updater URLs + cross-device/`0644`/XDG-Downloads download fix + `g_markup_escape_text` free, `setenv("GDK_BACKEND", "x11,wayland", 0)` in `ibus_engine.c` and `keykey_pad.c` with a headless Wayland smoke regression check, tightened Ubuntu 24.04 `debian/control` dependencies, `dist/SHA256SUMS.txt` generation in `build-deb.sh`, and `.github/workflows/ci-release.yml`), leaving protected `releases.json` untouched until your explicit release sign-off.
- **In-Scope Deliverables:** KeyKeyLinux updater URLs and atomic `0644` download staging (`Linux/src/keykey_prefs.c`), Wayland/Xwayland GDK backend preference (`Linux/src/ibus_engine.c`, `Linux/src/keykey_pad.c`), Ubuntu 24.04 `debian/control` ABI/runtime dependencies (`Packaging/ubuntu/debian/control`), bare-filename `dist/SHA256SUMS.txt` emission (`Packaging/ubuntu/build-deb.sh`), `THIRD_PARTY_NOTICES.md` Linux attribution, `docker/ubuntu-dev.Dockerfile` Wayland/XDG packages, `.github/workflows/ci-release.yml`, `Tools/smoke-linux.sh` regression checks, `docs/SYSTEM_KNOWLEDGE.md`, and `docs/governance/DEFERRED.md`.
- **Explicit Exclusions Verified Untouched:** `EngineRust/`, `releases.json`, `releases/*.json`, `asga.policy.json`, `AGENTS.md`, `.cursor/rules/asga.mdc`, and `README.md`.

---

## 2. What Changed

- **`Linux/src/keykey_prefs.c`:** Renamed all 8 `KeyKeyUbuntu` URLs/labels to `KeyKeyLinux`; freed `g_markup_escape_text()` in `set_update_status()`; added semver tag and `.deb` asset filename validation; replaced shell-interpolated `curl`, `sha256sum`, and `xdg-open` with positional arguments / arg-vector `g_spawn_*`; added `copy_file_atomic_0644()`, `stage_deb_atomic_0644()`, and `finish_verified_download_ex()` resolving XDG Downloads → `$HOME/Downloads` → `/tmp/<asset_name>` with `0644` permissions and guaranteed `.deb` extension; added `--updater-selftest`.
- **`Linux/src/ibus_engine.c` & `Linux/src/keykey_pad.c`:** Added `setenv("GDK_BACKEND", "x11,wayland", 0)` before `gtk_init_check()`/`gtk_init()` so parentless `GTK_WINDOW_POPUP` IME surfaces use Ubuntu 24.04's guaranteed Xwayland (`ubuntu-session Depends: xwayland`) while preserving user overrides and Wayland fallback.
- **`Packaging/ubuntu/debian/control`:** Updated `Depends:` to `libc6 (>= 2.39), ibus, libgtk-3-0t64, libibus-1.0-5, libsqlite3-0, libicu74, libx11-6, libxi6, fonts-noto-cjk, fonts-hanazono, curl, ca-certificates, xdg-utils`; updated `Homepage:` to `https://github.com/keithligh/KeyKeyLinux`; updated long description.
- **`Packaging/ubuntu/build-deb.sh`:** Removed duplicate `keykey-preferences.desktop` install and added bare-filename `dist/SHA256SUMS.txt` generation + `sha256sum -c` self-check.
- **`THIRD_PARTY_NOTICES.md`:** Added `KeyKey for Ubuntu (KeyKeyLinux)` / Linux attribution in header and Section 9.
- **`docker/ubuntu-dev.Dockerfile`:** Added `xdg-utils`, `weston`, and `xwayland`.
- **`.github/workflows/ci-release.yml`:** Added Ubuntu 24.04 `amd64` (+ public-repo `arm64`) CI build, 4-file/tag version consistency check, smoke suite, `apt-get install` verification, unified bare-filename `SHA256SUMS.txt` generation, and tagged GitHub Release publisher.
- **`Tools/smoke-linux.sh`:** Added `--updater-selftest`, zero-`KeyKeyUbuntu` grep, `debian/control` dependency assertions, `GDK_BACKEND` assertions, `dist/SHA256SUMS.txt` bare-filename verification, and pipe-safe live headless `weston --xwayland` popup check.
- **`docs/SYSTEM_KNOWLEDGE.md` & `docs/governance/DEFERRED.md`:** Recorded both platform Hidden Truths (`Reader: Tools/smoke-linux.sh`) and 2 open post-hardening deferrals.

---

## 3. Why This Is the Most Elegant Path

Each fix cures its canonical owner with minimal surface area and zero duplication: `keykey_prefs.c` owns update verification and now tests its own staging/checksum contract via `--updater-selftest`; `ibus_engine.c` and `keykey_pad.c` preserve all four required KeyKey custom GTK/Cairo IME panels via `GDK_BACKEND=x11,wayland` without rewriting rendering or violating `asga.policy.json`; `build-deb.sh` and `ci-release.yml` share the bare-filename `SHA256SUMS.txt` contract directly verified by `Tools/smoke-linux.sh`. Independent `asga-poet` audit (`conversationId: 95a8f906-eeb9-45ef-9585-73cdc472875e`) confirmed zero blockers and full SSOT alignment.

---

## 4. Verification Performed

- **Docker Ubuntu 24.04 (`keykey-ubuntu-dev`):**
  - `./Tools/build-linux.sh` → exit `0`, all 5 Linux binaries built cleanly with zero new compiler warnings.
  - `./Packaging/ubuntu/build-deb.sh` → exit `0`, built `dist/keykey_1.0.75_amd64.deb` (`30,525,514` bytes) and `dist/SHA256SUMS.txt` (`1d3cc2f5dd68a9ee247e921dc102c1dbf9e504cbc5c6a183a854db259328cb4f  keykey_1.0.75_amd64.deb`).
  - `./Tools/smoke-linux.sh` → exit `0`, `SMOKE OK` (passed `--updater-selftest`, zero-`KeyKeyUbuntu` check, `debian/control` check, `GDK_BACKEND` check, `SHA256SUMS.txt` check, and headless `weston 13.0.0 --xwayland` popup check).
  - `out=$(./Tools/smoke-linux.sh); echo SUBSHELL_OUT=$out` → exit `0`, `SUBSHELL_OUT=SMOKE OK` (no pipe hang).
  - `apt-get install -y --reinstall /workspace/dist/keykey_1.0.75_amd64.deb` + `dpkg -s keykey` → exit `0`, `Status: install ok installed`, all 13 `Depends:` satisfied.
- **Decisions API Trace:** `id=gen_01MARWVSETG2PPH9K8KP2XDRTC` (`google/gemini-decision-2`, `zdr=confirmed`) — `wayland_strategy=gdk_x11_fallback` (`p=0.97`), `deb_target_floor=pin_ubuntu_2404_noble` (`p=0.98`), `updater_exdev_perm_fix=yes` (`p=0.97`).
- **Enforcement Log (`.antigravity/asga-enforcement.log`):** Zero `ERROR` or `BLOCKED` entries since commit `085d23f`.
- **Visual Check Limitation:** Native GTK desktop UI was verified headlessly via `Xvfb` and headless `weston --xwayland` inside Docker; live visual inspection on a real Ubuntu 24.04 GNOME Wayland desktop is deferred for desktop sign-off (`docs/governance/DEFERRED.md`).

---

## 5. Deferred Items

Mirrored in [DEFERRED.md](../DEFERRED.md):
1. `Tools/asga-deb-gate.sh` — Refresh `receipts/keykey-1.0.75.{benchmark,assurance}.json` and run `python3 -m asga check-release` once external `ASGA_ROOT` Python package and explicit human release sign-off are supplied.
2. `Linux/src/ibus_engine.c` — Live Ubuntu 24.04 GNOME Wayland desktop visual & focus-loss preedit verification in native Wayland clients (GTK4 / Firefox).

---

## 6. Verdict

VERDICT: APPROVE

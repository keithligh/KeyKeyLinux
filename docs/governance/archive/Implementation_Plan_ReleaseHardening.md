# Implementation Plan — KeyKeyLinux Public Release Hardening

## 1. Verbatim Request & Scope Check

**Approved Proposal (previous assistant message):**
> **Recommended next step:** Execute one release-hardening commit addressing Findings **1–4** (`KeyKeyLinux` updater URLs + cross-device/`0644`/XDG-Downloads download fix + `g_markup_escape_text` free, `setenv("GDK_BACKEND", "x11,wayland", 0)` in `ibus_engine.c` and `keykey_pad.c` with a headless Wayland smoke regression check, tightened Ubuntu 24.04 `debian/control` dependencies, `dist/SHA256SUMS.txt` generation in `build-deb.sh`, and `.github/workflows/ci-release.yml`), leaving protected `releases.json` untouched until your explicit release sign-off. Tell me `go` if you approve executing this release-hardening pass.

**Verbatim Human Architect Approval:**
> `go`

**Scope Check:** Tightly scoped to Findings 1–4 across 8 project files (`Linux/src/keykey_prefs.c`, `Linux/src/ibus_engine.c`, `Linux/src/keykey_pad.c`, `Packaging/ubuntu/debian/control`, `Packaging/ubuntu/build-deb.sh`, `THIRD_PARTY_NOTICES.md`, `docker/ubuntu-dev.Dockerfile`, `.github/workflows/ci-release.yml`, plus `Tools/smoke-linux.sh` regression checks, `docs/SYSTEM_KNOWLEDGE.md`, and `docs/governance/DEFERRED.md`). Explicitly excludes `EngineRust/` (upstream `KeyKeyWin`-owned) and all protected governance/release files (`releases.json`, `releases/*.json`, `asga.policy.json`, `AGENTS.md`, `.cursor/rules/asga.mdc`, `README.md`).

---

## 2. Objective & Forensic Link

- **Objective:** Eliminate all 4 empirically verified public-release blockers so `KeyKeyLinux` builds, verifies, installs cleanly via `apt` on Ubuntu 24.04 (`noble`), positions custom GTK IME popups cleanly under Wayland sessions via Xwayland, verifies and stages GitHub Releases updates safely without shell injection or cross-device `EXDEV`/`0600` failures, and ships an automated GitHub Actions build/test/release pipeline generating bare-filename `SHA256SUMS.txt`.
- **Forensic RCA:** [Reasoning_Artifact_ReleaseHardening.md](Reasoning_Artifact_ReleaseHardening.md)
- **Settled Architectural Decisions (`id=gen_01MARWVSETG2PPH9K8KP2XDRTC`, `google/gemini-decision-2`, `zdr=confirmed`):**
  - `wayland_strategy`: `gdk_x11_fallback` (`p=0.97`, `c=0.97`)
  - `deb_target_floor`: `pin_ubuntu_2404_noble` (`p=0.98`, `c=0.98`)
  - `updater_exdev_perm_fix`: `yes` (`p=0.97`)

---

## 3. SSOT Map

- **Product Truth:** Approved release-hardening scope (`go`), `asga.policy.json` (9 preferences tabs + 4 custom IME panels), and `docs/upstream-parity-plan.md`.
- **Plan:** `docs/governance/Implementation_Plan_ReleaseHardening.md` and `docs/governance/System_Impact_ReleaseHardening.md`.
- **Owners:**
  - Self-updater & About metadata: `Linux/src/keykey_prefs.c`
  - IME & Typing Pad Wayland/X11 GDK backend selection: `Linux/src/ibus_engine.c`, `Linux/src/keykey_pad.c`
  - `.deb` runtime dependency & homepage metadata: `Packaging/ubuntu/debian/control`
  - `.deb` + `SHA256SUMS.txt` build packaging: `Packaging/ubuntu/build-deb.sh`
  - Third-party license notices: `THIRD_PARTY_NOTICES.md`
  - Dev container & CI release automation: `docker/ubuntu-dev.Dockerfile`, `.github/workflows/ci-release.yml`
  - Executable regression suite: `Tools/smoke-linux.sh`
- **Mirrors:** `docs/SYSTEM_KNOWLEDGE.md` (`Reader: Tools/smoke-linux.sh`), `docs/governance/DEFERRED.md`.
- **Retirement:**
  - Hardcoded `KeyKeyUbuntu` URLs/strings in `Linux/src/keykey_prefs.c` and `Packaging/ubuntu/debian/control` (replaced by `KeyKeyLinux`).
  - Misleading pre-24.04 fallback alternatives `| libgtk-3-0` and `| libicu72` in `Packaging/ubuntu/debian/control` (replaced by `libc6 (>= 2.39)`, `libgtk-3-0t64`, `libicu74`).
  - Duplicate `keykey-preferences.desktop` install line in `Packaging/ubuntu/build-deb.sh`.

---

## 4. Planned Changes per File

- **Modify** `Linux/src/keykey_prefs.c`: Fix `set_update_status()` leak; validate semver tags and `.deb` asset names; replace shell-interpolated `sha256sum`/`xdg-open`/`curl` with arg-vector `g_spawn_*` / positional args; add `stage_deb_atomic_0644()` + `finish_verified_download_ex()` (XDG Downloads → `$HOME/Downloads` → `/tmp/<asset_name>`, `0644`, `EXDEV`-safe copy); update all 8 `KeyKeyUbuntu` strings/URLs to `KeyKeyLinux`; add `--updater-selftest`.
- **Modify** `Linux/src/ibus_engine.c`: Call `setenv("GDK_BACKEND", "x11,wayland", 0)` before `gtk_init_check()` in `ensure_ui()` and `start_ibus()`.
- **Modify** `Linux/src/keykey_pad.c`: Call `setenv("GDK_BACKEND", "x11,wayland", 0)` before `gtk_init()` in `main()`.
- **Modify** `Packaging/ubuntu/debian/control`: Pin Ubuntu 24.04 dependencies (`libc6 (>= 2.39)`, `libgtk-3-0t64`, `libicu74`, `curl`, `ca-certificates`, `xdg-utils`, plus existing IBus/SQLite/X11/fonts), set `Homepage: https://github.com/keithligh/KeyKeyLinux`, update description.
- **Modify** `Packaging/ubuntu/build-deb.sh`: Remove duplicate `keykey-preferences.desktop` install; emit and verify bare-filename `dist/SHA256SUMS.txt`.
- **Modify** `THIRD_PARTY_NOTICES.md`: Include `KeyKey for Ubuntu (KeyKeyLinux)` in title/header and Section 9 platform list; normalize to pure LF.
- **Modify** `docker/ubuntu-dev.Dockerfile`: Add `xdg-utils`, `weston`, and `xwayland`.
- **Create** `.github/workflows/ci-release.yml`: Ubuntu 24.04 `amd64` (+ public-repo `arm64`) build/smoke/`apt-get install`/checksum CI and tagged GitHub Release publisher.
- **Modify** `Tools/smoke-linux.sh`: Add `--updater-selftest`, zero-`KeyKeyUbuntu` grep, `debian/control` dependency assertions, `GDK_BACKEND` assertions, `dist/SHA256SUMS.txt` bare-filename verification, and pipe-safe live headless `weston --xwayland` popup check.
- **Create** `docs/SYSTEM_KNOWLEDGE.md` and `docs/governance/DEFERRED.md`.

---

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Justification:** Every edit directly cures an empirically verified release failure without touching `EngineRust/`, `keykey_ui.c` rendering, or protected release manifests. Using `setenv("GDK_BACKEND", "x11,wayland", 0)` preserves all four mandatory custom KeyKey IME panels via Ubuntu 24.04's hard `ubuntu-session -> Depends: xwayland` dependency while honoring user overrides and Wayland fallback.
- **Risks & Rollback:**
  - Pipe-hang risk in `Tools/smoke-linux.sh` when backgrounding `weston` inside command substitution `$(...)`: mitigated by redirecting `weston` strictly `</dev/null >"$wl_log" 2>&1` and killing + waiting `$wl_pid`.
  - All edits are clean single-commit changes reversible via `git revert`.

---

## 6. Verification Plan

1. Verify pure LF line endings (`hasCR=False`) on all modified/created files.
2. Run inside `keykey-ubuntu-dev`:
   - `./Tools/build-linux.sh` (zero errors, zero new warnings)
   - `./Packaging/ubuntu/build-deb.sh` (`dist/keykey_1.0.75_amd64.deb` + bare-filename `dist/SHA256SUMS.txt`)
   - `./Tools/smoke-linux.sh` (prints `SMOKE OK`, including `--updater-selftest`, `SHA256SUMS.txt` check, and live `weston --xwayland` popup check) + verify `SMOKE_OUT="$(./Tools/smoke-linux.sh)"` returns promptly without hanging
   - `apt-get install -y --reinstall /workspace/dist/keykey_1.0.75_amd64.deb` + `dpkg -s keykey`
3. Run CodeRabbit CLI review (`review --agent --base-commit 085d23f`) after local commit.
4. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.

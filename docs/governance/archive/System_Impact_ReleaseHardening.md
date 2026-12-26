# System Impact — KeyKeyLinux Public Release Hardening

## Surfaces Touched

| File | Action | Surface |
| :--- | :---: | :--- |
| `Linux/src/keykey_prefs.c` | Modify | About tab metadata, GitHub Releases check/download/SHA-256 verification, `--updater-selftest` |
| `Linux/src/ibus_engine.c` | Modify | IBus IME daemon GTK display backend initialization (`GDK_BACKEND=x11,wayland`) |
| `Linux/src/keykey_pad.c` | Modify | Standalone typing pad GTK display backend initialization (`GDK_BACKEND=x11,wayland`) |
| `Packaging/ubuntu/debian/control` | Modify | Ubuntu 24.04 `.deb` runtime dependencies, ABI floor, homepage, description |
| `Packaging/ubuntu/build-deb.sh` | Modify | `.deb` staging cleanup + `dist/SHA256SUMS.txt` bare-filename generation & self-check |
| `THIRD_PARTY_NOTICES.md` | Modify | KeyKeyLinux attribution header & Section 9 platform list (LF normalized) |
| `docker/ubuntu-dev.Dockerfile` | Modify | Dev container packages (`xdg-utils`, `weston`, `xwayland`) |
| `.github/workflows/ci-release.yml` | Create | Automated Ubuntu 24.04 `amd64`/`arm64` CI build, smoke, `.deb` install test, and tag release |
| `Tools/smoke-linux.sh` | Modify | Updater selftest, release-metadata contract checks, `SHA256SUMS.txt` check, live headless Wayland test |
| `docs/SYSTEM_KNOWLEDGE.md` | Create | Platform Hidden Truths (`Reader: Tools/smoke-linux.sh`) |
| `docs/governance/DEFERRED.md` | Create | Open post-hardening real-desktop & ASGA release-gate rows |

---

## Consumers Traced

1. **`kk_ui_create()` / `gtk_init*()` consumers across `Linux/src/`:**
   - `Linux/src/ibus_engine.c:924, 1257` (uses `kk_ui_create`) → updated to set `GDK_BACKEND=x11,wayland` (`overwrite=0`).
   - `Linux/src/keykey_pad.c:398` (uses `kk_ui_create`) → updated to set `GDK_BACKEND=x11,wayland` (`overwrite=0`).
   - `Linux/src/keykey_prefs.c:6252` & `Linux/src/keykey_setup.c:299` (top-level GTK windows only; no `kk_ui_create` parentless popups) → intentionally left native.
2. **`SHA256SUMS.txt` producer/consumer contract:**
   - Producer: `Packaging/ubuntu/build-deb.sh` and `.github/workflows/ci-release.yml` emit `<64-hex>  keykey_<ver>_<arch>.deb` from inside `dist/`.
   - Consumer: `finish_verified_download_ex()` in `Linux/src/keykey_prefs.c` parses `<hash> <bare_filename>` and compares `!strcmp(file, app->asset_name)`.
3. **`Tools/smoke-linux.sh` & `Tools/asga-deb-gate.sh` assertions:**
   - `Tools/smoke-linux.sh` checks `kk-about-github`, `fonts-hanazono`, `Usage: keykey-preferences`, and `SMOKE OK` — all preserved and extended.
   - `Tools/asga-deb-gate.sh` captures `SMOKE_OUT="$("$ROOT_DIR/Tools/smoke-linux.sh")"` — headless `weston` redirection to log files ensures no background FD holds stdout open.
4. **Protected & Upstream Boundaries Verified Untouched:**
   - `EngineRust/` untouched.
   - `releases.json`, `releases/*.json`, `asga.policy.json`, `AGENTS.md`, `.cursor/rules/asga.mdc`, `README.md` untouched.

---

## Cascade Risks

- **Xwayland availability:** `ubuntu-session` on Ubuntu 24.04 has hard `Depends: xwayland`. Using `GDK_BACKEND=x11,wayland` with `overwrite=0` ensures pure-Wayland non-Xwayland environments still fall back to Wayland instead of failing to launch, and honors any user-supplied `GDK_BACKEND`.
- **Private vs public GitHub Actions runners:** `build-arm64` on `ubuntu-24.04-arm` is gated on `github.event.repository.private == false` so private-repo pushes pass on `ubuntu-24.04` while public releases automatically publish both `amd64` and `arm64`.
- **Cross-device `/tmp` → Downloads staging:** `stage_deb_atomic_0644()` handles both same-FS `rename()` and cross-FS `EXDEV` copy via `<dest>.part.<pid>` with `0644` permissions and `.deb` suffix preservation.

---

## Verification Evidence

- **LF line endings:** All 13 Linux C, shell, Dockerfile, YAML, and governance files verified `hasCR=False` (note: `THIRD_PARTY_NOTICES.md` retained Windows CRLF on disk during edit and will normalize to LF on `git add` per `.gitattributes` `* text=auto eol=lf`).
- **`./Tools/build-linux.sh` (`keykey-ubuntu-dev`):** Exit `0`; all 5 Linux binaries (`keykey-cli`, `keykey-pad`, `keykey-preferences`, `keykey-setup`, `ibus-engine-keykey`) built cleanly with zero new compiler warnings.
- **`./Packaging/ubuntu/build-deb.sh` (`keykey-ubuntu-dev`):** Exit `0`; built `dist/keykey_1.0.75_amd64.deb` (`30,525,514` bytes) and bare-filename `dist/SHA256SUMS.txt` (`1d3cc2f5dd68a9ee247e921dc102c1dbf9e504cbc5c6a183a854db259328cb4f  keykey_1.0.75_amd64.deb`), self-verified via `sha256sum -c`.
- **`./Tools/smoke-linux.sh` (`keykey-ubuntu-dev`):** Exit `0`, printed `SMOKE OK` (passed `--updater-selftest`, zero-`KeyKeyUbuntu` grep, `debian/control` dependency checks, `GDK_BACKEND=x11,wayland` checks, `dist/SHA256SUMS.txt` check, and live headless `weston 13.0.0 --xwayland` popup check).
- **Command-substitution pipe-hang check:** `out=$(./Tools/smoke-linux.sh); echo SUBSHELL_OUT=$out` → exit `0`, `SUBSHELL_OUT=SMOKE OK` promptly with no leaked background `weston` FDs.
- **`apt-get install -y --reinstall /workspace/dist/keykey_1.0.75_amd64.deb` + `dpkg -s keykey`:** Exit `0`, `Status: install ok installed`, all 13 Ubuntu 24.04 `Depends:` (`libc6 (>= 2.39)`, `ibus`, `libgtk-3-0t64`, `libibus-1.0-5`, `libsqlite3-0`, `libicu74`, `libx11-6`, `libxi6`, `fonts-noto-cjk`, `fonts-hanazono`, `curl`, `ca-certificates`, `xdg-utils`) satisfied and `postinst` / triggers completed cleanly.
- **ASGA Enforcement Log (`.antigravity/asga-enforcement.log`):** Zero `ERROR` or `BLOCKED` entries since commit `085d23f`.

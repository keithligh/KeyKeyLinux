# Implementation Plan — Native Fedora Workstation (GNOME + IBus) `.rpm` Packaging, GLib NFC (`libicu` Removal) & `v1.1.2` Pre-Bump (`FedoraRpmAndGlibNfcV112`)

## 1. Verbatim Request & Scope Check

- **Verbatim User Request:**
  > `user request, evaluate if this is feasible:`
  > `終於有粵語輸入法提供支援 Linux 嘅安裝包喇😭`
  > `但係我用緊 Fedora，可唔可以添加多個 .rpm 格式嘅安裝包😭🙏🏻`
  > *(followed by ROI evaluation & Decisions API confirmation `gen_01MB0WCK72TBG2S9X5QYRRAX43` and explicit authorization: `"go"`)*
- **Scope Check:** Bounded strictly to native **Fedora Workstation (GNOME + IBus)** `.rpm` packaging (`x86_64` + `aarch64`), replacing the single `libicu` NFC helper in `EngineRust/src/linux_text.c` with `libglib-2.0` (`g_utf8_normalize`) to eliminate `libicu` SONAME lock-in across Fedora 40/41/42+ and future Ubuntu LTS releases, making `keykey-preferences`'s updater `.rpm`-aware, adding non-blocking Fedora CI jobs to `.github/workflows/ci-release.yml`, pre-bumping to `1.1.2`, and updating docs/receipts. Non-GNOME Fedora spins (KDE/Fcitx5/Sway/`rpm-ostree`) and Arch/AUR are explicitly out of scope.

---

## 2. Objective & Forensic Link

- **Objective:** Deliver native Fedora Workstation (`x86_64` & `aarch64`) `.rpm` packages built via `rpmbuild` from the same single Rust + C codebase, with zero `libicu` linkage, automated version SSOT from `KEYKEY_APP_VERSION`, dual `.deb`/`.rpm` updater verification, and verified end-to-end smoke passes inside both Fedora 41 and Ubuntu 24.04 Docker containers.
- **Forensic Link:** New feature — no RCA required.
- **Settled Decisions:**
  - `rpm_feasible` = `yes` (`p=0.99`), `rpm_strategy` = `native_rpmbuild_glib_nfc` (`p=0.98`, `id=gen_01MB0VDJMVA75GPJQT0E0CGKJK`)
  - `positive_roi_if_gnome_scoped` = `yes` (`p=0.86`), `binary_decision` = `yes_ship_scoped_fedora_rpm` (`p=0.83`, `id=gen_01MB0WCK72TBG2S9X5QYRRAX43`)
  - `release_version_choice` = `bump_to_1_1_2` (`p=0.98`), `updater_pkg_format_detection` = `runtime_os_release_with_selftest_both` (`p=0.97`, `id=gen_01MB0Z3H99ERV63KGSR1SPYDZR`)

---

## 3. SSOT Map

| Slot | Canonical Authority |
| :--- | :--- |
| **Product Truth** | User request for Fedora `.rpm` + KeyKeyLinux native IBus + GTK 3 + pure-Rust architecture (`asga.policy.json`, `AGENTS.md`). |
| **Plan** | `docs/governance/Implementation_Plan_FedoraRpmAndGlibNfcV112.md` + `docs/governance/System_Impact_FedoraRpmAndGlibNfcV112.md`. |
| **Owners** | Unicode NFC normalization: `EngineRust/src/linux_text.c` (`g_utf8_normalize` via `libglib-2.0.so.0`); Canonical app version string: `KEYKEY_APP_VERSION` in `Linux/src/keykey_prefs.c`; Ubuntu `.deb` spec: `Packaging/ubuntu/{debian/control, build-deb.sh}`; Fedora `.rpm` spec: `Packaging/fedora/{keykey.spec, build-rpm.sh}`; In-app updater format detection: `Linux/src/keykey_prefs.c` (`detect_prefer_rpm_package`, `format_release_asset_name`). |
| **Mirrors** | `EngineRust/Cargo.{toml,lock}`, `Linux/data/keykey.xml.in`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-29-keykey-112.json`, `receipts/keykey-1.1.2.{benchmark,assurance}.json`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `README.md`, `README.en.md`, `docs/assets/{badge-release,badge-platform,architecture-overview}.svg`. |
| **Retirement** | Retire version-fragile `libicu` linkage (`-licuuc -licui18n -licudata`, `<unicode/*.h>`, `libicu74`, `libicu-dev`) across `EngineRust/src/linux_text.c`, `EngineRust/build.rs`, `Linux/Makefile`, `Packaging/ubuntu/debian/control`, and `.github/workflows/ci-release.yml`; retire duplicate hardcoded `VERSION=` assignments in `Packaging/ubuntu/build-deb.sh` and `Tools/asga-deb-gate.sh` in favor of reading `KEYKEY_APP_VERSION` from `Linux/src/keykey_prefs.c`. |

---

## 4. Planned Changes per File

- **Modify:** `EngineRust/src/linux_text.c` — replace ICU NFC with GLib `g_utf8_normalize` + `libc` `malloc` copy (handling interior `\0` safely).
- **Modify:** `EngineRust/build.rs` — switch `pkg-config` and `rustc-link-lib` from `icu-*` to `glib-2.0`.
- **Modify:** `EngineRust/src/linux_ffi.rs`, `EngineRust/src/lib.rs` — update doc comments and add `test_linux_glib_nfc_normalization_and_interior_nul`.
- **Modify:** `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock` — bump crate version to `1.1.2`.
- **Modify:** `Linux/Makefile` — replace `ICU_CFLAGS` / `-licu*` with `GLIB_CFLAGS` / `GLIB_LIBS`.
- **Modify:** `Linux/src/keykey_prefs.c` — bump `KEYKEY_APP_VERSION` to `"1.1.2"`, generalize two `"Ubuntu"` Appearance strings to `"Linux"`, add runtime `.deb`/`.rpm` updater detection (`detect_prefer_rpm_package`, `format_release_asset_name`, `is_safe_pkg_asset_name`), and expand `--updater-selftest` to verify both `.deb` and `.rpm`.
- **Modify:** `Linux/data/keykey.xml.in` — bump `<version>` to `1.1.2`.
- **Modify:** `Packaging/ubuntu/debian/control` — bump `Version: 1.1.2` and replace `libicu74` with `libglib2.0-0t64`.
- **Modify:** `Packaging/ubuntu/build-deb.sh` — derive `VERSION` from `Linux/src/keykey_prefs.c` and hash all `.deb`/`.rpm` files in `dist/SHA256SUMS.txt`.
- **Create:** `Packaging/fedora/keykey.spec`, `Packaging/fedora/build-rpm.sh` — native Fedora Workstation (GNOME + IBus) RPM spec & build script deriving `VERSION` from `KEYKEY_APP_VERSION`.
- **Modify:** `Tools/smoke-linux.sh` — verify zero `libicu` linkage via `ldd`, check `libglib2.0-0t64` and `Packaging/fedora/keykey.spec`, and match distro-neutral Linux Appearance labels.
- **Modify:** `Tools/asga-deb-gate.sh` — derive `VERSION` from `KEYKEY_APP_VERSION` and target `1.1.2` plan/receipts.
- **Modify:** `.github/workflows/ci-release.yml` — drop `libicu-dev`, add non-blocking Fedora 41 `x86_64` + `aarch64` RPM build/smoke/install jobs, and include `.rpm` assets in unified `SHA256SUMS.txt` and GitHub Releases.
- **Modify / Create:** `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-29-keykey-112.json`, `receipts/keykey-1.1.2.{benchmark,assurance}.json`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `docs/SYSTEM_KNOWLEDGE.md`, `README.md`, `README.en.md`, `docs/assets/{badge-release,badge-platform,architecture-overview}.svg`.

---

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Anti-Overengineering:** One codebase, one binary behavior, zero new Cargo crates, zero per-Fedora-version RPM matrix, and zero extra files to edit during future `KeyKeyWin` syncs.
- **Risks & Mitigations:**
  - *Cross-container glibc mismatch (`Fedora 41` glibc 2.40 vs `Ubuntu 24.04` glibc 2.39):* Run Fedora build/smoke first using clean build dir, then rebuild clean on Ubuntu 24.04 last.
  - *GLib `g_malloc` vs `libc` `free` mismatch:* Copy `g_utf8_normalize` result into `malloc()` buffer and `g_free()` immediately inside `kk_linux_normalize_nfc`.
  - *Fedora CI mirror flakiness blocking Ubuntu releases:* Mark Fedora CI jobs `continue-on-error: true` and gate `publish-release` on Ubuntu `build-amd64` / `build-arm64`.
- **Rollback:** Pre-commit `git reset --hard 39e50fd`; post-commit `git revert HEAD`.

---

## 6. Verification Plan

1. **Fedora 41 Container (`keykey-fedora-dev`):** `cargo test --lib`, `./Tools/build-linux.sh`, `bash ./Packaging/fedora/build-rpm.sh`, verify zero `libicu` in `ldd build/*`, run `./Tools/smoke-linux.sh` (`SMOKE OK`), and `dnf install -y dist/keykey-1.1.2-1.x86_64.rpm` + `/usr/bin/keykey-preferences --updater-selftest`.
2. **Ubuntu 24.04 Container (`keykey-ubuntu-dev` & `keykey-ubuntu-gui`):** Clean rebuild (`cargo test --lib --offline`, `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`), verify `dist/SHA256SUMS.txt` covers both `.deb` and `.rpm`, `dpkg -i dist/keykey_1.1.2_amd64.deb`, run `./Tools/smoke-linux.sh` (`SMOKE OK`).
3. **CodeRabbit CLI Review:** Run local `coderabbit.exe review --agent --uncommitted --include-untracked` and fix all valid findings.
4. **Visual Proof Attempt & Independent Audit:** Attempt live check on `keykey-ubuntu-gui` (`http://127.0.0.1:6080/vnc.html?autoconnect=true&resize=scale`) via `browser` subagent, then review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony before committing locally on `main` (NO `git tag`, NO `git push`).

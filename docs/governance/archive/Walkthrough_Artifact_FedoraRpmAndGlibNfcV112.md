# Walkthrough Artifact — Fedora Workstation `.rpm`, GLib NFC & v1.1.2 (`FedoraRpmAndGlibNfcV112`)

- **Plan:** `docs/governance/Implementation_Plan_FedoraRpmAndGlibNfcV112.md`
- **Impact:** `docs/governance/System_Impact_FedoraRpmAndGlibNfcV112.md`
- **Poet Auditor Subagent:** `asga-poet` (`7df13793-271f-4285-b6a3-e8cebd818b10`)

## 1. Mission & Scope

- **Verbatim User Request:**
  > 終於有粵語輸入法提供支援 Linux 嘅安裝包喇😭
  > 但係我用緊 Fedora，可唔可以添加多個 .rpm 格式嘅安裝包😭🙏🏻
  - Following feasibility analysis (`id=gen_01MB0VDJMVA75GPJQT0E0CGKJK`), ROI evaluation (`id=gen_01MB0WCK72TBG2S9X5QYRRAX43` -> `yes_ship_scoped_fedora_rpm`, `p=0.83`), and explicit Human Architect approval (`go`), implemented native **Fedora Workstation (GNOME + IBus) `.rpm` (`x86_64` + `aarch64`)** support alongside Ubuntu LTS (`.deb`) in `v1.1.2`.
- **In-Scope Deliverables:**
  1. Replace the version-fragile `libicu` NFC helper in `EngineRust/src/linux_text.c` with ABI-stable GLib `g_utf8_normalize` (`libglib-2.0.so.0`) across Rust build scripts, C Makefile, Ubuntu control, Dockerfile, and smoke checks.
  2. Add native Fedora RPM packaging (`Packaging/fedora/keykey.spec` + executable `Packaging/fedora/build-rpm.sh`) deriving `VERSION` from `KEYKEY_APP_VERSION` SSOT in `Linux/src/keykey_prefs.c`, and retire duplicated hardcoded `VERSION=` in `Packaging/ubuntu/build-deb.sh` and `Tools/asga-deb-gate.sh`.
  3. Upgrade `Linux/src/keykey_prefs.c`'s About updater to select `.deb` vs `.rpm` automatically via `/etc/os-release` (`detect_prefer_rpm_from_os_release` + `detect_prefer_rpm_package`, with `KEYKEY_PKG_FORMAT` override and live + synthetic fixture coverage in `--updater-selftest`), and generalize two Appearance strings to `"Linux"`.
  4. Add non-blocking Fedora 41 `x86_64` + `aarch64` CI jobs in `.github/workflows/ci-release.yml` while preserving Ubuntu LTS `.deb` as the Tier-1 release gate, retaining existing release assets when regenerating unified bare-filename `SHA256SUMS.txt`.
  5. Pre-bump `KeyKeyLinux` to `1.1.2`, refresh `receipts/keykey-1.1.2.{benchmark,assurance}.json`, update docs & SVG badges, and stage locally on `main` without tagging or pushing.
- **Explicit Exclusions:** Non-GNOME Fedora spins (KDE Plasma/Fcitx5, Sway, `rpm-ostree`), Arch/AUR, `DataTables/Relaxhk.cin`, `Databases/KeyKeyLexicon.klm`, `include/keykey_engine_ffi.h`, and remote git tag/push/GitHub Release publication.

## 2. What Changed

- **GLib NFC Core & Build Plumbing:**
  - `EngineRust/src/linux_text.c`: Replaced `<unicode/*.h>` ICU NFC with `<glib.h>` `g_utf8_validate` + `g_utf8_normalize(..., G_NORMALIZE_NFC)` with lossless interior-`\0` slicing and `malloc`/`g_free` allocator symmetry with `kk_linux_free`.
  - `EngineRust/build.rs`, `Linux/Makefile`, `docker/ubuntu-dev.Dockerfile`, `Packaging/ubuntu/debian/control`: Switched from `icu-*`/`libicu-dev`/`libicu74` to `glib-2.0`/`libglib2.0-dev`/`libglib2.0-0t64`; added `linux_text.c` and `build.rs` to `$(ENGINE_LIB)` prerequisites.
  - `EngineRust/src/lib.rs`, `EngineRust/src/linux_ffi.rs`: Updated GLib NFC comments and added `test_linux_glib_nfc_normalization_and_interior_nul`.
  - `docs/SYSTEM_KNOWLEDGE.md`: Appended §6 (`GLib g_utf8_normalize Over Version-Suffixed libicu SONAMEs Across Ubuntu & Fedora`, `Reader: Tools/smoke-linux.sh`).
- **RPM Packaging, Version SSOT & RPM-Aware Updater:**
  - `Packaging/fedora/keykey.spec` & `Packaging/fedora/build-rpm.sh` (`100755`): New native Fedora Workstation `.rpm` spec (full file parity with Ubuntu `.deb`, `Requires:` ABI-stable SONAMEs + `google-noto-sans-cjk-ttc-fonts`, `Recommends: unifont-ttf-fonts` for HKSCS Plane-2 `U+2011E`, `%changelog` for zero `rpmbuild` warnings) and reproducible packaging script.
  - `Packaging/ubuntu/build-deb.sh` & `Tools/asga-deb-gate.sh`: Derived `VERSION` from `KEYKEY_APP_VERSION` SSOT in `Linux/src/keykey_prefs.c`; `build-deb.sh` hashes both `keykey_${VERSION}_*.deb` and `keykey-${VERSION}-*.rpm` in `dist/SHA256SUMS.txt`.
  - `Linux/src/keykey_prefs.c`: Bumped `KEYKEY_APP_VERSION` to `"1.1.2"`, generalized two Appearance strings to `"Linux"`, replaced `is_safe_deb_asset_name` with `is_safe_pkg_asset_name` (`.deb`/`.rpm`), extracted `detect_prefer_rpm_from_os_release()` + `detect_prefer_rpm_package()` + `format_release_asset_name()`, and expanded `--updater-selftest` to exercise live host `/etc/os-release` (`KEYKEY_PKG_FORMAT` unset), 5 synthetic `/etc/os-release` fixtures (written via `kk_linux_write_atomic`), and end-to-end SHA-256 staging for both `.deb` and `.rpm`.
- **CI, Smoke Suite, Metadata, Receipts & Documentation:**
  - `.github/workflows/ci-release.yml`: Removed `libicu-dev`, updated version-consistency step for all 5 version owners (`PREFS_VER`/`CTRL_VER`/`IBUS_VER`/`CARGO_VER`/`SPEC_VER`), added non-blocking Fedora 41 `x86_64` and `aarch64` `.rpm` build/smoke/install jobs invoking `./Packaging/fedora/build-rpm.sh` directly, and hardened `publish-release` to retain existing release packages before regenerating unified `SHA256SUMS.txt`.
  - `Tools/smoke-linux.sh`: Enforced `libglib2.0-0t64`, zero `libicu` in `debian/control` and `ldd` across all 5 binaries, `test -x Packaging/fedora/build-rpm.sh`, distro-neutral Linux theme grep, and portable `zh_cn_locale` selection for glibc 2.40 `gettext`.
  - `EngineRust/Cargo.{toml,lock}`, `Linux/data/keykey.xml.in`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-29-keykey-112.json`, `receipts/keykey-1.1.2.{benchmark,assurance}.json`.
  - `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `README.md`, `README.en.md`, `docs/assets/{badge-release,badge-platform,architecture-overview}.svg`.

## 3. Why This Is the Most Elegant Path

- Eliminating the single `libicu` NFC dependency in favor of GLib's already-linked `libglib-2.0.so.0` removes the sole version-fragile SONAME across both Fedora releases and future Ubuntu LTS upgrades while requiring zero external Cargo crates and zero changes to `EngineRust`'s C FFI contract (`include/keykey_engine_ffi.h`).
- Keeping `KEYKEY_APP_VERSION` in `Linux/src/keykey_prefs.c` as the single version authority read by `build-deb.sh`, `build-rpm.sh`, `asga-deb-gate.sh`, and CI eliminates manual multi-script drift.
- Independent `asga-poet` audit (`7df13793-271f-4285-b6a3-e8cebd818b10`) caught two genuine verification gaps on round 1 (unexercised `/etc/os-release` parser in `--updater-selftest` and `100644` mode on `build-rpm.sh`), both cleanly fixed and re-verified on Fedora 41 and Ubuntu 24.04 before earning `VERDICT: APPROVE` on round 2.

## 4. Verification Performed

1. **Real Fedora 41 Container (`keykey-fedora-dev`, `registry.fedoraproject.org/fedora:41`):**
   - Clean `/workspace/build` & `/workspace/EngineRust/target`, `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline`: **113 passed; 0 failed** (including `test_linux_glib_nfc_normalization_and_interior_nul`).
   - `./Tools/build-linux.sh` + direct `./Packaging/fedora/build-rpm.sh`: built `dist/keykey-1.1.2-1.x86_64.rpm` (`15285970` bytes, SHA-256 `a84db1eaa36561493e1c375a42368320f39207229035562cae577829cdfa5757`) with zero `rpmbuild` warnings, zero `libicu` SONAMEs, and `Recommends: unifont-ttf-fonts`.
   - `dnf reinstall -y /workspace/dist/keykey-1.1.2-1.x86_64.rpm`: Complete.
   - `env -u KEYKEY_PKG_FORMAT /usr/bin/keykey-preferences --updater-selftest`: **`updater-selftest OK (host_pkg=rpm)`**.
   - `./Tools/smoke-linux.sh`: **`SMOKE OK`**.

2. **Clean Rebuild on Ubuntu 24.04 (`keykey-ubuntu-dev` & `keykey-ubuntu-gui`):**
   - Clean `/workspace/build` & `/workspace/EngineRust/target` (preserving `dist/keykey-1.1.2-1.x86_64.rpm`), `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline`: **113 passed; 0 failed**.
   - `./Tools/build-linux.sh` + `./Packaging/ubuntu/build-deb.sh`: built `dist/keykey_1.1.2_amd64.deb` (`30622516` bytes, SHA-256 `11a616104663d6e9a12fefeb60ee925c43b444df3c7d110af8ea56872b5128a6`).
   - `(cd dist && sha256sum -c SHA256SUMS.txt)`: `keykey_1.1.2_amd64.deb: OK` and `keykey-1.1.2-1.x86_64.rpm: OK`.
   - `ldd build/* | grep -i icu`: **`ZERO_ICU`**.
   - `dpkg -i /workspace/dist/keykey_1.1.2_amd64.deb`: installed cleanly in both `keykey-ubuntu-dev` and `keykey-ubuntu-gui` (`Depends:` uses `libglib2.0-0t64`, zero `libicu74`).
   - `env -u KEYKEY_PKG_FORMAT /usr/bin/keykey-preferences --updater-selftest`: **`updater-selftest OK (host_pkg=deb)`**.
   - `./Tools/smoke-linux.sh`: **`SMOKE OK`**.

3. **CodeRabbit CLI, Visual (`BROWSER_HOST_FACTS`), Integrity & Decisions Trace:**
   - Local CodeRabbit CLI (`coderabbit.exe review --agent --uncommitted --include-untracked`): 41 files reviewed, 0 critical findings; fixed the 1 valid minor finding in `.github/workflows/ci-release.yml` (retaining existing release packages before regenerating `SHA256SUMS.txt`).
   - Visual verification (`browser` subagent `d9bc43ca-d9ce-4c6a-8ede-fb939e5af100`, `BROWSER_HOST_FACTS`: `visited_origins: http://127.0.0.1:6080`, `blocked_origins: none`, inspected `final_step_25.png`): confirmed `KeyKey 1.1.2` About tab and Appearance tab (`橫式候選窗 (現代 Linux)`, `跟隨 Linux 系統主題`, crisp Cairo `即時預覽`, Floating Status Bar).
   - Integrity checks: all 5 version owners = `1.1.2`, `asga.policy.json` `required_doc_tokens` missing = `0`, `README.md`/`README.en.md` missing images/links = `0`, `CRLF_COUNT=0`, `git ls-files -s Packaging/fedora/build-rpm.sh` = `100755`, zero diff on `DataTables/`/`Databases/`/`include/keykey_engine_ffi.h`, `receipts/keykey-1.1.2.benchmark.json` SHA-256 `006874b67354e2d2db9ddeca14ea691c090368d38247b2f168c5561117d3b248` bound into `receipts/keykey-1.1.2.assurance.json`.
   - Decisions API trace IDs: `gen_01MB0VDJMVA75GPJQT0E0CGKJK`, `gen_01MB0WCK72TBG2S9X5QYRRAX43`, `gen_01MB0Z3H99ERV63KGSR1SPYDZR`.
   - Enforcement log (`.antigravity/asga-enforcement.log`) since `39e50fd`: 1 `BLOCKED` entry (`2026-12-29 21:50:08 +0800 shell-guard BLOCKED python -c` from a read-only inline validation attempt; immediately replaced with native PowerShell cmdlets; zero subsequent blocks).

## 5. Deferred Items

- Existing open row in `docs/governance/DEFERRED.md` (`Target: Tools/asga-deb-gate.sh`) updated for `1.1.2`: `receipts/keykey-1.1.2.{benchmark,assurance}.json` are refreshed and hash-bound, while external `ASGA_ROOT` (`python3 -m asga`) remains unbundled in the repository (`1.1.2` staged locally awaiting human testing and release approval). No new deferrals introduced.

## 6. Verdict

VERDICT: APPROVE

# System Impact — Native Fedora Workstation `.rpm` Packaging & GLib NFC (`FedoraRpmAndGlibNfcV112`)

## Surfaces Touched
- **Rust C-Helper & Build (`EngineRust/`):** `src/linux_text.c` (GLib `g_utf8_normalize` replacing ICU), `build.rs` (`glib-2.0` replacing `icu-*`), `src/linux_ffi.rs` + `src/lib.rs` (docs & NFC unit test), `Cargo.{toml,lock}` (`1.1.2`).
- **Linux Native Frontend & Build (`Linux/`):** `Makefile` (`GLIB_CFLAGS`/`GLIB_LIBS` replacing `ICU_CFLAGS`/`-licu*`), `src/keykey_prefs.c` (`KEYKEY_APP_VERSION "1.1.2"`, distro-neutral `"Linux"` appearance strings, runtime `.deb`/`.rpm` updater detection & dual selftest), `data/keykey.xml.in` (`1.1.2`).
- **Packaging & CI (`Packaging/`, `Tools/`, `.github/`):** `Packaging/ubuntu/{debian/control, build-deb.sh}` (`libglib2.0-0t64`, SSOT `VERSION` derivation, unified `SHA256SUMS.txt`), new `Packaging/fedora/{keykey.spec, build-rpm.sh}`, `Tools/{smoke-linux.sh, asga-deb-gate.sh}`, `.github/workflows/ci-release.yml` (non-blocking Fedora 41 `x86_64` + `aarch64` RPM jobs).
- **Release Metadata, Receipts & Docs:** `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-29-keykey-112.json`, `receipts/keykey-1.1.2.{benchmark,assurance}.json`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `docs/SYSTEM_KNOWLEDGE.md`, `README.md`, `README.en.md`, `docs/assets/{badge-release,badge-platform,architecture-overview}.svg`.

## Consumers Traced
- **`kk_linux_normalize_nfc` consumers:** `EngineRust/src/linux_ffi.rs::normalize_nfc` -> `cin.rs` (`.cin` deduplication), `engine.rs` (candidate & user phrase NFC normalization), `user_db.rs` (phrase import/storage), `keykey-cli`, `keykey-pad`, `keykey-preferences`, `keykey-setup`, `ibus-engine-keykey`. Preserves exact C ABI signature and `libc` `free()` ownership contract via `kk_linux_free`.
- **`KEYKEY_APP_VERSION` consumers:** `Linux/src/keykey_prefs.c` (About tab & updater version comparison), `Packaging/ubuntu/build-deb.sh`, `Packaging/fedora/build-rpm.sh`, `Tools/asga-deb-gate.sh`, `.github/workflows/ci-release.yml` version consistency check.
- **In-app updater consumers:** `Linux/src/keykey_prefs.c` (`apply_release_json`, `finish_verified_download_ex`, `--updater-selftest`) and `Tools/smoke-linux.sh`.
- **ASGA doc token gate:** `asga.policy.json` (`required_doc_tokens` for `README.md`: `keykey_1.1.2_amd64.deb`, `浮動狀態列`, `九個分頁`).

## Cascade Risks
- **Allocator mismatch (`g_malloc` vs `free`):** Mitigated by copying `g_utf8_normalize` output into `malloc()` and freeing with `g_free()` immediately inside `kk_linux_normalize_nfc`.
- **Interior `\0` bytes in UTF-8 strings passed to `g_utf8_normalize`:** Mitigated by slicing around interior `\0` bytes when `memchr(utf8, '\0', utf8_len) != NULL` and validating each slice via `g_utf8_validate`.
- **Cross-container glibc artifact mixing (`Fedora 41` glibc 2.40 vs `Ubuntu 24.04` glibc 2.39):** Mitigated by cleaning build artifacts when switching containers and finishing with a clean Ubuntu 24.04 build.
- **Fedora CI transient mirror outages:** Mitigated by `continue-on-error: true` on `build-rpm-*` and keeping `publish-release` gated on Ubuntu `.deb` jobs while bundling all available `.rpm` artifacts.

## Verification Evidence
- Recorded after Fedora 41 + Ubuntu 24.04 dual verification, CodeRabbit review, and `asga-poet` audit in `docs/governance/Walkthrough_Artifact_FedoraRpmAndGlibNfcV112.md` and `receipts/keykey-1.1.2.{benchmark,assurance}.json`.

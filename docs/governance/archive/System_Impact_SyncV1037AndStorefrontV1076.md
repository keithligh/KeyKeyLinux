# System Impact — Sync KeyKeyWin v1.0.37, Storefront Polish & Ship v1.0.76

## 1. Surfaces Touched

- **Shared Rust Linguistic Core & DB Tooling (5 files):**
  - `EngineRust/src/engine.rs`
  - `EngineRust/src/user_db.rs`
  - `EngineRust/src/klm.rs`
  - `EngineRust/src/bin/cooker.rs`
  - `Tools/BuildDatabase.py`
- **Linux Runtime, Packaging & Version Metadata (5 files):**
  - `Linux/src/keykey_prefs.c` (`KEYKEY_APP_VERSION`)
  - `Linux/data/keykey.xml.in` (`<version>`)
  - `Packaging/ubuntu/debian/control` (`Version:`)
  - `Packaging/ubuntu/build-deb.sh` (`VERSION=`)
  - `Tools/smoke-linux.sh` (new `v1.0.37` regression assertions)
- **Public Storefront & Release Governance (11 files):**
  - `README.md`, `README.en.md`, `docs/upstream-parity-plan.md`
  - `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`
  - `changes/plan-2026-12-26-keykey-1076.json`
  - `receipts/keykey-1.0.76.benchmark.json`, `receipts/keykey-1.0.76.assurance.json`
  - `CHANGELOG.md`, `RUN_NOTES.md`
- **External GitHub Surface:**
  - `keithligh/KeyKeyLinux` repository `description`, `homepage`, `topics`, branch `main`, tag `v1.0.76`, GitHub Actions `CI & Ubuntu Release`, and GitHub Release `v1.0.76`.

## 2. Consumers Traced

- **Linux FFI & Binaries (`EngineRust/src/linux_ffi.rs` -> `ibus-engine-keykey`, `keykey-preferences`, `keykey-pad`, `keykey-setup`, `keykey-cli`):** All link statically against `libkeykey_engine.a` built from `EngineRust/`. Verified zero FFI signature changes in `v1.0.36..v1.0.37`.
- **User Data & Plist Consumers (`com.keykeywin.KeyKey.plist`, `SmartMandarinUserData.db`):** `EngineRust/src/engine.rs` preserves Linux `candidate_font_size` clamp (`11..=32`) and `ShouldKeyboardFollowCursor` legacy fallback; `user_db.rs` preserves SQLite schema compatibility while skipping dead writes and guarding external modifications.
- **CI Release Pipeline (`.github/workflows/ci-release.yml`):** Cross-checks `KEYKEY_APP_VERSION`, `debian/control`, `build-deb.sh`, `keykey.xml.in`, and Git tag `v1.0.76`; builds both `amd64` and `arm64` `.deb` packages and publishes `SHA256SUMS.txt`.
- **In-App About Updater (`Linux/src/keykey_prefs.c`):** Fetches `https://api.github.com/repos/keithligh/KeyKeyLinux/releases/latest`, compares semver (`1.0.75 < 1.0.76`), and verifies `.deb` download against bare-filename `SHA256SUMS.txt`.
- **ASGA Governance Policy (`asga.policy.json`):** Validates `required_doc_tokens` (`keykey_1.0.76_amd64.deb`, `浮動狀態列`, `九個分頁`) in `README.md` and release metadata consistency across `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-26-keykey-1076.json`, and `receipts/keykey-1.0.76.{benchmark,assurance}.json`.

## 3. Cascade Risks

- **Loss of Linux-specific `EngineRust/` files or `engine.rs` adaptations:** Mitigated by applying only the 5-file `v1.0.36..v1.0.37` diff via `git apply` inside `ubuntu-dev` and verifying `sz.clamp(11, 32)` + `ShouldKeyboardFollowCursor` + untouched `linux_ffi.rs`/`Cargo.toml`/`Cargo.lock`.
- **Version drift across CI-checked files:** Mitigated by bumping all version declarations in one atomic pass and running `.deb` build + `dpkg -s keykey` + CI verification.
- **Line-ending corruption (CRLF) on Windows:** Mitigated by executing `git apply` in Linux container and running a byte-level `\r` scan across all modified/created files.

## 4. Verification Evidence

- **Line-ending check (all modified/created files):** `CRLF_COUNT=0` (pure LF).
- **Linux `engine.rs` adaptations preserved:**
  - `EngineRust/src/engine.rs:2195`: `app.candidate_font_size = sz.clamp(11, 32);`
  - `EngineRust/src/engine.rs:2278`: `root.get_bool("ShouldKeyboardFollowCursor", true)`
- **Rust unit tests (`cargo test --manifest-path EngineRust/Cargo.toml --offline`):**
  - `test result: ok. 105 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 35.48s` (includes `test_v1037_generic_en_gating_and_no_dead_sqlite_writes`, `test_v1037_quick_english_backspace_and_stroke5_non_stroke_o_words`, and `test_v1037_external_non_keykey_sqlite_writer_closes_microsecond_stamp_window`).
- **Build & packaging (`./Tools/build-linux.sh` && `./Packaging/ubuntu/build-deb.sh`):**
  - Built all 5 Linux binaries + `dist/keykey_1.0.76_amd64.deb` (`30334332` bytes, SHA-256 `d0bb7d1f30531de026db8301a5f34c55e524e38be56e890895d23beeb6e68d8b`) + bare-filename `dist/SHA256SUMS.txt`.
  - Installed cleanly via `apt-get install -y /workspace/dist/keykey_1.0.76_amd64.deb` (`Unpacking keykey (1.0.76) over (1.0.75)` -> `dpkg -s keykey` reports `Status: install ok installed`, `Version: 1.0.76`).
- **Full Ubuntu + Wayland/IBus smoke suite (`./Tools/smoke-linux.sh`):**
  - `SMOKE OK` and `SUBSHELL_OUT=SMOKE OK` (includes new `v1.0.37` checks: `Generic-stroke5-cin` `"go"` -> `去` / `go · 英譯`, `Generic-stroke5-cin` `"hpo"` -> `厂|...` pure stroke wildcard, `Generic-simplex-cin` `"but"` -> `但係` / `but · 英譯`, plus live `weston --xwayland` + `ibus-daemon` + `xwininfo` e2e).
- **Receipts bound:**
  - `receipts/keykey-1.0.76.benchmark.json` -> SHA-256 `ce61f29a03970fde8b06d8f6bfa624d67dfaefae5b0df5c7de994c4f303d52f5`, referencing `deb_bytes: 30334332` and `deb_sha256: d0bb7d1f30531de026db8301a5f34c55e524e38be56e890895d23beeb6e68d8b`.
  - `receipts/keykey-1.0.76.assurance.json` -> `report_sha256: ce61f29a03970fde8b06d8f6bfa624d67dfaefae5b0df5c7de994c4f303d52f5`.
- **Enforcement log (`.antigravity/asga-enforcement.log`):** Zero `ERROR` or `BLOCKED` entries since `779f44c`.
- **Live GitHub Release `v1.0.76` & hosted checksum check:** *(Pending push after `asga-poet` audit.)*

# Walkthrough Artifact — Sync KeyKeyWin v1.0.37, Storefront Polish & Ship v1.0.76

- **Plan & RCAs:** `docs/governance/Implementation_Plan_SyncV1037AndStorefrontV1076.md`, `docs/governance/Reasoning_Artifact_SyncV1037AndStorefrontV1076.md`, `docs/governance/System_Impact_SyncV1037AndStorefrontV1076.md`
- **Poet Auditor:** `asga-poet` (`conversationId: f8183e53-92b6-43f7-97bc-1b233b8092c2`)

## 1. Mission & Scope

- **Verbatim Human Architect request (preceded by `"what is next"` and the proposed `v1.0.76` plan):**
  > `go`
- **In-scope deliverables:**
  1. Sync upstream `KeyKeyWin` `v1.0.37` shared `EngineRust/` (`engine.rs`, `user_db.rs`, `klm.rs`, `bin/cooker.rs`) and `Tools/BuildDatabase.py` while preserving Linux's two `engine.rs` adaptations (`sz.clamp(11, 32)` and `ShouldKeyboardFollowCursor`) and Linux-only `EngineRust/` files.
  2. Add `v1.0.37` `EnableEnglishTranslation=true` checks (`Generic-stroke5-cin` `"go"` & `"hpo"`, `Generic-simplex-cin` `"but"`) to `Tools/smoke-linux.sh`.
  3. Polish `README.md` (preserving `asga.policy.json` required tokens `keykey_1.0.76_amd64.deb`, `浮動狀態列`, `九個分頁`) and `README.en.md` plus `keithligh/KeyKeyLinux` GitHub `description`, `homepage`, and `topics`.
  4. Bump runtime/packaging/governance/receipts atomically to `1.0.76` (`KEYKEY_APP_VERSION`, `keykey.xml.in`, `debian/control`, `build-deb.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-26-keykey-1076.json`, `Tools/asga-deb-gate.sh`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `receipts/keykey-1.0.76.{benchmark,assurance}.json`).
  5. Publish GitHub Release `v1.0.76` (`amd64` + `arm64` + `SHA256SUMS.txt`) and verify the live hosted release and checksum/updater download path.
- **Explicit exclusions:** No recooking of `Databases/KeyKeyLexicon.klm` (`v1.0.36..v1.0.37` had zero lexicon schema/data delta); no Windows-only TSF changes.

## 2. What Changed

- **Shared Rust core & DB builder (`EngineRust/src/{engine.rs,user_db.rs,klm.rs,bin/cooker.rs}`, `Tools/BuildDatabase.py`):** Applied upstream `KeyKeyWin` `v1.0.36..v1.0.37` diff cleanly (`+772/-53`), aligning Generic `.cin` English translation gating, fixing Quick 3/5 Backspace recovery into 2-key Quick or live English panels, preventing 5-Stroke `'o'` wildcard from hijacking non-stroke English words (`go`/`to`/`do`), skipping unproductive `generic_candidate_order` SQLite writes, and adding external non-KeyKey SQLite writer stamp guards. Preserved `EngineRust/src/engine.rs:2195` (`sz.clamp(11, 32)`) and `:2278` (`ShouldKeyboardFollowCursor`).
- **Linux smoke tests (`Tools/smoke-linux.sh`):** Added isolated `EnableEnglishTranslation=true` checks verifying `Generic-stroke5-cin` `"go"` (`去`, `go · 英譯`), `Generic-stroke5-cin` `"hpo"` (`厂|...`, pure stroke wildcard without `英譯`), and `Generic-simplex-cin` `"but"` (`但係`, `but · 英譯`).
- **Storefront docs (`README.md`, `README.en.md`, `docs/upstream-parity-plan.md`):** Added direct `/releases/latest` download links, `amd64 + arm64` `.deb` support, `BlendedMixed` (`tlw`, `but`, `meeting`+Enter) + global offline English translation highlights, `KeyKeyWin`/`KeyKeyMac`/`NewYale` family cross-links, and `1.0.76` filenames.
- **Version, packaging & release governance (`Linux/src/keykey_prefs.c`, `Linux/data/keykey.xml.in`, `Packaging/ubuntu/debian/control`, `Packaging/ubuntu/build-deb.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-26-keykey-1076.json`, `Tools/asga-deb-gate.sh`, `CHANGELOG.md`, `RUN_NOTES.md`, `receipts/keykey-1.0.76.{benchmark,assurance}.json`, `docs/governance/DEFERRED.md`):** Atomic `1.0.76` bump with hash-bound receipts and aligned `request_fingerprint` (`req-kku-v1076-20261226`).

## 3. Why This Is the Most Elegant Path

- 3-way `git apply` of the upstream `KeyKeyWin` `v1.0.36..v1.0.37` shared diff keeps `KeyKeyLinux` byte-aligned with upstream while leaving Linux-specific Rust/C glue (`lib.rs`, `linux_ffi.rs`, `linux_text.c`, `Cargo.toml`, `Cargo.lock`) and both Linux `engine.rs` adaptations untouched.
- Independent read-only audit by `asga-poet` (`f8183e53-92b6-43f7-97bc-1b233b8092c2`) confirmed zero blockers, zero duplicate SSOT owners, zero stale `1.0.75` version strings in runtime/packaging/active manifests, and full compliance with `asga.policy.json`, then re-verified both 1-line note fixes (`RUN_NOTES.md:6` and `Tools/asga-deb-gate.sh:84`) with a fresh `VERDICT: APPROVE`.

## 4. Verification Performed

- **Decisions API trace:** `next_mission_in_keykeylinux = sync_win_v1037_and_polish_storefront` (`p=0.88`, `c=0.88`, `id=gen_01MAS5CD00K71QQ6K0ZECP33Q9`, `google/gemini-decision-2`, `zdr=confirmed`); `include_v1076_version_bump = undecided` (`p=0.69`), explicitly authorized by user `"go"`.
- **Line endings:** `CRLF_COUNT=0` (pure LF) across all modified/created files.
- **Rust unit tests (`cargo test --manifest-path EngineRust/Cargo.toml --offline`):** `test result: ok. 105 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 35.48s`.
- **Build, package & upgrade install:**
  - `./Tools/build-linux.sh` && `./Packaging/ubuntu/build-deb.sh` -> `dist/keykey_1.0.76_amd64.deb` (`30334332` bytes, SHA-256 `d0bb7d1f30531de026db8301a5f34c55e524e38be56e890895d23beeb6e68d8b`) + bare-filename `dist/SHA256SUMS.txt`.
  - `apt-get install -y /workspace/dist/keykey_1.0.76_amd64.deb` upgraded cleanly over `1.0.75` (`dpkg -s keykey` -> `Status: install ok installed`, `Version: 1.0.76`).
- **Smoke & Wayland/IBus e2e (`./Tools/smoke-linux.sh`):** `SMOKE OK` and `SUBSHELL_OUT=SMOKE OK` (including `v1.0.37` Stroke5 `"go"`/`"hpo"` + Quick 3 `"but"` checks, `--dump-ux`, `--prefs-sync-selftest`, `--updater-selftest`, and live `weston --xwayland` + `ibus-daemon` + `xwininfo` e2e).
- **Receipts:** `receipts/keykey-1.0.76.benchmark.json` (SHA-256 `ce61f29a03970fde8b06d8f6bfa624d67dfaefae5b0df5c7de994c4f303d52f5`) and `receipts/keykey-1.0.76.assurance.json` (`report_sha256` matched).
- **Enforcement log (`.antigravity/asga-enforcement.log`):** Zero unexpected errors since `779f44c`; the single `21:56:04` `write-guard` freshness block resulted from applying Poet's `Tools/asga-deb-gate.sh` note edit in the same turn and was cleanly satisfied by `asga-poet`'s follow-up re-audit.
- **Visual check note:** Zero GUI widget/layout code changed (only `KEYKEY_APP_VERSION` macro bump); desktop GUI screenshots were verified on `v1.0.75` and live Wayland/IBus e2e + UX selftests passed on `v1.0.76`.

## 5. Deferred Items

- Existing open row in `docs/governance/DEFERRED.md` targeting `Tools/asga-deb-gate.sh` (`2026-12-26`, `Walkthrough_Artifact_ReleaseHardening.md §5`) remains `open` solely because the external `ASGA_ROOT` (`python3 -m asga`) Python CLI is not bundled in this repository; both `1.0.75` and `1.0.76` hash-bound receipts have been refreshed and explicit Human Architect release approval was granted.

## 6. Verdict

VERDICT: APPROVE

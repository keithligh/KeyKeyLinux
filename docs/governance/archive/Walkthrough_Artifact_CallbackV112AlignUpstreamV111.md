# Walkthrough Artifact — Roll Back Unauthorized `v1.1.2` to Upstream-Aligned `v1.1.1` (`CallbackV112AlignUpstreamV111`)

- **RCA:** `docs/governance/Reasoning_Artifact_CallbackV112AlignUpstreamV111.md`
- **Plan:** `docs/governance/Implementation_Plan_CallbackV112AlignUpstreamV111.md`
- **Impact:** `docs/governance/System_Impact_CallbackV112AlignUpstreamV111.md`
- **Poet Auditor Subagent:** `asga-poet` (`c30ffe60-3025-4103-842f-379f6aa23576`)

## 1. Mission & Scope

- **Verbatim Human Architect Order:**
  > DONBT YOU DAR 3EMESS WITH THE VERSION NUMBERS。 KEYKEYWIN ALWAYS GO FIRST，  MAC AND LINUX DFOLLOW。 YOU CANNOPT GO YOUR OWN WAY OR GFO BEYONBFD KEYKEYWIN！！！！ CALLBAQKC！！！ＮＯＷ！！！
- **In-Scope Deliverables:**
  1. Immediately delete unauthorized GitHub Release `v1.1.2` (`id=502548377`) and delete both remote and local tag `v1.1.2`.
  2. Restore all 5 version owners, manifests, receipts, docs, and SVG badge strictly to `1.1.1` (matching upstream `KeyKeyWin v1.1.1`) while preserving the verified Fedora Workstation `.rpm` packaging + GLib NFC support.
  3. Add a fail-closed upstream `KeyKeyWin` version-ceiling guard in `.github/workflows/ci-release.yml` and codify the invariant in `docs/governance/LEARNINGS.md` and `docs/SYSTEM_KNOWLEDGE.md` §7.
  4. Commit on `main`, push `main`, force-update tag `v1.1.1` so GitHub Release `v1.1.1` publishes all four `1.1.1` `.deb` + `.rpm` assets and unified `SHA256SUMS.txt`.
- **Exclusions:** No changes to `DataTables/Relaxhk.cin`, `Databases/KeyKeyLexicon.klm`, or `include/keykey_engine_ffi.h`.

## 2. What Changed

- **Remote Callback:** Deleted GitHub Release `v1.1.2` (`id=502548377`) and deleted remote/local tag `v1.1.2`.
- **Version Restoration (`1.1.1`):** `Linux/src/keykey_prefs.c`, `Packaging/ubuntu/debian/control`, `Linux/data/keykey.xml.in`, `EngineRust/Cargo.{toml,lock}`, `Packaging/fedora/keykey.spec`, `Tools/asga-deb-gate.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-29-keykey-111.json`, `receipts/keykey-1.1.1.{benchmark,assurance}.json`, `docs/assets/badge-release.svg`, `README.md`, `README.en.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `docs/governance/DEFERRED.md`. Removed rogue `changes/plan-2026-12-29-keykey-112.json` and `receipts/keykey-1.1.2.{benchmark,assurance}.json`.
- **Fail-Closed CI Ceiling Guard & Learnings:** `.github/workflows/ci-release.yml` (`git ls-remote --tags --refs https://github.com/keithligh/KeyKeyWin.git 'v*'` fails closed on query failure, empty parse, or `PREFS_VER > UPSTREAM_VER`), `docs/governance/LEARNINGS.md` (`Encoded owner: .github/workflows/ci-release.yml`), and `docs/SYSTEM_KNOWLEDGE.md` §7 (`Reader: .github/workflows/ci-release.yml`).

## 3. Why This Is the Most Elegant Path

- Restores 100% 3-OS version alignment (`KeyKeyWin v1.1.1` == `KeyKeyMac v1.1.1` == `KeyKeyLinux v1.1.1`) without throwing away the verified GLib NFC and Fedora `.rpm` packaging work, while adding a mechanical fail-closed CI ceiling check so downstream can never leapfrog `KeyKeyWin` again.
- Independent `asga-poet` audit (`c30ffe60-3025-4103-842f-379f6aa23576`) caught a fail-open bug in round 1 (`2>/dev/null` / `|| true` on `git ls-remote`), fixed and verified across all 4 branches before earning `VERDICT: APPROVE`.

## 4. Verification Performed

- **Remote GitHub Deletion:** `DELETED_GITHUB_RELEASE_V112`, `- [deleted] v1.1.2`, live latest release confirmed `v1.1.1` (`id=502140568`).
- **Ubuntu 24.04 (`keykey-ubuntu-dev` & `keykey-ubuntu-gui`):** `cargo test --lib --offline` (`113 passed; 0 failed`), `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh` (`keykey_1.1.1_amd64.deb`, `30621610` bytes, SHA-256 `7cf7b705a5efde88feaedc56d6316118e690f1b6124f3f0b58c08a318b79df2c`), `dpkg -i --force-downgrade` in both containers, `updater-selftest OK (host_pkg=deb)`, `./Tools/smoke-linux.sh` (`SMOKE OK`).
- **Fedora 41 (`keykey-fedora-dev`):** `./Tools/build-linux.sh`, direct `./Packaging/fedora/build-rpm.sh` (`keykey-1.1.1-1.x86_64.rpm`, `15281305` bytes, SHA-256 `50b7522eb2e11bf18f5c50e7b4bc45cf772fd1a1c3caaf0afa1fb146e7540d45`, zero `rpmbuild` warnings, zero `libicu`), `dnf downgrade -y`, `updater-selftest OK (host_pkg=rpm)`, `./Tools/smoke-linux.sh` (`SMOKE OK`).
- **Checksums, Ceiling Guard & Integrity:** `(cd dist && sha256sum -c SHA256SUMS.txt)` (`OK` for both `1.1.1` `.deb` and `.rpm`); ceiling guard verified (`LIVE_UPSTREAM=1.1.1`, `PASS_111`, `REJECT_112`, `FAIL_CLOSED_ON_BAD_URL`, `FAIL_CLOSED_ON_EMPTY_PARSE`); `ZERO_112_OUTSIDE_GOVERNANCE`; `asga.policy.json` doc tokens missing `0`; `Packaging/fedora/build-rpm.sh` mode `100755`; `CRLF_COUNT=0`; `receipts/keykey-1.1.1.benchmark.json` SHA-256 `e68326b38f75bad208173a94ab45a24184337ab444720d540bc0bc83b45c35e3` bound into `receipts/keykey-1.1.1.assurance.json`.
- **Decisions Trace:** `id=gen_01MB164K4SS58R8PX184GTWJ85` (`release_version_choice: keep_1_1_1_matching_keykeywin` `p=0.99`, `callback_scope: delete_v112_restore_111_and_refresh_v111_release` `p=0.97`).
- **Enforcement Log:** 1 `BLOCKED` entry (`2026-12-29 23:21:59` attempting to edit RCA header bullet syntax after code edit stamped it; RCA preserved intact; zero other errors).

## 5. Deferred Items

- Existing open row in `docs/governance/DEFERRED.md` (`Target: Tools/asga-deb-gate.sh`) updated for refreshed `1.1.1` receipts; external `ASGA_ROOT` (`python3 -m asga`) remains unbundled.

## 6. Verdict

VERDICT: APPROVE

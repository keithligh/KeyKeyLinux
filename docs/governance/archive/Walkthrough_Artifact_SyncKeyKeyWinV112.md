# Walkthrough — Sync KeyKeyLinux to Upstream KeyKeyWin `v1.1.2` (`6dfd8ce`)

## 1. Mission & Scope

- **Verbatim Ask:** Sync `KeyKeyLinux` to upstream `KeyKeyWin` tag `v1.1.2` (`https://github.com/keithligh/KeyKeyWin`, commit `6dfd8ce`) and bump version to `1.1.2`: pull `EngineRust/` (`src/engine.rs`, `src/ffi.rs`, `src/klm.rs`, `src/bin/cooker.rs`, `Cargo.toml`, `Cargo.lock`) and `Tools/BuildDatabase.py` (leaving `DataTables/Relaxhk.cin` and `Databases/KeyKeyLexicon.klm` untouched), decode the trailing 1-byte `toggle_full_width_with_shift_space` (`ToggleFullWidthWithShiftSpace`, default `false`) at EOF of `encode_appearance`, implement Linux IBus / GTK 3 / Preferences `v1.1.2` parity (preserve `Caps Lock -> uppercase A-Z` with neutral `[ A ]` indicator + localized `"Caps Lock"` tooltip + click recovery without flipping `false -> true`; eliminate the `Caps Lock + Shift` 2x2 trap; opt-in `Shift + Space` Full/Half-Width checkbox + dynamic `(Shift+Space)` menu labels + combined L/R `Shift` rollover suppression; direct Quick Start / UI text to `[半/全]`), verify with `cargo test` and Linux test suites, update release notes to `1.1.2`, and commit locally on `main` for testing before pushing.
- **Plan & Impact:** `docs/governance/Implementation_Plan_SyncKeyKeyWinV112.md`, `docs/governance/System_Impact_SyncKeyKeyWinV112.md`.
- **Explicit Exclusions:** No edits to `DataTables/Relaxhk.cin`, `Databases/KeyKeyLexicon.klm`, `include/keykey_engine_ffi.h`, `EngineRust/src/linux_ffi.rs`, `EngineRust/src/linux_text.c`, or `EngineRust/build.rs`. Local commit on `main` only — no `git tag`, no `git push`, no GitHub Release publish.

## 2. What Changed

- **Shared Rust Engine & Build Tooling (`KeyKeyWin@v1.1.2`, `6dfd8ce`):**
  - `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock`: Bumped `keykey_engine` version `1.1.1` -> `1.1.2`.
  - `EngineRust/src/engine.rs`: Added `pub toggle_full_width_with_shift_space: bool` (default `false`) to `AppearanceSettings`, loaded `ToggleFullWidthWithShiftSpace` in `EngineRuntime`, and added unit test `test_v112_toggle_full_width_with_shift_space_default_and_reload`.
  - `EngineRust/src/ffi.rs`: Appended `push_u8(&mut b, a.toggle_full_width_with_shift_space as u8)` at EOF of `encode_appearance`.
  - `EngineRust/src/klm.rs`, `EngineRust/src/bin/cooker.rs`, `Tools/BuildDatabase.py`: Updated fallback version metadata strings to `1.1.2-win11` / `1.1.2-win11-2026`.
- **Native Linux Core, GTK 3 UI, IBus & Preferences Parity (`v1.1.2`):**
  - `Linux/include/keykey_linux.h`, `Linux/include/keykey_ui.h`: Added `toggle_full_width_with_shift_space` to `KkAppearance`; added `lshift_held`, `rshift_held`, `shift_used_during_hold`, and `caps_lock_on` to `KkLinuxSession`; declared `kk_linux_reset_shift_hold`, `kk_linux_is_caps_lock_upper`, `kk_linux_click_alpha_indicator`, and `kk_ui_hw_caps_lock_on`.
  - `Linux/src/kk_core.c`: Decoded trailing `toggle_full_width_with_shift_space` byte in `kk_linux_get_appearance`; implemented L/R `Shift` hold & rollover tracking (preserving `shift_used_during_hold` across overlapping L/R Shift holds without latching on synthetic modifier-only events); gated `Shift + Space` full-width toggling on `toggle_full_width_with_shift_space && !shift_used_during_hold` while preserving full-width ideographic space `"\xE3\x80\x80"` in full-width mode; blocked bare `Shift` tap `0 -> 1` underneath hardware `Caps Lock` (`ST_LOCK`) while allowing `1 -> 0`; added `kk_linux_is_caps_lock_upper` and `kk_linux_click_alpha_indicator` (clears `1 -> 0` without toast, blocks `0 -> 1`, emits localized Caps Lock recovery tooltip).
  - `Linux/src/keykey_ui.c`: Implemented `kk_ui_hw_caps_lock_on` + `GdkKeymap::state-changed` live sync; rendered neutral `[ A ]` pill (`active = 0`) with localized `"Caps Lock"` hover tooltip on the Floating Bar; positioned unfocused Caps Lock tooltips adjacent to the Floating Bar; conditionally appended `(Shift+Space)` in the gear menu only when opted in.
  - `Linux/src/ibus_engine.c`, `Linux/src/keykey_pad.c`, `Linux/src/keykey_setup.c`: Wired `kk_linux_click_alpha_indicator`, `kk_linux_reset_shift_hold`, live Caps Lock sync on focus/enable/key events, GNOME Top-Bar `"A"` symbol + `KeyKey.Mode.Alpha` optimistic snap-back + dynamic `KeyKey.Mode.FullWidth` label, and `[半/全]` Quick Start / Typing Pad hints.
  - `Linux/src/keykey_prefs.c`: Bumped `KEYKEY_APP_VERSION` to `"1.1.2"`; added General tab `ToggleFullWidthWithShiftSpace` checkbox (`使用 Shift + 空白鍵切換全形／半形` / `使用 Shift + 空格键切换全角／半角` / `Shift + Space toggles Full / Half Width`) with `LivePrefs`, `load_all`, `save_all`, and `--prefs-sync-selftest` round-trip assertions.
- **Version `1.1.2` Packaging, Tests, Receipts & Documentation:**
  - `Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh`: Added full `v1.1.2` regression tests for default-off and opted-in `Shift + Space`, held-`Shift` and overlapping L/R `Shift` rollover, `Caps Lock` uppercase `"A"`, `Caps Lock + Shift` 2x2 guard, `[ A ]` click recovery, and live GNOME Shell 46 top-bar label/symbol assertions.
  - `Packaging/ubuntu/debian/control`, `Packaging/fedora/keykey.spec`, `Linux/data/keykey.xml.in`, `Tools/asga-deb-gate.sh`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-30-keykey-112.json`, `receipts/keykey-1.1.2.{benchmark,assurance}.json`, `docs/assets/badge-release.svg`, `docs/upstream-parity-plan.md`, `docs/SYSTEM_KNOWLEDGE.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `README.md`, `README.en.md`: Aligned version metadata, receipts, and user documentation to `1.1.2`.

## 3. Why This Is the Most Elegant Path

- One SSOT predicate (`kk_linux_is_caps_lock_upper`) and one alpha-click handler (`kk_linux_click_alpha_indicator`) in `Linux/src/kk_core.c` power Floating Bar, GNOME Top-Bar, and Typing Pad identically without duplicated state or extra IPC.
- Independent read-only review performed by `asga-poet` (`dbd6a548-6aca-440c-973b-5d670eef1d97`), returning `VERDICT: APPROVE` with zero blockers.

## 4. Verification Performed

1. **Pure-Rust Unit Tests (Ubuntu 24.04 `keykey-ubuntu-dev`):**
   - `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` -> `114 passed; 0 failed; 0 ignored` (including `test_v112_toggle_full_width_with_shift_space_default_and_reload`).
2. **Ubuntu 24.04 Tier-1 Build, `.deb`, Install & Full Smoke (`keykey-ubuntu-dev`):**
   - `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh` -> `dist/keykey_1.1.2_amd64.deb` (`30,821,080` bytes, SHA-256 `d18865b3ce3c3f1e4085041ea7c5a705dc48f3de64fff6a90724140f3f94b66e`).
   - `dpkg -i /workspace/dist/keykey_1.1.2_amd64.deb` -> `1.1.2`.
   - `./Tools/smoke-linux.sh` -> **`SMOKE OK`** (covering `--parity-selftest`, `--prefs-sync-selftest`, zero raw `fopen("w")`, zero `libicu` linkage, and live Weston + Xwayland + `ibus-daemon` GNOME Shell 46 e2e).
3. **Fedora 41 Workstation `.rpm`, Upgrade & Full Smoke (`keykey-fedora-dev`):**
   - `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh` -> `dist/keykey-1.1.2-1.x86_64.rpm` (`15,368,338` bytes, SHA-256 `ab950bdbb2b22a976c9daad301238187c0d4e1894f74e844993bb7cf959cf9c8`).
   - `dnf install -y` upgraded `keykey-1.1.1-1` -> `keykey-1.1.2-1`.
   - `./Tools/smoke-linux.sh` -> **`SMOKE OK`**.
4. **Unified Checksums, Upstream Version Ceiling & Receipts:**
   - `sha256sum -c SHA256SUMS.txt` (`keykey_1.1.2_amd64.deb: OK`, `keykey-1.1.2-1.x86_64.rpm: OK`).
   - Version alignment + upstream `KeyKeyWin` ceiling check: `prefs=1.1.2 ctrl=1.1.2 xml=1.1.2 cargo=1.1.2 upstream=1.1.2`.
   - Hash-bound `receipts/keykey-1.1.2.assurance.json` -> `report_sha256: a0c0bd722727cc1d0686b2dd63200351f3678da94c8950813cabb6a6b081d1d0`.
   - Untouched invariants verified via empty `git diff` on `DataTables/Relaxhk.cin`, `Databases/KeyKeyLexicon.klm`, `include/keykey_engine_ffi.h`, `EngineRust/src/linux_ffi.rs`, `EngineRust/src/linux_text.c`, and `EngineRust/build.rs`.
5. **Visual Proof (`keykey-ubuntu-gui`):**
   - Verified via `browser` subagent (`68a811e0-5122-4e96-b4ee-4570d79f50af`) cross-checked against `BROWSER_HOST_FACTS` (`visited_origins: http://127.0.0.1:6080`, `blocked_origins: none`, screenshot `final_step_17.png`): confirmed `KeyKey — 偏好設定` General tab renders `使用 Shift + 空白鍵切換全形／半形` unchecked by default, About tab renders `KeyKey  1.1.2`, and `KeyKey 打字練習` renders the `[半/全]` hint and Floating Status Bar cleanly.
6. **Enforcement Log Check:**
   - Confirmed by `asga-poet`: zero `ERROR` or `BLOCKED` entries in `.antigravity/asga-enforcement.log` since last commit.

## 5. Deferred Items

- Pre-existing open row in `docs/governance/DEFERRED.md` targeting `Tools/asga-deb-gate.sh` (external `ASGA_ROOT` / `python3 -m asga` CLI not bundled in this repo) remains open for the same environmental reason; refreshed hash-bound `1.1.2` receipts (`receipts/keykey-1.1.2.{benchmark,assurance}.json`) and `changes/plan-2026-12-30-keykey-112.json` were generated in its place. No new deferrals introduced.

## 6. Verdict

VERDICT: APPROVE

# System Impact Analysis — `LinuxPhilosophyAlignment`

- **Plan:** [Implementation_Plan_LinuxPhilosophyAlignment.md](Implementation_Plan_LinuxPhilosophyAlignment.md)
- **RCA:** [Reasoning_Artifact_LinuxPhilosophyAlignment.md](Reasoning_Artifact_LinuxPhilosophyAlignment.md)
- **Trigger:** Modifies `>3` source/packaging files and extends the shared C frontend contract `Linux/include/keykey_linux.h`.

---

## 1. Surfaces Touched
- **Shared Linux Core ABI & Session Runtime:** `Linux/include/keykey_linux.h`, `Linux/src/kk_core.c`
- **Custom Table Parsers:** `Linux/src/custom_assoc.c`
- **Desktop Applications & IBus Engine:** `Linux/src/ibus_engine.c`, `Linux/src/keykey_ui.c`, `Linux/src/keykey_prefs.c`, `Linux/src/keykey_pad.c`, `Linux/src/keykey_setup.c`
- **CLI & Automated Verification:** `Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh`
- **Linux Packaging:** `Packaging/ubuntu/build-deb.sh`, `Packaging/fedora/keykey.spec`
- **Untouched Read-Only Upstream Surfaces:** `EngineRust/`, `DataTables/`, `Databases/KeyKeyLexicon.klm`, `Tools/BuildDatabase.py` (zero modifications).

---

## 2. Consumers Traced
1. **`kk_linux_seed_generic_plist` (`void` -> `int`):**
   - `Linux/src/kk_core.c` (`kk_linux_import_cin`) — updated to check return value.
   - `Linux/src/keykey_prefs.c` (`save_all`) — updated to fold return value into `ok` + `failed_target`.
   - `Linux/src/keykey_cli.c` (`--parity-selftest`) — updated to assert return value `== 1`.
2. **`kk_linux_normalize_ui_lang`, `kk_linux_pick_ui_lang`, `kk_linux_boot_ui_language`, `kk_linux_prefs_im_name`:**
   - Consumed by all 5 Linux executables (`keykey-cli`, `keykey-pad`, `keykey-preferences`, `keykey-setup`, `ibus-engine-keykey`) via `$(BUILD)/kk_core.o`. Zero new link dependencies (`Linux/Makefile` unchanged; `ldd` stays free of `libicu`).
3. **`UserCannedMessages.plist` XML schema:**
   - Consumed by both `Linux/src/keykey_prefs.c` (`GMarkupParser`) and read-only `EngineRust/src/engine.rs::parse_canned_categories_from_xml_for_locale` + `EngineRust/src/plist.rs::unescape_xml`. Verified 100% entity and key compatibility.
4. **IBus Top-Bar Properties & GNOME Shell 46 `update-property` Protocol:**
   - `Tools/smoke-linux.sh` tests normal `KeyKey.UI.FloatingBar` + `KeyKey.IM.*` + `KeyKey.Rev.*` properties AND new unready `KeyKey.Error.Init` property when `KEYKEY_DATA_DIR` is invalid.
5. **Ubuntu `.deb` & Fedora `.rpm` Packaging:**
   - `Linux/data/keykey-pad.desktop` and `Linux/data/keykey-preferences.desktop` already declare `Icon=keykey`, verified before removing redundant `sed -i` lines in `build-deb.sh` and `keykey.spec`. Version remains `1.1.4` across all packaging metadata.

---

## 3. Cascade Risks & Mitigations
- **Risk 1: `g_watch_lock` deadlock with `g_engine_lock` in `ibus_engine.c`.**
  - *Mitigation:* Strict 2-level acyclic lock hierarchy (`g_engine_lock` -> leaf `g_watch_lock`). `press_poll_thread` never acquires `g_engine_lock`, and `g_watch_lock` is never held across X11 IPC, GTK/IBus calls, or Rust FFI.
- **Risk 2: Breaking `Tools/smoke-linux.sh` string assertions (`--list-ims`, `--dump-ux`, `--parse-assoc`, `--parse-english`, `keykey_pad.c` lexicon errors, `ibus-focus-in` Wayland log).**
  - *Mitigation:* All canonical English CLI diagnostics and `keykey_pad.c` primary strings remain verbatim; UI localization occurs strictly at GUI call sites in `keykey_prefs.c`; `--list-ims` vs `--dump-ux` IM names share one table with distinct runtime/Preferences English columns.
- **Risk 3: Breaking same-`user_dir` input-mode sharing (`keykey_cli.c:756-764`) when isolating cross-`user_dir` state.**
  - *Mitigation:* Shared mode table in `kk_core.c` keys by `user_dir`, preserving intra-profile sharing while isolating distinct profiles.

---

## 4. Verification Evidence
- **Upstream Read-Only Boundary & Version Ceiling:** `git diff --name-only` confirms **0** edits under `EngineRust/`, `DataTables/`, `Databases/KeyKeyLexicon.klm`, or `Tools/BuildDatabase.py`; package version remains strictly `1.1.4` across Ubuntu `.deb` and Fedora `.rpm`.
- **Rust Core Unit Tests:** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` -> **118 passed, 0 failed**.
- **Ubuntu 24.04 (`keykey-ubuntu-dev`):**
  - `./Tools/build-linux.sh`: built all 5 binaries cleanly (`keykey-cli`, `keykey-pad`, `keykey-preferences`, `keykey-setup`, `ibus-engine-keykey`).
  - `./build/keykey-cli --parity-selftest`: `parity-selftest OK` (covers missing `data_dir` `runtime_error`, explicit `KEYKEY_DATA_DIR` fail-fast, `kk_linux_boot_ui_language`, IM name SSOT, per-`user_dir` isolation, `CUSTOM_EN_MAX_CANDS == 36`, blank-line `custom_assoc` numbering, phrase import/export boolean + count, `kk_linux_alloc_fullwidth_ascii` `n=1`/`n=1500`/mixed, and built-in `BlendedMixed` `www.gov.hk` + Return full-width commit).
  - `xvfb-run -a ./build/keykey-preferences --prefs-sync-selftest`: `prefs-sync-selftest OK` (covers XML entity/multiline/`>1024B`/BOM/out-of-order/`<true/>`/40-deep nested metadata/CDATA round-trip, corrupt `UserCannedMessages.plist` banner preservation + non-overwrite on `save_snips()` and unrelated `save_all()`, and trilingual `localize_assoc_error` / `localize_english_error`).
  - `./build/keykey-preferences --updater-selftest`: `updater-selftest OK (host_pkg=deb)`.
  - `./Tools/smoke-linux.sh`: `SMOKE OK` (includes unready IBus `KeyKey.Error.Init` E2E check, Wayland E2E, GNOME Shell 46 `update-property`, XDG Desktop Portal, and `v1.1.4` IBus checks).
  - `./Packaging/ubuntu/build-deb.sh`: built `dist/keykey_1.1.4_amd64.deb` (`Version: 1.1.4`, all desktop `Icon=keykey` verified via `dpkg-deb -c`). (`Tools/asga-deb-gate.sh` remains blocked solely on external unbundled `ASGA_ROOT`, already tracked open in `docs/governance/DEFERRED.md`.)
- **Fedora 41 (`keykey-fedora-dev`):**
  - `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh`, `./Tools/smoke-linux.sh`: built `dist/keykey-1.1.4-1.x86_64.rpm` (`Version: 1.1.4`, `Release: 1`, zero `libicu` in `Requires`), refreshed `dist/SHA256SUMS.txt` with both `.deb` and `.rpm`, and printed `SMOKE OK`.
- **CodeRabbit CLI Review (`coderabbit review --agent --uncommitted`):** `status: review_completed`, 6 findings triaged and resolved (4 fixes applied in `keykey_prefs.c`, `ibus_engine.c`, `kk_core.c` + 2 verified non-issues in `EngineRust/src/user_db.rs` and `kk_core.c`), followed by full Ubuntu 24.04 + Fedora 41 + GUI re-verification.
- **Live Desktop GUI & Idle CPU (`keykey-ubuntu-gui` + `browser` subagent `630572d8-8244-4eca-95df-7487b9fc550f`):**
  - Idle CPU dropped from `19.1%` (`6` threads, old binary PID `151`) to **`0` CPU jiffies over 3 seconds (`t1=32 t2=32 delta=0`, `5` threads, refreshed binary PID `3266`)**.
  - Host-verified visual proof (`BROWSER_HOST_FACTS` `visited_origins: http://127.0.0.1:6080`, `final_step_11.png`): `KeyKey — 偏好設定` (`符號` tab, all 9 tabs, built-in categories with `內建` badges) and Floating Bar (`智慧粵語 | 中 | 半 | 繁`) rendered cleanly with zero glitches or error dialogs.

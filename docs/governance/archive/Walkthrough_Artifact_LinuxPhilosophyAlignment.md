# Walkthrough Artifact — `LinuxPhilosophyAlignment`

- **Plan:** [Implementation_Plan_LinuxPhilosophyAlignment.md](Implementation_Plan_LinuxPhilosophyAlignment.md)
- **RCA:** [Reasoning_Artifact_LinuxPhilosophyAlignment.md](Reasoning_Artifact_LinuxPhilosophyAlignment.md), [Reasoning_Artifact_DirectFullwidthHeapTest.md](Reasoning_Artifact_DirectFullwidthHeapTest.md)
- **System Impact:** [System_Impact_LinuxPhilosophyAlignment.md](System_Impact_LinuxPhilosophyAlignment.md)
- **Sentry Audit:** [Project_State_Audit.md](../Project_State_Audit.md)
- **Independent Poet Review:** `asga-poet` subagent (`7257d4e9-82ed-4af2-9de9-281fce854ff5`)

---

## 1. Mission & Scope

- **Verbatim Request (#58 & #59):** Deep audit the current codebase for alignment with the Human Architect's coding philosophy (`NO FALLBACK RULE`, `NO SILENCE FALLBACK`, `ERROR TRANSPARENCY RULE`, `SSOT`, `Safe Code Sharing`, `Avoid Over Engineering`, `Always Look at the Full Picture`, `NO BANDAID RULE`, `BUG-FIRST INVESTIGATION RULE`, `Investigate Root Cause`, and craft dignity), followed by execution approval (`go`).
- **In-Scope Deliverables:** Remediate every P0/P1/P2-2 defect across the Linux-native frontend (`Linux/include/`, `Linux/src/`, `Packaging/`, `Tools/smoke-linux.sh`), fix the Sentry-discovered `to_fullwidth_ascii` boundary and `kk_resolve_data_dir` fail-fast root causes, address valid CodeRabbit CLI findings, and verify on Ubuntu 24.04, Fedora 41, and live Ubuntu GUI desktop.
- **Explicit Exclusions:**
  - Read-only upstream mirrors (`EngineRust/`, `DataTables/`, `Databases/KeyKeyLexicon.klm`, `Tools/BuildDatabase.py`) remain 100% untouched per `AGENTS.md`.
  - Release version stays strictly at `1.1.4` (`KeyKeyWin` always leads per `docs/governance/LEARNINGS.md`).
  - Local commit on `main` only (no `git push`, no `git tag`).

---

## 2. What Changed

- **[Linux/include/keykey_linux.h](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/include/keykey_linux.h) & [Linux/src/kk_core.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/kk_core.c):**
  - Exported shared UI-language SSOT (`kk_linux_normalize_ui_lang`, `kk_linux_pick_ui_lang`, `kk_linux_boot_ui_language`) and unified built-in IM naming table (`kk_linux_localize_im_name`, `kk_linux_prefs_im_name`).
  - Fixed `kk_resolve_data_dir()` to fail fast (`return -1`) when an explicit `KEYKEY_DATA_DIR` / `KEYKEYWIN_DATA_DIR` lacks a lexicon; populated `sess->runtime_error` and logged to `stderr` on every `kk_linux_session_open()` failure, including `kk_session_create() == NULL`.
  - Fixed `to_fullwidth_ascii()` per-byte room bounds (`o + need >= out_len`), exported overflow-guarded `kk_linux_alloc_fullwidth_ascii()`, and retired fixed `fw[1024]` / `fw[4096]` stack truncation buffers.
  - Changed `kk_linux_seed_generic_plist()` to return `int` (`1`/`0`), checked plist writes in `kk_linux_import_cin()`, and added pre-write `.cin` backup/unlink rollback on `!config_ok` (CodeRabbit Finding 6).
  - Moved `keycode_evdev` into `KkLinuxSession` and replaced process-global `g_shared_*` mode scalars with a mutex-protected per-`user_dir` table (`g_shared_modes[]`, canonicalized via `realpath`).
- **[Linux/src/custom_assoc.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/custom_assoc.c):**
  - Aligned `CUSTOM_EN_MAX_CANDS` to `36` (matching upstream `EngineRust/src/engine.rs`).
  - Replaced `strtok_r` blank-line skipping with `strchr` physical line numbering, FNV-1a hash lookup, and `O(N)` `memcpy` serialization.
- **[Linux/src/keykey_setup.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/keykey_setup.c):**
  - Replaced shell-interpolated `gsettings` commands with shell-free `argv[]` `g_spawn_sync` and GLib `GVariant` `a(ss)` exact `('ibus', 'keykey')` tuple parsing/building.
  - Fixed `on_start` to check `add_input_source()`, surface `.kk-bad` errors, and never mark setup complete on failure or on `"只試打"` (`on_try`); checked `kk_linux_write_atomic()` in `mark_setup_complete()`.
  - Routed UI language selection through `kk_linux_boot_ui_language` / `kk_linux_pick_ui_lang`.
- **[Linux/src/keykey_pad.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/keykey_pad.c):**
  - Routed UI language through `kk_core.c` SSOT, kept verbatim primary lexicon error strings while appending `sess.runtime_error` via `gtk_message_dialog_format_secondary_text`, switched `ui_prefs` to `g_spawn_async`, added `G_FILE_MONITOR_WATCH_MOVES`, and cleaned up `reload_monitor` on window destroy.
- **[Linux/src/ibus_engine.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/ibus_engine.c) & [Linux/src/keykey_ui.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/keykey_ui.c):**
  - Added `!engine->ready` `g_printerr` logging and `register_unready_properties()` registering `KeyKey.Error.Init` (`symbol = "!"`) + clickable `KeyKey.Action.Preferences`.
  - Synchronized `{g_watch_win, g_watch_top, g_watch_poll_active}` under leaf `g_watch_lock` + `g_watch_cond` (strictly below `g_engine_lock`), lazy-starting `press_poll_thread` only when actively composing on X11 (`0` threads on Wayland, `0` wakeups when idle, `10 ms` poll when composing), guarded inactive engines in `update_watch_poll_state()` (CodeRabbit Finding 5), cleared watch/active pointers on `focus_out`/`disable`/`finalize`, and retired duplicate `thread_toplevel`/`window_pid_on`.
  - Checked `kk_linux_plist_write()` across `KeyKey.UI.FloatingBar`, `persist_bar_pos`, `on_menu_float`, and `on_symbol_cat`; routed `engine_t` / `ui_t` through `kk_linux_pick_ui_lang`; switched spawners to `g_spawn_async`; added `G_FILE_MONITOR_WATCH_MOVES`.
- **[Linux/src/keykey_prefs.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/keykey_prefs.c):**
  - Fixed `P0-1` boolean return handling and honest `kk_linux_phrase_count()` reporting across phrase import/export/delete/edit and exclusion restore.
  - Fixed `P0-3` GUI startup dialog (`runtime_error`) and `--dump-ux` failure exit code (`1`).
  - Fixed `P0-4` checked persistence across `write_generic_draft`, `write_cj_drafts`, and `save_all` (naming exact failing target + `user_dir`).
  - Rewrote `UserCannedMessages.plist` load/save with GLib `GMarkupParser` (`G_MARKUP_TREAT_CDATA_AS_TEXT`, dynamic stack capped at `4096` with `GMarkupError`, partial-category rollback, UTF-8 BOM strip, `<true/>`/`<false/>`, non-overwrite guard for corrupt files on both `save_snips()` and unrelated `save_all()`, `g_markup_escape_text`, `kk_linux_write_atomic`) — addressing `P1-2` and CodeRabbit Findings 1 & 4.
  - Implemented trilingual `localize_assoc_error` / `localize_english_error`, fixed `set_assoc_error_label` leak, added `ftell < 0` guards, hardened `copy_file_atomic_0644` with `O_EXCL | O_CLOEXEC`, routed UI language & IM names through `kk_core.c` SSOT, and expanded `--prefs-sync-selftest`.
- **[Linux/src/keykey_cli.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/keykey_cli.c), [Tools/smoke-linux.sh](file:///d:/Projects/Antigravity/KeyKeyLinux/Tools/smoke-linux.sh), [Packaging/ubuntu/build-deb.sh](file:///d:/Projects/Antigravity/KeyKeyLinux/Packaging/ubuntu/build-deb.sh), [Packaging/fedora/keykey.spec](file:///d:/Projects/Antigravity/KeyKeyLinux/Packaging/fedora/keykey.spec):**
  - Removed dead `sed -i 's/^Icon=.*/Icon=keykey/'` blocks from Ubuntu & Fedora packaging (`Linux/data/keykey-*.desktop` already declare `Icon=keykey`).
  - Added regression coverage to `--parity-selftest` and live unready `KeyKey.Error.Init` E2E verification to `Tools/smoke-linux.sh`.

---

## 3. Why This Is the Most Elegant Path

- Eliminates every silent fallback, fabricated count, unchecked disk write, and shell-interpolated command at its canonical owner rather than layering UI-level bandaids.
- Consolidates UI language normalization/picking, plist boot language, and built-in IM naming into `kk_core.c` with zero new external dependencies (`libicu`-free binaries preserved).
- Replaces a 1,000 Hz spinning X11 thread (`19.1%` idle CPU) with an event-gated condvar design (`0` idle CPU jiffies, `0` threads on Wayland) under a strict 2-level acyclic lock hierarchy.
- Independently audited and approved by isolated read-only `asga-poet` (`7257d4e9-82ed-4af2-9de9-281fce854ff5`).

---

## 4. Verification Performed

1. **Upstream Boundary & Version Ceiling:**
   - `git diff --name-only`: `0` files under `EngineRust/`, `DataTables/`, `Databases/KeyKeyLexicon.klm`, or `Tools/BuildDatabase.py`.
   - Package metadata verified at `Version: 1.1.4` across both Ubuntu `.deb` and Fedora `.rpm`.
2. **Rust Engine Tests:**
   - `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline`: **118 passed, 0 failed**.
3. **CodeRabbit CLI Review (`coderabbit review --agent --uncommitted`):**
   - `status: review_completed`, `6` findings triaged: `4` valid findings fixed (`keykey_prefs.c`, `ibus_engine.c`, `kk_core.c`) and re-verified across Ubuntu, Fedora, and live GUI; `2` verified non-issues (`EngineRust/src/user_db.rs::phrase_import_file` transactional rollback; `kk_linux_seed_generic_plist` repeated-seed return `1`).
4. **Ubuntu 24.04 (`keykey-ubuntu-dev`):**
   - `./Tools/build-linux.sh`: built all 5 binaries cleanly (`0` errors).
   - `./build/keykey-cli --parity-selftest`: `parity-selftest OK`.
   - `xvfb-run -a ./build/keykey-preferences --prefs-sync-selftest`: `prefs-sync-selftest OK`.
   - `./build/keykey-preferences --updater-selftest`: `updater-selftest OK (host_pkg=deb)`.
   - `./Tools/smoke-linux.sh`: `SMOKE OK` (includes unready IBus `KeyKey.Error.Init` E2E test, Wayland E2E, GNOME Shell 46 `update-property`, XDG Desktop Portal, and `v1.1.4` IBus checks).
   - `./Packaging/ubuntu/build-deb.sh`: built `dist/keykey_1.1.4_amd64.deb` (`sha256: 60892be0abcf3958fd93b82a5a175609d94210f1e69b455a8fb22ae8bdec9318`; `dpkg-deb -c` + `grep ^Icon=` verified `Icon=keykey` on all desktop entries).
5. **Fedora 41 (`keykey-fedora-dev`):**
   - `./Tools/build-linux.sh && ./Packaging/fedora/build-rpm.sh && ./Tools/smoke-linux.sh`: built `dist/keykey-1.1.4-1.x86_64.rpm` (`Version: 1.1.4`, `Release: 1`, zero `libicu` in `Requires`, `sha256: e488441df8eeae1b358076071e7901e7207c723c1f4ffdda0de147b53c2eb529`), refreshed `dist/SHA256SUMS.txt` with both `.deb` and `.rpm`, and printed `SMOKE OK`.
6. **Live Desktop GUI & Idle CPU (`keykey-ubuntu-gui` + `browser` subagent `630572d8-8244-4eca-95df-7487b9fc550f`):**
   - Idle CPU dropped from `19.1%` (`6` threads, old binary PID `151`) to **`0` CPU jiffies over 3s idle (`t1=32 t2=32 delta=0`, `5` threads, refreshed binary PID `3266`)**.
   - Host-verified visual proof (`BROWSER_HOST_FACTS`: `visited_origins: http://127.0.0.1:6080`, `blocked_origins: none`, `latest_screenshot: final_step_11.png`): `KeyKey — 偏好設定` (`符號` tab, all 9 tabs, built-in `內建` categories) and Floating Bar (`智慧粵語 | 中 | 半 | 繁`) rendered cleanly with zero glitches or error dialogs.
7. **Sentry Audit & Enforcement Log Check:**
   - Mid-mission 2-failure halt on `keykey_cli.c` (`to_fullwidth_ascii` off-by-one boundary bug) was resolved via isolated `asga-sentry` ([Project_State_Audit.md](../Project_State_Audit.md)) and method shift ([Reasoning_Artifact_DirectFullwidthHeapTest.md](Reasoning_Artifact_DirectFullwidthHeapTest.md)). Every current-mission entry in `.antigravity/asga-enforcement.log` is resolved and verified by `asga-poet`.

---

## 5. Deferred Items

- Existing open item in [DEFERRED.md](../DEFERRED.md): `Tools/asga-deb-gate.sh` requires the external unbundled `ASGA_ROOT` Python package (`python3 -m asga check-release`). No new deferrals were introduced in this mission.

---

## 6. Verdict

VERDICT: APPROVE

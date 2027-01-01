# Implementation Plan — KeyKeyLinux Native Philosophy Alignment & Defect Remediation (`LinuxPhilosophyAlignment`)

## 1. Verbatim Request & Scope Check
- **Verbatim Human Architect Request:**
  - Prior prompt:
    > Deep audit the current code base and see if it align with my coding philosophy:
    > NO FALLBACK RULE(IMPORTANT): If There Is an Error, Display an Error and Don’t Pretend It Works. NO SILENCE FALLBACK: Don’t fake it and pretend it was working. No mockup, dummy, or fake data or any fabricated misinformation.
    > ERROR TRANSPARENCY RULE: Be transparent to the user about the error, what is it and why it happen. Transparency is good UX.
    > Always build with proper architecture. Think as a System. When you implement new feature or fixes, always make sure you do not break other existing working functions.
    > Single Source of Truth (SSOT): For Core Functions and Features, Ensure all data has one authoritative source to maintain consistency and simplify updates. Use centralized data stores (e.g., JSON, configuration files) and access them through dedicated utilities to prevent data duplication or drift.
    > Safe Code Sharing: Write modular, reusable code with clear inputs/outputs, avoiding global state or tight coupling. Implement centralized utility functions for common tasks (e.g., file handling, validation, security) to ensure consistency and security across the codebase.
    > Avoid Over Engineering: Build simple, fit-for-purpose solutions that meet the project’s scope without unnecessary complexity or premature optimization. Choose lightweight technologies and approaches that align with the project’s constraints and scale. EXCEPT FOR SECURITY PURPOSE / USER EXPERIENCE QUALITY / ABSOLUTELY NECESSARY
    > Always Look at the Full Picture: Consider the entire system—frontend, backend, user experience, and deployment environment—when designing and implementing. Ensure the solution integrates seamlessly with existing components, respects platform constraints, and addresses user needs holistically.
    > NO BANDAID RULE: Never Apply Quick and Dirty Fixes: Avoid quick and dirty fixes, never patch over existing patches, and refrain from applying increasingly complex workarounds. Address problems at a macro level, identify the root problem, find the root cause, considering the system holistically, rather than focusing on micro-level symptoms.
    > BUG-FIRST INVESTIGATION RULE: ...
    > Investigate Root Cause When Debugging: ...
    > Please Code properly and do not take shortcuts. Code with dignity, honor and professional pride. ...
  - Execution authorization:
    > go
- **Scope Check:** Strictly Linux-native remediation (`P0-1..P0-4`, `P1-1..P1-4`, `P2-2`) inside `Linux/`, `Packaging/`, and `Tools/smoke-linux.sh`. Zero changes to read-only upstream `KeyKeyWin` mirrors (`EngineRust/`, `DataTables/`, `Databases/KeyKeyLexicon.klm`, `Tools/BuildDatabase.py`). Version stays `1.1.4` everywhere (`docs/governance/LEARNINGS.md`). Committed locally on `main` only (no `git push` or `git tag`).

---

## 2. Objective & Forensic Link
- **Objective:** Remediate every verified P0 and P1 coding-philosophy violation plus dead packaging bandaid across `KeyKeyLinux`'s native C/GTK/IBus frontend while preserving 100% of existing behavior, `Tools/smoke-linux.sh` contracts, and Ubuntu 24.04 / Fedora 41 packaging compatibility.
- **Forensic RCA Links:** [Reasoning_Artifact_LinuxPhilosophyAlignment.md](Reasoning_Artifact_LinuxPhilosophyAlignment.md) and [Reasoning_Artifact_DirectFullwidthHeapTest.md](Reasoning_Artifact_DirectFullwidthHeapTest.md) (backed by isolated `asga-forensic`, `asga-sentry`, and `asga-architect` reviews).

---

## 3. SSOT Map (Five Entries)

| Entry | Canonical Authority |
| :--- | :--- |
| **Product Truth** | `AGENTS.md`, `docs/governance/LEARNINGS.md` (upstream `KeyKeyWin` always leads version `1.1.4`), `docs/SYSTEM_KNOWLEDGE.md`, and `Tools/smoke-linux.sh` contracts (runtime vs Preferences English IM names, `keykey_pad.c` lexicon error substrings, zero `fopen(..., "w*")`, canonical English `--parse-assoc`/`--parse-english` CLI stderr diagnostics, Wayland focus log). |
| **Plan** | `docs/governance/Implementation_Plan_LinuxPhilosophyAlignment.md` + `docs/governance/System_Impact_LinuxPhilosophyAlignment.md` (`>3` files + shared `Linux/include/keykey_linux.h` C header contract). |
| **Owners** | 1. **UI language normalization / picking / boot-loading:** `kk_linux_normalize_ui_lang`, `kk_linux_pick_ui_lang`, `kk_linux_boot_ui_language` in `Linux/src/kk_core.c` (`Linux/include/keykey_linux.h`).<br>2. **Built-in IM names (runtime vs Preferences):** Unified static table in `Linux/src/kk_core.c` backing `kk_linux_localize_im_name` and `kk_linux_prefs_im_name`.<br>3. **Per-`user_dir` shared mode & per-session keycode base:** Mutex-protected per-`user_dir` table and `KkLinuxSession.keycode_evdev` in `Linux/src/kk_core.c`.<br>4. **Atomic persistence & plist write verification:** `kk_linux_write_atomic`, `kk_linux_seed_generic_plist` (`int`), and checked `kk_linux_plist_write` callers across `kk_core.c`, `keykey_prefs.c`, `ibus_engine.c`, `keykey_ui.c`.<br>5. **Snippets XML I/O:** GLib `GMarkupParser` + `g_markup_escape_text` + `kk_linux_write_atomic` in `Linux/src/keykey_prefs.c`.<br>6. **X11 focus-watch thread:** `g_watch_lock` + `g_watch_cond` + `g_watch_poll_active` in `Linux/src/ibus_engine.c`. |
| **Mirrors** | `EngineRust/`, `DataTables/`, `Databases/KeyKeyLexicon.klm`, `Tools/BuildDatabase.py` (read-only upstream `KeyKeyWin` mirrors — untouched). Thin file-local wrappers (`engine_t`, `ui_t`, `prefs_t`, `setup_t`, `pad_t`) delegate directly to `kk_linux_pick_ui_lang`. |
| **Retirement** | Retire: `kk_core.c` private `pick_ui_lang` & global `g_shared_mode_*` / `g_keycode_evdev`; `keykey_prefs.c` `normalize_ui_language`, `dump_pick`, `prefs_builtin_cin_name`, `dump_prefs_im_name`, duplicate built-in IM switch in `prefs_localize_mod_names`, `xml_escape`, `extract_plist_string`, `read_plist_string`; `keykey_setup.c` `fgets` `load_setup_language` & shell-interpolated `gsettings set`; `keykey_pad.c` `pad_pick` & `fgets` `pad_boot_language`; `ibus_engine.c` duplicate `thread_toplevel` & `window_pid_on`; `Packaging/ubuntu/build-deb.sh` & `Packaging/fedora/keykey.spec` dead `sed -i 's/^Icon=.*/Icon=keykey/'` blocks. |

---

## 4. Planned Changes per File

- **Modify** `Linux/include/keykey_linux.h`:
  - Add `int keycode_evdev;` to `KkLinuxSession`.
  - Change `kk_linux_seed_generic_plist` return type from `void` to `int`.
  - Declare `kk_linux_normalize_ui_lang`, `kk_linux_pick_ui_lang`, `kk_linux_boot_ui_language`, `kk_linux_prefs_im_name`, and `kk_linux_alloc_fullwidth_ascii`.
- **Modify** `Linux/src/kk_core.c`:
  - Implement `kk_linux_normalize_ui_lang`, `kk_linux_pick_ui_lang`, `kk_linux_boot_ui_language` (using `kk_plist_open` read-only + env fallback), and unified built-in IM table backing both `kk_linux_localize_im_name` and `kk_linux_prefs_im_name`.
  - Fail fast in `kk_resolve_data_dir()` when explicit `KEYKEY_DATA_DIR`/`KEYKEYWIN_DATA_DIR` lacks a lexicon (no silent fallback to exe-relative/system paths); populate `sess->runtime_error` and log to `stderr` when `kk_resolve_data_dir` fails or `kk_runtime_create` returns an empty message; check `kk_session_create()` for `NULL`.
  - Move `g_keycode_evdev` to `sess->keycode_evdev` (initialized to `-1` per session).
  - Replace global `g_shared_*` with a mutex-protected per-`user_dir` table.
  - Fix `to_fullwidth_ascii` exact per-byte room bounds (`o + need >= out_len`), export overflow-guarded `kk_linux_alloc_fullwidth_ascii()`, and replace fixed `char fw[1024]` / `char fw[4096]` with it.
  - Return `int` from `kk_linux_seed_generic_plist` (`1` = ok, `0` = fail) and check both `kk_linux_plist_write(g)` and `kk_linux_seed_generic_plist` in `kk_linux_import_cin`.
- **Modify** `Linux/src/custom_assoc.c`:
  - Raise `CUSTOM_EN_MAX_CANDS` from `24` to `36` (matching upstream `EngineRust`).
  - Replace `strtok_r` blank-line skipping with `strchr` physical line iteration and replace quadratic `strcat` serialization with `O(N)` `size_t used` + `memcpy`, preserving every exact English CLI error message.
- **Modify** `Linux/src/keykey_setup.c`:
  - Delegate `setup_t` and language bootstrap to `kk_linux_pick_ui_lang` and `kk_linux_boot_ui_language`.
  - Replace shell-interpolated `g_spawn_command_line_sync` / `run_capture` with shell-free `argv[]` `g_spawn_sync` and `GVariant` (`a(ss)`) parsing/building for exact `('ibus', 'keykey')` tuple checks.
  - Check `add_input_source` return in `on_start`, surface `err` visibly with `.kk-bad` on failure, check `kk_linux_write_atomic` in `mark_setup_complete`, and do NOT mark `setup-complete` on `"只試打"` (`on_try`) or failed `on_start`.
- **Modify** `Linux/src/keykey_pad.c`:
  - Delegate `pad_pick` / `pad_boot_language` to `kk_linux_pick_ui_lang` and `kk_linux_boot_ui_language`.
  - Preserve verbatim `'Could not load the KeyKey lexicon'` / `'无法加载 KeyKey 词库'` strings while appending `app.sess.runtime_error` via `gtk_message_dialog_format_secondary_text` and logging to `stderr`.
  - Use `g_spawn_async` (`argv[]`) for `ui_prefs`, pass `G_FILE_MONITOR_WATCH_MOVES` for `.keykey_reload_gen`, and clean up `app->reload_monitor` in `on_destroy`.
- **Modify** `Linux/src/ibus_engine.c`:
  - Delegate `engine_t` to `kk_linux_pick_ui_lang`; use `g_spawn_async` (`argv[]`) for `ui_prefs`/`ui_pad`; pass `G_FILE_MONITOR_WATCH_MOVES` for `.keykey_reload_gen`.
  - Log `runtime_error` in `keykey_engine_init` on `!engine->ready` and register diagnostic `KeyKey.Error.Init` + `KeyKey.Action.Preferences` `IBusPropList` on `enable`/`focus_in` (allowing `KeyKey.Action.Preferences` activation when `!engine->ready`).
  - Check `kk_linux_plist_write` in `KeyKey.UI.FloatingBar` handler; warn and revert on failure.
  - Remove duplicate `thread_toplevel` / `window_pid_on` (reuse `x_toplevel_window` / `x_window_pid`).
  - Synchronize `g_watch_win` / `g_watch_top` / `g_watch_poll_active` under leaf mutex `g_watch_lock` + `g_watch_cond` (strictly below `g_engine_lock`), lazily start `press_poll_thread` only when composing on an X11 window (`0` wakeups when idle or on Wayland, `10 ms` poll when actively composing), and clear watch/active pointers on `focus_out`/`disable`/`finalize`.
- **Modify** `Linux/src/keykey_ui.c`:
  - Delegate `ui_t` to `kk_linux_pick_ui_lang`; use `g_spawn_async` (`argv[]`) in `on_menu_prefs`.
  - Check `kk_linux_plist_write` in `persist_bar_pos`, `on_menu_float`, and `on_symbol_cat`, warning and reverting UI state on write failure.
- **Modify** `Linux/src/keykey_prefs.c`:
  - Fix `P0-1` (`on_phrase_import`, `on_phrase_export`, `on_phrase_del`, `on_excl_restore`, `on_phrase_edit` honest success/failure and real phrase counts; surface modal failure visibly on exclusion restore).
  - Fix `P0-3` (localized GTK error dialog with `runtime_error` on GUI startup failure; `dump_ux` prints stderr and returns `1` on session open failure).
  - Fix `P0-4` (`write_generic_draft` and `write_cj_drafts` return `int`; check every `kk_linux_plist_write` and `kk_linux_seed_generic_plist` in `save_all`; report exact failing target + `user_dir` instead of stale `g_strerror(errno)` `"Success"`).
  - Fix `P1-2` (rewrite `load_snips`/`save_snips` with GLib `GMarkupParser` + `g_markup_escape_text`, strip optional UTF-8 BOM, avoid duplicating custom categories as built-in, surface corrupt `UserCannedMessages.plist` errors in `app->error`, implement trilingual `localize_assoc_error` and `localize_english_error`, fix `set_assoc_error_label` memory leak, and guard `ftell < 0` + `O_EXCL` in `copy_file_atomic_0644`).
  - Fix `P1-3` (route `normalize_ui_language`, `prefs_t`, `dump_pick`, and built-in IM naming through `kk_linux_normalize_ui_lang`, `kk_linux_pick_ui_lang`, and `kk_linux_prefs_im_name`).
  - Extend `--prefs-sync-selftest` with snippets XML entity/multiline/>1024-byte/corrupt-file tests and localized error helper tests.
- **Modify** `Linux/src/keykey_cli.c`:
  - Check `kk_linux_seed_generic_plist` returns; extend `--parity-selftest` with missing `data_dir` `runtime_error`, `kk_linux_boot_ui_language` (single-line & `zh-SG`), per-`user_dir` shared mode isolation, `CUSTOM_EN_MAX_CANDS == 36`, phrase import/export boolean/count semantics, `custom_assoc` blank-line line-number accuracy, and `>1024`-byte full-width conversion.
- **Modify** `Packaging/ubuntu/build-deb.sh` & `Packaging/fedora/keykey.spec`:
  - Remove dead `sed -i 's/^Icon=.*/Icon=keykey/'` blocks (`Linux/data/keykey-{pad,preferences}.desktop` already have `Icon=keykey`).
- **Modify** `Tools/smoke-linux.sh`:
  - Add smoke check verifying unready `ibus-engine-keykey` (missing `KEYKEY_DATA_DIR`) registers `KeyKey.Error.Init` over IBus instead of failing silently.

---

## 5. Anti-Overengineering Justification & Risks / Rollback
- **Justification:** Zero new files, zero new external library dependencies, zero new background daemons or IPC protocols. Uses already-linked `libkeykey_engine.a` (`kk_plist_open`) and GLib 2.0 (`GMarkupParser`, `GVariant`, `g_spawn_sync`).
- **Risks & Mitigations:**
  1. Runtime vs Preferences English IM name split (`RelaxHK` vs `RelaxHK Cantonese (鬆馳耶魯)`): unified in one static table in `kk_core.c`, verified by both `--list-ims` and `--dump-ux`.
  2. X11 `press_poll_thread` locking/wakeup: strict 2-level acyclic lock order (`g_engine_lock` -> leaf `g_watch_lock`, never holding `g_watch_lock` across X11 IPC or FFI).
  3. Snippets XML backward compatibility: `GMarkupParser` supports BOM, out-of-order keys, `<true/>`/`<false/>` and `<string>true/false</string>`, matching `EngineRust`'s own parser.
- **Rollback:** `git checkout -- Linux/ Packaging/ Tools/smoke-linux.sh` cleanly restores `1510adc3` (`1.1.4`) with zero data migration needed.

---

## 6. Verification Plan
1. Verify read-only upstream integrity (`git diff --name-only` shows zero paths under `EngineRust/`, `DataTables/`, `Databases/`, `Tools/BuildDatabase.py`) and run `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` (`118/118` pass).
2. Ubuntu 24.04 (`keykey-ubuntu-dev`): `./Tools/build-linux.sh` (0 warnings), `./build/keykey-cli --parity-selftest`, `xvfb-run -a ./build/keykey-preferences --prefs-sync-selftest`, `./build/keykey-preferences --updater-selftest`, `./Tools/smoke-linux.sh` (`SMOKE OK`), `./Packaging/ubuntu/build-deb.sh`, `./Tools/asga-deb-gate.sh`.
3. Fedora 41 (`keykey-fedora-dev`): `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh`, `./Tools/smoke-linux.sh` (`SMOKE OK`).
4. Live desktop GUI & idle-wakeup verification in `keykey-ubuntu-gui`: install `.deb`, inspect `ibus-engine-keykey` idle thread state/CPU (`0%` idle), verify live GTK Preferences UI via `browser` subagent (`Model: "flash"`, verified against `BROWSER_HOST_FACTS`).
5. Local CodeRabbit CLI review (if authenticated) + **Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony** -> `docs/governance/Walkthrough_Artifact_LinuxPhilosophyAlignment.md` ending `VERDICT: APPROVE`, then local `git commit` on `main` only (NO `git push`).

# Implementation Plan — `ImportCinAndEnglishLoadHardening`

- **Architect Blueprint:** `asga-architect` subagent (`3a4dc1f1-e76a-477e-a5b5-0f5bf60e7848`)
- **Parent Mission Reference:** [Walkthrough_Artifact_LinuxPhilosophyAlignment.md](Walkthrough_Artifact_LinuxPhilosophyAlignment.md) (Poet Craft Notes from `7257d4e9-82ed-4af2-9de9-281fce854ff5`)

---

## 1. Verbatim Request & Scope Check

> Deep audit the current code base and see if it align with my coding philosophy: ... NO FALLBACK RULE(IMPORTANT): If There Is an Error, Display an Error and Don’t Pretend It Works. NO SILENCE FALLBACK ... Please Code properly and do not take shortcuts. Code with dignity, honor and professional pride.
>
> go
>
> WHY DO i HAVE TRO MESS WITH POWERSHELL. I HATE POWERSHE;LL;

**Scope Check:** Strictly 3 Linux-native C source files (`Linux/src/kk_core.c`, `Linux/src/keykey_prefs.c`, `Linux/src/keykey_cli.c`) closing the defensive I/O craft notes raised by `asga-poet` (`7257d4e9-82ed-4af2-9de9-281fce854ff5` and Round-1 blocker `050c7a73-801a-4dd5-95d2-79f91be2c40a`), followed by clean quote-free verification and a direct local `git commit` on `main` (zero PowerShell delegated to the user). Zero edits to read-only upstream mirrors (`EngineRust/`, `DataTables/`, `Databases/KeyKeyLexicon.klm`, `Tools/BuildDatabase.py`), zero C ABI/header edits, and version strictly remains `1.1.4` (`3 <= 3` files, no `System_Impact` needed).

---

## 2. Objective & Forensic Link

- **Objective:** Close the remaining defensive file-I/O gaps (`kk_linux_import_cin` global/per-module plist `stat`/`access` fail-closed guard + `NULL` guard + 0-byte `.cin` rollback, `load_custom_english_from_disk` `fseek`/`ftell` checking, and `--parse-assoc`/`--parse-english` `fseek`/`ftell` checking), add permanent `--parity-selftest` runtime rollback tests in `Linux/src/keykey_cli.c`, verify cleanly across Ubuntu 24.04, Fedora 41, and live Ubuntu GUI, and complete the local `git commit` on `main` directly.
- **Forensic Link:** Additive defensive I/O craft hardening from `asga-poet` review (`7257d4e9-82ed-4af2-9de9-281fce854ff5`, Round-1 repair `050c7a73-801a-4dd5-95d2-79f91be2c40a`) — no RCA required.

---

## 3. SSOT Map

- **Product Truth:** Linux-native `KeyKeyLinux` `v1.1.4` defensive I/O and No-Fallback/No-Silence invariants (`AGENTS.md`, `docs/governance/LEARNINGS.md`, `docs/SYSTEM_KNOWLEDGE.md`).
- **Plan:** `docs/governance/Implementation_Plan_ImportCinAndEnglishLoadHardening.md` (follow-up to [Implementation_Plan_LinuxPhilosophyAlignment.md](archive/Implementation_Plan_LinuxPhilosophyAlignment.md); `3 <= 3` files, zero global contract change — no `System_Impact` required).
- **Owners:**
  - `kk_linux_import_cin` & `kk_linux_write_atomic`: [Linux/src/kk_core.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/kk_core.c)
  - `load_custom_english_from_disk` & sibling `load_custom_assoc_from_disk`: [Linux/src/keykey_prefs.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/keykey_prefs.c)
  - CLI `--parse-assoc` / `--parse-english` & `--parity-selftest`: [Linux/src/keykey_cli.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/keykey_cli.c)
- **Mirrors:** None introduced; upstream read-only mirrors (`EngineRust/`, `DataTables/`, `Databases/KeyKeyLexicon.klm`, `Tools/BuildDatabase.py`) remain untouched.
- **Retirement:** None required.

---

## 4. Planned Changes per File

- **`Modify` `Linux/src/kk_core.c` (`kk_linux_import_cin`):**
  - Check both global `com.keykeywin.KeyKey.plist` and per-module `plist_path` via `stat()`/`access()`: if a path exists and is not a regular readable/writable file (`!S_ISREG(st.st_mode) || access(..., R_OK | W_OK) != 0`), or `stat` fails with `errno != ENOENT`, set `config_ok = 0` (since upstream `kk_plist_open()` wraps `PlistFile::open_or_new()` and returns a non-NULL empty `KkPlist*` on directories/unreadable files).
  - Keep `else { config_ok = 0; }` when `kk_linux_plist_open(sess, NULL)` returns `NULL`.
  - Pass `require_non_empty = 0` (`kk_linux_write_atomic(dest, prev_bytes, prev_len, 0)`) on rollback so even a 0-byte pre-existing `.cin` file restores cleanly.
- **`Modify` `Linux/src/keykey_prefs.c` (`load_custom_english_from_disk`):**
  - Check `if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return; }` and `if (n < 0 || fseek(f, 0, SEEK_SET) != 0) { fclose(f); return; }` before allocating/reading, matching sibling `load_custom_assoc_from_disk`.
- **`Modify` `Linux/src/keykey_cli.c` (`--parse-assoc`, `--parse-english`, `--parity-selftest`):**
  - Check `fseek`/`ftell` return values in `--parse-assoc` and `--parse-english`.
  - Add permanent `--parity-selftest` runtime assertions testing `kk_linux_import_cin` with `com.keykeywin.KeyKey.plist` replaced by a directory: (a) brand-new `.cin` returns `-1` with `"Unable to persist .cin module configuration."` and unlinks `dest`; (b) pre-existing 0-byte `.cin` returns `-1` and restores `dest` at `st_size == 0`.

---

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Justification:** Localized Linux-side `stat`/`access` guards and `fseek`/`ftell` checks keep upstream `EngineRust/` untouched while closing real fail-closed gaps, paired with permanent `--parity-selftest` runtime rollback tests (`3 <= 3` files, zero new headers or ABI changes).
- **Risks & Mitigations:**
  - `stat` returning `ENOENT` on a brand-new user profile is explicitly treated as valid (`kk_linux_plist_open` creates the file on write); only non-regular files, permission errors, or non-`ENOENT` `stat` failures trip `config_ok = 0`.
  - `prev_bytes` is always non-NULL when `had_prev != 0` because `malloc((size_t)psz + 1)` is checked immediately before writing `dest`.
- **Rollback:** `git checkout -- Linux/src/kk_core.c Linux/src/keykey_prefs.c Linux/src/keykey_cli.c` cleanly reverts all 3 edits.

---

## 6. Verification Plan

1. **Upstream Boundary & Version Guard:** `git diff --name-only` confirms zero edits under `EngineRust/`, `DataTables/`, `Databases/`, or `Tools/BuildDatabase.py`; version stays `1.1.4`.
2. **Ubuntu 24.04 (`keykey-ubuntu-dev`):** `./Tools/build-linux.sh`, `./build/keykey-cli --parity-selftest` (now executing both `kk_linux_import_cin` rollback branches at runtime), `xvfb-run -a ./build/keykey-preferences --prefs-sync-selftest`, `./build/keykey-preferences --updater-selftest`, `./Tools/smoke-linux.sh`, and `./Packaging/ubuntu/build-deb.sh`.
3. **Unmasked `ESPIPE` Check Against `./build/keykey-preferences` (`keykey-ubuntu-dev`):** Symlink `CustomEnglishTranslation.txt` to `/dev/stdin` piped from `true` (`ESPIPE` on `fseek(..., SEEK_END)`) and verify `xvfb-run -a ./build/keykey-preferences --prefs-sync-selftest` exits `0` (`prefs-sync-selftest OK`).
4. **Fedora 41 (`keykey-fedora-dev`):** `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh`, and `./Tools/smoke-linux.sh`.
5. **Live GUI `.deb` Refresh & Idle Jiffies (`keykey-ubuntu-gui`):** Install refreshed `dist/keykey_1.1.4_amd64.deb`, restart `ibus-engine-keykey`, verify `delta=0` idle jiffies over 3s via quote-free `pidof` (plus existing host-verified `BROWSER_HOST_FACTS` `final_step_11.png`).
6. **Final Audit & Local Commit:** Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony, write `Walkthrough_Artifact_ImportCinAndEnglishLoadHardening.md`, and run `git add -A` + local `git commit` on `main`.

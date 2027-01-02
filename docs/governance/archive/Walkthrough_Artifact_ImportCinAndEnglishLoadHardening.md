# Walkthrough Artifact — `ImportCinAndEnglishLoadHardening`

- **Plan:** [Implementation_Plan_ImportCinAndEnglishLoadHardening.md](Implementation_Plan_ImportCinAndEnglishLoadHardening.md)
- **Prior Approved Parent Mission (archived):** [Walkthrough_Artifact_LinuxPhilosophyAlignment.md](archive/Walkthrough_Artifact_LinuxPhilosophyAlignment.md)
- **Independent Poet Review:** `asga-poet` Round-2 subagent (`7fbe1f9b-44e6-4499-a48f-9e6f559ad03c`, after addressing Round-1 `050c7a73-801a-4dd5-95d2-79f91be2c40a`)

---

## 1. Mission & Scope

- **Verbatim Request:** Follow-up defensive I/O hardening closing `asga-poet`'s craft notes from the coding-philosophy alignment mission (`#58` + `#59`) and completing the local `git commit` on `main` directly without delegating PowerShell to the user (`WHY DO i HAVE TRO MESS WITH POWERSHELL. I HATE POWERSHE;LL;`).
- **In-Scope Deliverables:** Strictly 3 Linux-native C source files (`Linux/src/kk_core.c`, `Linux/src/keykey_prefs.c`, `Linux/src/keykey_cli.c`), full Ubuntu 24.04 + Fedora 41 + live GUI verification, and direct local `git commit` on `main`.
- **Explicit Exclusions:**
  - Zero modifications to read-only upstream mirrors (`EngineRust/`, `DataTables/`, `Databases/KeyKeyLexicon.klm`, `Tools/BuildDatabase.py`).
  - Version strictly preserved at `1.1.4` (`KeyKeyWin` leads per `docs/governance/LEARNINGS.md`).
  - Local commit only (no `git push`, no `git tag`, zero `Co-Authored-By:` trailers).

---

## 2. What Changed

- **[Linux/src/kk_core.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/kk_core.c) (`kk_linux_import_cin`):**
  - Added `stat()`/`access(..., R_OK | W_OK)` regular-file fail-closed guards on both `global_plist_path` (`com.keykeywin.KeyKey.plist`) and per-module `plist_path` before opening via read-only upstream `kk_plist_open()` (which returns a non-NULL empty dict when a path is a directory or unreadable).
  - Kept `else { config_ok = 0; }` on `kk_linux_plist_open(sess, NULL) == NULL`.
  - Changed pre-existing `.cin` rollback to `kk_linux_write_atomic(dest, prev_bytes, prev_len, 0)` so even a `0`-byte pre-existing `.cin` file restores cleanly on rollback.
- **[Linux/src/keykey_prefs.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/keykey_prefs.c) (`load_custom_english_from_disk`):**
  - Checked `fseek(f, 0, SEEK_END) != 0` and `n < 0 || fseek(f, 0, SEEK_SET) != 0` before allocating/reading, matching sibling `load_custom_assoc_from_disk`.
- **[Linux/src/keykey_cli.c](file:///d:/Projects/Antigravity/KeyKeyLinux/Linux/src/keykey_cli.c) (`--parse-assoc`, `--parse-english`, `--parity-selftest`):**
  - Checked `fseek`/`ftell` return values in both `--parse-assoc` and `--parse-english`.
  - Added permanent `--parity-selftest` runtime rollback assertions replacing `com.keykeywin.KeyKey.plist` with a directory and verifying both brand-new `.cin` unlinking (`rbnew.cin`) and pre-existing `0`-byte `.cin` restoration (`rbzero.cin`, `S_ISREG && st_size == 0`).

---

## 3. Why This Is the Most Elegant Path

- Closes the empirical upstream `PlistFile::open_or_new()` directory-plist gap cleanly in the Linux layer without touching read-only `EngineRust/`.
- Aligns every `fseek`/`ftell` reader across `kk_core.c`, `keykey_prefs.c`, and `keykey_cli.c` consistently and locks the `.cin` rollback contract with permanent unmasked tests in `--parity-selftest`.
- Independently audited and approved by isolated read-only `asga-poet` (`7fbe1f9b-44e6-4499-a48f-9e6f559ad03c`).

---

## 4. Verification Performed

1. **Upstream Boundary & Version Ceiling:** `git diff --name-only` confirmed zero edits under `EngineRust/`, `DataTables/`, `Databases/`, or `Tools/BuildDatabase.py`; package version stays `1.1.4`.
2. **Ubuntu 24.04 (`keykey-ubuntu-dev`):**
   - `./Tools/build-linux.sh`: built all 5 binaries cleanly (`0` errors).
   - `./build/keykey-cli --parity-selftest`: `parity-selftest OK` (executed both new `kk_linux_import_cin` rollback assertions at runtime).
   - `xvfb-run -a ./build/keykey-preferences --prefs-sync-selftest`: `prefs-sync-selftest OK`.
   - Unmasked `ESPIPE` test directly against `./build/keykey-preferences` (`CustomEnglishTranslation.txt -> /dev/stdin` piped from `true`): `prefs-sync-selftest OK` (`exit 0`).
   - `./build/keykey-preferences --updater-selftest`: `updater-selftest OK (host_pkg=deb)`.
   - `./Tools/smoke-linux.sh`: `SMOKE OK`.
   - `./Packaging/ubuntu/build-deb.sh`: built `dist/keykey_1.1.4_amd64.deb` (`sha256: be8cb4b3f36cd77fe28ea5590230f864006720d3f5e51a9abf445b4a7c6b7a3e`).
3. **Fedora 41 (`keykey-fedora-dev`):**
   - Standalone `./Tools/build-linux.sh && ./Packaging/fedora/build-rpm.sh && ./Tools/smoke-linux.sh`: built `dist/keykey-1.1.4-1.x86_64.rpm` (`Version: 1.1.4`, `Release: 1`, zero `libicu` in `Requires`, `sha256: a9db2d63c8b3758af3d5fc3dfefdb9c55d4127ab40753c5561c2355b51a928b5`), refreshed `dist/SHA256SUMS.txt`, and printed `SMOKE OK`.
4. **Live Ubuntu GUI & Idle CPU (`keykey-ubuntu-gui`):**
   - Installed refreshed `dist/keykey_1.1.4_amd64.deb`, restarted `ibus-engine-keykey`: `REAL_PID=3536`, `5` threads, `t1=36 t2=36 delta=0` idle CPU jiffies over 3s.
   - Zero UI/layout changes; prior host-verified `BROWSER_HOST_FACTS` screenshot (`final_step_11.png`) remains valid.
5. **Enforcement Log Check:** Verified by `asga-poet` (`7fbe1f9b-44e6-4499-a48f-9e6f559ad03c`) — all prior entries resolved (`architect-verified` logged cleanly; zero unaddressed errors or blocks).

---

## 5. Deferred Items

- Existing open item in [DEFERRED.md](../DEFERRED.md): `Tools/asga-deb-gate.sh` requires external unbundled `ASGA_ROOT`. No new deferrals introduced.

---

## 6. Verdict

VERDICT: APPROVE

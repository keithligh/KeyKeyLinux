# Walkthrough Artifact — CodeRabbit Linux Custom Table Fixes

## 1. Mission & Scope

- **Verbatim Request:**
  Approved proposal from the CodeRabbit review report:
  > Approve fixing the **3 Linux C findings** (`custom_assoc.c` hash index + UTF-8 `0xA0` trimming fix, and `keykey_prefs.c` `fclose` check) with regression tests verified inside `keykey-ubuntu-dev` while keeping `EngineRust/` untouched so the 5 shared Rust findings can land upstream in `KeyKeyWin` first.

  Human Architect approval:
  > go

- **RCA, Plan & Impact:** `docs/governance/Reasoning_Artifact_CodeRabbitLinuxFixes.md`, `docs/governance/Implementation_Plan_CodeRabbitLinuxFixes.md`, `docs/governance/System_Impact_CodeRabbitLinuxFixes.md`
- **In-Scope Deliverables:**
  - Fixed UTF-8 `0xA0` continuation-byte whitespace/delimiter corruption across both parsers in `Linux/src/custom_assoc.c`.
  - Replaced linear $O(N^2)$ English custom-table key lookup in `Linux/src/custom_assoc.c` with an open-addressed FNV-1a hash index preserving insertion order.
  - Checked `fclose(out) == 0` alongside `fwrite(...) == n` before atomic `rename(tmp, dest)` in both custom-table save paths in `Linux/src/keykey_prefs.c`.
  - Added regression coverage in `Linux/src/keykey_cli.c` and `Tools/smoke-linux.sh` and verified inside `keykey-ubuntu-dev`.
- **Explicit Exclusions:**
  - `EngineRust/` kept untouched per approved scope so the 5 shared upstream Rust findings land in `KeyKeyWin` first.
  - No `git push` performed without explicit Human Architect authorization.

## 2. What Changed

- **`Linux/src/custom_assoc.c` (Modified):** Restricted `is_trim_ws()` to ASCII whitespace only (`' '`, `'\t'`, `'\r'`, `'\n'`); added `is_nbsp_utf8()`, `trim_ws_prefix_len()`, and `trim_ws_suffix_len()` so `\xC2\xA0` NBSP and `\xE3\x80\x80` full-width space are matched strictly as complete UTF-8 sequences across `delim_len`, `tail_sep_len`, `is_en_key_delim_len`, `is_en_cand_sep_len`, `kk_linux_parse_custom_assoc`, and `kk_linux_parse_custom_english`; added `CustomEnTable` with an open-addressed power-of-2 FNV-1a `int *slots` index (load factor `<= 0.5`) storing `0`-based indices into the dense insertion-ordered `CustomEnWord` array, cleaned up via `custom_en_table_free(&table)` on every exit path.
- **`Linux/src/keykey_prefs.c` (Modified):** Updated both `save_custom_assoc_if_dirty()` and `save_custom_english_if_dirty()` to evaluate `write_ok = fwrite(...) == n` and `close_ok = fclose(out) == 0` unconditionally before `rename(tmp, dest)`, unlinking `tmp` and retaining the dirty flag on any write/close/rename failure.
- **`Linux/src/keykey_cli.c` (Modified):** Added a 20,000-distinct-key + trailing `aaaaa\t你\n` duplicate-merge and `0xA0` UTF-8 preservation test inside `--parity-selftest`.
- **`Tools/smoke-linux.sh` (Modified):** Added `我\t你\n` to `--parse-assoc` and `lift\t你\nlift\t你,好\n\xc2\xa0but=但係,不過\xc2\xa0\n` to `--parse-english`.

## 3. Why This Is the Most Elegant Path

- Cures all 3 defects at their canonical owners (`custom_assoc.c` and `keykey_prefs.c`), covering both custom-table parsers (`CustomAssociatedPhrases.txt` and `CustomEnglishTranslation.txt`) without duplicating helpers or adding external dependencies.
- Independently audited and approved by `asga-poet` (`conversationId: cbb19d7f-1b0d-4545-9642-413020285b5f`).

## 4. Verification Performed

- **LF line endings:** `Linux/src/custom_assoc.c`, `Linux/src/keykey_prefs.c`, `Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh` all verified `hasCR=False`.
- **Native build:** `docker compose exec -T ubuntu-dev ./Tools/build-linux.sh` -> exit 0, zero errors and zero new warnings.
- **Smoke & parity suite:** `docker compose exec -T ubuntu-dev ./Tools/smoke-linux.sh` -> exit 0, **`SMOKE OK`** (verifying `我\t你`, `lift\t你` + `lift\t你,好`, UTF-8 NBSP `\xC2\xA0` trimming, 20,000-distinct-key hash-index check, `xvfb-run` `--prefs-sync-selftest`, and all 12 built-in methods).
- **Debian package:** `docker compose exec -T ubuntu-dev ./Packaging/ubuntu/build-deb.sh` -> exit 0, built `dist/keykey_1.0.75_amd64.deb` (`30,468,354` bytes), verified via `dpkg-deb --info`.
- **Enforcement log (`.antigravity/asga-enforcement.log`):** Zero `ERROR` or `BLOCKED` entries in this mission.

## 5. Deferred Items

None (the 5 shared `EngineRust/` CodeRabbit findings are explicitly excluded from `KeyKeyLinux` per Human Architect scope so they land in upstream `KeyKeyWin` first).

## 6. Verdict

VERDICT: APPROVE

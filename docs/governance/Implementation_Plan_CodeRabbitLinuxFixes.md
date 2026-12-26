# Implementation Plan — CodeRabbit Linux Custom Table Fixes

## 1. Verbatim Request & Scope Check

Approved proposal from the CodeRabbit review report:
> Approve fixing the **3 Linux C findings** (`custom_assoc.c` hash index + UTF-8 `0xA0` trimming fix, and `keykey_prefs.c` `fclose` check) with regression tests verified inside `keykey-ubuntu-dev` while keeping `EngineRust/` untouched so the 5 shared Rust findings can land upstream in `KeyKeyWin` first.

Verbatim Human Architect approval:
> go

**Scope size:** Small, targeted bugfix across 4 non-governance files (`Linux/src/custom_assoc.c`, `Linux/src/keykey_prefs.c`, `Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh`).
- `EngineRust/` is explicitly excluded per approved scope so the 5 shared Rust findings land in upstream `KeyKeyWin` first.
- No `git push` is performed until explicitly authorized.

## 2. Objective & Forensic Link

- **Objective:** Eliminate all 3 confirmed Linux C CodeRabbit findings (UTF-8 `0xA0` continuation-byte corruption, $O(N^2)$ English custom-table lookup, and unchecked `fclose` before atomic rename) and guard them with automated regression tests inside `keykey-ubuntu-dev`.
- **Forensic Link:** `docs/governance/Reasoning_Artifact_CodeRabbitLinuxFixes.md`.

## 3. SSOT Map

- **Product Truth:** Approved CodeRabbit review findings on `42b25d8..HEAD` (`Linux/src/custom_assoc.c` & `Linux/src/keykey_prefs.c`) + existing `KeyKey` custom-table contracts (`CustomAssociatedPhrases.txt`, `CustomEnglishTranslation.txt`).
- **Plan:** `docs/governance/Implementation_Plan_CodeRabbitLinuxFixes.md` + `docs/governance/System_Impact_CodeRabbitLinuxFixes.md`.
- **Owners:**
  - `Linux/src/custom_assoc.c` — canonical parser/normalizer for `CustomAssociatedPhrases.txt` and `CustomEnglishTranslation.txt` (UTF-8 whitespace/delimiter handling and FNV-1a key index).
  - `Linux/src/keykey_prefs.c` — canonical atomic disk writer for `CustomAssociatedPhrases.txt` and `CustomEnglishTranslation.txt`.
  - `Linux/src/keykey_cli.c` & `Tools/smoke-linux.sh` — automated parity and CLI regression test suites.
- **Mirrors:** None.
- **Retirement:** None.

## 4. Planned Changes per File

- **Modify** `Linux/src/custom_assoc.c` — restrict `is_trim_ws` to ASCII whitespace only; add `is_nbsp_utf8`, `trim_ws_prefix_len`, `trim_ws_suffix_len` and use them in both `kk_linux_parse_custom_assoc` and `kk_linux_parse_custom_english` (including `delim_len`, `tail_sep_len`, `is_en_key_delim_len`, `is_en_cand_sep_len`); replace linear `find_en_word` scan with an open-addressed power-of-2 FNV-1a hash index storing `0`-based indices into the insertion-ordered `CustomEnWord` array, freeing all allocations cleanly on every exit path.
- **Modify** `Linux/src/keykey_prefs.c` — check both `fwrite(...) == n` and `fclose(out) == 0` (always closing `out`) before `rename(tmp, dest)` in both `save_custom_english_if_dirty` and `save_custom_assoc_if_dirty`; unlink `tmp` and preserve `dest` + dirty flag on failure.
- **Modify** `Tools/smoke-linux.sh` — add `--parse-english` regression tests for `lift\t你\nlift\t你,好\n` (trailing `0xA0` + duplicate key merge) and UTF-8 NBSP `\xC2\xA0` trimming, plus `--parse-assoc` regression test for `我\t你\n`.
- **Modify** `Linux/src/keykey_cli.c` — add a 20,000-distinct-key `kk_linux_parse_custom_english` regression test (including duplicate merge and `你`) inside `--parity-selftest`.

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Justification:** A compact ~45-line open-addressed FNV-1a `int` index table inside `custom_assoc.c` requires zero external libraries, preserves insertion order natively via the dense array, and eliminates the UI-thread $O(N^2)$ stall. Centralizing UTF-8 prefix/suffix trimming cures both parsers in one owner.
- **Risks & Mitigations:**
  - *Hash table rehash/memory leak on error paths:* Mitigated by storing `int` indices (never invalidated by `realloc(table)`) and freeing `slots`, `table`, and `text` through a unified `cleanup`/`fail` path.
  - *NBSP suffix matching false positives:* `\xC2` (`11000010`) and `\xE3` (`11100011`) are UTF-8 lead bytes and can never occur as continuation bytes (`10xxxxxx`), so checking `end[-2] == 0xC2 && end[-1] == 0xA0` and `is_fullwidth_space(end - 3)` cannot mis-match any valid multi-byte character.
- **Rollback:** `git checkout -- Linux/src/custom_assoc.c Linux/src/keykey_prefs.c Linux/src/keykey_cli.c Tools/smoke-linux.sh`.

## 6. Verification Plan

1. `docker compose exec -T ubuntu-dev ./Tools/build-linux.sh` — builds all 5 binaries cleanly with zero errors and zero new warnings.
2. `docker compose exec -T ubuntu-dev ./Tools/smoke-linux.sh` — prints `SMOKE OK`, exercising the new `你` (`0xA0`), `\xC2\xA0` NBSP, duplicate merge, and 20,000-key `--parity-selftest` checks.
3. `docker compose exec -T ubuntu-dev ./Packaging/ubuntu/build-deb.sh` — produces `dist/keykey_1.0.75_amd64.deb` cleanly.
4. Confirm LF endings (`hasCR=False`) on all modified files.
5. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.
6. Local commit followed by CodeRabbit CLI re-check (`--base-commit af44ef6`).

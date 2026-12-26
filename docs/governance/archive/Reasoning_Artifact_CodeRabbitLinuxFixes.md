# Reasoning Artifact — CodeRabbit Linux Custom Table Fixes

**Date:** 2026-12-26
**Repeat-Key:** problem=linux-custom-table-utf8-hash-fclose-defects · method=utf8-sequence-trim-fnv1a-index-and-checked-fclose
**Own-part:** Linux/src/custom_assoc.c and Linux/src/keykey_prefs.c custom-table import/save added in af44ef6 (inheriting pre-existing custom_assoc.c is_trim_ws/fclose patterns) · confirmed as the cause

## 1. The Symptom

CodeRabbit local review on `42b25d8..HEAD` (`af44ef6`) identified three confirmed defects in the Linux C frontend:
1. Valid UTF-8 CJK candidates whose final continuation byte is `0xA0` (for example `你` = `\xE4\xBD\xA0` in `lift<TAB>你`, `lift<TAB>你,好`, or `我<TAB>你`) have their trailing `0xA0` byte stripped during whitespace trimming and are subsequently rejected as invalid UTF-8.
2. Importing or reloading a large valid `CustomEnglishTranslation.txt` (up to the 4 MiB limit / ~100,000 keys) performs an $O(N^2)$ linear scan per line on the GTK Preferences UI thread, stalling the interface.
3. Saving `CustomEnglishTranslation.txt` (and `CustomAssociatedPhrases.txt`) in `Linux/src/keykey_prefs.c` ignores the return value of `fclose(out)` before `rename(tmp, dest)`, risking replacing a valid user table with a truncated file and clearing the dirty flag if flushing fails (for example on a full disk).

## 2. The Root Cause

1. **Byte-level `0xA0` matching in UTF-8 text (`Linux/src/custom_assoc.c:19, 84, 149, 402-403, 481-482`):** `is_trim_ws()` checked `c == 0xA0` (Latin-1 NBSP) as a single byte, and `tail_sep_len()` also matched raw `0xA0`. In UTF-8, U+00A0 NBSP is the 2-byte sequence `\xC2\xA0`, while standalone `0xA0` is a valid continuation byte in multi-byte characters (`你` = `E4 BD A0`, `加` = `E5 8A A0`, etc.). Walking backward byte-by-byte with `is_trim_ws((unsigned char)end[-1])` strips the final byte of any UTF-8 character ending in `0xA0`.
2. **Unindexed linear lookup (`Linux/src/custom_assoc.c:351-353`):** `find_en_word()` scanned `0..*count` with `strcmp` for every parsed line, making total parse time quadratic in unique key count.
3. **Unchecked stream close (`Linux/src/keykey_prefs.c:3476-3481, 3675-3680`):** Both `save_custom_assoc_if_dirty()` and `save_custom_english_if_dirty()` checked `fwrite(...) == n` but discarded `fclose(out)`'s return status before `rename(tmp, dest)`. Buffered writes can succeed in `fwrite` and only surface `ENOSPC`/`EIO` during `fclose`.

## 3. The Evidence

- `Linux/src/custom_assoc.c:19`: `is_trim_ws` contains `|| c == 0xA0`, invoked by line/token trimming at lines `145`, `149`, `245`, `398`, `402`, `477`, `481` and delimiter check at line `75`; `tail_sep_len` at line `84` also checks `|| c == 0xA0`.
- `Linux/src/custom_assoc.c:350-366`: `find_en_word` runs a `for (int i = 0; i < *count; i++)` linear scan over `CustomEnWord` entries.
- `Linux/src/keykey_prefs.c:3476-3481` (`save_custom_assoc_if_dirty`) and `Linux/src/keykey_prefs.c:3675-3680` (`save_custom_english_if_dirty`): `fclose(out);` is called without checking `== 0` before `rename(tmp, dest)`.

## 4. The Resolution

- **UTF-8-safe trimming & separators in `Linux/src/custom_assoc.c`:** Restrict `is_trim_ws()` strictly to ASCII whitespace (`' '`, `'\t'`, `'\r'`, `'\n'`), add `is_nbsp_utf8()` matching exact 2-byte `\xC2\xA0`, and centralize leading/trailing whitespace matching via `trim_ws_prefix_len()` and `trim_ws_suffix_len()` (recognizing ASCII 1-byte, NBSP 2-byte `\xC2\xA0`, and full-width space 3-byte `\xE3\x80\x80`) across both `kk_linux_parse_custom_assoc` and `kk_linux_parse_custom_english`, plus update `delim_len`, `tail_sep_len`, `is_en_key_delim_len`, and `is_en_cand_sep_len`.
- **FNV-1a open-addressed hash index in `Linux/src/custom_assoc.c`:** Maintain a dense insertion-ordered `CustomEnWord` array paired with a power-of-2 open-addressed `int *slots` index table (storing `0`-based indices, load factor `<= 0.5`, freed on every exit path) so `find_en_word()` runs in amortized $O(1)$ while preserving exact insertion order.
- **Checked `fclose` in `Linux/src/keykey_prefs.c`:** Always close `out` and verify `write_ok && close_ok` before `rename(tmp, dest)` in both `save_custom_english_if_dirty` and `save_custom_assoc_if_dirty`; on failure, unlink `tmp`, preserve `dest`, and retain the dirty flag.

## 5. Knowledge Preservation

No `docs/SYSTEM_KNOWLEDGE.md` entry is needed because deterministic regression tests in `Tools/smoke-linux.sh` (verifying `你` trailing `0xA0`, NBSP `\xC2\xA0`, and duplicate merging across both parsers) and `Linux/src/keykey_cli.c` (`--parity-selftest` 20,000-key hash-index check) directly enforce these invariants on every smoke run.

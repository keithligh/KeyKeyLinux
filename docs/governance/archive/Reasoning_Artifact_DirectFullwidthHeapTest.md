# Reasoning Artifact — `to_fullwidth_ascii` Off-by-One Truncation & Explicit `KEYKEY_DATA_DIR` Silent Fallback (`DirectFullwidthHeapTest`)

- **Date:** 2027-01-01
- **Repeat-Key:** `problem=full-width-conversion-drops-final-ascii-char-and-invalid-data-dir-fallback · method=fix-exact-per-byte-room-in-to-fullwidth-ascii-fail-fast-explicit-data-dir-and-export-direct-unit-test`
- **Own-part:** `Linux/src/kk_core.c:803-826` (`to_fullwidth_ascii` + `alloc_fullwidth_ascii`), `Linux/src/kk_core.c:476-491` (`kk_resolve_data_dir`), and `Linux/src/keykey_cli.c:2639-2689` (opaque check #7) · **confirmed as the cause** (verified independently by isolated `asga-forensic` and `asga-sentry`).
- **Materially Different Solution Class & Falsifier:** Previous Attempts #1–#2 (`task-4412`, `task-4421`) iterated inside `Linux/src/keykey_cli.c`'s synthetic `fwlong.cin` test harness without fixing `Linux/src/kk_core.c`. This Attempt #3 shifts directly to the **production owner `Linux/src/kk_core.c`** (`to_fullwidth_ascii` exact per-branch room check + overflow-guarded `kk_linux_alloc_fullwidth_ascii` export + `kk_resolve_data_dir` fail-fast on explicit invalid `KEYKEY_DATA_DIR`) and retires the synthetic `fwlong.cin` harness completely in favor of direct `n = 1` & `n = 1500` unit tests of `kk_linux_alloc_fullwidth_ascii` plus a built-in `BlendedMixed` `www.gov.hk` + Return full-width commit check with explicit `got` vs `expected` diagnostics. **Falsifier:** Zero synthetic `.cin` file creation or `Generic-fwlong-cin` module activation in `keykey_cli.c`, and a direct 1-char pure-ASCII test (`"a"` -> `"ａ"`, 3 bytes) that fails on the old `o + 4 < out_len` code (`""`, 0 bytes) and passes after the `kk_core.c` fix.

---

## 1. The Symptom

1. `keykey-cli --parity-selftest` check #7 (`Linux/src/keykey_cli.c:2639-2689`) failed twice (`task-4412`, `task-4421`) with `"parity-selftest: >1024-byte full-width committed text truncated or failed"` without printing observed vs expected byte lengths.
2. In addition, `asga-sentry` identified that `kk_resolve_data_dir()` (`Linux/src/kk_core.c:476-535`) silently ignores an invalid explicit `KEYKEY_DATA_DIR` / `KEYKEYWIN_DATA_DIR` and falls back to exe-relative/system paths, violating **No Silent Fallback** and preventing the `P0-3` unready-IBus smoke test in `Tools/smoke-linux.sh` from exercising the `!engine->ready` path.

---

## 2. The Root Cause

1. **Exact-Capacity Off-by-One in `to_fullwidth_ascii` (`Linux/src/kk_core.c:803-826`):**
   - `alloc_fullwidth_ascii` allocates the tight worst-case buffer `cap = n * 3 + 1` bytes.
   - `to_fullwidth_ascii` guarded its loop with `o + 4 < out_len`, requiring **5** free bytes (`o <= out_len - 5`) before emitting a 3-byte full-width character + 1 NUL byte.
   - For every pure-ASCII string of length `n >= 1`, on the final character `o = 3 * (n - 1)`, so `o + 4 = 3 * n + 1 == cap == out_len` makes `o + 4 < out_len` **false**, silently dropping the final character (`"a"` -> `""`, `"www.gov.hk"` -> `"ｗｗｗ．ｇｏｖ．ｈ"`, 400 `'x'` -> 399 `'ｘ'` / `1197` bytes instead of `1200`).
2. **Explicit `KEYKEY_DATA_DIR` Silent Fallback (`Linux/src/kk_core.c:476-491`):**
   - `if (env && env[0] && dir_has_lexicon(env))` combined presence check and validity check in one `if`, so an explicitly set `KEYKEY_DATA_DIR` pointing to a missing/corrupt directory fell through into `/proc/self/exe/..`, `/usr/share/keykey`, and `getcwd()`.

---

## 3. The Evidence

- `Linux/src/kk_core.c:806-829` (`o + 4 < out_len` vs `cap = n * 3 + 1`).
- `Linux/src/kk_core.c:476-535` (`if (env && env[0] && dir_has_lexicon(env))` fallthrough).
- `Linux/src/keykey_cli.c:2639-2689` (`fwlong.cin` check #7 omitting observed `strlen`).
- Verified independently by `asga-forensic` (`FORENSIC-RCA: READY`) and `asga-sentry` (`docs/governance/Project_State_Audit.md` `## Audit — 2027-01-01`).

---

## 4. The Resolution

1. In `Linux/src/kk_core.c` (`Linux/include/keykey_linux.h`):
   - Fix `to_fullwidth_ascii`: guard `if (!out || out_len == 0) return;` and check exact per-branch room (`size_t need = (*p >= 0x20 && *p <= 0x7E) ? 3 : 1; if (o + need >= out_len) break;`), then `out[o] = '\0';`.
   - Export `char *kk_linux_alloc_fullwidth_ascii(const char *in)` with overflow guard `if (n > (SIZE_MAX - 1) / 3) return NULL;` and call it from `handle_key_ex_inner` and `flush_shift_toggle_and_clear`.
   - Fix `kk_resolve_data_dir`: when `KEYKEY_DATA_DIR` or `KEYKEYWIN_DATA_DIR` is explicitly non-empty and `!dir_has_lexicon(env)`, return `-1` immediately (no silent fallback) so `kk_linux_session_open` surfaces `runtime_error` honestly.
2. In `Linux/src/keykey_cli.c`:
   - Remove the synthetic `fwlong.cin` block (`lines 2639-2689`) and replace it with:
     - Direct `kk_linux_alloc_fullwidth_ascii` unit checks for `n = 1` (`"a"` -> `"ａ"`, 3 bytes), `n = 1500` (`1499 * 'x' + ' '` -> `4500` UTF-8 bytes, checking first/last sequences), and mixed ASCII + UTF-8 passthrough, printing `got` vs `expected` on any mismatch.
     - Built-in `BlendedMixed` `www.gov.hk` + `0xff0d` (Return) commit under `full_width = 1`, asserting exact `"ｗｗｗ．ｇｏｖ．ｈｋ"` (`30` bytes) with observed-vs-expected diagnostics.

---

## 5. Knowledge Preservation

- Both the exact-capacity UTF-8 expansion guard (`o + need >= out_len`) and explicit `KEYKEY_DATA_DIR` fail-fast behavior are permanently guarded by unmasked regression assertions in `Linux/src/keykey_cli.c` (`--parity-selftest`) and `Tools/smoke-linux.sh` (`KeyKey.Error.Init`).

# System Impact — CodeRabbit Linux Custom Table Fixes

## Surfaces Touched

- **`Linux/src/custom_assoc.c`:** UTF-8-safe whitespace/delimiter handling (`\xC2\xA0` NBSP and `\xE3\x80\x80` full-width space only as complete UTF-8 sequences; no raw `0xA0` byte stripping) across both `kk_linux_parse_custom_assoc` and `kk_linux_parse_custom_english`, plus an FNV-1a open-addressed hash index for `CustomEnWord` lookup.
- **`Linux/src/keykey_prefs.c`:** Checked `fclose(out) == 0` alongside `fwrite(...) == n` before `rename(tmp, dest)` in both `save_custom_english_if_dirty` and `save_custom_assoc_if_dirty`.
- **`Linux/src/keykey_cli.c` & `Tools/smoke-linux.sh`:** Regression coverage for UTF-8 trailing `0xA0` (`你`), UTF-8 NBSP (`\xC2\xA0`), duplicate-key merge, and 20,000-distinct-key parsing throughput.

## Consumers Traced

- `build/keykey-cli` — links `build/custom_assoc.o`; invokes `kk_linux_parse_custom_assoc` (`--parse-assoc`, `--parity-selftest`) and `kk_linux_parse_custom_english` (`--parse-english`, `--parity-selftest`).
- `build/keykey-preferences` — links `build/custom_assoc.o`; invokes both parsers during disk load and GTK file-chooser import, and writes normalized tables atomically via `save_custom_assoc_if_dirty` / `save_custom_english_if_dirty`.
- `EngineRust/` — untouched per approved scope (5 shared upstream Rust CodeRabbit findings remain tracked for upstream `KeyKeyWin`).

## Cascade Risks

- **Insertion-order preservation:** Storing `0`-based indices in the hash table while appending to the dense `CustomEnWord` array keeps normalized output order 100% identical to before.
- **No public header/ABI changes:** Function signatures in `Linux/include/keykey_linux.h` are unchanged.

## Verification Evidence

- **LF line endings:** `Linux/src/custom_assoc.c`, `Linux/src/keykey_prefs.c`, `Linux/src/keykey_cli.c`, `Tools/smoke-linux.sh` all verified `hasCR=False`.
- **Native build:** `docker compose exec -T ubuntu-dev ./Tools/build-linux.sh` exited 0; compiled `custom_assoc.o`, `keykey-cli`, `keykey-preferences`, and all 5 targets cleanly with zero errors and zero new warnings.
- **Smoke & parity suite:** `docker compose exec -T ubuntu-dev ./Tools/smoke-linux.sh` exited 0 (`SMOKE OK`), verifying `我\t你` (`--parse-assoc`), `lift\t你` + `lift\t你,好` + `\xc2\xa0but=但係,不過\xc2\xa0` (`--parse-english`), 20,000-distinct-key hash-index + `你` merge (`--parity-selftest`), `xvfb-run` `--prefs-sync-selftest`, and all 12 built-in methods.
- **Debian package:** `docker compose exec -T ubuntu-dev ./Packaging/ubuntu/build-deb.sh` exited 0, built `dist/keykey_1.0.75_amd64.deb` (`30,468,354` bytes), verified via `dpkg-deb --info`.

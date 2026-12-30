# Root Cause Analysis — CodeRabbit `v1.1.2` Review Polish

**Date:** 2026-12-30
**Repeat-Key:** problem=coderabbit-v112-tooltip-monitor-and-test-isolation · method=bar-monitor-geo-isolated-selftest-and-explicit-shift-chords
**Own-part:** Commit `2bed98c` (`feat(linux): sync KeyKeyWin v1.1.2 Caps Lock [A] badge & opt-in Shift+Space`) · confirmed as the cause of the unfocused Floating Bar tooltip monitor mismatch in `Linux/src/keykey_ui.c` and `--parity-selftest` `--user-dir` persistence leak in `Linux/src/keykey_cli.c`, plus synthetic modifier-only `Shift+Space` chords in `Tools/smoke-linux.sh`.

## 1. The Symptom

CodeRabbit CLI review (`1f0a390..2bed98c`) flagged three localized issues:
1. `Linux/src/keykey_ui.c:616-625`: When unfocused (`!ui->focused`), the Caps Lock click tooltip computes `(x, y)` relative to the Floating Bar `(bx, by)` but clamps against `geo` queried from `(ui->caret_x, ui->caret_y)`. On a multi-monitor setup where the Floating Bar is on Monitor B while the last caret is on Monitor A, the tooltip clamps back onto Monitor A.
2. `Linux/src/keykey_cli.c:156`: `--parity-selftest` asserted default `ToggleFullWidthWithShiftSpace == false` directly on `sess` (which may use an explicit `--user-dir`), and then persisted `ToggleFullWidthWithShiftSpace = true` on line 185 without restoring it, breaking repeated `--user-dir <dir> --parity-selftest` runs.
3. `Tools/smoke-linux.sh:678,700`: `step6b` and `step6b3` sent synthetic `Shift+Space` (`SHIFT_MASK`) without explicit `Shift_L` press/release events, diverging from real keyboard chord sequences.

## 2. The Root Cause

1. `place_near_caret()` initialized `geo` once at function entry from `(ui->caret_x, ui->caret_y)` and did not refresh `geo` via `bar_monitor_geo(ui, bx, by, &geo)` inside the Floating Bar fallback branch.
2. The fresh-default check in `keykey_cli.c` shared the caller's `--user-dir` session instead of an isolated temporary directory, and left `ToggleFullWidthWithShiftSpace = true` written to `com.keykeywin.KeyKey.plist`.
3. `smoke-linux.sh` modeled `Shift+Space` using only a single `Space` key event with `SHIFT_MASK` instead of a full `Shift_L` press -> `Space` -> `Shift_L` release sequence.

## 3. The Evidence

- `Linux/src/keykey_ui.c:611-629` (`geo` queried at `ui->caret_x, ui->caret_y`, then used to clamp `bx, by`).
- `Linux/src/keykey_cli.c:153-188` (default assertion on `sess`, followed by `kk_linux_plist_set_bool(g, "ToggleFullWidthWithShiftSpace", 1)` with no restore).
- `Tools/smoke-linux.sh:678,700` (`ctx.process_key_event(ord(" "), 0, IBus.ModifierType.SHIFT_MASK)` without `Shift_L` press/release).

## 4. The Resolution

1. Forward-declare `bar_monitor_geo()` and call `bar_monitor_geo(ui, bx, by, &geo);` inside the unfocused Floating Bar tooltip branch of `place_near_caret()` in `Linux/src/keykey_ui.c`.
2. Verify default `ToggleFullWidthWithShiftSpace == false` in an isolated temporary `mkdtemp` session in `Linux/src/keykey_cli.c`, explicitly set `false` before the default-off test on `sess`, and reset/restore `ToggleFullWidthWithShiftSpace` cleanly after the opt-in test so repeated `--user-dir` runs pass.
3. Send full `Shift_L` press (`0xffe1, 50, 0`) -> `Space` (`ord(" "), 65, SHIFT_MASK`) -> `Shift_L` release (`0xffe1, 50, SHIFT_MASK | RELEASE_MASK`) sequences in `Tools/smoke-linux.sh` `step6b` and `step6b3`.

## 5. Knowledge Preservation

None needed — these are localized test-isolation and monitor-selection fixes on existing patterns (`bar_monitor_geo` already exists in `Linux/src/keykey_ui.c`).

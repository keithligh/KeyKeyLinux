# Walkthrough Artifact: KeyKeyLinux v1.2.2 Community Fixes (`KeyKeyWin#46`, `KeyKeyLinux#2`, and GTK Preferences Parity)

**Date:** 2027-01-02
**Plan:** [`docs/governance/Implementation_Plan_LinuxCommunityFixesV122.md`](Implementation_Plan_LinuxCommunityFixesV122.md)
**RCA:** [`docs/governance/Reasoning_Artifact_LinuxCommunityFixesV122.md`](Reasoning_Artifact_LinuxCommunityFixesV122.md)
**Impact:** [`docs/governance/System_Impact_LinuxCommunityFixesV122.md`](System_Impact_LinuxCommunityFixesV122.md)
**Independent Auditor:** `asga-poet` (`2eaad2ff-a4c9-4901-8e31-bb60f07554ae`)

## 1. Mission & Scope

- **Verbatim Ask:** Fix `keithligh/KeyKeyWin#46` (`pal.live` highlight sync + candidate Jyutping/annotation legibility) and `keithligh/KeyKeyLinux#2` (consolidate 3 visible GNOME app-grid launchers into 1 visible `KeyKey Preferences` launcher while keeping Setup Wizard and Typing Pad cleanly reachable from Preferences), credit `@elias-thorn`, pre-bump `KeyKeyLinux` to `v1.2.2`, update `Packaging/ReleaseNotes.md`, add regression tests, verify locally, run independent review, and commit locally on `main` (without pushing, tagging, or modifying GitHub issues until approved). Approved via `go` with the two small `KeyKeyWin v1.2.2` GTK Preferences parity guards (`on_prefs_key` Return focus exemption and `GenericDraft.cj_wild_touched` Cangjie wildcard preservation) and `EngineRust/Cargo.{toml,lock}` version sync matching upstream `KeyKeyWin@v1.2.2` (`8e2278d`).
- **Explicit Exclusions:** Zero edits to `EngineRust/src/*.rs`, `DataTables/`, `Tools/BuildDatabase.py`, or `Databases/KeyKeyLexicon.klm`. Zero `git push`, `git tag`, or remote GitHub mutations.

## 2. What Changed

- **`KeyKeyWin#46` (`Linux/include/keykey_ui.h`, `Linux/src/keykey_ui.c`, `Linux/src/ibus_engine.c`, `Linux/src/keykey_pad.c`):**
  - Derived `p.live` by blending `p.hi` into `p.bg` (`0.34` dark / `0.22` light, `alpha 0.92`) for both GNOME system accents and explicit `highlight_color` (preserving Classic purple's tuned `{0.34, 0.22, 0.52, 0.85}` default when `highlight_color` and `background_color` are unset), with L1 `< 0.08` visibility floor and WCAG `>= 4.5:1` attenuation.
  - Added exact WCAG 2.1 `rgba_contrast_ratio` in `contrast_fg_for()` for adaptive `p.hi_fg` (white on dark/mid accents, dark ink on bright/saturated highlights like Yellow, LightGray, White, `#009600`) and guarded `p.pill_fg` custom-text contrast against `p.pill`.
  - Updated inline preedit highlight foreground in `ibus_engine.c` and `keykey_pad.c` to query `kk_ui_palette_rgb(&appearance, "highlight_fg", ...)`.
  - Exported `kk_ui_candidate_annotation_font()` (`0.80x`, clamped `11..26 pt`), unified `layout_candidates()` and `on_cand_draw()` via `format_candidate_annotation_font_desc()` (`"Sans Medium %d"`), added high-contrast `Palette.ann` with custom `bg`/`fg` contrast guard, raised locked `annc.a` to `0.92`, and added unlocked live-row contrast guards.
- **`KeyKeyLinux#2` & `KeyKeyWin v1.2.2` GTK Guards (`Linux/data/*.desktop`, `Linux/src/keykey_prefs.c`, `README.md`, `README.en.md`):**
  - Added `NoDisplay=true` to `Linux/data/keykey-pad.desktop` and `Linux/data/keykey-setup.desktop`; added localized `Keywords*` and `Actions=setup;pad;` (`[Desktop Action setup]` / `[Desktop Action pad]`) to `Linux/data/keykey-preferences.desktop`.
  - Added `spawn_keykey_tool()` (sibling-first + error banner surfacing), footer `設定精靈...` / `Setup Wizard...` (`keykey-setup`), Sandbox-drawer `獨立試打視窗...` / `Typing Pad...` (`keykey-pad`) with `show_no_show_all_pane()` restoration and `rebuild_ui_language()` retranslation, and `refresh_default_color_swatches()` on theme changes.
  - Added `prefs_enter_focus_exempt()` in `on_prefs_key()` so `Enter` activates focused buttons/combos/trees instead of closing Preferences, and `GenericDraft.cj_wild_touched` + `(one[0] != 0 || more[0] != 0)` load check to preserve custom/partial Cangjie wildcards unless toggled or factory-reset.
- **Version `1.2.2`, ReleaseNotes, Metadata & Tests:**
  - Bumped all 5 CI version owners (`keykey_prefs.c`, `Packaging/ubuntu/debian/control`, `Linux/data/keykey.xml.in`, `EngineRust/Cargo.{toml,lock}`, `Packaging/fedora/keykey.spec`), refreshed `Packaging/ReleaseNotes.md` (crediting `@elias-thorn`, zero `—`/prose `--`), `docs/assets/badge-release.svg`, `README.md`, `README.en.md`, `docs/upstream-parity-plan.md`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`, `changes/plan-2027-01-02-keykey-122.json`, `receipts/keykey-1.2.2.{benchmark,assurance}.json`, `CHANGELOG.md`, `RUN_NOTES.md`, and `docs/governance/DEFERRED.md`.
  - Added 6 unmasked `v1.2.2` selftest suites in `run_prefs_sync_selftest()` and `desktop-file-validate` + `NoDisplay`/`Actions`/`KeyKeyWin#46` SSOT assertions in `Tools/smoke-linux.sh`.

## 3. Why This Is the Most Elegant Path

- Every behavior remains owned by its single canonical C module (`keykey_ui.c` for palette/typography, `keykey_prefs.c` for launcher spawning/focus/drafts, `Linux/data/*.desktop` for desktop integration) with zero new source files, zero FFI/KLM/SQLite churn, and 100% consumer alignment across candidate panel, Live Preview, floating bar, IBus inline preedit, and Typing Pad.
- Audited independently by read-only `asga-poet` (`2eaad2ff-a4c9-4901-8e31-bb60f07554ae`) with zero blockers.

## 4. Verification Performed

- **Shared-Core & Punctuation Guards:** `git diff --name-only EngineRust/src/ DataTables/ Tools/BuildDatabase.py Databases/` empty (`CORE_DIFF_EMPTY_OK`); `Packaging/ReleaseNotes.md` zero `—` and zero `--` (`RELEASENOTES_PUNCT_OK`); 5-way CI version lock `1.2.2` verified.
- **Rust Unit Tests:** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` -> `121 passed; 0 failed`.
- **Fedora 41 (`keykey-fedora-dev`, post-CodeRabbit):** `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh` (`keykey-1.2.2-1.x86_64.rpm`, SHA-256 `335da56d2d33345dabe6e4e3793e40499c097a4d23a9638b4348e46a0d40d7da`), `dnf reinstall -y`, `./Tools/smoke-linux.sh` (incl. `desktop-file-validate`) -> `SMOKE OK`.
- **Ubuntu 24.04 (`keykey-ubuntu-dev`, post-CodeRabbit):** `./Tools/build-linux.sh`, `--parity-selftest` (`parity-selftest OK`), `xvfb-run -a --prefs-sync-selftest` (`prefs-sync-selftest OK`), `--updater-selftest` (`updater-selftest OK (host_pkg=deb)`), `./Packaging/ubuntu/build-deb.sh` (`keykey_1.2.2_amd64.deb`, `30206616` bytes, SHA-256 `f4c0083a5e40c09a3ddda2abcdfda36b199db5d9b12f4d837b0cf2714f2074a8`), `dpkg -i`, `./Tools/smoke-linux.sh` -> `SMOKE OK`.
- **Live Desktop GUI (`keykey-ubuntu-gui`, `browser` subagent `beaccec5-a706-43a0-a13c-ec1cdaab851b`, verified against `BROWSER_HOST_FACTS`):** `visited_origins: http://127.0.0.1:6080`, `blocked_origins: none`, screenshot `final_step_51.png`. Confirmed Dark theme swatches + Live Preview sync, footer `設定精靈...`, expanded Sandbox `獨立試打視窗...`, and single visible `KeyKey 偏好設定` menu entry.
- **CodeRabbit CLI (`coderabbit.exe review --agent --uncommitted`):** Completed (`4` findings: 2 already-satisfied questions; 2 minor contrast improvements applied in `keykey_ui.c`, covered by `#009600`/`#888888` test in `keykey_prefs.c`, and re-verified on Fedora 41 + Ubuntu 24.04).
- **Enforcement Log (`.antigravity/asga-enforcement.log`):** Zero `ERROR` or `BLOCKED` entries since the `v1.2.1` commit.

## 5. Deferred Items

- Existing open row in [`docs/governance/DEFERRED.md`](DEFERRED.md) (`Tools/asga-deb-gate.sh` external `ASGA_ROOT` `python3 -m asga check-release` gate) remains open solely because external `ASGA_ROOT` is not bundled in the repository; `1.2.2` hash-bound receipts (`receipts/keykey-1.2.2.{benchmark,assurance}.json`) are refreshed and verified.

## 6. Verdict

VERDICT: APPROVE

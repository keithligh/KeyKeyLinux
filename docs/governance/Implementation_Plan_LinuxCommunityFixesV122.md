# Implementation Plan: KeyKeyLinux v1.2.2 Community Fixes (`KeyKeyWin#46`, `KeyKeyLinux#2`, and GTK Preferences Parity)

## 1. Verbatim Request & Scope Check

> Fix two verified Linux-native community issues in KeyKeyLinux on top of v1.2.1 (9487f56) as a focused v1.2.2 release (zero EngineRust/DataTables/BuildDatabase/KLM changes):
>
> 1. Fix KeyKeyWin#46 (Linux/src/keykey_ui.c) — credit @elias-thorn (Suggested-by / Ref: keithligh/KeyKeyWin#46):
>    - Sync pal.live from the user-selected highlight_color (with appropriate live-preview alpha/contrast) whenever highlight_color is configured, so choosing Blue (or any custom/preset highlight color) no longer renders row 0 light-brown before Up/Down locks candidate selection.
>    - Improve candidate Jyutping/pronunciation annotation legibility: bump candidate_annotation_font from 0.72x to ~0.78-0.82x with stronger weight/contrast (readable on both light and dark themes, horizontal and vertical popups).
> 2. Fix KeyKeyLinux#2 (Linux/data/*.desktop, packaging & Preferences integration) — credit @elias-thorn (Suggested-by / Ref: keithligh/KeyKeyLinux#2):
>    - Consolidate the 3 visible GNOME app-grid launchers (keykey-preferences.desktop, keykey-pad.desktop, keykey-setup.desktop) into 1 visible launcher (KeyKey Preferences), setting NoDisplay=true on keykey-pad.desktop and keykey-setup.desktop while ensuring typing sandbox / setup access stays cleanly reachable from Preferences (matching KeyKeyWin v1.2.1).
> 3. Pre-bump KeyKeyLinux to v1.2.2, update ReleaseNotes (crediting @elias-thorn), add regression tests for pal.live highlight sync, annotation sizing, and .desktop NoDisplay flags, build & test locally, run independent review, and commit locally on main. Do NOT git push or publish a tag/release until I test and approve.

User confirmation: `go` (approving the scoped plan including the two small `KeyKeyWin v1.2.2` GTK Preferences parity guards and syncing `EngineRust/Cargo.{toml,lock}` to `1.2.2` to satisfy the 5-way CI lock and match upstream `KeyKeyWin@v1.2.2` `8e2278d` with zero `EngineRust/src/*.rs`, `DataTables/`, `Tools/BuildDatabase.py`, or `Databases/KeyKeyLexicon.klm` changes).

**Scope Check:** Strictly bounded to `KeyKeyWin#46` (candidate highlight/annotation SSOT including `ibus_engine.c`/`keykey_pad.c` inline preedit `highlight_fg` consumer alignment), `KeyKeyLinux#2` (desktop launcher consolidation + Preferences launchers + README setup steps), the two approved `KeyKeyWin v1.2.2` GTK Preferences guards (`on_prefs_key` Return focus exemption and `GenericDraft.cj_wild_touched`), and the `1.2.2` version/metadata/test updates.

---

## 2. Objective & Forensic Link

- **Forensic RCA:** [`docs/governance/Reasoning_Artifact_LinuxCommunityFixesV122.md`](Reasoning_Artifact_LinuxCommunityFixesV122.md) (`asga-forensic` `0730f45b-532c-47c7-960d-600c59c71b48`).
- **Architect Blueprint:** Verified via isolated `asga-architect` (`97ff048f-ba1c-4b16-9ab3-210f08eb03f7`, `ARCHITECT-BLUEPRINT: READY`).
- **Objective:** Eliminate the achromatic/light-brown live candidate row 0 highlight defect across both default GNOME theme accents and custom highlight colors, make candidate Jyutping/pronunciation annotations crisp and legible across light/dark/classic themes and horizontal/vertical layouts, consolidate the 3 app-grid launchers into 1 clean **KeyKey Preferences** icon with 1-click access to Setup Wizard and Typing Pad, align the two `KeyKeyWin v1.2.2` Preferences guards, and verify everything cleanly as `KeyKeyLinux v1.2.2` on local `main`.

---

## 3. SSOT Map (Five Entries)

- **Product Truth:** [`docs/governance/Reasoning_Artifact_LinuxCommunityFixesV122.md`](Reasoning_Artifact_LinuxCommunityFixesV122.md), [`docs/upstream-parity-plan.md`](../upstream-parity-plan.md), upstream `KeyKeyWin@v1.2.2` (`8e2278d`), `keithligh/KeyKeyWin#46`, `keithligh/KeyKeyLinux#2`.
- **Plan:** [`docs/governance/Implementation_Plan_LinuxCommunityFixesV122.md`](Implementation_Plan_LinuxCommunityFixesV122.md) + [`docs/governance/System_Impact_LinuxCommunityFixesV122.md`](System_Impact_LinuxCommunityFixesV122.md) (`>3` files and exported `keykey_ui.h` contract extension).
- **Owners:**
  - Palette, live highlight blend, luminance-safe `hi_fg`, and candidate annotation typography: `Linux/include/keykey_ui.h`, `Linux/src/keykey_ui.c` (`resolve_palette`, `kk_ui_palette_rgb`, `kk_ui_candidate_annotation_font`, `format_candidate_annotation_font_desc`).
  - Desktop app-grid launchers & right-click quick actions: `Linux/data/keykey-preferences.desktop`, `Linux/data/keykey-pad.desktop`, `Linux/data/keykey-setup.desktop`.
  - In-app Setup Wizard / Typing Pad launchers, Return focus guard, Cangjie wildcard draft guard, and theme-swatch sync: `Linux/src/keykey_prefs.c`.
  - 5-way CI version lock (`.github/workflows/ci-release.yml:74-86`): `Linux/src/keykey_prefs.c` (`KEYKEY_APP_VERSION`), `Packaging/ubuntu/debian/control`, `Linux/data/keykey.xml.in`, `EngineRust/Cargo.toml`, `Packaging/fedora/keykey.spec`.
- **Mirrors:** `EngineRust/Cargo.lock`, `Packaging/ReleaseNotes.md`, `docs/assets/badge-release.svg`, `README.md`, `README.en.md`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`, `changes/plan-2027-01-02-keykey-122.json`, `receipts/keykey-1.2.2.{benchmark,assurance}.json`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `docs/governance/DEFERRED.md`.
- **Retirement:** Retire hardcoded Dark `p.live = {0.26, 0.26, 0.26, 0.90}` and Light `p.live = {0.86, 0.90, 0.98, 0.90}`, hardcoded white `p.hi_fg` on bright highlights, hardcoded `#ffffff`/`0xffffff` preedit highlight foreground in `ibus_engine.c`/`keykey_pad.c`, private `0.72x` `candidate_annotation_font()` + duplicated `"Sans %d"` annotation descriptors, and visible app-grid exposure of `keykey-pad.desktop` and `keykey-setup.desktop`.

---

## 4. Planned Changes per File

- **Modify `Linux/include/keykey_ui.h`:** Export `int kk_ui_candidate_annotation_font(int font);` and document all `kk_ui_palette_rgb` roles (`"highlight"`, `"highlight_fg"`, `"live"`, `"annotation"`, `"background"`, `"text"`).
- **Modify `Linux/src/keykey_ui.c`:**
  - Add `Rgba ann;` to `Palette` and pure WCAG/blend helpers (`rgba_luma`, `srgb_to_linear`, `rgba_rel_lum`, `rgba_contrast_ratio`, `rgba_blend`, `contrast_fg_for` with luminance floor `0.55`).
  - Update `resolve_palette()` to set high-contrast `p.ann` (`Classic {0.90,0.85,0.99}`, `Dark {0.82,0.84,0.88}`, `Light {0.26,0.28,0.34}` + custom `bg`/`fg` contrast guard `>= 4.5:1`), recompute `p.hi_fg = contrast_fg_for(p.hi)`, and derive `p.live` by blending `p.hi` into `p.bg` (`bg_dark ? 0.34 : 0.22`, preserving tuned Classic purple `{0.34, 0.22, 0.52, 0.85}` when `highlight_color` and `background_color` are unset, with visibility floor `< 0.08` L1 nudge and `>= 4.5:1` contrast attenuation).
  - Extend `kk_ui_palette_rgb()` with `"live"`, `"annotation"`, and `"highlight_fg"`.
  - Replace private `candidate_annotation_font()` with exported `kk_ui_candidate_annotation_font()` (`0.80x`, clamped `11..26`) and shared `format_candidate_annotation_font_desc()` (`"Sans Medium %d"`) used by both `layout_candidates()` and `on_cand_draw()`.
  - Update `on_cand_draw()` to paint unlocked annotations with `pal.ann`, locked annotations with `pal.hi_fg` (`a = 0.92`), and guard unlocked live-row `text`/`annc`/`keyc` contrast against blended `live_eff`.
- **Modify `Linux/src/ibus_engine.c`:** Query `kk_ui_palette_rgb(&appearance, "highlight_fg", ...)` for `IBUS_ATTR_TYPE_FOREGROUND` instead of hardcoded `0xffffff`.
- **Modify `Linux/src/keykey_pad.c`:** Query `kk_ui_palette_rgb(&appearance, "highlight_fg", ...)` for preedit `"foreground"` tag instead of hardcoded `"#ffffff"`.
- **Modify `Linux/data/keykey-pad.desktop`:** Add `NoDisplay=true` (keeping localized `Name`/`Comment`/`Exec` intact).
- **Modify `Linux/data/keykey-setup.desktop`:** Add `NoDisplay=true` (keeping localized `Name`/`Comment`/`Exec` intact).
- **Modify `Linux/data/keykey-preferences.desktop`:** Add localized setup/typing `Keywords*` (with trailing `;`) and `Actions=setup;pad;` (`[Desktop Action setup]`, `[Desktop Action pad]`). Keep `Linux/data/keykey-setup-autostart.desktop` untouched.
- **Modify `Linux/src/keykey_prefs.c`:**
  - Bump `KEYKEY_APP_VERSION` to `"1.2.2"`.
  - Add `spawn_keykey_tool(app, prog)` (checking sibling of `/proc/self/exe` before `G_SPAWN_SEARCH_PATH`, surfacing errors via `set_prefs_error()`), footer `設定精靈...` / `Setup Wizard...` (`keykey-setup`), Sandbox-drawer `獨立試打視窗...` / `Typing Pad...` (`keykey-pad`) inside a horizontal `sandbox_row`, `show_no_show_all_pane()` restoration in `restore_live_prefs()`, and retranslation in `rebuild_ui_language()`.
  - Add `on_theme_changed()` and update `on_prefs_system_theme_changed()` so theme-default color swatches refresh in sync with the live preview.
  - Extract `prefs_enter_focus_exempt(app, focus)` and exempt focused `GtkButton`, `GtkComboBox`, and `GtkTreeView` (excluding `app->ok_btn`) from `GDK_KEY_Return`/`GDK_KEY_KP_Enter` -> `on_ok()`.
  - Add `GenericDraft.cj_wild_touched`, set checkbox active on `(one[0] != 0 || more[0] != 0)` in `load_generic_pane()`, set `cj_wild_touched = 1` on explicit toggle (`on_cj_wild_toggled`) and `apply_factory_defaults_in_memory()`, clear in `save_all()`, and guard Cangjie wildcard writes in `write_generic_draft()`.
  - Add unmasked `v1.2.2` regression assertions to `run_prefs_sync_selftest()` covering `pal.live`, `highlight_fg`, `kk_ui_candidate_annotation_font`, `annotation` contrast, `setup_wizard_btn`/`open_pad_btn` + `spawn_keykey_tool` error surfacing, `prefs_enter_focus_exempt` + `on_prefs_key`, and `cj_wild_touched` partial/custom/toggle/reset flows.
- **Modify `EngineRust/Cargo.toml` & `EngineRust/Cargo.lock`:** Bump version `"1.2.1"` -> `"1.2.2"` matching upstream `KeyKeyWin@v1.2.2` verbatim (zero `EngineRust/src/*.rs` edits).
- **Modify `Packaging/ubuntu/debian/control`, `Linux/data/keykey.xml.in`, `Packaging/fedora/keykey.spec`:** Bump version to `1.2.2` and prepend `1.2.2-1` RPM `%changelog`.
- **Modify `Packaging/ReleaseNotes.md`:** Add bilingual `v1.2.2` release notes (zero `—`, zero prose `--`, crediting `@elias-thorn` for `KeyKeyWin#46` and `KeyKeyLinux#2`).
- **Modify `docs/assets/badge-release.svg`, `README.md`, `README.en.md`:** Update `1.2.1` -> `1.2.2` download links/badges and update Step 2 & Step 3 setup text for the single **KeyKey Preferences** app-grid icon + right-click actions + in-app Setup Wizard button.
- **Modify `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `docs/governance/DEFERRED.md`:** Update release metadata, gate target, changelog, parity plan, and deferral note to `1.2.2`.
- **Create `changes/plan-2027-01-02-keykey-122.json`** and **Create `receipts/keykey-1.2.2.{benchmark,assurance}.json`** (hash-bound to the built `dist/keykey_1.2.2_amd64.deb`).
- **Modify `Tools/smoke-linux.sh`:** Add `desktop-file-validate` on all 4 `.desktop` files, `NoDisplay=true` / `Actions=setup;pad;` checks, and `KeyKeyWin#46` SSOT assertions.

---

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Anti-Overengineering:** Zero new source files, zero build-system target churn, zero FFI/KLM/SQLite wire changes, zero new dependencies. Pure helpers live directly inside their existing canonical owners (`keykey_ui.c` and `keykey_prefs.c`).
- **Noise Floors:**
  - `contrast_fg_for`: `rgba_luma(bg) > 0.55` cleanly separates all dark/mid presets (Adwaita Blue `0.479`, Green `0.496`, Orange `0.445`, Red `0.301`, Purple `0.143`) from bright presets (Yellow `#CA8A04` `0.557`, LightGray `0.907`, White `0.989`).
  - `p.live` visibility floor: L1 RGB delta `< 0.08` nudges `p.live` by `0.14` toward opposite polarity so identical highlight/background still shows Row 0.
  - WCAG contrast floor: `>= 4.5:1` for primary candidate/annotation text, `>= 3.5:1` for secondary index key labels.
  - Annotation font scale: `0.80x` clamped `11..26` pt (`14 -> 11`, `16 -> 13`, `20 -> 16`, `24 -> 19`).
- **Risks & Rollback:**
  - `desktop-file-validate` syntax sensitivity -> validated mechanically in `Tools/smoke-linux.sh` on both Fedora 41 and Ubuntu 24.04.
  - Concurrent shared `/workspace/build` clobbering between Docker containers -> always run Fedora 41 first, then Ubuntu 24.04 second.
  - Atomic rollback: all work stays local on `main` (`git reset --hard 9487f565` restores `v1.2.1` cleanly before any push/tag).

---

## 6. Verification Plan

1. **Static & Scope Guards:**
   - Verify `git diff EngineRust/src/ DataTables/ Tools/BuildDatabase.py Databases/` is empty.
   - Verify 5-way CI version lock (`KEYKEY_APP_VERSION == debian/control == keykey.xml.in == EngineRust/Cargo.toml == keykey.spec == 1.2.2`).
   - Verify `Packaging/ReleaseNotes.md` contains zero em-dash `—` and zero prose `--`.
   - `git grep -n '1\.2\.1'` confirms zero stale active references.
2. **Rust Engine Regression:**
   - `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` (`0` failures).
3. **Fedora 41 Build, RPM & Smoke (`keykey-fedora-dev`, run first):**
   - Clean old `dist/*1.2.1*`, run `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh`, `./Tools/smoke-linux.sh` (`SMOKE OK` including `desktop-file-validate`).
4. **Ubuntu 24.04 Build, Selftests, Smoke & `.deb` (`keykey-ubuntu-dev`, run second):**
   - Clean build `./Tools/build-linux.sh`, run `--parity-selftest`, `--prefs-sync-selftest` (including all new `v1.2.2` unmasked branch assertions), `--updater-selftest`, `./Tools/smoke-linux.sh` (`SMOKE OK`), and `./Packaging/ubuntu/build-deb.sh`.
   - Write hash-bound `receipts/keykey-1.2.2.{benchmark,assurance}.json` from built `dist/keykey_1.2.2_amd64.deb`.
5. **Live GUI Visual Proof (`keykey-ubuntu-gui` + `browser` subagent `Model: "flash"`):**
   - Install `dist/keykey_1.2.2_amd64.deb` in `keykey-ubuntu-gui`, inspect Preferences footer (`設定精靈...` + `試打區 ▾` -> `獨立試打視窗...`), Appearance Live Preview, and single visible KeyKey entry in desktop Applications menu, verifying against `BROWSER_HOST_FACTS`.
6. **CodeRabbit Local Review:**
   - Run `C:\Users\keith\AppData\Local\Programs\coderabbit\coderabbit.exe review --agent --uncommitted`, fix any valid findings, and re-run affected builds/tests.
7. **Final Independent Review:**
   - Update `System_Impact_LinuxCommunityFixesV122.md` §4, run Pre-Poet §4/§6 self-check, and perform **Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony**, recording `docs/governance/Walkthrough_Artifact_LinuxCommunityFixesV122.md` ending `VERDICT: APPROVE`, then commit locally on `main` (NO `git push` / `git tag`).

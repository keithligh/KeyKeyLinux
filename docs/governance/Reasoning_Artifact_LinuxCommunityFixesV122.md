# Reasoning Artifact: KeyKeyLinux v1.2.2 Community Fixes (`KeyKeyWin#46`, `KeyKeyLinux#2`, and GTK Preferences Parity)

**Date:** 2027-01-02
**Repeat-Key:** problem=candidate_live_highlight_and_annotation_legibility_plus_duplicate_desktop_launchers · method=derive_pal_live_and_contrast_fg_from_pal_hi_boost_annotation_typography_and_consolidate_desktop_entries
**Own-part:** `Linux/src/keykey_ui.c` (`resolve_palette`, `candidate_annotation_font`, `layout_candidates`, `on_cand_draw`), `Linux/data/{keykey-preferences,keykey-pad,keykey-setup}.desktop`, and `Linux/src/keykey_prefs.c` (`on_prefs_key`, `load_generic_pane`, `write_generic_draft`) · confirmed as the root cause via isolated `asga-forensic` (`0730f45b-532c-47c7-960d-600c59c71b48`)

## 0. Failure-Count & Repeat Gate

- Checked `docs/governance/LEARNINGS.md` (1 entry: upstream `KeyKeyWin` always leads version number; upstream `KeyKeyWin` has published tag `v1.2.2` `8e2278d`, so `1.2.2 <= KeyKeyWin v1.2.2` complies strictly).
- Active unresolved `Reasoning_Artifact_*.md` files on these surfaces: `0` (prior mission artifacts are cleanly archived under `docs/governance/archive/`).

## 1. The Symptom

1. **`KeyKeyWin#46` (`@elias-thorn`, Fedora Workstation GNOME Wayland):**
   - With Preferences -> Appearance -> Highlight Color left on default (showing Blue swatch + Blue row 0 in Live Preview) or explicitly set to Blue/custom color, live candidate Row 0 renders dull greyish/light-brown before Up/Down locks selection.
   - Candidate Cantonese Jyutping annotations (`ShowCantonesePronunciation`) render too small and faint/washed out to read comfortably.
2. **`KeyKeyLinux#2` (`@elias-thorn`, Fedora Workstation GNOME):**
   - Installing `KeyKeyLinux` places 3 identical KeyKey icons in GNOME App Grid (`KeyKey 偏好設定`, `KeyKey 打字練習`, `開始使用 KeyKey`), confusing first-time users.
3. **`KeyKeyWin v1.2.2` GTK Preferences Equivalents:**
   - Pressing `Enter` while focused on a `GtkColorButton` or action button in `keykey-preferences` fires `on_ok()` and closes Preferences instead of activating the focused widget.
   - Saving unrelated Cangjie settings in Tab 2 overwrites custom or partial `MatchOneChar` / `MatchZeroOrMoreChar` values with `"?"` / `"*"`.

## 2. The Root Cause

1. **`pal.live` & `hi_fg` disconnected from `pal.hi` (`Linux/src/keykey_ui.c:495-546`):**
   - `resolve_palette()` hardcodes `p.live = {0.26, 0.26, 0.26, 0.90}` in Dark mode (achromatic grey/brownish tint ignoring GNOME `theme_selected_bg_color` Blue) and `{0.86, 0.90, 0.98, 0.90}` in Light mode.
   - Explicit `a->highlight_color` parsing (`L543-544`) updates only `p.hi` and `p.accent`, never `p.live` or `p.hi_fg` (hardcoded white `{1, 1, 1, 1}` even for bright custom highlights like Yellow/LightGray).
2. **Small, thin, low-contrast annotations (`Linux/src/keykey_ui.c:600-605, 1607, 1693, 1719-1725`):**
   - `candidate_annotation_font()` scales by `0.72` with floor `10 pt` (`10 pt` at default `14 pt` candidate font), both `layout_candidates()` and `on_cand_draw()` hardcode thin `"Sans %d"`, and `on_cand_draw()` paints with muted `pal.secondary` (`0.45` light / `0.65` dark, and `0.78` alpha when locked).
3. **3 visible `.desktop` files & missing in-app setup launcher (`Linux/data/*.desktop`, `Linux/src/keykey_prefs.c`):**
   - All three desktop files (`keykey-preferences.desktop`, `keykey-pad.desktop`, `keykey-setup.desktop`) omit `NoDisplay=true`, while `keykey-preferences` exposes no button to re-launch `keykey-setup` or standalone `keykey-pad`.
4. **Over-broad `Return` interception & unconditional Cangjie wildcard overwrite (`Linux/src/keykey_prefs.c:424-426, 2905-2913, 7499-7506`):**
   - `on_prefs_key()` only exempts `GtkEntry`/`GtkTextView`/`GtkSpinButton` on `GDK_KEY_Return`/`GDK_KEY_KP_Enter`, swallowing `Enter` on focused buttons/combos/tree views.
   - `load_generic_pane()` checks only `more[0] != 0` for `gen_cj_wild`, and `write_generic_draft()` writes literal `"?"`/`"*"` whenever `d->cj_wild` is true, clobbering custom/partial wildcard characters.

## 3. The Evidence

- `Linux/src/keykey_ui.c:495-546`: `p.live` hardcoded per theme; `parse_candidate_color(a->highlight_color, ...)` updates only `p.hi` and `p.accent`.
- `Linux/src/keykey_ui.c:600-605, 1607, 1693, 1717-1725`: `lround(font * 0.72)` (`10..22`), `"Sans %d"`, `pal.secondary`, `annc.a = 0.78`.
- `Linux/data/keykey-pad.desktop` & `Linux/data/keykey-setup.desktop`: missing `NoDisplay=true`; `Linux/data/keykey-setup-autostart.desktop` already sets `NoDisplay=true`.
- `Linux/src/keykey_prefs.c`: zero references to `keykey-setup` or `keykey-pad`; `on_prefs_key` at `L7499-7506`; `write_generic_draft` at `L424-426`.
- Upstream `KeyKeyWin@v1.2.2` (`8e2278d`): `EngineRust/Cargo.{toml,lock}` bumped to `1.2.2` with zero `EngineRust/src/*.rs`, `DataTables/`, `Tools/BuildDatabase.py`, or `KeyKeyLexicon.klm` changes; `.github/workflows/ci-release.yml:74-78` requires all 5 version owners (`keykey_prefs.c`, `debian/control`, `keykey.xml.in`, `EngineRust/Cargo.toml`, `keykey.spec`) to match.

## 4. The Resolution

1. Derive `p.live` by blending `p.hi` into `p.bg` (for both default GNOME theme accent and explicit `highlight_color`) and compute luminance-safe `p.hi_fg` + live contrast guard in `Linux/src/keykey_ui.c`; export `"live"`, `"annotation"`, and `"highlight_fg"` roles in `kk_ui_palette_rgb()` for direct unit testing.
2. Raise `kk_ui_candidate_annotation_font(font)` to `0.80x` (clamped `11..26`), unify layout + drawing on `"Sans Medium %d"` via one shared helper, add high-contrast `pal.ann`, and raise locked `annc.a` to `0.92`.
3. Add `NoDisplay=true` to `Linux/data/keykey-pad.desktop` and `Linux/data/keykey-setup.desktop`, add `Actions=setup;pad;` + localized keywords to `Linux/data/keykey-preferences.desktop`, and expose 1-click **Setup Wizard (`keykey-setup`)** and **Typing Pad (`keykey-pad`)** launchers inside `Linux/src/keykey_prefs.c`.
4. Exempt interactive focused widgets (`GtkButton`, `GtkComboBox`, `GtkTreeView`) from `Return` -> `on_ok()` in `on_prefs_key()`, preserve custom/partial Cangjie wildcards unless explicitly toggled in `write_generic_draft()`, bump all 5 CI version owners (including `EngineRust/Cargo.{toml,lock}` per `KeyKeyWin@v1.2.2`) to `1.2.2`, and verify across Fedora 41, Ubuntu 24.04, live GUI, CodeRabbit, and `asga-poet`.

## 5. Knowledge Preservation

- Upstream version ceiling invariant is already recorded in `docs/governance/LEARNINGS.md` (encoded in `.github/workflows/ci-release.yml`). No duplicate prose needed; new `pal.live` / annotation / `.desktop` `NoDisplay` invariants will be mechanically encoded in `run_prefs_sync_selftest()` and `Tools/smoke-linux.sh`.

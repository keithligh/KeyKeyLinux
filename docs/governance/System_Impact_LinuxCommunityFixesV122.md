# System Impact: KeyKeyLinux v1.2.2 Community Fixes (`KeyKeyWin#46`, `KeyKeyLinux#2`, and GTK Preferences Parity)

**Date:** 2027-01-02
**Plan:** [`docs/governance/Implementation_Plan_LinuxCommunityFixesV122.md`](Implementation_Plan_LinuxCommunityFixesV122.md)
**Forensic RCA:** [`docs/governance/Reasoning_Artifact_LinuxCommunityFixesV122.md`](Reasoning_Artifact_LinuxCommunityFixesV122.md)

## 1. Surfaces Touched

- **Candidate UI & Palette SSOT:** `Linux/include/keykey_ui.h`, `Linux/src/keykey_ui.c`
- **Inline Preedit Highlight Consumers:** `Linux/src/ibus_engine.c`, `Linux/src/keykey_pad.c`
- **Freedesktop App-Grid Launchers:** `Linux/data/keykey-preferences.desktop`, `Linux/data/keykey-pad.desktop`, `Linux/data/keykey-setup.desktop`
- **GTK Preferences Application & Selftests:** `Linux/src/keykey_prefs.c`
- **5-Way CI Version Lock & Release Metadata:** `EngineRust/Cargo.toml`, `EngineRust/Cargo.lock`, `Packaging/ubuntu/debian/control`, `Linux/data/keykey.xml.in`, `Packaging/fedora/keykey.spec`, `Packaging/ReleaseNotes.md`, `docs/assets/badge-release.svg`, `README.md`, `README.en.md`, `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`, `changes/plan-2027-01-02-keykey-122.json`, `receipts/keykey-1.2.2.{benchmark,assurance}.json`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `docs/governance/DEFERRED.md`
- **Smoke & Packaging Verification:** `Tools/smoke-linux.sh`

## 2. Consumers Traced

- **`kk_ui_palette_rgb()` / `kk_ui_highlight_rgb()` / `resolve_palette()`:**
  - `Linux/src/keykey_ui.c` (`on_cand_draw`, `on_bar_draw`, `on_buffer_draw`, `on_bubble_draw`, `on_punct_draw`, `on_symbol_draw`, `kk_draw_appearance_preview`)
  - `Linux/src/ibus_engine.c` (`apply_snapshot` inline preedit highlight bg + fg -> updated to query `"highlight_fg"`)
  - `Linux/src/keykey_pad.c` (`show_preedit` inline preedit highlight bg + fg -> updated to query `"highlight_fg"`)
  - `Linux/src/keykey_prefs.c` (`apply_color_button`, `on_preview_draw`, `on_theme_changed`, `on_prefs_system_theme_changed`, `run_prefs_sync_selftest`)
- **`.desktop` entries:**
  - `Packaging/ubuntu/build-deb.sh` (installs all 4 `.desktop` files -> preserved)
  - `Packaging/fedora/keykey.spec` (installs and lists all 4 `.desktop` files -> preserved)
  - `Packaging/ubuntu/uninstall.sh` (removes all 3 `/share/applications/keykey-*.desktop` -> preserved)
  - `Tools/smoke-linux.sh` (verifies `Name[zh_CN]` + extended with `desktop-file-validate`, `NoDisplay=true`, and `Actions=setup;pad;`)
- **Shared Core Boundary (Untouched):**
  - `EngineRust/src/*.rs`, `DataTables/`, `Tools/BuildDatabase.py`, `Databases/KeyKeyLexicon.klm` -> strictly unmodified.

## 3. Cascade Risks

- **Bright Custom Highlight Readability:** Switching `p.hi_fg` to dark text on high-luma highlights (`rgba_luma(p.hi) > 0.55`) affects candidate locked rows, floating bar pills, Appearance Live Preview, and inline preedit in `ibus_engine.c` & `keykey_pad.c`. Mitigated by routing all consumers through `kk_ui_palette_rgb(..., "highlight_fg", ...)` and verifying preset luma values in `run_prefs_sync_selftest()`.
- **GTK `no_show_all` Sandbox Drawer:** Adding `open_pad_btn` inside `app->sandbox_drawer` could stay hidden if `gtk_widget_show_all()` were used directly on a `no_show_all` widget. Mitigated by packing `sandbox_row` without `no_show_all` and calling `show_no_show_all_pane(app->sandbox_drawer)` on toggle and in `restore_live_prefs()`.
- **Freedesktop `.desktop` Validation:** Invalid `Actions=` or missing trailing `;` in localized `Keywords[...]` breaks GNOME launcher parsing or `desktop-file-validate`. Mitigated by validating all 4 `.desktop` files with `desktop-file-validate` in `Tools/smoke-linux.sh`.
- **Upstream Version Ceiling:** Bumping to `1.2.2` requires upstream `KeyKeyWin` tag `v1.2.2` to exist and all 5 CI version files to match identically. Already verified upstream `KeyKeyWin@v1.2.2` (`8e2278d`) is published.

## 4. Verification Evidence

- **Scope & Shared-Core Guard:** `git diff --name-only EngineRust/src/ DataTables/ Tools/BuildDatabase.py Databases/` -> empty (`CORE_DIFF_EMPTY_OK`).
- **5-Way CI Version Lock:** `prefs=1.2.2 ctrl=1.2.2 ibus=1.2.2 cargo=1.2.2 spec=1.2.2` (`<= KeyKeyWin v1.2.2`).
- **ReleaseNotes Punctuation Check:** Zero em-dash (`—`) and zero prose `--` (`RELEASENOTES_PUNCT_OK`).
- **Rust Unit Tests:** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` -> `121 passed; 0 failed`.
- **Fedora 41 (`keykey-fedora-dev`, post-CodeRabbit final rebuild):** `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh` (`keykey-1.2.2-1.x86_64.rpm`, SHA-256 `335da56d2d33345dabe6e4e3793e40499c097a4d23a9638b4348e46a0d40d7da`), `dnf reinstall -y ./dist/keykey-1.2.2-1.x86_64.rpm`, `./Tools/smoke-linux.sh` (including `desktop-file-validate` on all 4 `.desktop` files) -> `SMOKE OK`.
- **Ubuntu 24.04 (`keykey-ubuntu-dev`, post-CodeRabbit final rebuild):** `./Tools/build-linux.sh`, `./build/keykey-cli --parity-selftest` -> `parity-selftest OK`, `xvfb-run -a ./build/keykey-preferences --prefs-sync-selftest` (including all 6 `v1.2.2` unmasked suites + saturated green `#009600`/`#888888` contrast case) -> `prefs-sync-selftest OK`, `./build/keykey-preferences --updater-selftest` -> `updater-selftest OK (host_pkg=deb)`, `./Packaging/ubuntu/build-deb.sh` (`keykey_1.2.2_amd64.deb`, `30206616` bytes, SHA-256 `f4c0083a5e40c09a3ddda2abcdfda36b199db5d9b12f4d837b0cf2714f2074a8`), `dpkg -i ./dist/keykey_1.2.2_amd64.deb`, `./Tools/smoke-linux.sh` -> `SMOKE OK`.
- **Live Desktop GUI Visual Verification (`keykey-ubuntu-gui` via `browser` subagent `beaccec5-a706-43a0-a13c-ec1cdaab851b`, verified against `BROWSER_HOST_FACTS`):** Visited `http://127.0.0.1:6080` (`blocked_origins: none`, screenshot `final_step_51.png`). Confirmed Dark theme swatches (`Blue`/`Dark`/`White`) + Live Preview sync, footer `設定精靈...` button beside `試打區 ▾`, expanded Sandbox drawer showing `獨立試打視窗...` beside the input field, and single visible `KeyKey 偏好設定` launcher in XFCE Applications menu (zero duplicate `KeyKey 打字練習` or `開始使用 KeyKey` entries).
- **CodeRabbit CLI Review (`coderabbit.exe review --agent --uncommitted`):** Completed (`4` findings: 2 questions already satisfied by `EngineRust/Cargo.lock` and `changes/plan-2027-01-02-keykey-122.json`; 2 minor contrast fixes in `Linux/src/keykey_ui.c` — exact WCAG `rgba_contrast_ratio` in `contrast_fg_for()` and `p.pill_fg` contrast guard — applied with regression test in `Linux/src/keykey_prefs.c` and re-verified on both Fedora 41 and Ubuntu 24.04).
- **Receipts:** `receipts/keykey-1.2.2.benchmark.json` and `receipts/keykey-1.2.2.assurance.json` hash-bound to final `keykey_1.2.2_amd64.deb`.

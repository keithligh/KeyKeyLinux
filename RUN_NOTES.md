# Engineering Run Notes

## KKU-2027-01-02-V122 — Fix `KeyKeyWin#46` live highlight & annotation legibility, `KeyKeyLinux#2` single app-grid launcher, and `KeyKeyWin v1.2.2` GTK Preferences guards

- **Hypothesis:** Deriving `pal.live` by blending `pal.hi` into `pal.bg` (with luminance-safe `highlight_fg` queried across candidate popup, live preview, `ibus_engine.c`, and `keykey_pad.c`), upgrading candidate annotation typography to `0.80x` (`11..26 pt`) `Sans Medium` + dedicated high-contrast `pal.ann` + locked `0.92` opacity, consolidating GNOME app-grid launchers to 1 visible `keykey-preferences.desktop` (`NoDisplay=true` on `keykey-pad`/`keykey-setup`, Freedesktop `Actions=setup;pad;`, and in-app `Setup Wizard...`/`Typing Pad...` launchers), and adding `on_prefs_key` Return focus exemption + `GenericDraft.cj_wild_touched` wildcard preservation resolves `keithligh/KeyKeyWin#46` and `keithligh/KeyKeyLinux#2` (credited to `@elias-thorn`) with zero shared-core `.rs`, `.cin`, or `.klm` drift.
- **Smoke:** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` (`121` passed, `0` failed), `./Tools/build-linux.sh`, `./Packaging/fedora/build-rpm.sh`, `./Packaging/ubuntu/build-deb.sh`, `--parity-selftest`, `--prefs-sync-selftest` (including `v1.2.2` live highlight, `highlight_fg`, annotation font/contrast, sandbox launcher, Return focus, and Cangjie wildcard assertions), `--updater-selftest`, `desktop-file-validate`, live desktop GUI verification, and `./Tools/smoke-linux.sh` (`SMOKE OK` on both Fedora 41 and Ubuntu 24.04).
- **Assurance receipt:** Hash-bound `receipts/keykey-1.2.2.{benchmark,assurance}.json` (`advisory_only: true`, `await_human_release_approval`).
- **Decision:** Staged locally on `main`; awaiting local user testing and explicit human approval before tagging or pushing.

## KKU-2027-01-02-V121 — Sync KeyKeyWin v1.2.1 (`ed8f796`), recooked `v1.2.0` spoken Cantonese & 18,281-word `@E:` lexicon, Cantonese-first defaults & 8-tab Don Norman GTK 3 Preferences

- **Hypothesis:** Syncing `KeyKeyWin@v1.2.1` (`ed8f796`, covering `v1.1.5` + `v1.2.0` 2027 New Year Release + `v1.2.1`) shared `EngineRust/` (preserving Linux shims and keeping `DataTables/Relaxhk.cin` and `DataTables/NewYale.cin` untouched), `Tools/BuildDatabase.py`, and `THIRD_PARTY_NOTICES.md`, recooking `Databases/KeyKeyLexicon.klm` (20,296 spoken HK Cantonese sentence bigrams + 18,281 `@E:` English-to-HK entries), aligning canonical 12-item built-in IM order (`#1 SmartCantonese -> #2 BlendedMixed -> #3 Generic-NewYale-cin` default-suppressed `-> #4 Generic-Relaxhk-cin`), Cantonese-first `Space = NextPage` default across `SmartCantonese`/`BlendedMixed`/`HanyuPinyin`, and 3 `SmartCantonese` helpers default ON (`seed_missing_only`), and consolidating GTK 3 Preferences into an 8-tab user-centered layout achieves 100% `KeyKeyWin v1.2.1` parity with zero C FFI/KLM/SQLite schema changes.
- **Smoke:** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` (`121` passed, `0` failed), `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `./Packaging/fedora/build-rpm.sh`, dual-distro install (`dpkg -i` on Ubuntu 24.04 + `dnf upgrade`/`reinstall` on Fedora 41), `--parity-selftest`, `--prefs-sync-selftest`, `--updater-selftest`, live desktop GUI verification, and `./Tools/smoke-linux.sh` (`SMOKE OK` on both Ubuntu 24.04 and Fedora 41).
- **Assurance receipt:** Hash-bound `receipts/keykey-1.2.1.{benchmark,assurance}.json` (`advisory_only: true`, `await_human_release_approval`).
- **Decision:** Staged locally on `main`; awaiting local user testing and explicit human approval before tagging or pushing.

## KKU-2026-12-31-V114 — Sync KeyKeyWin v1.1.4 (`6cf2f3b`), `ShowCantonesePronunciation` inline Jyutping + tones & `AssociatedPhraseSpacePages` Spacebar paging

- **Hypothesis:** Syncing `KeyKeyWin@v1.1.4` (`6cf2f3b`) shared core (`EngineRust/src/{cantonese.rs,engine.rs,klm.rs,bin/cooker.rs}`, `EngineRust/Cargo.{toml,lock}`, `Tools/BuildDatabase.py`, preserving Linux shims), widening candidate annotation buffers to `KK_CAND_ANN_MAX` (`160`) in `Linux/src/keykey_ui.c`, wiring both opt-in GTK 3 Preferences toggles (`ShowCantonesePronunciation` under SmartCantonese and two-way mirrored `AssociatedPhraseSpacePages` under General + Cangjie/Quick with non-destructive master `assoc` sensitivity gating and `LivePrefs` preservation), and bumping all `KeyKeyLinux` version owners and bilingual `Packaging/ReleaseNotes.md` to `1.1.4` achieves 100% `KeyKeyWin v1.1.4` parity with zero FFI/KLM/SQLite schema changes.
- **Smoke:** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` (`118` passed, `0` failed), `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `./Packaging/fedora/build-rpm.sh`, dual-distro install (`dpkg -i` on Ubuntu 24.04 + `dnf upgrade`/`reinstall` on Fedora 41), `--parity-selftest` (`v1.1.4` Jyutping + `AssociatedPhraseSpacePages` checks), `--prefs-sync-selftest` (non-destructive gating, two-way mirror, `LivePrefs`, horizontal/vertical annotation formatter), live `ibus-daemon` `ProcessKeyEvent` multi-page vs single-page `Space` checks, live desktop GUI screenshot verification, and `./Tools/smoke-linux.sh` (`SMOKE OK` on both Ubuntu 24.04 and Fedora 41).
- **Assurance receipt:** Hash-bound `receipts/keykey-1.1.4.{benchmark,assurance}.json` (`advisory_only: true`, `await_human_release_approval`).
- **Decision:** Staged locally on `main`; awaiting local user testing and explicit human approval before tagging or pushing.

## KKU-2026-12-30-V113 — Sync KeyKeyWin v1.1.3 (`d83420c` / `2e30c18`), `BlendedMixed` Layer 3.5 Cangjie prefix tail, Issue #41 Caps Lock startup lock & Issue #1 Linux Auto Dark Mode

- **Hypothesis:** Syncing `KeyKeyWin@v1.1.3` (`d83420c` / `2e30c18`) shared core (`EngineRust/src/{engine.rs,klm.rs,bin/cooker.rs}`, `EngineRust/Cargo.{toml,lock}`, `Tools/BuildDatabase.py`), implementing Issue #41 GTK 3 Preferences non-destructive `InitialInputMode` disable + localized explanation hint under `EnablesCapsLockAsAlphanumericModeToggle` along with startup/UI hardware Caps Lock sync, fixing Issue #1 Linux `Auto` Dark Mode on Fedora/GNOME 42+ via `GIO` XDG Desktop Portal (`org.freedesktop.appearance` `color-scheme`) & GNOME `GSettings` live monitoring, and shipping bilingual `Packaging/ReleaseNotes.md` wired into `.github/workflows/ci-release.yml` aligns `KeyKeyLinux` with `KeyKeyWin v1.1.3` with zero FFI/plist/KLM schema changes.
- **Smoke:** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` (`115` passed, including `test_v113_blended_mixed_post_exact_cangjie_prefix_tail`), `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `./Packaging/fedora/build-rpm.sh`, dual-distro install (`dpkg -i` on Ubuntu 24.04 + `dnf upgrade`/`reinstall` on Fedora 41), `--parity-selftest`, `--prefs-sync-selftest` (Issue #41 + Issue #1 non-latching dark/light checks), live D-Bus Portal `--theme-portal-selftest` (`ReadOne`/`Read` + `SettingChanged` Dark -> Light -> Dark), live XFCE dark-mode desktop GUI verification, and `./Tools/smoke-linux.sh` (`SMOKE OK` on both Ubuntu 24.04 and Fedora 41).
- **Assurance receipt:** Hash-bound `receipts/keykey-1.1.3.{benchmark,assurance}.json` (`advisory_only: true`, `await_human_release_approval`).
- **Decision:** Staged locally on `main`; awaiting local user testing and explicit human approval before tagging or pushing.

## KKU-2026-12-30-V112 — Sync KeyKeyWin v1.1.2 (`6dfd8ce`), neutral `[ A ]` Caps Lock indicator, `Caps Lock + Shift` 2x2 guard & opt-in `Shift + Space`

- **Hypothesis:** Syncing `KeyKeyWin@v1.1.2` (`6dfd8ce`) `EngineRust/` (`ToggleFullWidthWithShiftSpace` default `false` + trailing `encode_appearance` byte) and `Tools/BuildDatabase.py`, implementing native Linux IBus / GTK 3 / Preferences parity (neutral `[ A ]` Floating Bar & GNOME Top-Bar indicator with localized `"Caps Lock"` tooltip and click recovery, `Caps Lock + Shift` 2x2 guard, opt-in `ToggleFullWidthWithShiftSpace` checkbox + dynamic `(Shift+Space)` menu labels + combined L/R `Shift` rollover guard, and `[半/全]` Quick Start copy), and bumping version metadata to `1.1.2` eliminates all three mode-switching traps while staying aligned with upstream `KeyKeyWin v1.1.2`.
- **Smoke:** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` (`114` passed, including `test_v112_toggle_full_width_with_shift_space_default_and_reload`), `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `./Packaging/fedora/build-rpm.sh`, dual-distro install (`dpkg -i` on Ubuntu 24.04 + `dnf upgrade` on Fedora 41), `--parity-selftest` & `--prefs-sync-selftest` `v1.1.2` assertions, and `./Tools/smoke-linux.sh` (`SMOKE OK` on both Ubuntu 24.04 and Fedora 41).
- **Assurance receipt:** Hash-bound `receipts/keykey-1.1.2.{benchmark,assurance}.json` (`advisory_only: true`, `await_human_release_approval`).
- **Decision:** Staged locally on `main`; awaiting local user testing and explicit human approval before tagging or pushing.

## KKU-2026-12-29-V111 — Sync KeyKeyWin v1.1.1 (`970009f`), IBus/atomic hardening, GLib NFC & Fedora Workstation `.rpm`

- **Hypothesis:** Syncing `KeyKeyWin@v1.1.1` (`970009f`) `EngineRust/`, hardening Linux IBus password-purpose/reload-deferral/caret/atomic writes, replacing the version-pinned `libicu` NFC helper with ABI-stable GLib `g_utf8_normalize` (`libglib-2.0.so.0`), adding native Fedora Workstation (GNOME + IBus) `.rpm` packaging (`Packaging/fedora/{keykey.spec,build-rpm.sh}`) + runtime `/etc/os-release` `.deb`/`.rpm` updater detection, and enforcing the upstream `KeyKeyWin` version-ceiling guard in `.github/workflows/ci-release.yml` delivers Ubuntu `.deb` (Tier-1) and Fedora Workstation `.rpm` under upstream-aligned `1.1.1`.
- **Smoke:** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline` (`113` tests including `test_linux_glib_nfc_normalization_and_interior_nul`), `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `./Packaging/fedora/build-rpm.sh`, dual-distro install (`dpkg -i` on Ubuntu 24.04 + `dnf reinstall` on Fedora 41), live `/etc/os-release` `--updater-selftest` (`host_pkg=deb` / `host_pkg=rpm`), zero `libicu` linkage across all 5 binaries, and `./Tools/smoke-linux.sh` (`SMOKE OK` on both Ubuntu 24.04 and Fedora 41).
- **Assurance receipt:** Hash-bound `receipts/keykey-1.1.1.{benchmark,assurance}.json` (`advisory_only: true`, `await_human_release_approval`).
- **Decision:** Aligned strictly to upstream `KeyKeyWin v1.1.1` and refreshed `v1.1.1` release assets (`.deb` + `.rpm`).

## KKU-2026-12-28-V110 — Unified v1.1.0 milestone: Ubuntu GNOME Top-Bar / IBus Property Menu & unified ReverseLookup SSOT

- **Hypothesis:** Wiring a cached `IBusPropList` + `ibus_engine_update_property` diff-updater + `engine_class->property_activate` handler in `Linux/src/ibus_engine.c` (matching GNOME Shell 46's one-shot `register-properties` + `update-property` lifecycle, radio deselection guard, zero `.cin` rescan on toggles, and `ShouldShowFloatingBar` recovery), extracting one shared `kk_linux_list_reverse_lookups` SSOT in `Linux/src/kk_core.c` consumed by `keykey_prefs.c`, `keykey_ui.c`, and `ibus_engine.c`, and aligning the package version to unified cross-platform milestone `1.1.0` closes both native Linux menu/UI parity gaps and synchronizes `KeyKeyLinux` with `KeyKeyWin 1.1.0` and `KeyKeyMac 1.1.0`.
- **Smoke:** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline`, `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `.deb` install (`Version: 1.1.0`), and `./Tools/smoke-linux.sh` (including `--parity-selftest` `kk_linux_list_reverse_lookups` canonical 11 + custom `.cin` checks and live headless `weston --xwayland` + `ibus-daemon` GNOME Shell 46 one-shot `register-properties` + `update-property` e2e covering Floating Bar restore, `ReverseLookup-Cantonese-Jyutping` selection, `Shift+Space` -> `KeyKey.Mode.FullWidth` roundtrip, and `Generic-cj5-hk-cin` sub-IM switch).
- **Assurance receipt:** Hash-bound `receipts/keykey-1.1.0.{benchmark,assurance}.json` (`advisory_only: true`, `await_human_release_approval`).
- **Decision:** Staged locally on `main`; awaiting local user testing and explicit human release approval before tagging or pushing.

## KKU-2026-12-26-V1077 — KeyKeyWin v1.0.38 BlendedMixed dual-code & Linux frontend parity

- **Hypothesis:** Syncing upstream `KeyKeyWin` `v1.0.38` (`EngineRust/src/{engine.rs, ffi.rs, klm.rs, bin/cooker.rs}`, `Tools/BuildDatabase.py`), reconciling `include/keykey_engine_ffi.h` (`kk_session_note_passthrough_key`), wiring pass-through digit-context resets across `kk_core.c`/`ibus_engine.c`/`keykey_pad.c`, upgrading horizontal compact candidate annotations (`+<rad>·倉`, `譯·粵`) in `keykey_ui.c`, and updating `BlendedMixed` dual-code CJ3+CJ5 labels in `keykey_prefs.c` brings Ubuntu to 100% `v1.0.38` parity while staging `1.0.77` locally for testing.
- **Smoke:** `cargo test --manifest-path EngineRust/Cargo.toml --lib --offline`, `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `.deb` install (`Version: 1.0.77`), and `./Tools/smoke-linux.sh` (including new `v1.0.38` `BlendedMixed` `igp`/`iogp`, `dlwv`/`dllv`, `grmb` `(+金)`, `tklau315@gmail.com`, `www.gov.hk`, `12:30`/`3.14`, `3 . -> 。`, `zero`, `--parity-selftest` shifted `:` + focus-out reset, `--prefs-sync-selftest` `+金·倉`/`譯·粵` formatter checks, and headless `weston` + `ibus-daemon` e2e).
- **Assurance receipt:** Hash-bound `receipts/keykey-1.0.77.{benchmark,assurance}.json` (`advisory_only: true`, `await_human_release_approval`).
- **Decision:** Staged locally on `main`; awaiting local user testing and explicit human release approval before tagging or pushing.

## KKU-2026-12-26-V1076 — KeyKeyWin v1.0.37 EngineRust parity & public storefront polish

- **Hypothesis:** Syncing upstream `KeyKeyWin` `v1.0.37` shared `EngineRust/` fixes (Generic `.cin` English translation gating, Quick Backspace recovery, 5-Stroke non-stroke `'o'` English translation vs pure-stroke wildcard, SQLite dead-write skip and external stamp guard) and `Tools/BuildDatabase.py`, polishing `README.md`/`README.en.md` and GitHub repo metadata, and shipping `1.0.76` keeps Ubuntu at 100% engine parity with `KeyKeyWin` while exercising the `1.0.75 -> 1.0.76` live release & updater path.
- **Smoke:** `cargo test --offline`, `./Tools/build-linux.sh`, `./Packaging/ubuntu/build-deb.sh`, `.deb` install (`Version: 1.0.76`), and `./Tools/smoke-linux.sh` (including new `v1.0.37` 5-Stroke `go`/`hpo` and Quick 3 `but` `EnableEnglishTranslation` checks plus live headless `weston` + `ibus-daemon` e2e).
- **Assurance receipt:** Hash-bound `receipts/keykey-1.0.76.{benchmark,assurance}.json` (`advisory_only: true`).
- **Decision:** Explicitly approved by Human Architect (`go`) for public GitHub Release `v1.0.76`.

## KKU-2026-12-25-LINUX — Native Linux last-mile closeout

- **Hypothesis:** KeyKey for Ubuntu is finished as a native Linux IME when Preferences cannot overwrite a live input-method change, every built-in method still commits, CLI and GUI tools answer `--help` on stdout without opening a window, Preferences CSS loads on GTK 3, and the product copy describes the Ubuntu IME directly.
- **Smoke:** `mgoi` + Space committed `唔該`; Cangjie 3, Quick 3, Quick 5, 5-Stroke, Hanyu Pinyin, Smart Phonetic, and Traditional Phonetic committed; Hanyu Pinyin `dao` + Tab + Space committed `刀`; `--dump-ux` reported `ssot=KeyKey`; `--prefs-sync-selftest` reloaded a live input-method change and kept that method on Apply; `--parity-selftest` cycled with Ctrl+\ while composing and committed Ctrl+9 `3`; `keykey-cli`, Preferences, setup, pad, and the IBus engine printed `--help`.
- **Decision:** Still awaiting explicit human release approval.

## KKU-2026-12-25-CINLANG — Custom .cin names follow Preferences language

- **Hypothesis:** Preferences matches KeyKeyMac only when custom `.cin` names follow CinHelper as soon as the UI language changes, and hyphenated table filenames still remove and seed correctly.
- **Smoke:** `mgoi` + Space committed `唔該`; `--dump-ux` reported `ssot=KeyKeyMac`; English Preferences showed `Demo` and `MyCustomEN` before Apply; Simplified Chinese showed `示范` and `简体显示`; hyphenated `custom-juFE.cin` removed cleanly.
- **Decision:** Still awaiting explicit human release approval.

## KKU-2026-12-25-UX — About GitHub link alignment

- **Hypothesis:** The About tab matches KeyKeyMac only when the GitHub releases link sits as a leading caption link under the author row.
- **Smoke:** `mgoi` + Space committed `唔該`; Preferences `--dump-ux` reported `ssot=KeyKeyMac`; the rebuilt About tab left-aligned the GitHub link; the Appearance sandbox committed `唔該` and showed `漢語拼音反查 唔該: wú · gāi`.
- **Decision:** Still awaiting explicit human release approval.

## KKU-2026-12-24-V1075 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Preferences Pinyin add kept `拼調:tiao2,yin1,ci2`, and a toned update stored `拼調:diao4,yin1,ci2`.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1074 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Hanyu Pinyin `dao` + Tab cycled to `刀` even when IBus sent hardware Tab/Return/Esc keycodes.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1073 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Preferences listed `好打注音`; the Appearance sandbox committed `唔該` through KeyKey.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1072 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; gear-menu Hanyu Pinyin reverse lookup showed `xiāng · gǎng` after `香港`; the phrase-edit placeholder included `拼:`.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1071 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Hanyu Pinyin `wo` + Space committed `我`; `lv` showed `綠`; Preferences listed `漢語拼音` after `五筆畫`.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1070 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; RelaxHK `ngo` showed `我`; 5-Stroke `h` rendered HKSCS Plane-2 candidates after the package required `fonts-hanazono`.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1069 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; IBus descriptions translated to Simplified Chinese; Mousepad showed inline `唔該` preedit; floating buffer, Cangjie reverse lookup, and the `全形` / `半形` toast matched KeyKeyMac.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1068 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Cangjie generation and Appearance orientation used joined segmented controls matching KeyKeyMac; the typing pad showed `唔該` candidates, the symbol table, the punctuation keyboard, and the gear menu.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1067 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; desktop launchers now include `zh_CN` names; the Preferences sandbox committed `唔該` while KeyKey was the active input source; English Preferences listed Mac CinHelper names such as `Smart Cantonese` and `NewYale Cantonese (新耶魯)`.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1066 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Preferences Generic listed custom tables in KeyKeyMac filename order (`alpha.cin` before `Zebra.cin`); the Generic left pane used the Mac 220 px width; the Phrases reading-mode combo used the Mac 240 px width.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1065 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; IBus disable now deactivates the session and flushes learned phrases the way KeyKeyMac `deactivateServer` does; Cangjie reverse lookup showed `倉頡三代反查 唔: 口一一口`.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1064 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Ctrl+Alt+S dismissed associated phrases and switched to simplified; Preferences language change kept module checkboxes, enabled Apply, and saved on OK; the Preferences sandbox committed `唔該` while KeyKey was the active input source.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1063 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Escape left the symbol table open; a Mousepad click dismissed the reverse-lookup tooltip; phrase-edit and exclusions sheets showed the Mac headlines; the Preferences sandbox committed `唔該` while KeyKey was the active input source.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1062 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Shift+Space while composing kept the candidate snapshot; Escape closed the symbol table; the Preferences sandbox composed and committed `唔該` while KeyKey was the active input source.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1061 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; a 40-key Smart Cantonese page drew all 40 candidates, and the Preferences sandbox committed `mgoi` as `唔該`.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1060 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Preferences tab chips stayed 74×46, Cangjie wildcard followed `MatchZeroOrMoreChar`, custom tables showed a muted `自訂` badge, and phrase readings used secondary color.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1059 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; 40 custom `.cin` tables all appeared in the input-method list, matching KeyKeyMac unlimited user tables.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1058 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Preferences loaded a 4097-head custom associated-phrase table, matching KeyKeyMac.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1057 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Snippets showed the full hiragana list and a 71-item custom category, the custom name survived Apply and reload, and Appearance Apply wrote `#10B981` back into the hex field.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1056 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; phrase-edit Return saved the reading, About notices loaded `LICENSE.txt`, Theme Default restored the fallback color swatch, and a failed save used the locale error text.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1055 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Preferences showed the Mac footer divider and a font-scaled live preview, About retranslated the update status after a language change, and the symbol table reopened on the last category.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1054 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; a fresh `zh_CN` profile listed simplified input-method names, and Start KeyKey showed English and simplified Chinese copy.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1053 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Preferences kept phrase drafts and sandbox text across a UI language change, and an open candidate panel refreshed after a font-size reload.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1052 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Preferences Escape cancelled and Return saved, the dirty sandbox showed the Mac info icon, and a mode toast appeared only while the pad was focused.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1051 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Generic NewYale and Quick 5 used the KeyKeyMac missing-plist defaults, and a custom Appearance highlight hex updated the preset combo to `自訂 (#3366CC)`.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1050 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Cangjie and Generic tabs stayed in sync for 倉頡三代, and About notices used the Mac horizontal row.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1049 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Preferences Snippets rows showed full punctuation glyphs, the live typing sandbox used KeyKey when it was the active input source, and a mode toast appeared when `ShouldUseNotifyWindow` was on.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1048 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Preferences loaded and saved the KeyKeyMac `KeyboardFormShouldFollowCursor` plist key.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1047 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; scrolling Preferences left combo values unchanged, matching KeyKeyMac pickers.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1046 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Ctrl/Alt shortcuts followed the KeyKeyMac hardware key when IBus reported raw evdev keycodes.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1045 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; IBus Space kept the Space key when the backend reported raw evdev keycodes.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1044 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; opening the symbol table, punctuation keyboard, or simplified toggle dismissed associated phrases like KeyKeyMac.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-24-V1043 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; inline composition highlight used the same candidate highlight color as KeyKeyMac.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-23-V1042 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Preferences steppers showed each Mac live value once.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-23-V1041 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; candidate, floating-buffer, and reverse-lookup tooltip fonts used the KeyKeyMac clamps.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-23-V1040 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; OneKey masked candidate keys stayed `·` like KeyKeyMac, and Cangjie Shift+Return committed the raw reading.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Gate:** `check-release` refused to treat the package as approved, which is the required fail-closed outcome.
- **Residual risk:** A human must still approve any public release. This run does not publish a GitHub Release.

## KKU-2026-12-23-V1039 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; KeyKeyMac engine clamp, Shift raw ASCII, RelaxHK `鬆馳耶魯`, and Preferences Apply Now matched the Mac SSOT.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Decision:** Not approved for a user-facing GitHub Release until a human sets release authorization.

## KKU-2026-12-23-V1038 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; a new session adopted the shared English and full-width mode.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Decision:** Not approved for a user-facing GitHub Release until a human sets release authorization.

## KKU-2026-12-23-V1037 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Ctrl+Alt+S kept the composing snapshot.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Decision:** Not approved for a user-facing GitHub Release until a human sets release authorization.

## KKU-2026-12-23-V1036 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; width and simplified toggles kept the composing snapshot.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Decision:** Not approved for a user-facing GitHub Release until a human sets release authorization.

## KKU-2026-12-23-V1035 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; the Preferences reload marker refreshed appearance; a delimiter-only associated-phrase line used the KeyKeyMac error text.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Decision:** Not approved for a user-facing GitHub Release until a human sets release authorization.

## KKU-2026-12-23-V1034 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Caps Lock plus full width committed `ａ`; empty associated-phrase import used the KeyKeyMac English error.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Decision:** Not approved for a user-facing GitHub Release until a human sets release authorization.

## KKU-2026-12-23-V1033 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Ctrl+Alt+. kept composing text; Shift+Tab was handled while composing.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Decision:** Not approved for a user-facing GitHub Release until a human sets release authorization.

## KKU-2026-12-23-V1032 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; Shift+1 composed `！`; invalid `.cin` import was rejected.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Decision:** Not approved for a user-facing GitHub Release until a human sets release authorization.

## KKU-2026-12-23-V1031 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; idle Preferences reload, F20 pass-through, and commit-composition checks also passed.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Decision:** Not approved for a user-facing GitHub Release until a human sets release authorization.

## KKU-2026-12-23-V1030 — Ubuntu desktop package gate

- **Hypothesis:** A double-click `.deb` is safe to offer only after the Cantonese smoke path passes and the package hash is recorded.
- **Preflight:** `PASS` for a prospective `deb` plan that requires smoke verification and human release approval.
- **Smoke:** `mgoi` + Space committed `唔該`; RelaxHK, NewYale, and Cangjie 5 checks also passed.
- **Assurance receipt:** Advisory hash-bound receipt stored beside the benchmark report (`advisory_only: true`).
- **Decision:** Not approved for a user-facing GitHub Release until a human sets release authorization.

## KKU-2026-12-23-UX — Faithful KeyKeyMac user experience

- **Hypothesis:** The Ubuntu port is only faithful when the floating bar, candidate panel, symbol table, punctuation keyboard, and nine preference tabs match KeyKeyMac.
- **Preflight:** Prospective UX fields in `asga.policy.json` refuse a plan that omits those surfaces or names any SSOT other than KeyKeyMac.
- **Smoke:** Existing Cantonese / RelaxHK / NewYale / Cangjie commits, plus `keykey-preferences --dump-ux`.
- **This round:** Ctrl+Alt panel shortcuts keep composition, Shift+Tab, UTF-16 caret mapping, and remaining Preferences chrome.
- **Decision:** Still awaiting explicit human release approval.

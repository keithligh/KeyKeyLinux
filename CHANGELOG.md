# KeyKey for Ubuntu Changelog

| Date | Plan ID | Service | Version | Outcome |
|---|---|---|---|---|
| 2027-01-02 | KKU-2027-01-02-V122 | keykey | 1.2.2 | Fixed `KeyKeyWin#46` (`Suggested-by: @elias-thorn`): synced `pal.live` from active theme accent & custom `highlight_color` with luminance-safe `highlight_fg` across candidate popup, live preview, IBus inline preedit, and Typing Pad, and boosted candidate Jyutping/annotation legibility (`0.80x` `11..26 pt` `Sans Medium`, high-contrast `pal.ann`, locked `a=0.92`); fixed `KeyKeyLinux#2` (`Suggested-by: @elias-thorn`): consolidated 3 app-grid launchers into 1 visible `KeyKey Preferences` launcher (`NoDisplay=true` on `keykey-pad`/`keykey-setup`, `Actions=setup;pad;`, in-app `Setup Wizard...` & `Typing Pad...` launchers); aligned `KeyKeyWin v1.2.2` GTK Preferences Return focus exemption & Cangjie custom/partial wildcard preservation; verified across Rust, Ubuntu 24.04 `.deb`, Fedora 41 `.rpm`, and live desktop GUI; staged locally on `main` awaiting testing |
| 2027-01-02 | KKU-2027-01-02-V121 | keykey | 1.2.1 | Synced KeyKeyWin v1.2.1 (`ed8f796`, covering v1.1.5 + v1.2.0 2027 New Year Release + v1.2.1) shared `EngineRust/` (`opt-level = "s"`, `engine.rs`, `cantonese.rs`, `bin/cooker.rs`, `bin/english_lexicon.rs`), `Tools/BuildDatabase.py` (36 SHA-256 pinned permissive artifacts across 13 sources), and `THIRD_PARTY_NOTICES.md`; recooked `Databases/KeyKeyLexicon.klm` (20,296 spoken HK Cantonese sentence bigrams + 18,281 `@E:` English-to-HK entries + 14,865 `@CI:` keys); aligned canonical 12-item built-in IM order (`#1 SmartCantonese -> #2 BlendedMixed -> #3 Generic-NewYale-cin -> #4 Generic-Relaxhk-cin`), Cantonese-first `UseSpaceAsFirstCandidateSelectionKey = false` (NextPage) default across `SmartCantonese`/`BlendedMixed`/`HanyuPinyin`, and 3 `SmartCantonese` helpers default ON (`seed_missing_only`); redesigned GTK 3 Preferences into an 8-tab Don Norman layout; verified across Rust (121 tests), Ubuntu 24.04 `.deb`, Fedora 41 `.rpm`, and live desktop GUI; staged locally on `main` awaiting testing |
| 2026-12-31 | KKU-2026-12-31-V114 | keykey | 1.1.4 | Synced KeyKeyWin v1.1.4 (`6cf2f3b`) EngineRust (`ShowCantonesePronunciation` opt-in inline LSHK Jyutping + tone annotations with homograph & `pinjam` support, `Ref: keithligh/KeyKeyLinux#1`; `AssociatedPhraseSpacePages` opt-in bare-Space cycling for multi-page Associated Phrases, `Ref: keithligh/KeyKeyMac#7`) and `Tools/BuildDatabase.py`, wired both opt-in GTK 3 Preferences checkboxes (SmartCantonese + mirrored General/Cangjie non-destructively gated by master Associated Phrases), widened candidate annotation buffers to `160` bytes in `keykey_ui.c`, updated `Packaging/ReleaseNotes.md` with credits for `@elias-thorn` & `@SklyC`, and verified across Rust (118 tests), Ubuntu 24.04 `.deb`, Fedora 41 `.rpm`, and live desktop GUI; staged locally on `main` awaiting testing |
| 2026-12-30 | KKU-2026-12-30-V113 | keykey | 1.1.3 | Synced KeyKeyWin v1.1.3 (`d83420c` / `2e30c18`) EngineRust (`collect_blended_cangjie_prefix_hits` single-owner helper + Layer 3.5 post-exact 3..4-key Cangjie prefix tail + Step 5 `rank_end_idx` bigram guard) and `Tools/BuildDatabase.py`, implemented Issue #41 non-destructive `InitialInputMode` lock & trilingual wrapping hint under `EnablesCapsLockAsAlphanumericModeToggle` plus startup/UI hardware Caps Lock alignment, fixed Issue #1 Linux `Auto` Dark Mode on Fedora/GNOME 42+ via `GIO` XDG Desktop Portal & `GSettings` `color-scheme` live monitoring, added bilingual `Packaging/ReleaseNotes.md` wired into CI releases, and verified across Rust, Ubuntu 24.04 `.deb`, and Fedora 41 `.rpm`; staged locally on `main` awaiting testing |
| 2026-12-30 | KKU-2026-12-30-V112 | keykey | 1.1.2 | Synced KeyKeyWin v1.1.2 (`6dfd8ce`) EngineRust (`ToggleFullWidthWithShiftSpace` default `false` + trailing `encode_appearance` byte) and `Tools/BuildDatabase.py`, added General Preferences checkbox + dynamic `(Shift+Space)` menu suffix + combined L/R `Shift` rollover guard, projected neutral `[ A ]` Caps Lock indicator + localized tooltip + click recovery across Floating Bar & GNOME Top-Bar, eliminated `Caps Lock + Shift` 2x2 trap, and updated Quick Start/UI text to `[半/全]`; dual-distro Ubuntu 24.04 & Fedora 41 smoke passed; staged locally on `main` awaiting testing |
| 2026-12-29 | KKU-2026-12-29-V111 | keykey | 1.1.1 | Synced KeyKeyWin v1.1.1 (`970009f`) EngineRust (`OVIMGeneric` prefix-gap continuity & dead-key beep preservation, `BlendedMixed` TC2SC/passthrough bigram & digit resets, `user_db` coalescing & immutable URI reads, `atomic_io` SSOT, `kk_session_activate` reload deferral), hardened Linux IBus password-purpose lifecycle/reload deferral/multi-monitor caret/atomic writes, replaced version-pinned `libicu` NFC with ABI-stable GLib `g_utf8_normalize`, added native Fedora Workstation (GNOME + IBus) `.rpm` (`x86_64` + `aarch64`) packaging & `/etc/os-release` updater detection, and added upstream KeyKeyWin version-ceiling CI check; dual-distro Ubuntu 24.04 & Fedora 41 smoke passed |
| 2026-12-28 | KKU-2026-12-28-V110 | keykey | 1.1.0 | Unified 3-OS milestone v1.1.0: wired Ubuntu GNOME Top-Bar / IBus Property Menu (`IBusPropList` + `property_activate` + GNOME Shell 46 `update-property`) and unified `ReverseLookup-*` SSOT across Preferences, Floating Bar gear menu, and IBus top bar; desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-26 | KKU-2026-12-26-V1077 | keykey | 1.0.77 | Synced KeyKeyWin v1.0.38 BlendedMixed dual-code CJ3+CJ5, ASCII tokens, radical hints & #2+ bigrams; desktop `.deb` smoke passed; approved for GitHub Release |
| 2026-12-26 | KKU-2026-12-26-V1076 | keykey | 1.0.76 | Synced KeyKeyWin v1.0.37 shared EngineRust, polished READMEs & repo metadata; desktop `.deb` + Wayland smoke passed; approved for GitHub Release |
| 2026-12-24 | KKU-2026-12-24-V1075 | keykey | 1.0.75 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1074 | keykey | 1.0.74 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1073 | keykey | 1.0.73 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1072 | keykey | 1.0.72 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1071 | keykey | 1.0.71 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1070 | keykey | 1.0.70 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1069 | keykey | 1.0.69 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1068 | keykey | 1.0.68 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1067 | keykey | 1.0.67 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1066 | keykey | 1.0.66 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1065 | keykey | 1.0.65 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1064 | keykey | 1.0.64 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1063 | keykey | 1.0.63 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1062 | keykey | 1.0.62 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1061 | keykey | 1.0.61 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1060 | keykey | 1.0.60 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1059 | keykey | 1.0.59 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1058 | keykey | 1.0.58 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1057 | keykey | 1.0.57 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1056 | keykey | 1.0.56 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1055 | keykey | 1.0.55 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1054 | keykey | 1.0.54 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1053 | keykey | 1.0.53 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1052 | keykey | 1.0.52 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1051 | keykey | 1.0.51 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1050 | keykey | 1.0.50 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1049 | keykey | 1.0.49 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1048 | keykey | 1.0.48 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1047 | keykey | 1.0.47 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1046 | keykey | 1.0.46 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1045 | keykey | 1.0.45 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1044 | keykey | 1.0.44 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-24 | KKU-2026-12-24-V1043 | keykey | 1.0.43 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-23 | KKU-2026-12-23-V1042 | keykey | 1.0.42 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-23 | KKU-2026-12-23-V1041 | keykey | 1.0.41 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-23 | KKU-2026-12-23-V1040 | keykey | 1.0.40 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-23 | KKU-2026-12-23-V1039 | keykey | 1.0.39 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-23 | KKU-2026-12-23-V1038 | keykey | 1.0.38 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-23 | KKU-2026-12-23-V1037 | keykey | 1.0.37 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-23 | KKU-2026-12-23-V1036 | keykey | 1.0.36 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-23 | KKU-2026-12-23-V1035 | keykey | 1.0.35 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-23 | KKU-2026-12-23-V1034 | keykey | 1.0.34 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-23 | KKU-2026-12-23-V1033 | keykey | 1.0.33 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-23 | KKU-2026-12-23-V1032 | keykey | 1.0.32 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-23 | KKU-2026-12-23-V1031 | keykey | 1.0.31 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-23 | KKU-2026-12-23-V1030 | keykey | 1.0.30 | Desktop `.deb` smoke passed; awaiting human release approval |
| 2026-12-23 | KKU-2026-12-23-UX | keykey | 1.0.33 | Faithful KeyKeyMac UX port; awaiting human release approval |

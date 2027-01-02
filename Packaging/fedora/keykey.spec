%global debug_package %{nil}
%global _build_id_links none

Name:           keykey
Version:        %{?_kk_version}%{!?_kk_version:1.2.2}
Release:        1
Summary:        KeyKey Cantonese-first Traditional Chinese IME (Fedora Workstation GNOME / IBus)
License:        MIT AND CC0-1.0 AND CC-BY-4.0 AND Apache-2.0 AND Unicode-3.0
URL:            https://github.com/keithligh/KeyKeyLinux

Requires:       ibus
Requires:       gtk3
Requires:       glib2
Requires:       sqlite-libs
Requires:       libX11
Requires:       libXi
Requires:       xorg-x11-server-Xwayland
Requires:       google-noto-sans-cjk-ttc-fonts
Recommends:     unifont-ttf-fonts
Requires:       curl
Requires:       ca-certificates
Requires:       xdg-utils

%description
KeyKey is an offline Cantonese-first Traditional Chinese IBus input method
(Smart Cantonese NewYale default, Mixed Cangjie+Cantonese+EN, RelaxHK,
NewYale, Quick/Cangjie 3 & 5, 5-Stroke, Orthodox Hanyu Pinyin, Smart and
Traditional Phonetic, and custom .cin tables) with a floating status bar,
candidate panel, symbol table, punctuation keyboard, and eight-tab GTK 3
preferences app. Scoped for Fedora Workstation (GNOME + IBus).

%install
rm -rf %{buildroot}
mkdir -p \
  %{buildroot}%{_bindir} \
  %{buildroot}%{_libexecdir} \
  %{buildroot}%{_datadir}/keykey/Databases \
  %{buildroot}%{_datadir}/keykey/DataTables \
  %{buildroot}%{_datadir}/applications \
  %{buildroot}%{_datadir}/ibus/component \
  %{buildroot}%{_datadir}/icons/hicolor/scalable/apps \
  %{buildroot}%{_sysconfdir}/xdg/autostart \
  %{buildroot}%{_datadir}/doc/keykey \
  %{buildroot}%{_datadir}/mime/packages \
  %{buildroot}%{_datadir}/locale/zh_HK/LC_MESSAGES \
  %{buildroot}%{_datadir}/locale/zh_TW/LC_MESSAGES \
  %{buildroot}%{_datadir}/locale/zh_CN/LC_MESSAGES

install -m 0755 "%{_kk_root}/build/keykey-cli" %{buildroot}%{_bindir}/keykey-cli
install -m 0755 "%{_kk_root}/build/keykey-pad" %{buildroot}%{_bindir}/keykey-pad
install -m 0755 "%{_kk_root}/build/keykey-preferences" %{buildroot}%{_bindir}/keykey-preferences
install -m 0755 "%{_kk_root}/build/keykey-setup" %{buildroot}%{_bindir}/keykey-setup
install -m 0755 "%{_kk_root}/build/ibus-engine-keykey" %{buildroot}%{_libexecdir}/ibus-engine-keykey
install -m 0644 "%{_kk_root}/Databases/KeyKeyLexicon.klm" %{buildroot}%{_datadir}/keykey/Databases/KeyKeyLexicon.klm
install -m 0644 "%{_kk_root}/DataTables/Relaxhk.cin" %{buildroot}%{_datadir}/keykey/DataTables/Relaxhk.cin
install -m 0644 "%{_kk_root}/DataTables/NewYale.cin" %{buildroot}%{_datadir}/keykey/DataTables/NewYale.cin
install -m 0644 "%{_kk_root}/LICENSE.txt" %{buildroot}%{_datadir}/keykey/LICENSE.txt
install -m 0644 "%{_kk_root}/THIRD_PARTY_NOTICES.md" %{buildroot}%{_datadir}/keykey/THIRD_PARTY_NOTICES.md
install -m 0644 "%{_kk_root}/Linux/data/keykey-setup.desktop" %{buildroot}%{_datadir}/applications/keykey-setup.desktop
install -m 0644 "%{_kk_root}/Linux/data/keykey-pad.desktop" %{buildroot}%{_datadir}/applications/keykey-pad.desktop
install -m 0644 "%{_kk_root}/Linux/data/keykey-preferences.desktop" %{buildroot}%{_datadir}/applications/keykey-preferences.desktop
install -m 0644 "%{_kk_root}/Linux/data/keykey-setup-autostart.desktop" %{buildroot}%{_sysconfdir}/xdg/autostart/keykey-setup.desktop
install -m 0644 "%{_kk_root}/Linux/data/keykey.svg" %{buildroot}%{_datadir}/icons/hicolor/scalable/apps/keykey.svg
install -m 0644 "%{_kk_root}/README.md" %{buildroot}%{_datadir}/doc/keykey/README.md
install -m 0644 "%{_kk_root}/LICENSE" %{buildroot}%{_datadir}/doc/keykey/copyright
install -m 0644 "%{_kk_root}/THIRD_PARTY_NOTICES.md" %{buildroot}%{_datadir}/doc/keykey/THIRD_PARTY_NOTICES.md
install -m 0644 "%{_kk_root}/Linux/data/keykey-cin.xml" %{buildroot}%{_datadir}/mime/packages/keykey-cin.xml
install -m 0644 "%{_kk_root}/build/locale/zh_HK/LC_MESSAGES/keykey.mo" %{buildroot}%{_datadir}/locale/zh_HK/LC_MESSAGES/keykey.mo
install -m 0644 "%{_kk_root}/build/locale/zh_TW/LC_MESSAGES/keykey.mo" %{buildroot}%{_datadir}/locale/zh_TW/LC_MESSAGES/keykey.mo
install -m 0644 "%{_kk_root}/build/locale/zh_CN/LC_MESSAGES/keykey.mo" %{buildroot}%{_datadir}/locale/zh_CN/LC_MESSAGES/keykey.mo
sed "s|@LIBEXECDIR@|%{_libexecdir}|g" "%{_kk_root}/Linux/data/keykey.xml.in" > %{buildroot}%{_datadir}/ibus/component/keykey.xml

%post
if command -v update-desktop-database >/dev/null 2>&1; then
  update-desktop-database -q %{_datadir}/applications || :
fi
if command -v update-mime-database >/dev/null 2>&1; then
  update-mime-database %{_datadir}/mime >/dev/null 2>&1 || :
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
  gtk-update-icon-cache -q %{_datadir}/icons/hicolor || :
fi
if command -v ibus >/dev/null 2>&1; then
  ibus write-cache >/dev/null 2>&1 || :
fi

%postun
if command -v update-desktop-database >/dev/null 2>&1; then
  update-desktop-database -q %{_datadir}/applications || :
fi
if command -v update-mime-database >/dev/null 2>&1; then
  update-mime-database %{_datadir}/mime >/dev/null 2>&1 || :
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
  gtk-update-icon-cache -q %{_datadir}/icons/hicolor || :
fi
if command -v ibus >/dev/null 2>&1; then
  ibus write-cache >/dev/null 2>&1 || :
fi

%files
%{_bindir}/keykey-cli
%{_bindir}/keykey-pad
%{_bindir}/keykey-preferences
%{_bindir}/keykey-setup
%{_libexecdir}/ibus-engine-keykey
%{_datadir}/keykey/
%{_datadir}/applications/keykey-setup.desktop
%{_datadir}/applications/keykey-pad.desktop
%{_datadir}/applications/keykey-preferences.desktop
%config(noreplace) %{_sysconfdir}/xdg/autostart/keykey-setup.desktop
%{_datadir}/icons/hicolor/scalable/apps/keykey.svg
%{_datadir}/doc/keykey/
%{_datadir}/mime/packages/keykey-cin.xml
%{_datadir}/locale/zh_HK/LC_MESSAGES/keykey.mo
%{_datadir}/locale/zh_TW/LC_MESSAGES/keykey.mo
%{_datadir}/locale/zh_CN/LC_MESSAGES/keykey.mo
%{_datadir}/ibus/component/keykey.xml

%changelog
* Sat Jan 02 2027 Keith Li <https://keithli.com> - 1.2.2-1
- Fix KeyKeyWin#46 (Suggested-by: @elias-thorn): sync live candidate row 0 highlight from theme accent and custom highlight color with luminance-safe highlight foreground across candidate panel, live preview, IBus preedit, and Typing Pad; boost candidate Jyutping/pronunciation annotation legibility (0.80x 11..26 pt Sans Medium + higher-contrast palette)
- Fix KeyKeyLinux#2 (Suggested-by: @elias-thorn): consolidate 3 visible GNOME app-grid launchers into 1 visible KeyKey Preferences launcher with NoDisplay=true on keykey-pad/keykey-setup, Freedesktop right-click Setup Wizard and Typing Pad quick actions, and in-app Preferences launchers
- Align KeyKeyWin v1.2.2 GTK Preferences guards: preserve focused button/combo/tree Enter activation instead of closing Preferences, and preserve custom/partial Cangjie wildcard characters across unrelated edits

* Sat Jan 02 2027 Keith Li <https://keithli.com> - 1.2.1-1
- Sync upstream KeyKeyWin v1.2.1 (covering v1.1.5, v1.2.0 2027 New Year Release, and v1.2.1): recooked KeyKeyLexicon.klm with 20,296 spoken HK Cantonese sentence bigrams and 18,281-word offline English-to-HK-Cantonese lexicon, opt-level=s release profile, Cantonese-first Space=NextPage default, and 3 SmartCantonese flags default ON (seed-missing-only)
- Reorder canonical 12 built-in input methods (#1 SmartCantonese -> #2 BlendedMixed -> #3 NewYale single-char table -> #4 RelaxHK) and consolidate GTK 3 Preferences into an 8-tab user-centered layout

* Thu Dec 31 2026 Keith Li <https://keithli.com> - 1.1.4-1
- Sync upstream KeyKeyWin v1.1.4: opt-in inline Cantonese Jyutping + tone candidate annotations (ShowCantonesePronunciation, Ref: keithligh/KeyKeyLinux#1) and opt-in Spacebar page-cycling for multi-page Associated Phrases (AssociatedPhraseSpacePages, Ref: keithligh/KeyKeyMac#7)
- Wire both opt-in checkboxes in GTK 3 Preferences and widen candidate annotation buffers to 160 bytes for long Cantonese phrases

* Wed Dec 30 2026 Keith Li <keith@keithli.com> - 1.1.3-1
- Sync upstream KeyKeyWin v1.1.3: BlendedMixed Layer 3.5 post-exact 3..4-key Cangjie prefix completions and Issue #41 non-destructive InitialInputMode lock + hint under Caps Lock toggle
- Fix Linux Auto dark theme on Fedora/GNOME 42+ via GIO XDG Desktop Portal and GSettings color-scheme live monitoring (Issue #1)

* Wed Dec 30 2026 Keith Li <keith@keithli.com> - 1.1.2-1
- Sync upstream KeyKeyWin v1.1.2: opt-in Shift+Space full-width toggle with held-Shift rollover guard, neutral [A] Caps Lock indicator + tooltip, and Caps Lock + Shift 2x2 trap elimination

* Tue Dec 29 2026 Keith Li <keith@keithli.com> - 1.1.1-1
- Add native Fedora Workstation (GNOME + IBus) .rpm packaging and replace libicu NFC with ABI-stable GLib g_utf8_normalize

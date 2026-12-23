# KeyKey for Ubuntu

The classic KeyKey typing feel, ported to Ubuntu. This is a Cantonese-first Traditional Chinese IME: continuous Smart Cantonese, Quick / Cangjie (5th and 3rd generation), Five-Stroke, Smart / Traditional Phonetic, and custom `.cin` tables.

Sister projects: [KeyKeyMac](https://github.com/keithligh/KeyKeyMac) · [KeyKeyWin](https://github.com/keithligh/KeyKeyWin) · [繁體中文](README.md)

## What this is

KeyKey for Ubuntu reuses the same pure-Rust linguistic engine and `KeyKeyLexicon.klm` lexicon as KeyKeyMac and KeyKeyWin, with a native Ubuntu frontend on **IBus + GTK 3**. Typing stays fully offline.

The default method is **Smart Cantonese (New Yale)**. You can switch to RelaxHK Jyutping, the New Yale character table, Quick/Cangjie, Five-Stroke, and Phonetic.

The user experience follows KeyKeyMac and KeyKeyWin: a floating status bar, vertical or horizontal candidate window, symbol table, and punctuation keyboard. Preferences have nine tabs: General, Cantonese, Phonetic, Cangjie/Quick, Generic, Appearance, Phrases, Snippets, and About.

## Install on Ubuntu Desktop

The simplest path is a `.deb`. No terminal and no compiler.

1. Download `keykey_1.0.30_amd64.deb`.
2. Double-click it in Files.
3. Ubuntu opens the software installer. Choose **Install** and enter your password.
4. **Start KeyKey** opens when installation finishes. If it does not, launch it from the app grid.
5. Choose **開始使用** or **只試打**, type `mgoi`, then Space, and confirm you get **唔該**.
6. To type in any window, add KeyKey to input sources if needed, then switch with **Super+Space**.

If KeyKey does not appear yet, log out and back in, reopen **Start KeyKey**, and choose **再檢查一次**.

To remove KeyKey, use Ubuntu Software / App Center. Your dictionary stays in `~/.local/share/KeyKey` unless you delete that folder yourself.

## Build from source

Ubuntu 24.04 or compatible, plus:

```bash
sudo apt-get install -y build-essential pkg-config cargo \
  libgtk-3-dev libibus-1.0-dev ibus libsqlite3-dev libicu-dev \
  fonts-noto-cjk dpkg-dev
```

```bash
./Tools/build-linux.sh
./Packaging/ubuntu/build-deb.sh
sudo apt install ./dist/keykey_1.0.30_amd64.deb
```

## Try it

| Type | Result |
| :--- | :--- |
| `mgoi` + Space | 唔該 |
| `neihou` + Space | 你好 |
| `hai` + Space | 係 |
| RelaxHK `ngo` + `1` | 我 |
| Cangjie 5 `a` + Space + `1` | 日 |

Useful shortcuts: `Ctrl+\` cycles methods, `1–9, 0` selects candidates, Space commits the first Smart Cantonese candidate, `Shift+Space` toggles full-width.

User data lives in `~/.local/share/KeyKey` and stays compatible with the Windows / macOS `.plist` and SQLite formats.

## Uninstall

Desktop users can remove KeyKey from Ubuntu Software. Developers who installed from source can run:

```bash
./Packaging/ubuntu/uninstall.sh
./Packaging/ubuntu/uninstall.sh --purge-user-data
```

## License

MIT. Lexicon and table notices are in [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

KeyKey for Ubuntu was created by Keith Li and is not affiliated with Yahoo.

# KeyKey for Ubuntu

The classic KeyKey typing feel, ported to Ubuntu. This is a Cantonese-first Traditional Chinese IME: continuous Smart Cantonese, Quick / Cangjie (5th and 3rd generation), Five-Stroke, Smart / Traditional Phonetic, and custom `.cin` tables.

Sister projects: [KeyKeyMac](https://github.com/keithligh/KeyKeyMac) · [KeyKeyWin](https://github.com/keithligh/KeyKeyWin) · [繁體中文](README.md)

## What this is

KeyKey for Ubuntu reuses the same pure-Rust linguistic engine and `KeyKeyLexicon.klm` lexicon as KeyKeyMac and KeyKeyWin, with a native Ubuntu frontend on **IBus + GTK 3**. Typing stays fully offline.

The default method is **Smart Cantonese (New Yale)**. You can switch to RelaxHK Jyutping, the New Yale character table, Quick/Cangjie, Five-Stroke, and Phonetic.

## Requirements

Ubuntu 24.04 or compatible, plus:

```bash
sudo apt-get install -y build-essential pkg-config cargo \
  libgtk-3-dev libibus-1.0-dev ibus libsqlite3-dev libicu-dev \
  fonts-noto-cjk
```

## Build and install

```bash
./Tools/build-linux.sh
./Packaging/ubuntu/install.sh          # user install into ~/.local
./Packaging/ubuntu/install.sh --system # system install into /usr
```

Then add **KeyKey** under Settings → Keyboard → Input Sources, and switch with **Super+Space**. The installer writes `/usr/share/ibus/component/keykey.xml` so IBus can find the engine. You can also open **KeyKey Typing Pad** (`keykey-pad`) and try input immediately.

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

```bash
./Packaging/ubuntu/uninstall.sh
./Packaging/ubuntu/uninstall.sh --purge-user-data
```

## License

MIT. Lexicon and table notices are in [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

KeyKey for Ubuntu was created by Keith Li and is not affiliated with Yahoo.

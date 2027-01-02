<div align="center">
  <img src="docs/assets/keykey-logo.svg" alt="KeyKey for Ubuntu Logo" width="108" height="108" />
  <h1>KeyKey for Ubuntu</h1>
  <p>
    <strong>The classic KeyKey typing soul, reborn natively for Ubuntu Linux.</strong><br />
    <strong>Cantonese-focused, while shipping a complete 12-mode Traditional Chinese IME suite</strong>: continuous <strong>Smart Cantonese</strong>, <strong>Blended Mixed</strong>, <strong>RelaxHK</strong>, <strong>NewYale</strong>, <strong>Quick 3 &amp; 5 (HK)</strong>, <strong>Cangjie 3 &amp; 5 (HK)</strong>, <strong>5-Stroke</strong>, <strong>Orthodox Hanyu Pinyin (HK Traditional)</strong>, <strong>Smart &amp; Traditional Phonetic (Bopomofo)</strong>, plus 1-click <strong><code>.cin</code> custom table import</strong> — all powered by an instant, 100% offline <strong>pure-Rust</strong> engine.
  </p>

  <table>
    <tr>
      <td align="center">
        🖥️🍎 <strong>Available Across Windows 11, macOS &amp; Ubuntu Linux!</strong> Need Windows or Mac? Get <strong><a href="https://github.com/keithligh/KeyKeyWin">KeyKey for Windows 11 (<code>KeyKeyWin</code>) →</a></strong> &nbsp;|&nbsp; <strong><a href="https://github.com/keithligh/KeyKeyMac">KeyKey for macOS (<code>KeyKeyMac</code>) →</a></strong><br />
        <sub>Same pure-Rust engine, 12 input methods, <code>.plist</code> settings &amp; SQLite user phrase database across all three platforms &nbsp;·&nbsp; Powered by <a href="https://github.com/keithligh/NewYale"><strong>NewYale</strong></a></sub>
      </td>
    </tr>
  </table>

  <p>
    <sub>KeyKey for Ubuntu (<code>KeyKeyLinux</code>) created by <strong>Keith Li</strong>, follow me on <a href="https://www.linkedin.com/in/keithlihk/">LinkedIn</a> or <a href="https://keithli.com">keithli.com</a></sub>
  </p>

  <p>
    <a href="README.md"><strong>繁體中文</strong></a> &nbsp;|&nbsp; <strong>English</strong>
  </p>

  <p>
    <a href="https://github.com/keithligh/KeyKeyLinux/releases/latest"><img src="docs/assets/badge-release.svg" alt="Release v1.2.2" height="24" /></a>
    <a href="https://github.com/keithligh/KeyKeyLinux"><img src="docs/assets/badge-star-en.svg" alt="GitHub: Star This Project" height="24" /></a>
    <a href="#download-and-install"><img src="docs/assets/badge-platform.svg" alt="Linux (.deb and .rpm): Ubuntu 24.04+ and Fedora Workstation 41+" height="24" /></a>
    <a href="#input-methods-and-everyday-shortcuts"><img src="docs/assets/badge-hk.svg" alt="Input Methods: Cantonese, Mixed, Quick, Cangjie, 5-Stroke, Hanyu Pinyin, Phonetic, .cin" height="24" /></a>
    <a href="#under-the-hood-systems-architecture"><img src="docs/assets/badge-rust.svg" alt="Core Engine: Pure Rust, 0 Crates" height="24" /></a>
    <a href="#privacy-and-clean-room-mit-licensing"><img src="docs/assets/badge-privacy.svg" alt="Privacy: Offline IME, 0 Telemetry" height="24" /></a>
    <a href="LICENSE.txt"><img src="docs/assets/badge-license.svg" alt="License: MIT" height="24" /></a>
    <a href="README.md"><img src="docs/assets/badge-lang-zh.svg" alt="README: 繁體中文" height="24" /></a>
  </p>

  <p>
    <a href="#already-built-in-popular-features-at-a-glance"><strong>Popular Features</strong></a> &nbsp;·&nbsp;
    <a href="#download-and-install"><strong>Download &amp; Install</strong></a> &nbsp;·&nbsp;
    <a href="#orthodox-hanyu-pinyin-aligned-with-hong-kong-education-standards"><strong>Hanyu Pinyin (HK Education)</strong></a> &nbsp;·&nbsp;
    <a href="#windows-macos-editions-and-newyale-ecosystem"><strong>Windows, macOS &amp; NewYale</strong></a> &nbsp;·&nbsp;
    <a href="#our-story">Our Story</a> &nbsp;·&nbsp;
    <a href="#visual-tour">Visual Tour</a> &nbsp;·&nbsp;
    <a href="#input-methods-and-everyday-shortcuts">Input Methods</a> &nbsp;·&nbsp;
    <a href="#why-keykey-for-ubuntu-stands-apart">Why KeyKey</a> &nbsp;·&nbsp;
    <a href="#under-the-hood-systems-architecture">Architecture</a> &nbsp;·&nbsp;
    <a href="#privacy-and-clean-room-mit-licensing">Licensing</a> &nbsp;·&nbsp;
    <a href="#building-and-testing-from-source">Build</a> &nbsp;·&nbsp;
    <a href="#contributing">Contributing</a> &nbsp;·&nbsp;
    <a href="#support-keykey-for-ubuntu">Support</a> &nbsp;·&nbsp;
    <a href="#author">Author</a>
  </p>

  <br />
  <img src="docs/assets/hero-showcase.png" alt="KeyKey for Ubuntu Native IBus + GTK 3 + Cairo UI Showcase: Multi-Theme Floating Status Bars, Light Smart Cantonese, Classic KeyKey Purple Mixed Mode, Dark Offline English Translation, 18-Category Symbol Picker, and NewYale Reverse Lookup" width="100%" />
</div>

<br />

## Already Built In: Popular Features at a Glance

The features users ask for most are **already built into `KeyKeyLinux` (`v1.2.2`)** through the shared Windows, macOS, and Linux pure-Rust core (`EngineRust/`), 100% offline with zero third-party plugins:

1. **All 12 Traditional Chinese IMEs + Custom `.cin`:** Alongside **Smart Cantonese**, **Blended Mixed**, **RelaxHK**, and **NewYale**, KeyKey natively supports **Quick 3**, **Quick 5 (HK)**, **Cangjie 3**, **Cangjie 5 (HK)**, **5-Stroke**, **Orthodox Hanyu Pinyin (HK Traditional)**, **Smart Phonetic (Bopomofo)**, **Traditional Phonetic (Bopomofo)**, and 1-click custom `.cin` table import on Linux (`IBus + GTK 3`, both **X11 and Wayland**).
2. **Type English, Output Chinese:** Open Linux GTK `keykey-preferences` (`Preferences → General` or `Preferences → Cangjie/Quick`) and check **"English-to-Cantonese/Traditional translation candidates"** (to enable English-to-Cantonese and Traditional Chinese translation). It works across **Quick, Cangjie, Smart Cantonese, Hanyu Pinyin, and 5-Stroke** (and is always active in Blended Mixed) — type `apple → 蘋果`, `forget → 唔記得`, `but → 但係`, or `lift → 𨋢` to see `· 英譯` tagged candidates backed by **2,000+ built-in offline entries**, plus **custom English word-table import** (`Import...` → `~/.local/share/KeyKey/CustomEnglishTranslation.txt`, UTF-8, UTF-16, or Big5).
3. **Blended Mixed (Badge `混`):** Dual-code **Cangjie 3 + Hong Kong Cangjie 5** without mode switching (configurable Gen 3 or Gen 5 priority, including post-exact 3–4 key prefix completions and remaining-radical hints like `喿 (+木)` and `頡 (+金)`), spoken Cantonese (following your Smart Cantonese scheme), offline English translations (`· 英譯`), and seamless URLs, emails, and ASCII/numeric tokens (`www.gov.hk`, `gpt4`, `12:30`), with `Enter` committing raw English anytime.
4. **Associated Phrases & Opt-In Spacebar Page-Cycling (`v1.1.4`):** Enable **"Enable Associated Phrases (Shift + 1..9)"** in **Preferences → General** or **Preferences → Cangjie/Quick** for built-in **Cantonese Everyday (Default)** and **Traditional Written Chinese** lexicons, **custom phrase-table import** (`CustomAssociatedPhrases.txt`), and opt-in **"Space cycles associated phrase pages (multi-page)"** (`AssociatedPhraseSpacePages`, default off; single-page popups still dismiss and pass `Space` through cleanly).
5. **Inline Cantonese Jyutping + Tone Annotations (`v1.1.4`):** Enable opt-in **"Show Cantonese Jyutping + tone next to candidates (e.g. hoeng1 gong2)"** (`ShowCantonesePronunciation`, default off) in **Preferences → Cantonese** across all 5 Cantonese input schemes in both vertical and horizontal layouts, with context-aware homograph disambiguation (`haang → 行 haang4` vs `hong → 行 hong4`) and compound changed-tone `pinjam` (`阿爸阿媽 aa3 baa4 aa3 maa1`), coexisting with `· 英譯` while keeping committed text clean.
6. **Native Linux Desktop Integration:** Automatic GNOME 42+ / XDG Desktop Portal dark-theme following (plus Light, Dark, and Classic KeyKey Purple Dark themes), native X11 & Wayland IBus + GTK 3 overlays, full GNOME Top-Bar IBus menu, automatic password-field scrubbing (`IBUS_INPUT_PURPOSE_PASSWORD`), and conflict-free opt-in shortcuts (bare `Shift`, `Caps Lock`, `Shift + Space`, and backtick `` ` `` are disabled by default).

> [!TIP]
> Want to preview the native Linux GTK Preferences tabs and candidate popups? Jump to the **[Visual Tour](#visual-tour)** below, or inspect the **[full 12-mode Input Methods table](#input-methods-and-everyday-shortcuts)**.

---

## Our Story

**KeyKey for Ubuntu (`KeyKeyLinux`) is built out of love — bringing the sister edition of [`KeyKeyWin`](https://github.com/keithligh/KeyKeyWin) and [`KeyKeyMac`](https://github.com/keithligh/KeyKeyMac) natively to Ubuntu Linux (`amd64` & `arm64`).** For nearly two decades, countless people loved classic KeyKey, not for gimmicks or bloat, but because it stayed out of your way: instant response, a clean floating bar, thoughtful candidate ordering, and effortless `.cin` tables that felt like second nature.

It is also built to **preserve the living art of 「我手寫我口」 (*writing directly as we speak*)** for Cantonese speakers. Expressing everyday spoken Cantonese naturally (`唔該晒`, `喺邊度`, `屋企`, `傾偈`) is a cherished part of Hong Kong and Cantonese culture. While remaining a complete Traditional Chinese IME suite (Mixed, Quick, Cangjie, 5-Stroke, Hanyu Pinyin, Phonetic, and custom `.cin`), KeyKey for Ubuntu puts natural continuous Cantonese first so Cantonese speakers can write in their own voice effortlessly on the Linux desktop.

**Built clean-room from the ground up, not a fork, for the next 20+ years.** KeyKey for Ubuntu shares the zero-dependency pure-Rust linguistic engine (`EngineRust/`) and `"KKLM2026"` zero-copy memory-mapped lexicon with `KeyKeyWin` and `KeyKeyMac`, paired with native **IBus (`libibus-1.0`)**, **GTK 3 + Cairo/Pango** non-activating popup overlays, GNOME Top-Bar `IBusPropList` radio/toggle integration, an 8-tab GTK 3 Preferences app (`keykey-preferences`), guided setup (`keykey-setup`), and system `libsqlite3` WAL storage with POSIX atomic persistence (`fsync` + atomic `rename` + parent-directory `fsync`). Alongside Ubuntu LTS (`.deb`), native **Fedora Workstation (GNOME + IBus) `.rpm`** packages are also provided.

<p align="center">
  <a href="https://github.com/keithligh/KeyKeyLinux"><img src="docs/assets/star-banner-en.svg" alt="Star KeyKeyLinux on GitHub to help more Cantonese and Traditional Chinese users discover it" width="100%" /></a>
</p>

---

## Fast, Familiar, Cantonese-First Traditional Chinese Suite

- **Type Cantonese the way Hong Kong actually speaks:** Write full multi-syllable phrases naturally in **Smart Cantonese** (**NewYale** multi-habit default, **Yale**, **Sidney Lau**, **EduHK**, and **LSHK Jyutping** always last), switch to Keith Li's bundled personal **RelaxHK Cantonese** `.cin` (`11,671` entries), or use the bundled multi-habit **NewYale Cantonese** single-character `.cin` (from [`keithligh/NewYale`](https://github.com/keithligh/NewYale), `179,651` entries).
- **Every Hong Kong & classic KeyKey mode ready out of the box:** Switch instantly between classic **Quick 3**, **Cangjie 3**, **Quick 5 (HK)**, **Cangjie 5 (HK)**, **Blended Mixed (badge `混`: Cangjie + Cantonese + English translation)**, **5-Stroke** (simultaneous `hspnz` + `wsadz` + `jklui`, plus opt-in G6/T5 `uiojkl` and G6 one-handed Numpad modes), **Orthodox Hanyu Pinyin (HK Traditional)**, **Smart Phonetic**, and **Traditional Phonetic**, with an opt-in global **offline English-to-Cantonese/Traditional translation** toggle (`apple → 蘋果`, `but → 但係`, `forget → 唔記得`, `lift → 𨋢`, plus custom `CustomEnglishTranslation.txt` import) in **Preferences → General**, preserving authentic Hong Kong Traditional glyphs (`裏`, `着`, `羣`, `啓`, `峯`, `污`, `衞`, `綫`, `邨`, `滙`, `恒`, `麪`, `菓`, `鈎`) and HKSCS Plane-2 characters (`𨋢`) with zero Private Use Area "tofu" boxes.
- **1-Click `.cin` custom tables:** Import UTF-8, UTF-16, or Big5/CP950 `.cin` tables in **Preferences → Generic** (or double-click `.cin` files directly in Files via registered MIME association) with atomic persistence and live dynamic candidate ordering.
- **Native Linux Desktop (Ubuntu `.deb` + Fedora Workstation `.rpm`, `amd64`/`x86_64` & `arm64`/`aarch64`, X11 & Wayland), 100% offline IME engine:** Crisp GTK 3 + Cairo rendering in *Linux System Auto*, *Light*, *Dark*, or *Classic KeyKey Purple Dark*; full GNOME Top-Bar IBus property menu (switch sub-IMs, toggle modes, change reverse lookup, or restore the Floating Bar even when hidden); automatic password-field scrubbing (`IBUS_INPUT_PURPOSE_PASSWORD`); smooth across Firefox, Chrome, LibreOffice, VS Code, JetBrains IDEs, and Terminal, with **zero cloud typing calls, zero telemetry, zero ads, and 100% Windows ↔ macOS ↔ Linux `.plist` & SQLite compatibility**.

---

## Orthodox Hanyu Pinyin Aligned with Hong Kong Education Standards

While KeyKey for Ubuntu remains Cantonese-first with **Smart Cantonese (`NewYale`)** untouched as its default, it also bundles a standalone, first-class Traditional Chinese **Hanyu Pinyin (`漢語拼音`, badge `拼`)** input method. Offered humbly as a clean-room open-source contribution, it aims to give Hong Kong students, teachers, schools, and everyday Ubuntu Linux users a calm, accurate, fully offline way to type Hong Kong Traditional Chinese using orthodox Putonghua Hanyu Pinyin.

- **Faithful to the *Scheme of Hanyu Pinyin* (`《漢語拼音方案》`):** Full-syllable (`全拼`) input for single characters and standard 2-to-4-syllable vocabulary, with segmented Pinyin preedit and progressive prefix commit. Enforces strict `v` for `ü` (`nv → 女`, `lv → 綠`, `nve → 虐`, `lve → 略`, distinct from `nu`/`lu`, while `j/q/x/y` follow standard `ju/qu/xu/yu`), supports the `'` syllable divider (`xi'an → 西安`, `qi'e → 企鵝`), pairs `1–9` direct selection with `Tab` live tone cycling by default, and includes an opt-in **Numeric Tone Keys (`1–5`)** drill mode in **Preferences → Pinyin / Phonetic** (covering textbook `一`/`不` tone sandhi). Initial-only shortcuts and fuzzy-accent crutches are intentionally omitted so typing steadily reinforces standard initials, finals, tones, and Traditional character recognition.
- **Hong Kong Education Putonghua Readings & Traditional Glyph Standards:** Built exclusively from SHA-256-verified permissive open-source datasets (Unicode 16.0.0 `Unihan.zip` and `OpenCC` `HKVariants`), following Putonghua standard pronunciation (`kTGHZ2013` / *Putonghua Pronunciation Table for Variant-Reading Words*, e.g. `laji → 垃圾`, `xingqi → 星期`, `qi'e → 企鵝`, `weifeng → 微風`, `woniu → 蝸牛`, `baokuo → 包括`, `yeti → 液體`) and Hong Kong Education Bureau reference Traditional forms (`kHKGlyph` / *List of Graphemes of Commonly-Used Chinese Characters* and *Hong Kong Chinese Lexical Lists for Primary Learning*, e.g. `衞生`, `麪包`, `裏面`, `温暖`, `路線`, reading-split `着` vs `著`, plus everyday Hong Kong vocabulary such as `邨`, `埗`, `鰂`, `八達通`, and `課室`) alongside Hong Kong corner quotation marks (`「 」` / `『 』`).
- **Ready Out of the Box Across Ubuntu:** Integrated across the GNOME Top-Bar IBus menu, Floating Status Bar, `Ctrl + \` switching, **Preferences → Pinyin / Phonetic**, **Reverse Lookup: Hanyu Pinyin** (displaying complete Tones 1–4 and neutral-tone diacritics), One-Key `` `p<pinyin> `` lookup, and the **User Phrase Editor** (`Hanyu Pinyin` mode), 100% offline with zero telemetry or ads, suitable for both home and classroom Linux desktops.

---

## Download and Install

> [!TIP]
> **Also using Windows 11 or macOS?** Native sister editions are available for all three desktop OSes: **[Get KeyKey for Windows 11 (`keithligh/KeyKeyWin`) →](https://github.com/keithligh/KeyKeyWin)** &nbsp;|&nbsp; **[Get KeyKey for macOS (`keithligh/KeyKeyMac`) →](https://github.com/keithligh/KeyKeyMac)** (100% compatible `.plist` settings & SQLite user phrase database).

**Ubuntu 24.04 LTS or later (Tier-1 primary platform, native `amd64` & `arm64` `.deb`) and Fedora Workstation 41+ (GNOME + IBus, native `x86_64` & `aarch64` `.rpm`):**

| Package | Description | Size |
| :--- | :--- | ---: |
| **[`keykey_1.2.2_amd64.deb`](https://github.com/keithligh/KeyKeyLinux/releases/download/v1.2.2/keykey_1.2.2_amd64.deb)** | **Ubuntu Recommended:** Native 64-bit Intel / AMD Ubuntu desktop `.deb` package | `~21.9 MiB` |
| **[`keykey_1.2.2_arm64.deb`](https://github.com/keithligh/KeyKeyLinux/releases/download/v1.2.2/keykey_1.2.2_arm64.deb)** | **Ubuntu ARM64:** Native ARM64 `.deb` for ARM laptops/workstations, Raspberry Pi 5, and Apple Silicon Ubuntu VMs | `~22.4 MiB` |
| **[`keykey-1.2.2-1.x86_64.rpm`](https://github.com/keithligh/KeyKeyLinux/releases/download/v1.2.2/keykey-1.2.2-1.x86_64.rpm)** | **Fedora Workstation (GNOME + IBus):** Native 64-bit Intel / AMD `.rpm` package | `~14.7 MiB` |
| **[`keykey-1.2.2-1.aarch64.rpm`](https://github.com/keithligh/KeyKeyLinux/releases/download/v1.2.2/keykey-1.2.2-1.aarch64.rpm)** | **Fedora Workstation ARM64 (GNOME + IBus):** Native `aarch64` `.rpm` package | `~14.5 MiB` |
| [All Releases (`v1.2.2`)](https://github.com/keithligh/KeyKeyLinux/releases/latest) | Release notes & [`SHA256SUMS.txt`](https://github.com/keithligh/KeyKeyLinux/releases/download/v1.2.2/SHA256SUMS.txt) (`.deb` + `.rpm` SHA-256 verification digests) | - |

> [!NOTE]
> **Fedora support scope:** `.rpm` packages target standard **Fedora Workstation (GNOME + IBus)**, sharing the same GNOME + IBus + GTK 3 runtime stack as Ubuntu LTS. Non-GNOME spins (KDE Plasma / Fcitx5, Sway, or immutable `rpm-ostree` variants) are out of scope. Ubuntu LTS (`.deb`) remains the Tier-1 release gate.

### 3-Step Ubuntu / Fedora Desktop Setup

1. **Download & double-click the package:**
   - **Ubuntu:** Grab `keykey_1.2.2_amd64.deb` (or `keykey_1.2.2_arm64.deb` on ARM64) from [GitHub Releases](https://github.com/keithligh/KeyKeyLinux/releases/latest), double-click it in Files, and click **Install** in Ubuntu App Center.
   - **Fedora Workstation (GNOME):** Grab `keykey-1.2.2-1.x86_64.rpm` (or `keykey-1.2.2-1.aarch64.rpm`), double-click to install via GNOME Software, or run `sudo dnf install ./keykey-1.2.2-1.x86_64.rpm`.
2. **Open KeyKey Preferences & run the Setup Wizard:** Installing KeyKey adds one clean **KeyKey Preferences** icon to your app grid (the Setup Wizard also runs automatically after first desktop install, and is reachable anytime via right-click -> **Setup Wizard** / **Typing Pad** or the **Setup Wizard...** and **Sandbox** buttons at the bottom of Preferences). Click **Try Typing** to type `mgoi` + `1` (or `Enter`) -> **唔該**, then click **Start Using** to register KeyKey in GNOME / Ubuntu Input Sources.
3. **Switch with `Super + Space`:** KeyKey is ready across any desktop window. If KeyKey does not appear in the top-bar input list immediately, log out and back in once, then open **KeyKey Preferences** -> **Setup Wizard...** and click **Check Again**.

### How to Update & Clean Uninstall

- **In-App Update Check:** Click `⚙` on the Floating Status Bar (or the GNOME Top-Bar IBus menu) → **Check for Updates…**, or open **Preferences → About → Check for Updates**. `keykey-preferences` queries GitHub Releases over HTTPS only when clicked, automatically selects `.deb` or `.rpm` via `/etc/os-release`, strictly verifies `SHA256SUMS.txt` before staging the package, and preserves 100% of `~/.local/share/KeyKey`.
- **Clean Uninstall:** Remove **KeyKey** anytime via Ubuntu App Center or GNOME Software. Your personal dictionary and custom `.cin` tables stay safely in `~/.local/share/KeyKey` unless you explicitly remove them.

<details>
<summary><strong>Terminal <code>apt</code> / <code>dnf</code> installation, checksum verification &amp; clean uninstall commands</strong></summary>

<br />

- **Ubuntu — verify SHA-256 & install via `apt` (`amd64`):**
  ```bash
  sha256sum -c SHA256SUMS.txt --ignore-missing
  sudo apt install ./keykey_1.2.2_amd64.deb
  ```
- **Fedora Workstation — verify SHA-256 & install via `dnf` (`x86_64`):**
  ```bash
  sha256sum -c SHA256SUMS.txt --ignore-missing
  sudo dnf install ./keykey-1.2.2-1.x86_64.rpm
  ```
- **Uninstall (Ubuntu / Fedora) or source uninstall script:**
  ```bash
  # Ubuntu:
  sudo apt remove keykey
  # Fedora Workstation:
  sudo dnf remove keykey
  # Or if installed from source:
  ./Packaging/ubuntu/uninstall.sh
  # To also purge ~/.local/share/KeyKey user data:
  ./Packaging/ubuntu/uninstall.sh --purge-user-data
  ```

</details>

---

## Windows, macOS Editions and NewYale Ecosystem

| Companion Repository | Platform / Role | Why It Pairs with KeyKey for Ubuntu |
| :--- | :--- | :--- |
| **[`keithligh/KeyKeyWin`](https://github.com/keithligh/KeyKeyWin)** | **Windows 11 Native Edition** (`x64` &amp; `WOW64 x86` TSF + Direct2D, upstream) | Also use a Windows PC, or sharing KeyKey with friends and teammates on Windows? **[KeyKeyWin](https://github.com/keithligh/KeyKeyWin)** shares the exact same zero-crate pure-Rust engine, `"KKLM2026"` zero-copy lexicon, 12 built-in input methods, `.plist` preferences, and `SmartMandarinUserData.db` SQLite WAL user phrases (`%APPDATA%\KeyKey` ↔ `~/.local/share/KeyKey`). |
| **[`keithligh/KeyKeyMac`](https://github.com/keithligh/KeyKeyMac)** | **macOS Universal Native Edition** (Apple Silicon `arm64` &amp; Intel `x86_64` `InputMethodKit` + AppKit) | Also use a Mac? **[KeyKeyMac](https://github.com/keithligh/KeyKeyMac)** (macOS 13 Ventura+) keeps 100% parity across typing rules, themes, and user phrase storage (`~/Library/Application Support/KeyKey` ↔ `~/.local/share/KeyKey`). |
| **[`keithligh/NewYale`](https://github.com/keithligh/NewYale)** | **新耶魯 (`NewYale`) Cantonese Romanization &amp; `.cin`** (`27,050` characters + HKSCS) | **[NewYale](https://github.com/keithligh/NewYale)** was clean-room designed **specifically to power the KeyKey family (`KeyKeyWin`, `KeyKeyMac`, and `KeyKeyLinux`)** — driving both continuous **Smart Cantonese** (as its default scheme) and the bundled **`NewYale.cin`** single-character mode with offline dynamic frequency learning. Type Cantonese naturally without tone digits `1–6` — uniting **Cantonese Yale**, **HK ID-card &amp; street-sign English** (`gwaan` / `kwan` / `guan` → `關`), **Sidney Lau**, **EduHK**, **Guangdong**, and 1-hop spoken **`懶音`**. |

---

## Visual Tour

Every screenshot below is captured directly from KeyKey for Ubuntu's production **GTK 3 + Cairo / Pango** `IBus` typing overlays and 8-tab `keykey-preferences` application.

### Native On-Screen Tools, Horizontal Candidate Bar & Multi-Theme Floating Bars

<p align="center">
  <img src="docs/assets/ibus-tools-showcase.png" alt="KeyKey for Ubuntu 46-Key QWERTY Punctuation Keypad, 18-Category Symbol Picker, Classic Purple Horizontal Candidate Bar, and Light/Classic/Dark Floating Status Bars" width="100%" />
</p>

<p align="center">
  <sub><strong>Top:</strong> 46-key QWERTY Screen Punctuation Keypad (<code>Ctrl + Alt + ,</code>) &amp; 18-category Symbol &amp; Snippet Picker (<code>Ctrl + Alt + .</code>) · <strong>Middle:</strong> Classic KeyKey Purple Horizontal 10-key Candidate Bar · <strong>Bottom:</strong> Light, Classic Purple, and Dark Floating Status Bars (synced live with the GNOME Top-Bar IBus menu).</sub>
</p>

### Preferences & Customization (`keykey-preferences` — 8 Native Tabs)

<table>
  <tr>
    <td width="50%" align="center">
      <img src="docs/assets/prefs-cantonese.png" alt="KeyKey for Ubuntu Smart Cantonese Settings Tab" width="100%" /><br />
      <sub><strong>Smart Cantonese (<code>Cantonese</code>):</strong> NewYale (default), Yale, Sidney Lau, EduHK, and Jyutping schemes, Hong Kong lazy-sound tolerance, abbreviations, configurable <code>Space</code> key, and <code>v1.1.4</code> inline Jyutping + tone annotations.</sub>
    </td>
    <td width="50%" align="center">
      <img src="docs/assets/prefs-cangjie.png" alt="KeyKey for Ubuntu Cangjie and Quick 3 and 5 Settings Tab" width="100%" /><br />
      <sub><strong>Cangjie &amp; Quick (<code>Cangjie/Quick</code>):</strong> Independent Gen 3 and Hong Kong Gen 5 settings, <code>*</code> / <code>?</code> wildcards, <code>BIG5-HKSCS</code> filtering, Blended Mixed generation priority, English translation, and Associated Phrases Spacebar paging.</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="docs/assets/prefs-generic-cin.png" alt="KeyKey for Ubuntu Unified Generic and Custom .cin Tab" width="100%" /><br />
      <sub><strong>Generic Shape &amp; Custom <code>.cin</code> Manager (<code>Generic</code>):</strong> Built-in RelaxHK, NewYale &amp; HK shape modules alongside 1-click <code>.cin</code> import, auto-compose fidelity &amp; dynamic MRU frequency ranking.</sub>
    </td>
    <td width="50%" align="center">
      <img src="docs/assets/prefs-appearance.png" alt="KeyKey for Ubuntu Appearance and Live Candidate Preview Tab" width="100%" /><br />
      <sub><strong>Appearance &amp; Live Preview (<code>Appearance</code>):</strong> Automatic GNOME / XDG Desktop Portal dark-theme following, Light, Dark, and Classic KeyKey Purple themes, vertical/horizontal candidates, custom colors &amp; live Cairo preview.</sub>
    </td>
  </tr>
</table>

---

## Input Methods and Everyday Shortcuts

### 12 Built-In Input Methods + Unlimited Custom `.cin` Tables

| # | Input Method | Badge | Highlights & Key Capabilities |
| :---: | :--- | :---: | :--- |
| 1 | **Smart Cantonese** | `粵` | Continuous multi-syllable Viterbi engine supporting **NewYale** multi-habit (default), **Yale**, **Sidney Lau**, **EduHK**, and **LSHK Jyutping** (always last); built-in 1-hop spoken lazy-sound tolerance in NewYale; live `1–9, 0` selection; progressive phrase selection; 10-second reverse lookup tooltip; and `v1.1.4` opt-in inline Jyutping + tone annotations (`hoeng1 gong2`). |
| 2 | **Blended Mixed** | `混` | Simultaneous CJ3 + HK CJ5 dual-code Cangjie (configurable priority with post-exact 3–4 key prefix completions and remaining-radical hints like `喿 (+木)` and `頡 (+金)`), continuous Cantonese (following your Smart Cantonese scheme), offline English-to-Cantonese/Traditional translation (`apple → 蘋果`, `but → 但係`, `forget → 唔記得`, `lift → 𨋢`), and seamless URL, email, and ASCII/numeric typing (`www.gov.hk`, `gpt4`, `12:30`) with source tags (`倉` / `粵` / `英譯` / `EN`) and raw-English commit on `Enter`. |
| 3 | **RelaxHK Cantonese** | `鬆` | Keith Li's personal Yale-derived Cantonese `.cin` table (`DataTables/Relaxhk.cin`, `11,671` entries) bundled verbatim with relaxed lazy-sound tolerance, prefix-gap continuity (`cheu`/`cheun` → `cheung`), Space paging, and MRU ordering. |
| 4 | **NewYale Cantonese** | `耶` | Bundled multi-habit Hong Kong Cantonese single-character `.cin` (`DataTables/NewYale.cin` from [`keithligh/NewYale`](https://github.com/keithligh/NewYale), `179,651` entries) preserving exact-key homophone buckets up to `4,096`. |
| 5 | **Quick 3** | `速` | Classic KeyKey Quick 3 (`BIG5-HKSCS` default filter), curated-base NFC deduplication, zero PUA tofu glyphs, independent Gen 3 preferences, and shared Associated Phrases and English-translation support. |
| 6 | **Cangjie 3** | `倉` | Classic KeyKey Cangjie 3 (`BIG5-HKSCS` default filter) matching traditional leading-candidate order, `*` / `?` wildcard support, and zero PUA tofu glyphs. |
| 7 | **Quick 5 (HK)** | `速` | Authentic Hong Kong 5th-gen Quick with recent-frequency ranking, classic `z*` punctuation priority, HK standard glyphs, HKSCS coverage, and Associated Phrases Spacebar paging. |
| 8 | **Cangjie 5 (HK)** | `倉` | Hong Kong Cangjie 5 preserving HK glyph shapes (`裏`, `着`, `羣`, `啓`, `邨`, `滙`, `恒`, `麪`) and paired `<head>*<tail>` wildcards. |
| 9 | **5-Stroke** | `筆` | Supports standard `hspnz`, HK Cantonese `wsadz`, and right-hand `jklui` (`o` = `*` wildcard) simultaneously, plus opt-in G6/T5 **`uiojkl`** (`l` = `*`) and **G6 one-handed Numpad mode** (`78945 = 一丨丿丶乛`, `6 = *`, `.` delete/unlock, `0` lock for `1–9`, `+ / -` page) in **Preferences → Generic → 5-Stroke**. |
| 10 | **Orthodox Hanyu Pinyin (HK Traditional)** | `拼` | Orthodox Traditional Chinese Putonghua Hanyu Pinyin aligned with Hong Kong education standards (full-syllable single characters and 2–4 syllable vocabulary, strict `ü → v`, `'` divider, `kTGHZ2013` Putonghua readings + `kHKGlyph` HK forms, `Tab` tone cycling, opt-in `1–5` numeric tone-drill mode, Reverse Lookup, and User Phrase Editor support). |
| 11 | **Smart Phonetic (Bopomofo)** | `注` | Continuous Traditional Chinese Bopomofo Viterbi engine backed by 2026 McBopomofo + OpenFormosa corpus, with `BopomofoCorrection`. |
| 12 | **Traditional Phonetic (Bopomofo)** | `注` | Classic character-by-character Bopomofo with 5 keyboard layouts and optional Big5 or extended Unicode filter. |
| + | **Custom `.cin` Tables** | `泛` | Import UTF-8, UTF-16, or Big5/CP950 `.cin` tables in **Preferences → Generic** (or double-click `.cin` files) with live auto-compose, HKSCS Plane-2 (`𨋢`), and dynamic frequency ordering. |

### Everyday Ubuntu Linux Keyboard Shortcuts

| Shortcut | Action |
| :--- | :--- |
| `Super + Space` | Switch Ubuntu / GNOME input source to **KeyKey** |
| `Shift` *(tap, opt-in)* or `Caps Lock` *(opt-in)* | Toggle Chinese / English mode *(disabled by default so `Shift` never interferes with IDEs such as JetBrains Double-Shift; enable in Preferences → General)* |
| `Ctrl + \` | Cycle enabled KeyKey input methods |
| `1–9, 0` | Select candidate directly on every keystroke |
| `Space` | Send first / highlighted candidate *(default)* or page to next candidates *(configurable in Preferences → Cantonese)* |
| Floating Bar `[半/全]` or `Shift + Space` *(opt-in)* | Toggle full-width / half-width mode *(click `[半/全]` or GNOME top-bar menu by default; `Shift + Space` is disabled by default — enable in Preferences → General, with built-in held-Shift rollover protection)* |
| `Ctrl + 2..6` or `Shift + ←/→` + `Enter` | Save an inline custom Cantonese phrase on the fly |
| `Tab` | Split syllables manually (`斷詞`) in Smart Cantonese; cycle tones in Hanyu Pinyin |
| `Ctrl + Alt + .` | Open the 18-category **Symbol & Snippet Picker** |
| `Ctrl + Alt + ,` | Open the 46-key **Screen Punctuation Keypad** |
| `Ctrl + Alt + S` *(opt-in)* | Optional shortcut to toggle Traditional / Simplified Chinese (`OpenCC` TC→SC; disabled by default; Floating Bar `[繁]`/`[簡]` and GNOME top-bar menu always available) |
| `Ctrl + Alt + G` *(opt-in)* | Optional shortcut to repeat last committed text *(disabled by default)* |
| `Ctrl + 9` | Open inline **Evaluator** calculator (`=expr`) |
| `` ` `` *(opt-in)* | Optional **One-Key** menu *(disabled by default so backtick never interferes with coding or Markdown)* |

<details>
<summary><strong>Quick Try-It Examples (test in <code>Start KeyKey</code> or <code>keykey-pad</code>)</strong></summary>

<br />

| Type | Result |
| :--- | :--- |
| `mgoi` + Space | 唔該 |
| `neihou` + Space | 你好 |
| `hai` + Space | 係 |
| Mixed `tlw` | 苖 (Cangjie) / 銅鑼灣 (Cantonese) |
| Mixed `but` | 但係 (offline English translation) |
| Mixed `meeting` + `Enter` | meeting |
| RelaxHK `ngo` + `1` | 我 |
| Cangjie / Quick `a` + Space + `1` | 日 |
| Five-Stroke `hspnz` + Space | 札 |
| Hanyu Pinyin `wo` + Space | 我 |
| Hanyu Pinyin `dao` + `Tab` + Space | 刀 |
| Smart Phonetic `su3` + Space | 你 |
| Traditional Phonetic `su3` + `Enter` | 你 |

</details>

---

## Why KeyKey for Ubuntu Stands Apart

| Dimension | Traditional Linux Table IMEs | KeyKey for Ubuntu (`v1.2.2`, 2027) |
| :--- | :--- | :--- |
| **Architecture** | Fragmented schemas, external plugins, or X11-only overlays | **Native `.deb` (Ubuntu `amd64`/`arm64`) + `.rpm` (Fedora Workstation `x86_64`/`aarch64`)**, **IBus + GTK 3 + Cairo** (**X11 & Wayland**) + zero-crate pure-Rust engine |
| **Lexicon Memory** | Per-keystroke SQLite lookups or heavy startup loads | **`KKLM2026` (`KeyKeyLexicon.klm`, `45.34 MiB`)** zero-copy POSIX `mmap(PROT_READ, MAP_SHARED)` with FNV-1a verification and `< 1 ms` cold start |
| **User Storage & Durability** | Direct overwrites vulnerable to torn files | System **`libsqlite3` (WAL + immutable read-only fast path)** + full **POSIX atomic persistence** (`0600` mode preservation, `fsync`, atomic `rename`, parent-dir `fsync`) |
| **Cantonese & HK Suite** | Jyutping-only tables or missing HK glyph standards | **Continuous Smart Cantonese Viterbi** (*NewYale* default, *Yale*, *Sidney Lau*, *EduHK*, *Jyutping* last) + **RelaxHK** + **NewYale** + HK **Quick/Cangjie `3代` & `5代`** + **Mixed (Cangjie + Cantonese + EN)** + **5-Stroke G6** + Orthodox **Hanyu Pinyin (`漢語拼音`)** |
| **Desktop Polish & Security** | Hard to switch modes if bar is hidden; password field leaks | **Full GNOME Top-Bar `IBusPropList` menu** + **automatic `IBUS_INPUT_PURPOSE_PASSWORD` scrubbing** + 8-tab GTK 3 Preferences + **100% offline IME engine** |
| **Cross-Platform Parity** | Linux-only configs incompatible with Windows/macOS | **100% `.plist` & SQLite WAL schema compatibility** with [`KeyKeyWin`](https://github.com/keithligh/KeyKeyWin) & [`KeyKeyMac`](https://github.com/keithligh/KeyKeyMac) for effortless Windows ↔ macOS ↔ Ubuntu migration |
| **IP & Reproducibility** | Mixed Copyleft / non-commercial corpora | **MIT License**; **27 SHA-256-pinned permissive upstream datasets (11 sources)** + inline WHATWG HKSCS-2016 (`CC0-1.0`) + Keith Li's `Relaxhk.cin` (`MIT`) & `NewYale.cin` (`MIT` / `CC-BY-4.0`) |

---

## Under the Hood: Systems Architecture

<p align="center">
  <img src="docs/assets/architecture-overview.svg" alt="KeyKey for Ubuntu Systems Architecture: Reproducible 27-Dataset Lexicon Pipeline and Native Ubuntu IBus + GTK 3 + Pure-Rust Runtime" width="100%" />
</p>

1. **Zero-Crate Pure-Rust Linguistic Core (`EngineRust/`):** Memory-safe pure-Rust static library (`libkeykey_engine.a`, `0` external Cargo crates in [`EngineRust/Cargo.toml`](EngineRust/Cargo.toml)) compiled natively for `amd64`/`x86_64` and `arm64`/`aarch64`, using `linux_ffi.rs` backed exclusively by system `libsqlite3`, POSIX `mmap`, and ABI-stable GLib NFC (`libglib-2.0.so.0`) / `iconv` (CP950/Big5-HKSCS), with unified POSIX atomic persistence in `atomic_io.rs`.
2. **Zero-Copy `KeyKeyLexicon.klm` (`"KKLM2026"` v2, `45.34 MiB`):** Read-only POSIX `mmap` of `/usr/share/keykey/Databases/KeyKeyLexicon.klm` with bounds-checked slice reads, FNV-1a integrity verification, shared page cache, and sub-millisecond cold start.
3. **System `libsqlite3` WAL + POSIX Atomic Persistence:** Personal phrases (`~/.local/share/KeyKey/SmartMandarinUserData.db`) use WAL mode, lock-free `data_version` cross-process sync, and `file://...?immutable=1` read-only opens when no `-wal`/`-journal` exists; all `.plist`, imported `.cin`, custom dictionaries, and snippets write atomically via `atomic_io.rs` and `kk_linux_write_atomic` (preserving existing file modes, `fsync`, `rename`, and parent-directory `fsync`).
4. **Strict Offline `ibus-engine-keykey` & Wayland/X11 Hardening:** `/usr/libexec/ibus-engine-keykey` contains zero networking code; sibling-session reload deferral prevents focus changes from disrupting active composition; password fields (`IBUS_INPUT_PURPOSE_PASSWORD` / `PIN`) scrub cleanly without leaking commits across single-context, re-focus, and cross-client transitions; manual HTTPS update checks with mandatory `SHA256SUMS.txt` verification live exclusively inside `keykey-preferences`.

---

## Privacy and Clean-Room MIT Licensing

### Privacy Commitment
- **100% Offline IME Process:** `ibus-engine-keykey` contains zero networking code and opens zero sockets. Your keystrokes and personal phrases never leave your Ubuntu machine.
- **User-Initiated Update Checks Only:** `keykey-preferences` makes zero startup or background network requests; it checks GitHub Releases strictly when you click **Check for Updates**, verifying `SHA256SUMS.txt` before staging the `.deb` / `.rpm`.
- **Zero Telemetry, Transparent Local Storage:** No analytics, no ads, and no cloud sync daemons; user preferences and phrases live in plain XML `.plist` and local SQLite WAL files under `~/.local/share/KeyKey`.

### Reproducible 27-Artifact Permissive Corpus Pipeline (`Tools/BuildDatabase.py`)
Every lexicon build verifies **27 upstream plain-text datasets from 11 permissive open-source repositories** pinned by exact Commit SHA and SHA-256 (plus inline WHATWG HKSCS-2016 `CC0-1.0` and bundled `Relaxhk.cin` / `NewYale.cin`, with air-gapped `--from-source-only` support):

| Upstream Source | Files | License | Role in `KeyKeyLexicon.klm` |
| :--- | :---: | :---: | :--- |
| `openvanilla/OpenVanilla` | 6 | `MIT` | Classic Cangjie 3, Quick 3, Phonetic & punctuation `.cin` tables |
| `rime/rime-cantonese` (CanCLID) | 2 | `CC-BY-4.0` | Modern Hong Kong Cantonese characters and multi-character phrases |
| `yuetyam/jyutping` | 2 | `CC0-1.0` | Cantonese character frequency statistics and 5-Stroke table |
| `Jackchows/Cangjie5` | 1 | `MIT` | Hong Kong Cangjie 5 table (`Cangjie5_HK.txt`) |
| `openvanilla/McBopomofo` | 4 | `MIT` | 2026 Traditional Chinese Phonetic lexicon, phrases & frequency data |
| `chiakich/ChiaKey-Lexicon` (OpenFormosa CV25) | 1 | `CC0-1.0` / `CC-BY-4.0` | Traditional Chinese bigram language model |
| `BYVoid/OpenCC` | 5 | `Apache-2.0` | TC→SC conversion & Hong Kong standard variant tables (`HKVariants*.txt`) |
| `fcbond/hkcancor` | 1 | `CC-BY-4.0` | Hong Kong Cantonese Corpus (spoken frequencies & associated phrases) |
| `CTCPC` (via `pycantonese`) | 1 | `CC0-1.0` | Modern spoken Hong Kong Cantonese dialogue corpus |
| `CanCLID/expressions` | 3 | `CC0-1.0` | Everyday Hong Kong Cantonese idioms & abbreviations |
| `Unicode 16.0.0 Unihan` | 1 | `Unicode-3.0` | Orthodox Hanyu Pinyin readings (`kTGHZ2013`/`kMandarin`/`kHanyuPinlu`) & HK glyph standard (`kHKGlyph`) |
| Keith Li (`DataTables/Relaxhk.cin`) | 1 | `MIT` | Bundled RelaxHK Cantonese `.cin` table |
| Keith Li ([`keithligh/NewYale`](https://github.com/keithligh/NewYale), `DataTables/NewYale.cin`) | 1 | `MIT` / `CC-BY-4.0` | Bundled multi-habit NewYale Cantonese `.cin` table |

Copyleft (`GPL`/`LGPL`), `ODbL-1.0`, `CC-BY-SA`, Non-Commercial (`NC`), and legacy `BSD-3-Clause` sources are strictly excluded. Full upstream attributions and SHA-256 commit pins ship in [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) and inside **Preferences → About → View Notices…**.

---

## Building and Testing from Source

### Prerequisites
Ubuntu 24.04 LTS (or Fedora Workstation 41+), Rust (`1.85+`), and standard GTK 3 / IBus development packages:

```bash
# 0. Install build, GTK 3, IBus, and headless Wayland/IBus test dependencies (Ubuntu)
sudo apt-get update && sudo apt-get install -y \
  build-essential pkg-config cargo \
  libgtk-3-dev libibus-1.0-dev ibus libsqlite3-dev libglib2.0-dev \
  libx11-dev libxi-dev fonts-noto-cjk dpkg-dev gettext \
  python3 xvfb dbus-x11 weston xwayland x11-utils python3-gi gir1.2-ibus-1.0

# 1. Run pure-Rust linguistic core unit tests (118 tests)
cargo test --manifest-path EngineRust/Cargo.toml --lib

# 2. Build native Linux binaries (ibus-engine-keykey, keykey-preferences, keykey-setup, keykey-pad, keykey-cli)
./Tools/build-linux.sh

# 3. Package Ubuntu .deb and bare-filename SHA256SUMS.txt
./Packaging/ubuntu/build-deb.sh

# 4. Run full Linux smoke & integration suite (RelaxHK, zero raw fopen("w") & zero libicu audit, Weston + IBus e2e)
./Tools/smoke-linux.sh

# 5. Install locally for testing
sudo apt install ./dist/keykey_1.2.2_$(dpkg --print-architecture).deb
```

<details>
<summary><strong>Building &amp; packaging <code>.rpm</code> from source on Fedora Workstation 41+</strong></summary>

```bash
sudo dnf install -y \
  gcc make pkgconf-pkg-config cargo rust \
  gtk3-devel ibus-devel ibus sqlite-devel glib2-devel \
  libX11-devel libXi-devel rpm-build gettext python3 \
  google-noto-sans-cjk-ttc-fonts unifont-ttf-fonts desktop-file-utils shared-mime-info hicolor-icon-theme

cargo test --manifest-path EngineRust/Cargo.toml --lib
./Tools/build-linux.sh
./Packaging/fedora/build-rpm.sh
sudo dnf install ./dist/keykey-1.2.2-1.$(uname -m).rpm
```

</details>

<details>
<summary><strong>Repository Layout (<code>KeyKeyLinux/</code>)</strong></summary>

```text
KeyKeyLinux/
├── DataTables/        # Bundled Relaxhk.cin (MIT) & NewYale.cin (MIT / CC-BY-4.0)
├── Databases/         # Zero-copy memory-mapped KeyKeyLexicon.klm ("KKLM2026" v2)
├── EngineRust/        # Zero-crate pure-Rust core (atomic_io.rs, linux_ffi.rs, KeyKeyDbCooker)
├── include/           # Shared C FFI header (keykey_engine_ffi.h)
├── Linux/
│   ├── src/           # ibus_engine.c, kk_core.c, keykey_ui.c, keykey_prefs.c, keykey_setup.c, keykey_pad.c, keykey_cli.c
│   ├── include/       # keykey_linux.h, keykey_ui.h
│   ├── data/          # IBus component XML, .desktop launchers, MIME association, keykey.svg icon
│   └── po/            # zh_HK / zh_TW / zh_CN gettext translations
├── Packaging/
│   ├── ubuntu/        # .deb packaging script, DEBIAN control/maintainer scripts & uninstaller
│   └── fedora/        # Fedora Workstation .rpm spec & packaging script
├── Tools/             # build-linux.sh, smoke-linux.sh, asga-deb-gate.sh, BuildDatabase.py
└── docs/assets/       # Native Ubuntu screenshots, vector badges & systems architecture diagram
```

</details>

---

## Support KeyKey for Ubuntu

<p align="center">
  <a href="https://github.com/keithligh/KeyKeyLinux"><img src="docs/assets/badge-star-en.svg" alt="GitHub: Star This Project" height="24" /></a>&nbsp;
  <a href="https://github.com/keithligh/KeyKeyLinux/releases"><img src="docs/assets/badge-watch-en.svg" alt="Updates: Watch Releases" height="24" /></a>&nbsp;
  <a href="#our-story"><img src="docs/assets/badge-community-en.svg" alt="Heritage: Keep 我手寫我口 Alive" height="24" /></a>
</p>

If KeyKey for Ubuntu brings back the crisp typing flow you loved in classic KeyKey, or helps you write natural Cantonese on Linux, please click **Star** at the top-right of this GitHub repository! Also check out the Windows 11 edition at [`keithligh/KeyKeyWin`](https://github.com/keithligh/KeyKeyWin), the macOS edition at [`keithligh/KeyKeyMac`](https://github.com/keithligh/KeyKeyMac), and [`keithligh/NewYale`](https://github.com/keithligh/NewYale) — the multi-habit Hong Kong Cantonese romanization scheme purpose-built for the KeyKey family.

---

## Contributing

- **Upstream SSOT for Shared Core:** [`keithligh/KeyKeyWin`](https://github.com/keithligh/KeyKeyWin) is the single upstream Source of Truth for `EngineRust/`, `DataTables/`, and `Tools/BuildDatabase.py` (synced one-way from `KeyKeyWin` release tags). Open Issues and Pull Requests in `KeyKeyLinux` strictly for Linux-native frontend and packaging changes (`Linux/`, `IBus + GTK`, Wayland / X11, `.deb` and `.rpm`).
- **Read Before Contributing:** See **[`CONTRIBUTING.en.md`](CONTRIBUTING.en.md)** before opening an Issue or Pull Request. Contributors using AI coding agents should also read root **[`AGENTS.md`](AGENTS.md)**.

---

## Author

KeyKey for Ubuntu (`KeyKeyLinux`) created by **Keith Li**, follow me on [LinkedIn](https://www.linkedin.com/in/keithlihk/) or [keithli.com](https://keithli.com).

KeyKey for Ubuntu is shared openly under the MIT License in the hope that it serves users and fellow developers for the next 20+ years. You are warmly welcome to study, build upon, or fork this project. If you do, retaining the creator credit above alongside the MIT notice in [`LICENSE.txt`](LICENSE.txt) is very much appreciated.

---

## License

**MIT License** (see [`LICENSE.txt`](LICENSE.txt)). All KeyKey for Ubuntu source code is MIT-licensed, and all cooked lexicon inputs use strictly permissive datasets (`MIT`, `CC0-1.0`, `CC-BY-4.0`, `Apache-2.0`, `Unicode-3.0`; zero `BSD-3-Clause`); see [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) for complete upstream attributions and SHA-256 commit pins.

<sub>KeyKey for Ubuntu is an independent clean-room community open-source project and is not affiliated with, endorsed by, or sponsored by the Education Bureau (EDB) of the Hong Kong SAR Government, Canonical / Ubuntu, or Yahoo.</sub>

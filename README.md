<div align="center">
  <img src="docs/assets/keykey-logo.svg" alt="KeyKey for Ubuntu 標誌" width="108" height="108" />
  <h1>KeyKey for Ubuntu</h1>
  <p>
    <strong>經典 KeyKey 打字靈魂，為 Ubuntu Linux 原生重鑄。</strong><br />
    以<strong>粵語輸入優先</strong>，同時齊備<strong>全套 12 種繁體中文輸入法</strong>：內建連續整句<strong>智慧粵語</strong>、<strong>混合輸入（倉頡＋粵語＋英譯）</strong>、<strong>鬆馳耶魯</strong>、<strong>新耶魯</strong>、<strong>速成（三代及五代香港）</strong>、<strong>倉頡（三代及五代香港）</strong>、<strong>五筆畫</strong>、<strong>正統漢語拼音（香港繁體）</strong>、<strong>好打注音</strong>與<strong>傳統注音</strong>，另支援一鍵匯入 <strong><code>.cin</code> 自訂碼表</strong>，全套由零外部依賴、完全離線的<strong>純 Rust 引擎</strong>驅動。
  </p>

  <table>
    <tr>
      <td align="center">
        🖥️🍎 <strong>跨平台 KeyKey 家族三端同步！</strong> 需要 Windows 或 Mac 版本？立即前往 <strong><a href="https://github.com/keithligh/KeyKeyWin">KeyKey for Windows 11 (<code>KeyKeyWin</code>) →</a></strong> &nbsp;|&nbsp; <strong><a href="https://github.com/keithligh/KeyKeyMac">KeyKey for macOS (<code>KeyKeyMac</code>) →</a></strong><br />
        <sub>Windows 11、macOS 與 Ubuntu Linux 共用同一套純 Rust 核心、12 種輸入法、<code>.plist</code> 設定與個人詞庫 &nbsp;·&nbsp; 預設配搭 <a href="https://github.com/keithligh/NewYale"><strong>新耶魯 (NewYale)</strong></a> 粵語方案</sub>
      </td>
    </tr>
  </table>

  <p>
    <sub>KeyKey for Ubuntu (<code>KeyKeyLinux</code>) 由 <strong>Keith Li</strong> 創作，歡迎於 <a href="https://www.linkedin.com/in/keithlihk/">LinkedIn</a> 或 <a href="https://keithli.com">keithli.com</a> 追蹤我</sub>
  </p>

  <p>
    <strong>繁體中文</strong> &nbsp;|&nbsp; <a href="README.en.md"><strong>English</strong></a>
  </p>

  <p>
    <a href="https://github.com/keithligh/KeyKeyLinux/releases/latest"><img src="docs/assets/badge-release.svg" alt="最新版本 v1.2.2" height="24" /></a>
    <a href="https://github.com/keithligh/KeyKeyLinux"><img src="docs/assets/badge-star-zh.svg" alt="GitHub: 按 Star 支持專案" height="24" /></a>
    <a href="#下載及安裝"><img src="docs/assets/badge-platform.svg" alt="Linux (.deb 與 .rpm): Ubuntu 24.04+ 與 Fedora Workstation 41+" height="24" /></a>
    <a href="#內建輸入法與常用快捷鍵"><img src="docs/assets/badge-hk.svg" alt="內建輸入法：粵、混、速、倉、筆、拼、注、.cin" height="24" /></a>
    <a href="#核心系統架構"><img src="docs/assets/badge-rust.svg" alt="純 Rust 核心：零外部套件" height="24" /></a>
    <a href="#私隱保障與開源詞庫授權"><img src="docs/assets/badge-privacy.svg" alt="離線輸入法引擎、零追蹤" height="24" /></a>
    <a href="LICENSE.txt"><img src="docs/assets/badge-license.svg" alt="MIT 開源授權" height="24" /></a>
    <a href="README.en.md"><img src="docs/assets/badge-lang-en.svg" alt="README: English" height="24" /></a>
  </p>

  <p>
    <a href="#熱門功能一覽現已內建"><strong>熱門功能一覽</strong></a> &nbsp;·&nbsp;
    <a href="#下載及安裝"><strong>下載及安裝</strong></a> &nbsp;·&nbsp;
    <a href="#支援香港教育標準的正統漢語拼音輸入法"><strong>漢語拼音（香港教育標準）</strong></a> &nbsp;·&nbsp;
    <a href="#windowsmacos-版本與新耶魯生態"><strong>跨平台與新耶魯</strong></a> &nbsp;·&nbsp;
    <a href="#初心與理念">初心與理念</a> &nbsp;·&nbsp;
    <a href="#介面與工具預覽">介面預覽</a> &nbsp;·&nbsp;
    <a href="#內建輸入法與常用快捷鍵">輸入法與快捷鍵</a> &nbsp;·&nbsp;
    <a href="#為何選擇-keykey-for-ubuntu">為何選擇 KeyKey</a> &nbsp;·&nbsp;
    <a href="#核心系統架構">系統架構</a> &nbsp;·&nbsp;
    <a href="#私隱保障與開源詞庫授權">開源授權</a> &nbsp;·&nbsp;
    <a href="#從原始碼編譯與測試">從原始碼編譯</a> &nbsp;·&nbsp;
    <a href="#參與貢獻">參與貢獻</a> &nbsp;·&nbsp;
    <a href="#支持與推廣">支持專案</a> &nbsp;·&nbsp;
    <a href="#作者">作者</a>
  </p>

  <br />
  <img src="docs/assets/hero-showcase.png" alt="KeyKey for Ubuntu 原生 IBus + GTK 3 + Cairo 介面預覽：多主題浮動狀態列、淺色智慧粵語、經典紫黑混合輸入、深色離線英譯查字、18 分類符號表及新耶魯反查提示" width="100%" />
</div>

<br />

## 熱門功能一覽（現已內建）

大家最常查詢的實用功能全部已經透過 Windows、macOS 與 Linux 共用的純 Rust 核心（`EngineRust/`）**原裝內建於 `KeyKeyLinux`（`v1.2.2`）**，100% 完全離線，毋須額外外掛：

1. **全套 12 種繁體中文輸入法 ＋ 自訂 `.cin` 碼表：** 除**智慧粵語**、**混合輸入**、**鬆馳耶魯**與**新耶魯**外，原生完整支援**速成三代**、**速成五代（香港）**、**倉頡三代**、**倉頡五代（香港）**、**五筆畫**、**正統漢語拼音（香港繁體）**、**好打注音**、**傳統注音**與一鍵匯入自訂 `.cin` 碼表，讓慣用各類繁體輸入法的用家在 Linux（`IBus + GTK 3`，同時支援 **X11 與 Wayland**）一樣順手使用。
2. **入英出中／粵（打英文直出粵語與繁體中文）：** 於 Linux GTK 偏好設定（`keykey-preferences`）打開 **「偏好設定 → 一般」** 或 **「偏好設定 → 倉頡/速成」**，勾選 **「打英文單字直出粵語／繁體翻譯候選（如 but → 但係、forget → 唔記得、lift → 𨋢）」** 即可全域啟用；同時支援**速成、倉頡、智慧粵語、漢語拼音及五筆畫**（混合輸入則預設常駐開啟）。輸入 `apple → 蘋果`、`forget → 唔記得`、`but → 但係`、`lift → 𨋢` 即於候選窗顯示附帶 `· 英譯` 標籤的譯詞；內建超過 **2,000 筆離線詞條**，並可於同頁點按 **「匯入詞表...」** 匯入自訂英譯詞表（`~/.local/share/KeyKey/CustomEnglishTranslation.txt`，支援 UTF-8、UTF-16 與 Big5）。
3. **混合輸入（徽章 `混`）：** 免切換同時支援**倉頡三代＋香港五代雙碼輸入**（可自訂優先世代，並於精確碼後提供 3–4 碼前綴補完及剩餘字根提示，例如 `喿 (+木)`、`頡 (+金)`）、**口語粵語輸入**（沿用智慧粵語拼音方案）、**離線英譯候選**（`· 英譯`），以及無縫輸入網址、電郵、英數混合詞與時間數字（如 `www.gov.hk`、`gpt4`、`12:30`），按 `Enter` 隨時送出英文原文。
4. **聯想詞與選用「空白鍵翻頁」（`v1.1.4`）：** 於 **「偏好設定 → 一般」** 或 **「偏好設定 → 倉頡/速成」** 開啟 **「啟用聯想詞 (Shift + 1..9)」**，內建**廣東話口語優先（預設）**與**傳統書面語**兩套詞庫，支援匯入自訂聯想詞表（`CustomAssociatedPhrases.txt`），並新增選用 **「按空白鍵翻頁聯想詞（多頁時翻至下一頁）」**（`AssociatedPhraseSpacePages`，預設關閉；多頁聯想詞可按空白鍵循環翻頁，單頁聯想詞或停用時則維持關閉聯想窗並直接輸入空白）。
5. **候選字詞旁顯示粵拼與聲調（`v1.1.4`）：** 於 **「偏好設定 → 粵語」** 勾選選用 **「候選字詞旁顯示粵拼與聲調（如 hoeng1 gong2）」**（`ShowCantonesePronunciation`，預設關閉），同時支援直式與橫式候選窗及全部 5 種粵語方案（新耶魯、耶魯、劉錫祥、教院、粵拼），自動辨別破音字（例如 `haang → 行 haang4`、`hong → 行 hong4`）與複合詞變調（例如 `阿爸阿媽 aa3 baa4 aa3 maa1`），可與 `· 英譯` 並存，同時保持送出文字乾淨不含拼音標註。
6. **原生 Linux 桌面深度整合：** 透過 XDG Desktop Portal 與 GNOME `GSettings` 自動跟隨系統深色／淺色主題（另備淺色、深色與經典 KeyKey 紫黑主題），完整支援 **X11 與 Wayland** 下的 IBus + GTK 3 浮動視窗、GNOME 頂部列完整輸入法選單、密碼欄位自動清除保護，以及預設零衝突的安全快捷鍵（單按 `Shift`、`Caps Lock`、`Shift + Space` 與反引號 `` ` `` 預設均停用，不干擾 IDE、Markdown 或終端機）。

> [!TIP]
> 想先看實際 Linux GTK 偏好設定與候選視窗畫面？可跳至下方 **[介面與工具預覽](#介面與工具預覽)**，或直接瀏覽 **[12 種內建輸入法完整列表](#內建輸入法與常用快捷鍵)**。

---

## 初心與理念

**KeyKey for Ubuntu（`KeyKeyLinux`）源於一份熱愛，是 [`KeyKeyWin`](https://github.com/keithligh/KeyKeyWin) 與 [`KeyKeyMac`](https://github.com/keithligh/KeyKeyMac) 的原生 Ubuntu Linux（`amd64` 與 `arm64`）姊妹版本。** 過去近二十年，無數用家鍾愛經典 KeyKey，不是因為它花巧，而是因為它恰如其分：反應迅捷、浮動列清爽自然、候選字排序貼心順手、自訂 `.cin` 碼表隨插即用。

同時，我們亦希望透過順手自然的粵語輸入法，**守護並傳承粵語「我手寫我口」的書寫藝術**。能夠隨心所欲地打出日常粵語（如 `唔該晒`、`喺邊度`、`屋企`、`傾偈`），是粵語使用者珍貴的語言文化與生活印記。KeyKey for Ubuntu 在齊備全套繁體中文輸入法（混合輸入、速成、倉頡、五筆畫、漢語拼音、注音與自訂 `.cin`）的基礎上，堅持以粵語輸入為先，讓粵語用家在 Ubuntu Linux 桌面同樣可以毫無阻礙地寫出自己的聲音。

**由零開始的淨室（Clean-Room）原生重構，並非分支（Fork），為未來二十年而建。** KeyKey for Ubuntu 共用 `KeyKeyWin` 與 `KeyKeyMac` 零外部依賴的純 Rust 語言引擎（`EngineRust/`）與 `"KKLM2026"` 零拷貝共享記憶體詞庫，配搭原生 **IBus（`libibus-1.0`）**、**GTK 3 + Cairo/Pango** 非搶焦點浮動視窗、GNOME 頂部列 `IBusPropList` 輸入法選單、八個分頁原生 GTK 3 偏好設定（`keykey-preferences`）、引導設定精靈（`keykey-setup`），以及系統內建 `libsqlite3` WAL 個人詞庫與 POSIX 原子落盤機制（`fsync` + 原子 `rename` + 上層目錄 `fsync`）。除 Ubuntu LTS（`.deb`）外，亦提供原生 **Fedora Workstation（GNOME + IBus）`.rpm`** 安裝包。

<p align="center">
  <a href="https://github.com/keithligh/KeyKeyLinux"><img src="docs/assets/star-banner-zh.svg" alt="請在 GitHub 右上角點按 Star 支持 KeyKey for Ubuntu" width="100%" /></a>
</p>

---

## 熟悉手感，粵語優先的全套繁體中文體驗

- **貼近香港日常口語的智慧粵語、鬆馳耶魯與新耶魯：** 支援連續多字詞整句輸入，內建**新耶魯（NewYale，跨習慣融合預設）**、**耶魯粵語（Yale）**、**劉錫祥（Sidney Lau）**、**教院拼音（EduHK）**及**香港粵拼（LSHK Jyutping，永遠排於最後）**，並原封隨附作者 Keith Li 個人持續修訂的**鬆馳耶魯（RelaxHK）** `.cin`（`11,671` 筆）與跨習慣單字碼表**新耶魯（NewYale）**（源自 [`keithligh/NewYale`](https://github.com/keithligh/NewYale)，`179,651` 筆）。
- **齊備所有香港與經典 KeyKey 輸入法：** 隨時切換經典 **速成三代**、**倉頡三代**、**速成五代（香港）**、**倉頡五代（香港）**、**混合輸入（倉頡＋粵語＋英譯，徽章 `混`）**、**五筆畫**（同時支援 `hspnz`、`wsadz` 及 `jklui`，另附可選六碼／T5 `uiojkl` 與 G6 數字小鍵盤單手模式）、**正統漢語拼音（香港繁體）**、**好打注音**與**傳統注音**，並可於 **偏好設定 → 一般** 或 **倉頡／速成** 開啟全域 **離線英譯粵語／繁體候選**（如 `but → 但係`、`forget → 唔記得`、`lift → 𨋢`，亦支援匯入 `CustomEnglishTranslation.txt`），完整保留香港繁體標準字形（`裏`、`着`、`羣`、`啓`、`峯`、`污`、`衞`、`綫`、`邨`、`滙`、`恒`、`麪`、`菓`、`鈎`）及 HKSCS 第二平面字元（如 `𨋢`），零 PUA 豆腐亂碼。
- **一鍵匯入自訂 `.cin` 碼表：** 於 **偏好設定 → 通用** 匯入 UTF-8、UTF-16 或 Big5/CP950 `.cin` 表格（或於檔案管理員直接雙擊 `.cin` 檔案），支援即時組字、原子安全寫入與動態詞頻排序。
- **原生 Linux 桌面（Ubuntu `.deb` + Fedora Workstation `.rpm`，`amd64`/`x86_64` 與 `arm64`/`aarch64`，X11 & Wayland），100% 離線輸入法引擎：** 支援 *跟隨 Linux 系統主題*、*淺色*、*深色* 與 *經典 KeyKey 紫黑主題*；完整整合 GNOME 頂部列 IBus 屬性選單（即使隱藏浮動語言列仍可切換子輸入法與反查編碼）及密碼欄位自動清除保護（`IBUS_INPUT_PURPOSE_PASSWORD`）；在 Firefox、Chrome、LibreOffice、VS Code、JetBrains IDE 與終端機同樣流暢，**打字全程零聯網、零遙測追蹤，並與 Windows 版 `KeyKeyWin` 及 macOS 版 `KeyKeyMac` 完全相容 `.plist` 設定與個人詞庫**。

---

## 支援香港教育標準的正統「漢語拼音」輸入法

KeyKey for Ubuntu 繼續堅持以 **智慧粵語（新耶魯 `NewYale`）** 作為預設輸入法；同時，為方便香港學生、教師、學校及習慣以普通話拼音書寫香港繁體中文的 Linux 用家，KeyKey for Ubuntu 亦隨附獨立的一級繁體中文 **漢語拼音（`HanyuPinyin`，狀態徽章 `拼`）** 輸入法。我們期望以謙卑務實的開源社群力量，為日常課堂練習、功課撰寫與文件輸入多提供一個安靜、準確且完全離線的原生 Ubuntu 選擇。

- **嚴格依循《漢語拼音方案》正統拼寫：** 支援單字及 2 至 4 字標準詞語全拼輸入，組字區清晰顯示分節拼音，並支援分段漸進上屏。嚴格區分 `ü`（打 `v`：`nv → 女`、`lv → 綠`、`nve → 虐`、`lve → 略`）與 `u`（`nu`、`lu`），依標準省略 `j/q/x/y` 後的兩點（`ju/qu/xu/yu`），支援隔音符號 `'`（`xi'an → 西安`、`qi'e → 企鵝`），預設支援 `1–9` 直接選字及 `Tab` 即時切換聲調，並可於 **偏好設定 → 拼音／注音** 開啟 **「以數字鍵 1–5 輸入聲調」** 正音練習模式（涵蓋課本「一」「不」變調）。不設簡拼或模糊音捷徑，專心配合標準聲韻母、聲調與繁體字形辨識練習。
- **對齊香港教育課程普通話讀音與香港繁體字形：** 詞庫建基於經 SHA-256 校驗的寬鬆授權開源語料（Unicode 16.0.0 `Unihan.zip` 與 `OpenCC` `HKVariants`），以《通用規範漢字字典》（`kTGHZ2013`）與《普通話異讀詞審音表》為普通話標準讀音基準（如 `laji → 垃圾`、`xingqi → 星期`、`qi'e → 企鵝`、`weifeng → 微風`、`woniu → 蝸牛`、`baokuo → 包括`、`yeti → 液體`），並依香港《常用字字形表》（`kHKGlyph`）與《香港小學學習字詞表》優先呈現香港規範繁體字形（如 `衞生`、`麪包`、`裏面`、`温暖`、`路線`、按讀音區分 `着` 與 `著`，以及 `邨`、`埗`、`鰂`、`八達通`、`課室` 等香港生活詞彙）與香港書面引號「」／『』。
- **開箱即用，與 Ubuntu 桌面體驗無縫銜接：** GNOME 頂部列輸入法選單、浮動狀態列、`Ctrl + \` 切換、「偏好設定 → 拼音／注音」、「反查漢語拼音」（完整顯示一至四聲與輕聲標調）、一點通 `` `p<拼音> `` 反查及「偏好設定 → 詞庫」漢語拼音自訂詞彙管理均已完整整合；完全離線運作，零追蹤、零廣告，適合家庭與校園 Linux 電腦使用。

---

## 下載及安裝

> [!TIP]
> **同時使用 Windows 11 或 Mac？** 我們亦提供原生跨平台姊妹正式版：**[前往下載 KeyKey for Windows 11（`keithligh/KeyKeyWin`）→](https://github.com/keithligh/KeyKeyWin)** &nbsp;|&nbsp; **[前往下載 KeyKey for macOS（`keithligh/KeyKeyMac`）→](https://github.com/keithligh/KeyKeyMac)**（三平台共用 `.plist` 設定與 SQLite 個人詞庫，隨時直接搬移備份）。

**Ubuntu 24.04 LTS 或更新版本（主要一級支援，原生 `amd64` 與 `arm64` `.deb`）及 Fedora Workstation 41+（GNOME + IBus，原生 `x86_64` 與 `aarch64` `.rpm`）：**

| 系統／安裝檔案 | 說明 | 檔案大小 |
| :--- | :--- | ---: |
| **[`keykey_1.2.2_amd64.deb`](https://github.com/keithligh/KeyKeyLinux/releases/download/v1.2.2/keykey_1.2.2_amd64.deb)** | **Ubuntu 推薦：** 64 位元 Intel / AMD 桌面及手提電腦原生 Ubuntu `.deb` 安裝包 | `~21.9 MiB` |
| **[`keykey_1.2.2_arm64.deb`](https://github.com/keithligh/KeyKeyLinux/releases/download/v1.2.2/keykey_1.2.2_arm64.deb)** | **Ubuntu ARM64：** 適用於 ARM 筆電／工作站、Raspberry Pi 5 及 Apple Silicon Ubuntu 虛擬機 | `~22.4 MiB` |
| **[`keykey-1.2.2-1.x86_64.rpm`](https://github.com/keithligh/KeyKeyLinux/releases/download/v1.2.2/keykey-1.2.2-1.x86_64.rpm)** | **Fedora Workstation（GNOME + IBus）：** 64 位元 Intel / AMD 原生 `.rpm` 安裝包 | `~14.7 MiB` |
| **[`keykey-1.2.2-1.aarch64.rpm`](https://github.com/keithligh/KeyKeyLinux/releases/download/v1.2.2/keykey-1.2.2-1.aarch64.rpm)** | **Fedora Workstation ARM64（GNOME + IBus）：** 原生 `aarch64` `.rpm` 安裝包 | `~14.5 MiB` |
| [所有版本（`v1.2.2`）](https://github.com/keithligh/KeyKeyLinux/releases/latest) | 版本更新紀錄與 [`SHA256SUMS.txt`](https://github.com/keithligh/KeyKeyLinux/releases/download/v1.2.2/SHA256SUMS.txt)（`.deb` + `.rpm` SHA-256 校驗值） | - |

> [!NOTE]
> **Fedora 支援範圍說明：** `.rpm` 安裝包專為標準 **Fedora Workstation（GNOME + IBus）** 而設，與 Ubuntu LTS 共用同一套 GNOME + IBus + GTK 3 體驗；非 GNOME 桌面分支（如 KDE Plasma / Fcitx5、Sway 或不可變 `rpm-ostree` 系統）目前不在正式支援範圍內。Ubuntu LTS（`.deb`）維持主要一級測試平台。

### 3 步完成 Ubuntu / Fedora 桌面安裝

1. **下載並雙擊安裝包：**
   - **Ubuntu：** 前往 [GitHub Releases](https://github.com/keithligh/KeyKeyLinux/releases/latest) 下載 `keykey_1.2.2_amd64.deb`（或 `keykey_1.2.2_arm64.deb`），在檔案管理員中雙擊並透過 Ubuntu 軟件中心按「**安裝**」。
   - **Fedora Workstation（GNOME）：** 下載 `keykey-1.2.2-1.x86_64.rpm`（或 `keykey-1.2.2-1.aarch64.rpm`），雙擊以 GNOME Software 安裝，或在終端機執行 `sudo dnf install ./keykey-1.2.2-1.x86_64.rpm`。
2. **開啟「KeyKey 偏好設定」並完成首次設定精靈：** 安裝完成後，應用程式列表只會顯示單一清爽的 **KeyKey 偏好設定** 圖示（首次安裝亦會自動啟動設定精靈；亦可右鍵點按圖示選擇 **設定精靈** / **打字練習**，或在偏好設定底部直接點按 **「設定精靈...」** 與 **「試打區」**）。先點按 **只試打** 輸入 `mgoi` 再按 `1`（或 `Enter`），立即體驗打出 **唔該**；再按 **開始使用** 將 KeyKey 加入 GNOME / Ubuntu 輸入來源。
3. **隨時按 `Super + Space` 切換至 KeyKey：** 在任何應用程式視窗均可直接打字。若 KeyKey 暫時未出現於頂部列輸入來源清單，登出再登入一次，然後開啟 **KeyKey 偏好設定** 點按底部的 **設定精靈...** 再按 **再檢查一次** 即可。

### 更新與乾淨解除安裝

- **應用程式內手動檢查更新：** 點按浮動語言列 `⚙`（或 GNOME 頂部列 KeyKey 選單）→ **檢查更新…**，或前往 **偏好設定 → 關於 → 立即檢查更新**。`keykey-preferences` 僅於您主動點按時透過 HTTPS 查詢 GitHub Releases，依系統（`/etc/os-release`）自動選擇對應 `.deb` 或 `.rpm`、嚴格核對 `SHA256SUMS.txt` 並原子暫存新版安裝包，升級完整保留 `~/.local/share/KeyKey` 個人詞庫與自訂 `.cin` 碼表。
- **乾淨解除安裝：** 桌面用家可隨時於 Ubuntu 軟件中心或 GNOME Software 移除 **KeyKey**；個人詞庫與設定預設會安全保留在 `~/.local/share/KeyKey`。

<details>
<summary><strong>終端機 <code>apt</code> / <code>dnf</code> 一鍵安裝、驗證雜湊與完整解除安裝指令</strong></summary>

<br />

- **Ubuntu — 驗證 SHA-256 並以 `apt` 安裝（`amd64`）：**
  ```bash
  sha256sum -c SHA256SUMS.txt --ignore-missing
  sudo apt install ./keykey_1.2.2_amd64.deb
  ```
- **Fedora Workstation — 驗證 SHA-256 並以 `dnf` 安裝（`x86_64`）：**
  ```bash
  sha256sum -c SHA256SUMS.txt --ignore-missing
  sudo dnf install ./keykey-1.2.2-1.x86_64.rpm
  ```
- **移除（Ubuntu / Fedora）或透過原始碼解除安裝腳本：**
  ```bash
  # Ubuntu：
  sudo apt remove keykey
  # Fedora Workstation：
  sudo dnf remove keykey
  # 或若從原始碼安裝：
  ./Packaging/ubuntu/uninstall.sh
  # 若要一併徹底清除 ~/.local/share/KeyKey 個人詞庫與設定：
  ./Packaging/ubuntu/uninstall.sh --purge-user-data
  ```

</details>

---

## Windows、macOS 版本與新耶魯生態

| 姊妹開源專案 | 平台／定位 | 為何與 KeyKey for Ubuntu 完美配搭 |
| :--- | :--- | :--- |
| **[`keithligh/KeyKeyWin`](https://github.com/keithligh/KeyKeyWin)** | **Windows 11 原生姊妹版**（`x64` 與 `WOW64 x86` TSF + Direct2D，上游主線） | 同時使用 Windows 電腦，或想推薦給身邊的 Windows 親友與同事？**[`KeyKeyWin`](https://github.com/keithligh/KeyKeyWin)** 與 `KeyKeyLinux` 共用同一套零外部依賴純 Rust 核心、`"KKLM2026"` 零拷貝詞庫、12 種內建輸入法、`.plist` 偏好設定與 `SmartMandarinUserData.db` SQLite WAL 個人詞庫（`%APPDATA%\KeyKey` ↔ `~/.local/share/KeyKey` 無縫搬移）。 |
| **[`keithligh/KeyKeyMac`](https://github.com/keithligh/KeyKeyMac)** | **macOS 原生通用姊妹版**（Apple Silicon `arm64` 與 Intel `x86_64` `InputMethodKit` + AppKit） | 同時使用 Mac 電腦？**[`KeyKeyMac`](https://github.com/keithligh/KeyKeyMac)**（macOS 13 Ventura+）與 `KeyKeyLinux` 維持 100% 相同的打字邏輯、外觀主題與個人詞庫結構（`~/Library/Application Support/KeyKey` ↔ `~/.local/share/KeyKey` 直接互通）。 |
| **[`keithligh/NewYale`](https://github.com/keithligh/NewYale)** | **新耶魯（`NewYale`）香港粵語方案及 `.cin` 碼表**（收錄 `27,050` 漢字及 HKSCS） | **[`NewYale`（新耶魯）](https://github.com/keithligh/NewYale)** 是**專為配搭 KeyKey 家族（Windows／macOS／Ubuntu）而淨室研發**的多習慣香港粵語拼音方案，同時驅動連續整句**智慧粵語**（預設方案）及內建 **`NewYale.cin`** 單字碼表的離線動態詞頻學習。免打聲調數字 `1–6`，自然融合**耶魯拼音**、**香港身份證與街牌英文拼法**（`gwaan`／`kwan`／`guan` 皆直出 `關`）、**劉錫祥**、**教院**、**廣東**及單步口語**懶音**。 |

---

## 介面與工具預覽

以下所有截圖均直接擷取自 KeyKey for Ubuntu 原生 **GTK 3 + Cairo / Pango** `IBus` 輸入法浮動介面與八個分頁 `keykey-preferences` 偏好設定程式。

### 原生螢幕輔助工具、橫式候選字列與多主題浮動狀態列

<p align="center">
  <img src="docs/assets/ibus-tools-showcase.png" alt="KeyKey for Ubuntu 46 鍵螢幕標點符號鍵盤、18 分類符號表、經典紫黑橫式候選字列與淺色／經典紫黑／深色浮動狀態列" width="100%" />
</p>

<p align="center">
  <sub><strong>上排：</strong>46 鍵 QWERTY 螢幕標點符號鍵盤（<code>Ctrl + Alt + ,</code>）與 18 分類符號與罐頭訊息表（<code>Ctrl + Alt + .</code>） · <strong>中排：</strong>經典 KeyKey 紫黑橫式 10 鍵候選字列 · <strong>下排：</strong>淺色、經典紫黑與深色浮動狀態列（支援 GNOME 頂部列 IBus 選單同步切換）。</sub>
</p>

### 偏好設定與個人化調整（`keykey-preferences` — 8 個原生分頁）

<table>
  <tr>
    <td width="50%" align="center">
      <img src="docs/assets/prefs-cantonese.png" alt="KeyKey for Ubuntu 智慧粵語設定分頁" width="100%" /><br />
      <sub><strong>智慧粵語（<code>粵語</code>）：</strong>切換新耶魯（預設）／耶魯／劉錫祥／教院／粵拼、香港懶音容錯、首字母簡拼／混拼、空白鍵功能與 <code>v1.1.4</code> 候選字詞旁顯示粵拼與聲調選項。</sub>
    </td>
    <td width="50%" align="center">
      <img src="docs/assets/prefs-cangjie.png" alt="KeyKey for Ubuntu 倉頡與速成五代及三代設定分頁" width="100%" /><br />
      <sub><strong>倉頡與速成（<code>倉頡/速成</code>）：</strong>獨立管理經典三代與香港五代設定、萬用字元（<code>*</code> / <code>?</code>）、<code>BIG5-HKSCS</code> 篩選、混合輸入世代優先、英譯候選與聯想詞空白鍵翻頁。</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="docs/assets/prefs-generic-cin.png" alt="KeyKey for Ubuntu 通用形碼與自訂 .cin 碼表管理分頁" width="100%" /><br />
      <sub><strong>通用與自訂 <code>.cin</code> 管理（<code>通用</code>）：</strong>統一管理鬆馳耶魯、新耶魯與內建香港形碼模組，支援一鍵匯入自訂 <code>.cin</code> 表格與動態字頻排序（MRU）。</sub>
    </td>
    <td width="50%" align="center">
      <img src="docs/assets/prefs-appearance.png" alt="KeyKey for Ubuntu 外觀主題與即時候選字預覽分頁" width="100%" /><br />
      <sub><strong>外觀與即時預覽（<code>外觀</code>）：</strong>支援 GNOME／XDG Portal 自動跟隨深色主題、淺／深色與經典 KeyKey 紫黑配色、直／橫式候選窗、自訂色彩與即時 Cairo 預覽。</sub>
    </td>
  </tr>
</table>

---

## 內建輸入法與常用快捷鍵

### 12 種內建輸入法 + 無限擴充自訂 `.cin` 碼表

| # | 輸入法 | 徽章 | 特色與核心能力 |
| :---: | :--- | :---: | :--- |
| 1 | **智慧粵語** | `粵` | 連續多音節 Viterbi 引擎，支援**新耶魯（預設）**、**耶魯**、**劉錫祥**、**教院**及**香港粵拼（永遠排最後）**；預設新耶魯內建單步口語懶音容錯、每鍵即時 `1–9, 0` 選字、漸進選詞、10 秒反查提示，以及 `v1.1.4` 選用候選字詞旁顯示粵拼與聲調（`hoeng1 gong2`）。 |
| 2 | **混合輸入（倉頡＋粵語＋英譯）** | `混` | 免切換同時輸入三代＋香港五代雙碼倉頡（可選優先世代，具 3–4 碼前綴補完與 `(+字根)` 餘碼提示，如 `喿 (+木)`、`頡 (+金)`）、粵語連續拼音（沿用智慧粵語方案）、離線英譯粵語／繁體（如 `apple → 蘋果`、`but → 但係`、`forget → 唔記得`、`lift → 𨋢`）及網址／電郵／數字直打（`www.gov.hk`、`gpt4`、`12:30`），候選窗清楚標註來源標籤（`倉`／`粵`／`英譯`／`EN`），按 `Enter` 直出英文原文。 |
| 3 | **鬆馳耶魯（RelaxHK）** | `鬆` | 作者 Keith Li 基於耶魯個人修訂的 `.cin` 碼表（`DataTables/Relaxhk.cin`，`11,671` 筆，原封隨附），支援寬鬆懶音拼法、前綴補完連貫（`cheu`/`cheun` → `cheung`）與常用字置頂（MRU）。 |
| 4 | **新耶魯（NewYale）** | `耶` | 隨附跨習慣香港粵語單字 `.cin`（`DataTables/NewYale.cin`，源自 [`keithligh/NewYale`](https://github.com/keithligh/NewYale)，`179,651` 筆），保留高達 `4,096` 筆精確同音字候選。 |
| 5 | **速成三代** | `速` | 經典 KeyKey 三代速成（預設 `BIG5-HKSCS` 字集），經 NFC 去重與零 PUA 豆腐字處理，具獨立三代偏好設定，並可共用聯想詞與離線英譯候選。 |
| 6 | **倉頡三代** | `倉` | 經典 KeyKey 三代倉頡（預設 `BIG5-HKSCS` 字集），承襲傳統首選字序、支援 `*` / `?` 萬用字元與零 PUA 豆腐字處理。 |
| 7 | **速成五代（香港）** | `速` | 正宗香港五代速成，支援動態常用字置頂、經典 `z*` 標點優先、香港標準字形、HKSCS 與聯想詞空白鍵翻頁。 |
| 8 | **倉頡五代（香港）** | `倉` | 香港倉頡五代，保留香港字形寫法（`裏`、`着`、`羣`、`啓`、`邨`、`滙`、`恒`、`麪`）與 `<首碼>*<尾碼>` 萬用字元。 |
| 9 | **五筆畫** | `筆` | 同時支援標準 `hspnz`、香港粵語 `wsadz` 及 `jklui`（`o` 為 `*` 萬用字元），並可於 **偏好設定 → 通用 → 五筆畫** 啟用六碼／T5 **`uiojkl`**（`l` 為 `*`）與 **G6 數字小鍵盤單手模式**（`78945 = 一丨丿丶乛`、`6 = *`、`.` 刪筆／返回、`0` 鎖定 `1–9` 選字、`+ / -` 翻頁）。 |
| 10 | **正統漢語拼音（香港繁體）** | `拼` | 支援香港教育標準的正統普通話繁體漢語拼音（全拼單字及 2–4 字標準詞語），嚴格 `ü → v`（`nv`/`lv`/`nve`/`lve`）與 `'` 隔音符號，以《通用規範漢字字典》與香港《常用字字形表》為讀音及字形基準，支援 `Tab` 切換聲調、可選 `1–5` 數字聲調練習模式、反查漢語拼音及詞庫自訂詞管理。 |
| 11 | **好打注音** | `注` | 連續整句繁體中文注音 Viterbi 引擎，採用 2026 McBopomofo + OpenFormosa 語料，支援 5 種鍵盤排列與注音文自動校正。 |
| 12 | **傳統注音** | `注` | 經典逐字繁體注音，支援 5 種鍵盤排列與可選 Big5 或 Unicode 擴展字集篩選。 |
| + | **自訂 `.cin` 碼表** | `泛` | 於 **偏好設定 → 通用**（或直接雙擊 `.cin` 檔案）匯入 UTF-8、UTF-16 與 Big5/CP950 `.cin` 表格，支援即時組字、HKSCS 第二平面字元（`𨋢`）與動態詞頻學習。 |

### Ubuntu Linux 日常快捷鍵

| 快捷鍵 | 功能說明 |
| :--- | :--- |
| `Super + Space` | 切換 Ubuntu / GNOME 輸入來源至 **KeyKey** |
| `Shift` *（單擊，選用）* 或 `Caps Lock` *（選用）* | 切換中文／英文模式 *（預設停用，絕不干擾 JetBrains IDE 雙擊 `Shift` 等開發者快捷鍵；可於「偏好設定 → 一般」啟用）* |
| `Ctrl + \` | 循環切換已啟用的 KeyKey 輸入法模組 |
| `1–9, 0` | 每鍵即時 10 鍵選取候選字詞 |
| `Space` | 送出首選／反白候選字 *（預設）* 或翻頁 *（可於「偏好設定 → 粵語」自訂）* |
| 浮動列 `[半/全]` 或 `Shift + Space` *（選用）* | 切換全形／半形模式 *（預設請點按浮動列 `[半/全]` 或頂部列選單；`Shift + Space` 預設停用，可於「偏好設定 → 一般」啟用，並內建按住 Shift 連打防誤觸保護）* |
| `Ctrl + 2..6` 或 `Shift + ←/→` + `Enter` | 打字途中即時儲存個人粵語詞彙 |
| `Tab` | 智慧粵語手動斷詞分節；漢語拼音即時切換聲調 |
| `Ctrl + Alt + .` | 開啟 18 分類 **符號與罐頭訊息表** |
| `Ctrl + Alt + ,` | 開啟 46 鍵 **螢幕標點符號鍵盤** |
| `Ctrl + Alt + S` *（選用）* | 選用快捷鍵：切換繁體／簡體中文（`OpenCC` 繁轉簡；預設停用，浮動列 `[繁]`／`[簡]` 及頂部列選單隨時可按） |
| `Ctrl + Alt + G` *（選用）* | 選用快捷鍵：重複輸出上一次送出文字 *（預設停用）* |
| `Ctrl + 9` | 開啟即時 **數學運算器（Evaluator）** |
| `` ` `` *（選用）* | 選用 **一點通（One-Key）** 選單 *（預設停用，不干擾寫程式或 Markdown）* |

<details>
<summary><strong>快速試打範例（安裝後可於 <code>開始使用 KeyKey</code> 或 <code>keykey-pad</code> 測試）</strong></summary>

<br />

| 輸入 | 結果 |
| :--- | :--- |
| `mgoi` + 空白鍵 | 唔該 |
| `neihou` + 空白鍵 | 你好 |
| `hai` + 空白鍵 | 係 |
| 混合輸入 `tlw` | 苖（倉頡）／銅鑼灣（粵語） |
| 混合輸入 `but` | 但係（離線英譯） |
| 混合輸入 `meeting` + `Enter` | meeting |
| 鬆馳耶魯 `ngo` + `1` | 我 |
| 倉頡／速成 `a` + 空白鍵 + `1` | 日 |
| 五筆畫 `hspnz` + 空白鍵 | 札 |
| 漢語拼音 `wo` + 空白鍵 | 我 |
| 漢語拼音 `dao` + `Tab` + 空白鍵 | 刀 |
| 好打注音 `su3` + 空白鍵 | 你 |
| 傳統注音 `su3` + `Enter` | 你 |

</details>

---

## 為何選擇 KeyKey for Ubuntu

| 比較項目 | 傳統 Linux 查表式輸入法 | KeyKey for Ubuntu（`v1.2.2`，2027） |
| :--- | :--- | :--- |
| **系統架構** | 零散腳本、外部函式庫或僅支援單一桌面協定 | **原生 `.deb`（Ubuntu `amd64`/`arm64`）+ `.rpm`（Fedora Workstation `x86_64`/`aarch64`）**，內建 **IBus + GTK 3 + Cairo**（同時支援 **X11 與 Wayland**）+ 零外部套件純 Rust 核心 |
| **詞庫記憶體** | 每次按鍵查詢 SQLite 或高記憶體啟動 | **`KKLM2026`（`KeyKeyLexicon.klm`，`45.34 MiB`）** 零拷貝 POSIX `mmap(PROT_READ, MAP_SHARED)` 與 FNV-1a 校驗，低於 1 毫秒冷啟動 |
| **個人詞庫與耐用性** | 非原子覆寫易於異常斷電損毀 | 系統 **`libsqlite3`（WAL 模式 + 不可變唯讀快速路徑）** + 全套 **POSIX 原子落盤**（`0600` 權限保護、`fsync`、原子 `rename`、上層目錄 `fsync`） |
| **粵語與香港支援** | 偏重粵拼或缺乏整句／香港標準字形 | **連續智慧粵語 Viterbi**（新耶魯預設／耶魯／劉錫祥／教院／粵拼排最後）+ **鬆馳耶魯** + **新耶魯** + 香港 **速成／倉頡 `3代` 與 `5代`** + **混合輸入（倉頡＋粵語＋英譯）** + **五筆畫 G6** + 正統 **漢語拼音（香港繁體）** |
| **桌面整合與私隱** | 隱藏浮動列後難切換設定，密碼欄偶有殘留 | **GNOME 頂部列完整 IBus 選單** + **密碼欄自動清除（`IBUS_INPUT_PURPOSE_PASSWORD`）** + 8 分頁原生設定程式 + **100% 離線輸入法引擎** |
| **跨平台相容** | Linux 專屬格式，難以與其他系統共用 | 與 [`KeyKeyWin`](https://github.com/keithligh/KeyKeyWin) 及 [`KeyKeyMac`](https://github.com/keithligh/KeyKeyMac) **100% 相容 `.plist` 與 SQLite WAL 個人詞庫**，Windows ↔ macOS ↔ Ubuntu 無縫遷移 |
| **授權與語料** | 來源分散或混合 Copyleft／非商用語料 | **MIT 開源授權**；**27 個經 SHA-256 校驗的寬鬆授權上游資料集（11 個來源）** + 內嵌 WHATWG HKSCS-2016（`CC0-1.0`）+ `Relaxhk.cin`（`MIT`）與 `NewYale.cin`（`MIT`／`CC-BY-4.0`） |

---

## 核心系統架構

<p align="center">
  <img src="docs/assets/architecture-overview.svg" alt="KeyKey for Ubuntu 系統架構圖：27 個寬鬆授權語料建置流程與原生 Ubuntu IBus + GTK 3 + Rust 執行架構" width="100%" />
</p>

1. **零外部套件純 Rust 核心（`EngineRust/`）：** 編譯為原生靜態函式庫（`libkeykey_engine.a`，[`EngineRust/Cargo.toml`](EngineRust/Cargo.toml) 宣告零外部 Cargo crate），透過 `linux_ffi.rs` 直接銜接系統內建 `libsqlite3`、POSIX `mmap` 與 ABI 穩定的 GLib NFC（`libglib-2.0.so.0`）/ `iconv`（CP950/Big5-HKSCS），並以 `atomic_io.rs` 統一負責原子落盤與上層目錄 `fsync`。
2. **零拷貝 `KeyKeyLexicon.klm`（`"KKLM2026"` v2，`45.34 MiB`）：** 透過唯讀 POSIX `mmap` 映射至 `/usr/share/keykey/Databases/KeyKeyLexicon.klm`，配合邊界檢查切片與 FNV-1a 完整性校驗，實現低於 1 毫秒冷啟動與低記憶體共享頁快取。
3. **POSIX 原子落盤與系統 `libsqlite3` WAL 同步：** 個人詞庫（`~/.local/share/KeyKey/SmartMandarinUserData.db`）採用 WAL 模式、無鎖 `data_version` 跨程式同步及無 `-wal` 時的 `file://...?immutable=1` 唯讀快速路徑；所有 `.plist`、自訂 `.cin` 匯入、詞表與罐頭訊息皆經 `atomic_io.rs` 與 `kk_linux_write_atomic` 原子寫入（保留原有權限、絕不覆寫半成品）。
4. **嚴格離線 `ibus-engine-keykey` 與 Wayland/X11 安全整合：** 輸入法引擎本體（`/usr/libexec/ibus-engine-keykey`）零網路程式碼；跨視窗切換採用「組字中延後重載」機制避免中斷同進程其他輸入內容；針對密碼欄（`IBUS_INPUT_PURPOSE_PASSWORD` / `PIN`）即時清除暫存且零送出；手動更新檢查與強制 `SHA256SUMS.txt` 校驗僅於獨立的 `keykey-preferences` 內按需執行。

---

## 私隱保障與開源詞庫授權

### 私隱承諾
- **輸入法引擎 100% 完全離線：** `ibus-engine-keykey` 不含任何網路程式碼，亦不開啟任何網路連線；您的打字內容與個人詞庫絕不離開本機。
- **僅於主動點按時檢查更新：** `keykey-preferences` 啟動及背景零聯網，**僅在您主動點按「立即檢查更新」時**才透過 HTTPS 連線至 GitHub Releases 並嚴格核對 `SHA256SUMS.txt`。
- **零遙測、透明本機儲存：** 無任何統計追蹤或廣告；所有設定與個人詞庫以可讀 XML `.plist` 與本機 SQLite WAL 存放於 `~/.local/share/KeyKey`。

### 可重現的 27 個寬鬆授權語料建置流程（`Tools/BuildDatabase.py`）
詞庫建置流程以確切 Commit SHA 與 SHA-256 鎖定來自 **11 個寬鬆開源專案的 27 個上游資料檔**（連同內嵌 WHATWG HKSCS-2016 `CC0-1.0` 與隨附之 `Relaxhk.cin`、`NewYale.cin`，並支援 `--from-source-only` 離線建置）：

| 上游資料來源 | 檔案數 | 授權條款 | 於 `KeyKeyLexicon.klm` 之用途 |
| :--- | :---: | :---: | :--- |
| `openvanilla/OpenVanilla` | 6 | `MIT` | 經典倉頡三代、速成三代、注音與標點 `.cin` 碼表 |
| `rime/rime-cantonese`（CanCLID） | 2 | `CC-BY-4.0` | 現代香港粵語單字與多字詞彙表 |
| `yuetyam/jyutping` | 2 | `CC0-1.0` | 粵語字頻統計與五筆畫碼表 |
| `Jackchows/Cangjie5` | 1 | `MIT` | 倉頡五代香港字形碼表（`Cangjie5_HK.txt`） |
| `openvanilla/McBopomofo` | 4 | `MIT` | 2026 繁體中文注音詞庫、標準詞彙與字頻語料 |
| `chiakich/ChiaKey-Lexicon`（OpenFormosa CV25） | 1 | `CC0-1.0` / `CC-BY-4.0` | 繁體中文雙詞（Bigram）語言模型資料 |
| `BYVoid/OpenCC` | 5 | `Apache-2.0` | 繁體轉簡體及香港標準異體字詞轉換表（含 `HKVariants.txt` 與 `HKVariantsPhrases.txt`） |
| `fcbond/hkcancor` | 1 | `CC-BY-4.0` | 香港粵語語料庫（口語詞頻與聯想詞） |
| `CTCPC`（via `pycantonese`） | 1 | `CC0-1.0` | 現代香港粵語口語對話語料 |
| `CanCLID/expressions` | 3 | `CC0-1.0` | 香港粵語日常習慣用語與縮寫語料 |
| `Unicode 16.0.0 Unihan` | 1 | `Unicode-3.0` | 正統漢語拼音讀音（`kTGHZ2013`/`kMandarin`/`kHanyuPinlu`）與香港《常用字字形表》（`kHKGlyph`） |
| Keith Li（`DataTables/Relaxhk.cin`） | 1 | `MIT` | 隨附基於耶魯個人修訂的鬆馳耶魯（RelaxHK）`.cin` 碼表 |
| Keith Li（[`keithligh/NewYale`](https://github.com/keithligh/NewYale)，`DataTables/NewYale.cin`） | 1 | `MIT` / `CC-BY-4.0` | 隨附新耶魯（NewYale）跨習慣香港粵語 `.cin` 碼表 |

嚴格排除 Copyleft（`GPL`/`LGPL`）、`ODbL-1.0`、`CC-BY-SA`、非商業條款（`NC`）及舊式 `BSD-3-Clause` 來源。完整上游授權與 SHA-256 校驗紀錄見 [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) 及 **偏好設定 → 關於 → 檢視授權與鳴謝…**。

---

## 從原始碼編譯與測試

需求：Ubuntu 24.04 LTS（或 Fedora Workstation 41+）、Rust（`1.85+`）與以下系統開發套件：

```bash
# 0. 安裝編譯、GTK 3、IBus 與無頭 Wayland/IBus 測試依賴（Ubuntu）
sudo apt-get update && sudo apt-get install -y \
  build-essential pkg-config cargo \
  libgtk-3-dev libibus-1.0-dev ibus libsqlite3-dev libglib2.0-dev \
  libx11-dev libxi-dev fonts-noto-cjk dpkg-dev gettext \
  python3 xvfb dbus-x11 weston xwayland x11-utils python3-gi gir1.2-ibus-1.0

# 1. 執行純 Rust 語言引擎單元測試（118 項）
cargo test --manifest-path EngineRust/Cargo.toml --lib

# 2. 編譯原生 Linux 執行檔（ibus-engine-keykey、keykey-preferences、keykey-setup、keykey-pad、keykey-cli）
./Tools/build-linux.sh

# 3. 打包 Ubuntu .deb 與 SHA256SUMS.txt
./Packaging/ubuntu/build-deb.sh

# 4. 執行完整 Linux 冒煙與整合測試（含 RelaxHK、零非原子寫入與零 libicu 稽核及 Weston + IBus 端對端測試）
./Tools/smoke-linux.sh

# 5. 本機安裝測試
sudo apt install ./dist/keykey_1.2.2_$(dpkg --print-architecture).deb
```

<details>
<summary><strong>Fedora Workstation 41+ 從原始碼編譯與打包 <code>.rpm</code></strong></summary>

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
<summary><strong>專案目錄結構（<code>KeyKeyLinux/</code>）</strong></summary>

```text
KeyKeyLinux/
├── DataTables/        # 隨附 Relaxhk.cin（MIT）與 NewYale.cin（MIT / CC-BY-4.0）
├── Databases/         # 零拷貝共享記憶體詞庫 KeyKeyLexicon.klm ("KKLM2026" v2)
├── EngineRust/        # 零外部套件純 Rust 核心（含 atomic_io.rs、linux_ffi.rs 與 KeyKeyDbCooker）
├── include/           # 共享 C FFI 標頭檔（keykey_engine_ffi.h）
├── Linux/
│   ├── src/           # ibus_engine.c、kk_core.c、keykey_ui.c、keykey_prefs.c、keykey_setup.c、keykey_pad.c、keykey_cli.c
│   ├── include/       # keykey_linux.h、keykey_ui.h
│   ├── data/          # IBus 元件 XML、.desktop 啟動器、MIME 設定與 keykey.svg 圖示
│   └── po/            # zh_HK / zh_TW / zh_CN gettext 翻譯檔
├── Packaging/
│   ├── ubuntu/        # .deb 打包腳本、DEBIAN 控制檔與解除安裝腳本
│   └── fedora/        # Fedora Workstation .rpm spec 與打包腳本
├── Tools/             # build-linux.sh、smoke-linux.sh、asga-deb-gate.sh、BuildDatabase.py
└── docs/assets/       # README 原生 Ubuntu 截圖、向量徽章與系統架構圖
```

</details>

---

## 支持與推廣

<p align="center">
  <a href="https://github.com/keithligh/KeyKeyLinux"><img src="docs/assets/badge-star-zh.svg" alt="GitHub: 按 Star 支持專案" height="24" /></a>&nbsp;
  <a href="https://github.com/keithligh/KeyKeyLinux/releases"><img src="docs/assets/badge-watch-zh.svg" alt="版本通知: Watch 新版本" height="24" /></a>&nbsp;
  <a href="#初心與理念"><img src="docs/assets/badge-community-zh.svg" alt="文化傳承: 守護粵語 我手寫我口" height="24" /></a>
</p>

如果 KeyKey for Ubuntu 讓你重拾經典 KeyKey 爽快順手的打字節奏，或幫助你在 Linux 桌面更自在地書寫香港粵語，歡迎在 GitHub 右上角點按 **Star** 支持這個開源專案！同時亦歡迎瀏覽姊妹版本 [`keithligh/KeyKeyWin`](https://github.com/keithligh/KeyKeyWin)（Windows 11）與 [`keithligh/KeyKeyMac`](https://github.com/keithligh/KeyKeyMac)（macOS），以及專為 KeyKey 家族研發的多習慣香港粵語方案 [`keithligh/NewYale`](https://github.com/keithligh/NewYale)。

---

## 參與貢獻

- **共用核心由上游單向同步：** [`keithligh/KeyKeyWin`](https://github.com/keithligh/KeyKeyWin) 是 `EngineRust/`、`DataTables/` 與 `Tools/BuildDatabase.py` 的唯一上游真相來源（SSOT），`KeyKeyLinux` 僅接受 Linux 原生前端（`Linux/`、`IBus + GTK`、Wayland 與 X11 整合、`.deb` 與 `.rpm` 打包）相關的 Issue 與 Pull Request。
- **提交前請先閱讀指南：** 請參閱 **[`CONTRIBUTING.md`](CONTRIBUTING.md)**；使用 AI Coding Agent 的開發者請同時參閱根目錄的 **[`AGENTS.md`](AGENTS.md)**。

---

## 作者

KeyKey for Ubuntu（`KeyKeyLinux`）由 **Keith Li** 創作，歡迎於 [LinkedIn](https://www.linkedin.com/in/keithlihk/) 或 [keithli.com](https://keithli.com) 追蹤我。

KeyKey for Ubuntu 以 MIT 開源授權釋出，衷心期望它能陪伴用家與開發者走過未來二十年甚至更長的日子。誠摯歡迎各位研究、改編或 Fork 本專案；若您以此建立衍生作品，除了依 MIT 條款保留 [`LICENSE.txt`](LICENSE.txt) 外，如能一併保留上述原作者署名，將非常感激。

---

## 授權條款

本專案採用 **MIT 授權條款（MIT License）**（詳見 [`LICENSE.txt`](LICENSE.txt)）。所有 KeyKey for Ubuntu 原始碼均以 MIT 授權釋出，所有編譯詞庫均嚴格採用相容的寬鬆授權資料集（`MIT`、`CC0-1.0`、`CC-BY-4.0`、`Apache-2.0`、`Unicode-3.0`；零 `BSD-3-Clause`）；完整上游出處與 SHA-256 校驗紀錄請參閱 [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md)。

<sub>KeyKey for Ubuntu 為獨立開發的開源社群專案，與香港特別行政區政府教育局（EDB）、Canonical / Ubuntu 及 Yahoo 均無任何隸屬、官方合作、認可或贊助關係。</sub>

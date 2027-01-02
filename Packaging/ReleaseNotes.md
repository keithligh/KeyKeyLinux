## KeyKey for Linux v1.2.1

本版本以繁體中文與英文雙語發佈版本說明。
KeyKey for Linux publishes bilingual Traditional Chinese and English release notes.

### 繁體中文

本版本由 `v1.1.4` 一次過對齊上游 `KeyKeyWin` `v1.1.5`、`v1.2.0`（2027 新年特別版）及 `v1.2.1` 全部核心引擎、詞庫與原生桌面體驗更新：

- **2027 新年大更新：更懂香港口語的整句模型與 9.1 倍擴容英譯粵／繁體詞庫（`v1.2.0`）：**
  - 重新編譯 `KeyKeyLexicon.klm` 共享記憶體詞庫：新增來自 `HKCanCor` 與 `CTCPC` 的 **20,296 筆香港粵語口語雙詞（Bigram）**，日常粵語整句連打準確度大幅提升（例如輸入 `ngogokdak -> 我覺得`、`keoiwaa -> 佢話`、`yatgo -> 一個`、`mji -> 唔知`）。
  - 離線英文翻譯香港粵語／繁體詞庫（`@E:`）由 2,000 筆擴容至 **18,281 個常用英文詞條**（納入 Unicode CLDR 49.1 與 OMW WordNet 寬鬆授權語料，並保留香港地道詞彙優先，例如 `gas -> 煤氣`、`but -> 但係`、`forget -> 唔記得`、`lift -> 𨋢`）。
- **粵語優先預設：空白鍵翻頁與智慧粵語三大輔助功能開箱即用（`v1.2.0` / `v1.2.1`）：**
  - **空白鍵預設翻頁：** 全新安裝或尚未儲存設定的用戶，在**智慧粵語**、**混合輸入**與**漢語拼音**中按空白鍵預設翻至下一頁候選（`UseSpaceAsFirstCandidateSelectionKey = false`），按 `1` 即可直接送出首選（`Enter` 於智慧粵語送出目前組字，於混合輸入與漢語拼音則送出原始英文／拼音字母；純倉頡三代／五代則維持經典單頁空白送出習慣）。
  - **智慧粵語三大拼音輔助預設啟用：** 在「智慧粵語」分頁下的 **「懶音容錯」**（`FuzzyLazySounds`）、**「首字母簡拼」**（`EnablePhonologicalAbbreviations`，例如 `mgs -> 唔該晒`、`tst -> 尖沙咀`、`dlc -> 凍檸茶`）及 **「首字母混拼」**（`EnableMixedPhonologicalAbbreviations`，例如 `dunglc -> 凍檸茶`、`gwongdw -> 廣東話`）改為預設啟用（`true`）。
  - **無痛升級保障：** 升級自舊版本的用戶若曾明確儲存自訂設定（例如將上述任一選項設為關閉，或將空白鍵設為送出首選），原有 `.plist` 個人選擇會完整保留，絕不被覆蓋。
- **粵語與混合輸入排序優化（`v1.2.1`）：**
  - 內建輸入法清單、GNOME 頂部列選單、浮動列選單與 `Ctrl+\` 循環順序統一調整為：**`#1 智慧粵語` -> `#2 混合輸入（倉頡＋粵語＋英譯）` -> `#3 新耶魯（單字碼表）` -> `#4 鬆馳耶魯`**（其後為速成三代、倉頡三代、速成五代、倉頡五代、五筆畫、漢語拼音、好打注音、傳統注音）；「新耶魯（單字碼表）」維持初次安裝預設隱藏，避免與「智慧粵語」混淆，可隨時於偏好設定勾選開啟。
- **GTK 3 偏好設定全新 8 分頁人性化介面重整（`v1.2.1`）：**
  - 將舊版分散的 9 個分頁（「倉頡／速成」與「通用」重複設定）整合為直覺的 **8 個分頁**（**一般 ｜ 智慧粵語 ｜ 混合與碼表 ｜ 拼音／注音 ｜ 個人詞庫 ｜ 符號常用 ｜ 外觀與提示 ｜ 關於**）：
    - **「一般」分頁：** 將 **「介面語言」** 提升至頂部（免捲動即可切換），將互斥的 Shift／Caps Lock 核取方塊整合為單一 **「中／英切換鍵」** 下拉選單，作為聯想詞與英譯中／粵設定的唯一入口（含 `.txt/.tsv/.csv` 格式提示與自動鎖定按鈕），快捷鍵衝突時顯示清晰提示訊息。
    - **「智慧粵語」分頁：** 標題更新為 **「智慧粵語設定」**，啟用數字標調時動態提示與數字選字鍵的互動方式，並附上常用快捷鍵小貼士。
    - **「混合與碼表」分頁：** 以單一主從清單統合 `#2 混合輸入`、粵語單字碼表、倉頡／速成三代與五代、五筆畫及自訂 `.cin`，依所選輸入法只顯示相關選項，並以清晰二選一單選鈕取代互斥核取方塊。
    - **「拼音／注音」分頁：** 頂部新增 **漢語拼音 ｜ 好打注音 ｜ 傳統注音** 切換列，並新增漢語拼音獨立空白鍵設定與傳統注音獨立選字鍵設定。
    - **「個人詞庫」與「符號常用」分頁：** 加入即時儲存說明與空白清單引導橫幅；「符號常用」對內建唯讀分類與缺少系統詞庫情況提供清晰引導橫幅。
    - **「外觀與提示」分頁：** 改為左右並排佈局讓 **即時候選字預覽** 常駐右側，簡化色彩選擇列為「預設下拉選單＋調色盤色塊」，並將透明浮動列開關與浮動語言列連動。
    - **全域底部工具列安全網：** 新增可撤銷的 **「還原預設值...」**（保留語言、個人詞庫、常用文字與自訂 `.cin`）、隨頁可開合的 **「試打區」**、按「套用」時的 **`✓ 已套用`** 即時回饋，以及尚有未儲存變更時的關閉前確認提示。
- **系統優化（`v1.1.5`）：** Rust 核心改用體積最佳化編譯（`opt-level = "s"`），並進一步強化核心與 Linux 前端穩定性。
- **升級方式：**
  - **Ubuntu（`.deb`）：** 下載 `keykey_1.2.1_amd64.deb`（或 ARM64 `keykey_1.2.1_arm64.deb`），或透過「偏好設定 -> 關於 -> 檢查更新」下載並完成 SHA-256 校驗後安裝（完整保留 `~/.local/share/KeyKey` 個人詞庫與設定）。
  - **Fedora Workstation（`.rpm`）：** 下載 `keykey-1.2.1-1.x86_64.rpm`（或 ARM64 `keykey-1.2.1-1.aarch64.rpm`），執行 `sudo dnf upgrade ./keykey-1.2.1-1.x86_64.rpm` 或透過 GNOME Software 升級。

### English

This release catches `KeyKeyLinux` up from `v1.1.4` to upstream `KeyKeyWin` `v1.2.1` in one clean update covering `v1.1.5`, `v1.2.0` (2027 New Year Release), and `v1.2.1`:

- **2027 New Year Lexicon Upgrade: Spoken HK Cantonese Bigrams & 9.1x Larger English-to-HK Lexicon (`v1.2.0`):**
  - Freshly recooked `KeyKeyLexicon.klm` adding **20,296 spoken Hong Kong Cantonese sentence bigrams** from `HKCanCor` and `CTCPC` for dramatically sharper natural sentence prediction (`ngogokdak -> 我覺得`, `keoiwaa -> 佢話`, `yatgo -> 一個`, `mji -> 唔知`).
  - Expanded the offline `@E:` English-to-Cantonese/Traditional lexicon 9.1x from ~2,000 entries to **18,281 entries** using permissive Unicode CLDR 49.1 and OMW WordNet data with authentic Hong Kong colloquial priority (`gas -> 煤氣`, `but -> 但係`, `forget -> 唔記得`, `lift -> 𨋢`).
- **Cantonese-First Defaults: Space Pages Candidates & All 3 Smart Cantonese Helpers Enabled (`v1.2.0` / `v1.2.1`):**
  - **Spacebar Pages Candidates by Default:** On fresh installs or unset profiles, `Space` advances to the next candidate page (`UseSpaceAsFirstCandidateSelectionKey = false`) in **Smart Cantonese**, **Mixed**, and **Hanyu Pinyin**, while `1` selects the first candidate (`Enter` commits the composed phrase in Smart Cantonese, and commits raw Latin or Pinyin text in Mixed and Hanyu Pinyin; classic single-page Space commit is preserved on pure Cangjie 3 and 5).
  - **All 3 Smart Cantonese Helpers On by Default:** **Fuzzy Cantonese pronunciation** (`FuzzyLazySounds`), **Initial abbreviations** (`EnablePhonologicalAbbreviations`, e.g. `mgs -> 唔該晒`, `tst -> 尖沙咀`, `dlc -> 凍檸茶`), and **Mixed abbreviations** (`EnableMixedPhonologicalAbbreviations`, e.g. `dunglc -> 凍檸茶`, `gwongdw -> 廣東話`) now default to enabled (`true`).
  - **Upgrade-Safe Persistence:** Existing users who explicitly saved custom values in `.plist` (such as disabling any of the three flags or setting Space to commit `#1`) keep their saved preferences untouched.
- **Canonical 12-Item Input Method Order (`v1.2.1`):**
  - Built-in input methods across GNOME Top-Bar, Floating Bar menu, `Ctrl+\` cycle, and Preferences now follow: **`#1 Smart Cantonese` -> `#2 Mixed (Cangjie + Cantonese + EN)` -> `#3 NewYale (Single-Char Table)` -> `#4 RelaxHK`** (followed by Quick 3, Cangjie 3, Quick 5 HK, Cangjie 5 HK, 5-Stroke, Hanyu Pinyin, Smart Phonetic, Traditional Phonetic). `NewYale (Single-Char Table)` remains suppressed by default on fresh installs unless explicitly enabled in Preferences.
- **Redesigned 8-Tab User-Centered GTK 3 Preferences UI (`v1.2.1`):**
  - Consolidated the fragmented 9-tab layout (eliminating duplicate Cangjie/Quick editors and developer `Generic` jargon) into **8 intuitive tabs**: **General | Smart Cantonese | Mixed & Tables | Pinyin / Phonetic | Phrases | Snippets | Appearance | About**:
    - **General:** Promoted **Interface Language** above the fold, unified mutually exclusive Shift / Caps Lock checkboxes into one **Chinese/EN Toggle** dropdown, made General the single owner of Associated Phrases and English Translation (with `.txt/.tsv/.csv` hints and gated custom table buttons), and added an inline notice when `Ctrl+Alt` shortcuts collide.
    - **Smart Cantonese:** Renamed heading to **Smart Cantonese Settings** (`智慧粵語設定`), added dynamic guidance when numeric tones `1-6` overlap digit selection keys, and added a concise power-shortcut tip.
    - **Mixed & Tables:** One authoritative master-detail list unifying `#2 Mixed`, Cantonese `.cin` tables, Cangjie/Quick Gen 3 & Gen 5, 5-Stroke, and custom `.cin` tables, showing only contextual controls for the selected table and replacing competing checkboxes with a clear two-way compose mode radio choice.
    - **Pinyin / Phonetic:** Added a top 3-engine segmented switcher (**Hanyu Pinyin | Smart Phonetic | Traditional Phonetic**), independent Hanyu Pinyin Space key behavior, and independent Traditional Phonetic selection keys.
    - **Phrases & Snippets:** Added immediate-save clarity, empty-state guidance banners, and clear banners on Snippets for read-only built-in categories or missing lexicon diagnostics.
    - **Appearance:** Switched to a side-by-side layout keeping the **Live Preview** sticky beside controls, simplified color rows to two widgets (Preset dropdown + Color Swatch button), and gated transparent floating bar on floating bar visibility.
    - **Global Footer Safety Nets:** Added reversible **Restore Defaults...** (preserving language, user phrases, snippets, custom tables, and `.cin` files), a collapsible **Sandbox** drawer usable from any tab, a **`✓ Applied`** feedback pulse, and an unsaved-changes close confirmation dialog.
- **Core Size Optimization (`v1.1.5`):** Built `EngineRust` release artifacts with `opt-level = "s"` for leaner native binaries.
- **How to Upgrade:**
  - **Ubuntu (`.deb`):** Install `keykey_1.2.1_amd64.deb` (or `keykey_1.2.1_arm64.deb` on ARM64), or use **Preferences -> About -> Check for Updates** (mandatory SHA-256 verification; preserves `~/.local/share/KeyKey`).
  - **Fedora Workstation (`.rpm`):** Install `keykey-1.2.1-1.x86_64.rpm` (or `keykey-1.2.1-1.aarch64.rpm` on ARM64) via GNOME Software or `sudo dnf upgrade ./keykey-1.2.1-1.x86_64.rpm`.

### 下載與校驗

- **Ubuntu 桌面版（`.deb`）：** `keykey_1.2.1_amd64.deb`、`keykey_1.2.1_arm64.deb`
- **Fedora Workstation（`.rpm`）：** `keykey-1.2.1-1.x86_64.rpm`、`keykey-1.2.1-1.aarch64.rpm`
- **SHA-256 校驗碼：** `SHA256SUMS.txt`

### Downloads & Checksums

- **Ubuntu Desktop (`.deb`):** `keykey_1.2.1_amd64.deb`, `keykey_1.2.1_arm64.deb`
- **Fedora Workstation (`.rpm`):** `keykey-1.2.1-1.x86_64.rpm`, `keykey-1.2.1-1.aarch64.rpm`
- **Checksums:** `SHA256SUMS.txt`

KeyKeyLinux created by Keith Li, follow me on [LinkedIn](https://www.linkedin.com/in/keithlihk/) or [keithli.com](https://keithli.com/). MIT License.

**Full Changelog**: https://github.com/keithligh/KeyKeyLinux/compare/v1.1.4...v1.2.1

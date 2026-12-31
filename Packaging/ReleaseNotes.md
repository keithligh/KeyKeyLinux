## KeyKey for Linux v1.1.4

本版本以繁體中文與英文雙語發佈版本說明。
KeyKey for Linux publishes bilingual Traditional Chinese and English release notes.

### 繁體中文

- **聯想詞新增「空白鍵翻頁」選項（`AssociatedPhraseSpacePages`，預設關閉）：**
  - 可於「偏好設定 -> 一般」或「偏好設定 -> 倉頡／速成」勾選「按空白鍵翻頁聯想詞（多頁時翻至下一頁）」（與「啟用聯想詞」連動，停用聯想詞時非破壞性鎖定並保留原有設定）。
  - 啟用後，當聯想詞視窗有 2 頁以上時，按空白鍵可直接翻至下一頁（最後一頁自動循環回第 1 頁）；若只有 1 頁或未啟用此選項，按空白鍵會維持原本的關閉聯想詞並輸入空白行為，不會卡住空白鍵。
- **智慧粵語新增「候選字詞旁顯示粵拼與聲調」選項（`ShowCantonesePronunciation`，預設關閉）：**
  - 可於「偏好設定 -> 粵語」勾選「候選字詞旁顯示粵拼與聲調（如 `hoeng1 gong2`）」。
  - 啟用後，橫式與直式候選視窗皆會於候選字詞旁清楚顯示標準香港粵拼及聲調數字（無論使用新耶魯、耶魯、劉錫祥、教院或粵拼輸入皆適用），支援破音字辨別（例如輸入 `haang` 顯示 `行 haang4`、輸入 `hong` 顯示 `行 hong4`）與複合詞變調（例如 `阿爸阿媽 aa3 baa4 aa3 maa1`），可與英譯候選並存，同時保持實際送出的文字乾淨不含讀音標註。
- **特別鳴謝：**
  - 感謝 **@SklyC** 於 `keithligh/KeyKeyMac#7` 提出聯想詞空白鍵翻頁的實用建議。
  - 感謝 **@elias-thorn** 於 `keithligh/KeyKeyLinux#1` 提出粵語候選字顯示粵拼與聲調的構想。
- **升級方式：**
  - **Ubuntu（`.deb`）：** 下載 `keykey_1.1.4_amd64.deb`（或 ARM64 `keykey_1.1.4_arm64.deb`），或透過「偏好設定 -> 關於 -> 檢查更新」下載並完成 SHA-256 校驗後安裝（完整保留 `~/.local/share/KeyKey` 個人詞庫與設定）。
  - **Fedora Workstation（`.rpm`）：** 下載 `keykey-1.1.4-1.x86_64.rpm`（或 ARM64 `keykey-1.1.4-1.aarch64.rpm`），執行 `sudo dnf upgrade ./keykey-1.1.4-1.x86_64.rpm` 或透過 GNOME Software 升級。

### English

- **Opt-In Spacebar Page-Cycling for Associated Phrases (`AssociatedPhraseSpacePages`, default off):**
  - Enable **"Space cycles associated phrase pages (multi-page)"** in **Preferences -> General** or **Preferences -> Cangjie & Quick** (mirrored across both tabs and non-destructively gated by the master Associated Phrases checkbox).
  - When enabled and the Associated Phrases popup spans 2 or more pages, pressing bare `Space` advances to the next page (wrapping back to page 1 after the last page). On single-page popups or when disabled, `Space` keeps its existing dismiss-and-insert behavior so normal spacing is never trapped.
- **Opt-In Inline Cantonese Jyutping + Tone Annotations (`ShowCantonesePronunciation`, default off):**
  - Enable **"Show Cantonese Jyutping + tone next to candidates (e.g. hoeng1 gong2)"** in **Preferences -> Cantonese**.
  - Displays canonical LSHK Jyutping with tone digits next to `SmartCantonese` candidates in both horizontal and vertical layouts across all 5 Cantonese input schemes, with context-aware homograph disambiguation (`行` shows `haang4` for `haang` and `hong4` for `hong`), compound changed-tone (`pinjam`) support (`阿爸阿媽` shows `aa3 baa4 aa3 maa1`), clean coexistence with English translation annotations, and clean committed text.
- **Community Credits:**
  - Thank you to **@SklyC** for proposing Spacebar page-cycling in Associated Phrases (`keithligh/KeyKeyMac#7`).
  - Thank you to **@elias-thorn** for proposing inline Cantonese Jyutping and tone annotations (`keithligh/KeyKeyLinux#1`).
- **How to Upgrade:**
  - **Ubuntu (`.deb`):** Install `keykey_1.1.4_amd64.deb` (or `keykey_1.1.4_arm64.deb` on ARM64), or use **Preferences -> About -> Check for Updates** (mandatory SHA-256 verification; preserves `~/.local/share/KeyKey`).
  - **Fedora Workstation (`.rpm`):** Install `keykey-1.1.4-1.x86_64.rpm` (or `keykey-1.1.4-1.aarch64.rpm` on ARM64) via GNOME Software or `sudo dnf upgrade ./keykey-1.1.4-1.x86_64.rpm`.

### 下載與校驗

- **Ubuntu 桌面版（`.deb`）：** `keykey_1.1.4_amd64.deb`、`keykey_1.1.4_arm64.deb`
- **Fedora Workstation（`.rpm`）：** `keykey-1.1.4-1.x86_64.rpm`、`keykey-1.1.4-1.aarch64.rpm`
- **SHA-256 校驗碼：** `SHA256SUMS.txt`

### Downloads & Checksums

- **Ubuntu Desktop (`.deb`):** `keykey_1.1.4_amd64.deb`, `keykey_1.1.4_arm64.deb`
- **Fedora Workstation (`.rpm`):** `keykey-1.1.4-1.x86_64.rpm`, `keykey-1.1.4-1.aarch64.rpm`
- **Checksums:** `SHA256SUMS.txt`

KeyKeyLinux created by Keith Li, follow me on [LinkedIn](https://www.linkedin.com/in/keithlihk/) or [keithli.com](https://keithli.com/). MIT License.

**Full Changelog**: https://github.com/keithligh/KeyKeyLinux/compare/v1.1.3...v1.1.4

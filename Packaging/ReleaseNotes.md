## KeyKey for Linux v1.1.3

本版本以繁體中文與英文雙語發佈版本說明。
KeyKey for Linux publishes bilingual Traditional Chinese and English release notes.

### 繁體中文

- **混合輸入（`BlendedMixed`）支援精準倉頡碼後的 3–4 碼字根前綴補完：**
  - 在「混合輸入（倉頡＋粵語＋英譯）」中，即使已輸入的 3–4 個倉頡字根已有精準匹配字（例如輸入 `rrr` 已對應 `#1 品`），候選窗亦會在保留 `#1` 精準倉頡字與粵語／英譯候選順序（如 `tlw` 保持 `#1 苖`、`#2 銅鑼灣` 並免受雙字詞重排干擾）的前提下，於 `EN` 之前補上最多 12 個 `BIG5-HKSCS` 雙代倉頡前綴候選與剩餘字根提示（如 `喿 (+木)`、`噪 (+木)`、`𠻝 (+竹)`、`嘽 (+十)`、`碞 (+口)`、`㗊 (+口)`、`㗁 (+尸)`、`喦 (+山)`、`嵒 (+山)`），同時保留 `Space` 送出 `#1`、`Enter` 送出原始英文字串，以及獨立「倉頡三代／五代」原有的經典 Yahoo! KeyKey 精準配對行為。
- **偏好設定：修正「使用 Caps Lock 切換中／英文」與「啟動預設模式」介面衝突（Issue #41）：**
  - 當勾選「使用 Caps Lock 切換中／英文」時，中／英文模式由鍵盤實體 Caps Lock 指示燈 1:1 決定（熄燈＝中文，亮燈＝英文）。「偏好設定 -> 一般」現會自動停用「啟動預設模式」下拉選單並顯示清楚說明（同時完整保留您原先選擇的初始模式設定於 `.plist`，日後取消勾選 Caps Lock 切換即可恢復），啟動及切換焦點時亦會即時對齊硬體 Caps Lock 狀態。
- **修正 Fedora / GNOME 42+「跟隨 Linux 系統主題」自動深色模式（Issue #1）：**
  - 透過 `GIO` 即時偵測並訂閱 XDG Desktop Portal（`org.freedesktop.appearance` `color-scheme`）與 GNOME `GSettings`（`org.gnome.desktop.interface` `color-scheme`），讓浮動語言列、候選字視窗、符號表、標點鍵盤、齒輪選單、偏好設定及首次啟動精靈於系統切換淺／深色模式時即時同步，無須改寫 GTK 4 或破壞 Wayland 浮動窗定位。
- **升級方式：**
  - **Ubuntu（`.deb`）：** 下載 `keykey_1.1.3_amd64.deb`（或 ARM64 `keykey_1.1.3_arm64.deb`），或透過「偏好設定 -> 關於 -> 檢查更新」下載並完成 SHA-256 校驗後安裝（完整保留 `~/.local/share/KeyKey` 個人詞庫與設定）。
  - **Fedora Workstation（`.rpm`）：** 下載 `keykey-1.1.3-1.x86_64.rpm`（或 ARM64 `keykey-1.1.3-1.aarch64.rpm`），執行 `sudo dnf upgrade ./keykey-1.1.3-1.x86_64.rpm` 或透過 GNOME Software 升級。

### English

- **Post-Exact 3–4-Key Cangjie Prefix Completions in Mixed Mode (`BlendedMixed`):**
  - When typing a 3–4-key Cangjie sequence that already has an exact match (such as `rrr -> #1 品`), Mixed Mode now appends up to 12 `BIG5-HKSCS` dual-generation Cangjie prefix completions with remaining-radical hints (`喿 (+木)`, `噪 (+木)`, `𠻝 (+竹)`, `嘽 (+十)`, `碞 (+口)`, `㗊 (+口)`, `㗁 (+尸)`, `喦 (+山)`, `嵒 (+山)`) right after Cantonese (`粵`) / English (`英譯`) candidates and before trailing `EN`. Slot `#1` exact Cangjie, `#2+` Cantonese/English ordering (e.g., `tlw -> #1 苖, #2 銅鑼灣`, guarded against Step 5 bigram reordering), `Space` committing `#1`, `Enter` committing raw ASCII, and standalone classic Yahoo! KeyKey Cangjie 3/5 behavior remain 100% intact.
- **Preferences: Resolve `Caps Lock` Toggle vs. `Initial Input Mode` Conflict (Issue #41):**
  - When **"Caps Lock toggles Chinese / English"** is checked, input mode follows the hardware Caps Lock LED 1:1 (OFF = Chinese, ON = English). **Preferences -> General** now non-destructively disables **Initial Input Mode** (preserving the saved `InitialInputMode` value in `.plist` so unchecking Caps Lock toggle restores it) and displays a localized explanation hint underneath; startup and focus changes align immediately with hardware Caps Lock state.
- **Fix Fedora / GNOME 42+ Automatic Dark Mode (`Follow Linux System Theme`, Issue #1):**
  - Query and subscribe via `GIO` to XDG Desktop Portal (`org.freedesktop.appearance` `color-scheme`) and GNOME `GSettings` (`org.gnome.desktop.interface` `color-scheme`), syncing both Cairo IME popups and GTK 3 windows (`keykey-preferences`, gear menu, symbol table, `keykey-pad`, `keykey-setup`) live on Light/Dark switches without breaking GTK 3 Wayland popup positioning.
- **How to Upgrade:**
  - **Ubuntu (`.deb`):** Install `keykey_1.1.3_amd64.deb` (or `keykey_1.1.3_arm64.deb` on ARM64), or use **Preferences -> About -> Check for Updates** (mandatory SHA-256 verification; preserves `~/.local/share/KeyKey`).
  - **Fedora Workstation (`.rpm`):** Install `keykey-1.1.3-1.x86_64.rpm` (or `keykey-1.1.3-1.aarch64.rpm` on ARM64) via GNOME Software or `sudo dnf upgrade ./keykey-1.1.3-1.x86_64.rpm`.

### 下載檔案 / Release Assets

- **Ubuntu Desktop (`.deb`):** `keykey_1.1.3_amd64.deb`, `keykey_1.1.3_arm64.deb`
- **Fedora Workstation (`.rpm`):** `keykey-1.1.3-1.x86_64.rpm`, `keykey-1.1.3-1.aarch64.rpm`
- **SHA-256 校驗碼 / Checksums:** `SHA256SUMS.txt`

KeyKeyLinux created by Keith Li, follow me on [LinkedIn](https://www.linkedin.com/in/keithlihk/) or [keithli.com](https://keithli.com/). MIT License.

**Full Changelog**: https://github.com/keithligh/KeyKeyLinux/compare/v1.1.2...v1.1.3

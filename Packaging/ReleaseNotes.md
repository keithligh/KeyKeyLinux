## KeyKey for Linux v1.2.2

本版本以繁體中文與英文雙語發佈版本說明。
KeyKey for Linux publishes bilingual Traditional Chinese and English release notes.

### 繁體中文

本版本聚焦修復兩項由社群回報的 Linux 桌面原生體驗問題，並補齊上游 `KeyKeyWin v1.2.2` 偏好設定細節保護：

- **候選窗即時選取反白色彩同步與高對比文字（`KeyKeyWin#46`）：**
  - 修復深色模式（含預設跟隨系統主題與手動選取藍色或任何自訂反白色彩）下，按上下方向鍵鎖定前第 1 列候選項目顯示灰啡色反白的問題；即時反白列現會直接依目前主題強調色或自訂 `選取反白色彩` 柔和混色顯示，與偏好設定右側即時預覽一致（經典紫黑主題預設配色完整保留）。
  - 當選用明亮反白色彩（如黃色、淺灰或白色）時，候選窗、即時預覽、浮動列膠囊、IBus 內嵌組字區與獨立打字練習視窗均會自動切換為高對比深色前景文字，確保清晰易讀。
- **候選字詞粵拼與標註可讀性提升（`KeyKeyWin#46`）：**
  - 將候選字詞旁的粵拼與來源標註字體比例由 `0.72x` 提升至 `0.80x`（鎖定 `11..26 pt`）並統一採用 `Sans Medium` 字重，配合深色、淺色、經典及自訂背景的專用高對比標註色板與鎖定列 `0.92` 不透明度，在直式與橫式候選窗下同樣清晰好讀。
- **精簡 GNOME 應用程式列表為單一「KeyKey 偏好設定」圖示（`KeyKeyLinux#2`）：**
  - 將原本出現於 GNOME 應用程式列表的 3 個 KeyKey 圖示整併為單一可見的 **KeyKey 偏好設定** 圖示（為 `keykey-pad.desktop` 與 `keykey-setup.desktop` 加上 `NoDisplay=true`，同時保留首次安裝自動啟動與視窗圖示對應）。
  - 右鍵點按 **KeyKey 偏好設定** 圖示即可透過快捷動作直達 **設定精靈** 與 **打字練習**；偏好設定視窗底部亦新增一鍵 **「設定精靈...」** 按鈕，展開 **「試打區」** 後旁邊並設有 **「獨立試打視窗...」** 按鈕。
- **GTK 3 偏好設定細節保護（對齊 `KeyKeyWin v1.2.2`）：**
  - 當鍵盤焦點位於顏色選擇按鈕、一般按鈕、下拉選單或列表時按 `Enter` 會正常觸發該控制項，不再誤關偏好設定視窗。
  - 編輯倉頡其他設定並儲存時，除非手動切換萬用字元開關或執行還原預設值，否則完整保留自訂或單項萬用字元（`MatchOneChar` / `MatchZeroOrMoreChar`）設定。
- **特別鳴謝（Community Credits）：**
  - 感謝 `@elias-thorn` 回報並協助驗證候選窗反白與標註可讀性（`keithligh/KeyKeyWin#46`）及 GNOME 應用程式列表重複圖示問題（`keithligh/KeyKeyLinux#2`）。
- **升級方式：**
  - **Ubuntu（`.deb`）：** 下載 `keykey_1.2.2_amd64.deb`（或 ARM64 `keykey_1.2.2_arm64.deb`），或透過「偏好設定 -> 關於 -> 檢查更新」下載並完成 SHA-256 校驗後安裝（完整保留 `~/.local/share/KeyKey` 個人詞庫與設定）。
  - **Fedora Workstation（`.rpm`）：** 下載 `keykey-1.2.2-1.x86_64.rpm`（或 ARM64 `keykey-1.2.2-1.aarch64.rpm`），執行 `sudo dnf upgrade ./keykey-1.2.2-1.x86_64.rpm` 或透過 GNOME Software 升級。

### English

This focused release resolves two verified Linux desktop community issues and adds `KeyKeyWin v1.2.2` Preferences safety parity:

- **Synced Live Candidate Highlight & Adaptive Contrast (`KeyKeyWin#46`):**
  - Fixed live (pre-lock) candidate row 0 rendering as dull grey/light-brown in Dark Mode (both on default system accent and when selecting Blue or any custom highlight color). The live highlight row now blends cleanly from the active theme accent or configured Highlight Color so live typing matches the Appearance preview (Classic Purple's tuned default tint is preserved).
  - Bright highlight colors (such as Yellow, LightGray, or White) automatically switch highlight text to high-contrast dark ink across the candidate popup, Appearance preview, floating bar pills, IBus inline preedit, and Typing Pad.
- **Improved Candidate Jyutping & Annotation Legibility (`KeyKeyWin#46`):**
  - Increased candidate annotation typography from `0.72x` to `0.80x` (`11..26 pt`) using unified `Sans Medium` weight, backed by a dedicated high-contrast annotation palette across Dark, Light, Classic, and custom backgrounds plus `0.92` locked-row opacity for crisp horizontal and vertical rendering.
- **Single Clean GNOME App-Grid Launcher (`KeyKeyLinux#2`):**
  - Consolidated the 3 duplicate KeyKey app-grid icons into a single visible **KeyKey Preferences** launcher by setting `NoDisplay=true` on `keykey-pad.desktop` and `keykey-setup.desktop` while preserving first-run autostart and window icon matching.
  - Added Freedesktop right-click quick actions (**Setup Wizard** and **Typing Pad**) to **KeyKey Preferences**, plus 1-click **Setup Wizard...** in the Preferences footer and **Typing Pad...** inside the collapsible Sandbox drawer.
- **GTK 3 Preferences Safety Guards (`KeyKeyWin v1.2.2` Parity):**
  - Pressing `Enter` while focus is on a color button, action button, combo box, or tree view now activates that control instead of dismissing Preferences.
  - Saving unrelated Cangjie settings preserves custom or partial wildcard keys (`MatchOneChar` / `MatchZeroOrMoreChar`) unless the wildcard toggle is explicitly changed or factory defaults are restored.
- **Community Credits:**
  - Special thanks to `@elias-thorn` for reporting and helping verify candidate highlight & annotation legibility (`keithligh/KeyKeyWin#46`) and GNOME app-grid launcher consolidation (`keithligh/KeyKeyLinux#2`).
- **How to Upgrade:**
  - **Ubuntu (`.deb`):** Install `keykey_1.2.2_amd64.deb` (or `keykey_1.2.2_arm64.deb` on ARM64), or use **Preferences -> About -> Check for Updates** (mandatory SHA-256 verification; preserves `~/.local/share/KeyKey`).
  - **Fedora Workstation (`.rpm`):** Install `keykey-1.2.2-1.x86_64.rpm` (or `keykey-1.2.2-1.aarch64.rpm` on ARM64) via GNOME Software or `sudo dnf upgrade ./keykey-1.2.2-1.x86_64.rpm`.

### 下載與校驗

- **Ubuntu 桌面版（`.deb`）：** `keykey_1.2.2_amd64.deb`、`keykey_1.2.2_arm64.deb`
- **Fedora Workstation（`.rpm`）：** `keykey-1.2.2-1.x86_64.rpm`、`keykey-1.2.2-1.aarch64.rpm`
- **SHA-256 校驗碼：** `SHA256SUMS.txt`

### Downloads & Checksums

- **Ubuntu Desktop (`.deb`):** `keykey_1.2.2_amd64.deb`, `keykey_1.2.2_arm64.deb`
- **Fedora Workstation (`.rpm`):** `keykey-1.2.2-1.x86_64.rpm`, `keykey-1.2.2-1.aarch64.rpm`
- **Checksums:** `SHA256SUMS.txt`

KeyKeyLinux created by Keith Li, follow me on [LinkedIn](https://www.linkedin.com/in/keithlihk/) or [keithli.com](https://keithli.com/). MIT License.

**Full Changelog**: https://github.com/keithligh/KeyKeyLinux/compare/v1.2.1...v1.2.2

> [!IMPORTANT]
> **請勿在 `KeyKeyLinux` 修改 `EngineRust/`、`DataTables/` 或 `Tools/BuildDatabase.py`！**
> 這些共用核心檔案會由上游主倉庫 **[`keithligh/KeyKeyWin`](https://github.com/keithligh/KeyKeyWin/issues/new/choose)** 的發佈標籤單向同步並覆寫。
> 若你的改動涉及輸入法引擎、詞庫或跨平台功能，請先到 `KeyKeyWin` 開設簡短設計 Issue 或 PR，讓你的貢獻能順利同步至 Windows、macOS 與 Linux 三個平台。

## 變更摘要
<!-- 簡要說明這個 PR 解決了哪個 Linux 原生前端或打包問題 -->

- 相關 Issue：Fixes <!-- #123 或 keithligh/KeyKeyWin#44 -->

## 影響範圍（僅限 Linux 原生前端）
- [ ] Linux 原生介面與 IBus 引擎封裝（`Linux/`）
- [ ] Linux 打包與安裝腳本（`Packaging/ubuntu/`、`Packaging/fedora/`）
- [ ] 文件或測試

## 檢查清單
- [ ] 已閱讀 [`CONTRIBUTING.md`](https://github.com/keithligh/KeyKeyWin/blob/main/CONTRIBUTING.md)（[English](https://github.com/keithligh/KeyKeyWin/blob/main/CONTRIBUTING.en.md)），重大改動已先在 Issue 對齊設計
- [ ] 未修改下游唯讀鏡像檔案（`EngineRust/`、`DataTables/`、`Tools/BuildDatabase.py`），亦未修改受保護字表 `DataTables/Relaxhk.cin`
- [ ] 未手動修改發佈版本號或 `Packaging/ReleaseNotes.md`（版本號緊貼上游 `KeyKeyWin`，發佈時由維護者統一更新）
- [ ] 已執行 Linux 本地建置與測試並確認通過：
  - `./Tools/build-linux.sh`
  - `./Tools/smoke-linux.sh`

## 測試紀錄
```text
<!-- 貼上測試通過摘要與測試環境（例如 Ubuntu 24.04 / Fedora 41） -->
```

## 致謝與參考來源（選填）
<!-- 本專案暫未採用 Co-authored-by 機制；如本 PR 參考了其他貢獻者的 Issue、建議或原型，請在此註明，我們會在 Commit（Reported-by / Suggested-by / Ref）與發佈筆記公開致謝 -->
- 參考來源：<!-- 例如：Reported-by: @username / Suggested-by: @username / Ref: keithligh/KeyKeyWin#44 -->

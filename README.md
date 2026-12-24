<div align="center">
  <h1>KeyKey for Ubuntu</h1>
  <p>
    <strong>經典 KeyKey 打字靈魂，移植到 Ubuntu。</strong><br />
    以<strong>粵語輸入優先</strong>的全套<strong>繁體中文輸入法</strong>：連續整句<strong>智慧粵語</strong>、速成／倉頡（5代與3代）、五筆畫、漢語拼音、好打／傳統注音，以及自訂 <code>.cin</code> 碼表。<br />
    <sub>The classic KeyKey typing soul, ported to Ubuntu. Cantonese-first Traditional Chinese IME.</sub>
  </p>
  <p>
    上游專案：
    <a href="https://github.com/keithligh/KeyKeyMac">KeyKeyMac</a>
    ·
    <a href="README.en.md">English</a>
  </p>
</div>

## 這是什麼

KeyKey for Ubuntu 共用 KeyKeyMac 的純 Rust 語言引擎與 `KeyKeyLexicon.klm` 詞庫，並以 Ubuntu 內建的 **IBus + GTK 3** 做成原生桌面輸入法。打字全程離線。

預設輸入法是 **智慧粵語（新耶魯）**。可隨時切換鬆馳耶魯、新耶魯單字碼表、速成／倉頡、五筆畫、漢語拼音與注音。

使用者體驗以 KeyKeyMac 為準：打字時會出現**浮動狀態列**、直式或橫式候選窗、符號表與標點鍵盤。偏好設定有**九個分頁**：一般、粵語、拼音／注音、倉頡/速成、通用、外觀、詞庫、符號、關於。

## 安裝（Ubuntu 桌面用家）

最簡單的方法是安裝 `.deb`，不必開終端機，也不必自己編譯。

1. 下載 `keykey_1.0.75_amd64.deb`。
2. 在檔案管理員雙擊這個檔案。
3. Ubuntu 會開啟軟件安裝畫面。按 **安裝**，然後輸入密碼。
4. 安裝完成後，會自動開啟 **開始使用 KeyKey**。如果沒有出現，到應用程式列表開啟它。
5. 先按 **開始使用** 或 **只試打**，輸入 `mgoi` 再按空白鍵，確認出現 **唔該**。
6. 若要在任何視窗打字，確認 KeyKey 已加入輸入來源。之後用 **Super+Space** 切換到 KeyKey。

如果 KeyKey 暫時未出現在輸入法清單，登出再登入，然後再開啟 **開始使用 KeyKey**，按 **再檢查一次**。

解除安裝：開啟 Ubuntu 的應用程式／軟件中心，找到 KeyKey，選擇移除。個人詞庫預設會保留在 `~/.local/share/KeyKey`。

## 從原始碼編譯（開發者）

Ubuntu 24.04 或相容版本，以及：

```bash
sudo apt-get install -y build-essential pkg-config cargo \
  libgtk-3-dev libibus-1.0-dev ibus libsqlite3-dev libicu-dev \
  libx11-dev libxi-dev \
  fonts-noto-cjk dpkg-dev gettext
```

```bash
./Tools/build-linux.sh
./Packaging/ubuntu/build-deb.sh
sudo apt install ./dist/keykey_1.0.75_amd64.deb
```

## 試打

| 輸入 | 結果 |
| :--- | :--- |
| `mgoi` + 空白鍵 | 唔該 |
| `neihou` + 空白鍵 | 你好 |
| `hai` + 空白鍵 | 係 |
| 鬆馳耶魯 `ngo` + `1` | 我 |
| 倉頡五代 `a` + 空白鍵 + `1` | 日 |
| 漢語拼音 `wo` + 空白鍵 | 我 |
| 漢語拼音 `dao` + `Tab` + 空白鍵 | 刀 |

常用快捷鍵：

| 快捷鍵 | 功能 |
| :--- | :--- |
| `Ctrl+\` | 循環切換 KeyKey 輸入法 |
| `1–9, 0` | 選取候選字 |
| 空白鍵 | 送出首選（智慧粵語預設） |
| `Shift+空白鍵` | 全形／半形 |
| `Ctrl+Alt+,` | 標點鍵盤 |
| `Ctrl+Alt+.` | 符號表 |
| `Tab` | 漢語拼音切換聲調；智慧粵語手動斷詞 |

個人詞庫與 `.plist` 設定放在 `~/.local/share/KeyKey`，格式與 KeyKeyMac 相容。

## 解除安裝

桌面用家：在 Ubuntu 軟件中心移除 KeyKey。

開發者若用原始碼安裝：

```bash
./Packaging/ubuntu/uninstall.sh
# 若要一併清除個人詞庫：
./Packaging/ubuntu/uninstall.sh --purge-user-data
```

## 授權

MIT License。詞庫與碼表授權見 [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md)。

KeyKey for Ubuntu 由 Keith Li 創作，與 Yahoo 並無隸屬關係。

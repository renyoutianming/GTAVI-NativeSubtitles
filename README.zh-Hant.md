# GTAVI-NativeSubtitles（GtaNativeSub）

[简体中文](README.md) · [English](README.en.md) · **繁體中文** · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md)

> 目前版本 **v0.4.9** · [下載發布包](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [GTA6-Mods 介紹頁](https://gta6-mods.fr/zh/gtavi-nativesubtitles/)

給《GTA VI》PC 非官方移植版使用的中文本地化模組：**把遊戲原生對白字幕替換成譯文，並替電台、歌詞、路人閒聊、警察調度等本來沒有字幕的音訊補上字幕**。

## 能做到什麼程度

| 項目 | 效果 |
| --- | --- |
| **原生對白字幕** | 直接改掉遊戲自己要顯示的字串，不在畫面上另疊一層 HUD。遊戲原本的字體、描邊、顯示時間與「說話人: 內容」格式完全保留；查不到譯文或遊戲版本不符時會顯示原文，不會亂碼或當機。 |
| **音訊字幕** | 電台主持人、音樂歌詞、附近路人、警察調度會以原生對白風格顯示。電台會冠上電台名稱（如 `Afrobank FM: …`），警用語音冠上 `調度員` / `空中調度` / `警員`；歌詞與路人不加前綴。 |
| **分類自訂** | 依譯文庫六個分類（廣播和播客、音樂和歌詞、NPC對話、警用無線電、零英里：基地和軍用無線電、警務報道補充）分別設定：**顯示開關、位置、字號（60–180%）、說話人／正文／描邊顏色**。位置可選底部原生字幕位、頂部、左側或右側貼邊窄欄（不擋畫面中央），四個位置的範圍也可調整。 |
| **遊戲內設定面板** | 按 **F8**（可自訂）或從暫停選單進入，共五個頁籤：通用／分類／位置／面板／更新。任何調整立即生效並自動寫回 `config.ini`，不用重開遊戲。面板支援 **12 種介面語言**，「面板顯示語言」與「譯文語言」各自獨立。 |
| **檢查更新** | 「更新」頁可**手動**檢查本模組與譯文庫是否有新版，由你決定要或不要；下載會驗 SHA256，等遊戲關閉後自動安裝並備份舊檔，保留你的 `config.ini`。 |

**先確認適用範圍**

- 原生**對白**字幕的位置與字號由遊戲控制，本模組只換文字；能自由調整位置、顏色、字號的是上述六類**音訊字幕**。
- 發布包內附的是**簡體中文**譯文庫（約 126.6 萬條，來自 LocalizationPlus）。面板可以切換成繁體中文介面，但**不會因此把字幕譯文變成繁體**；想換譯文需在「翻譯語言」列選用 `data\` 裡其他 `.nsr` 譯文庫。
- 只適用於下列特定遊戲建置與載入器；不含遊戲本體或任何繞過防盜版的程式，僅供單機使用。

## 安裝前準備

1. **Windows 10/11 x64**，且已裝好可正常進遊戲的《GTA VI》PC 非官方移植版（本版對應 Scarlett：`game\game_scarlett_master.exe`，PE 時間戳 `0x6AF783D4`）。
2. **VISE 相容載入器**（[VISE 安裝說明](https://gta6-mods.fr/zh/vise-vi-script-extender/)）：Vodka 系 runner 裝到 `plugins\`，ViceHook / LARP 裝到 `mods\`。本模組是 ASI 外掛，必須由這類載入器載入。
3. **遊戲字型需含中文字形**，否則譯文會顯示成方框。
4. 安裝前請**關閉遊戲與啟動器**，磁碟預留約 600 MB（壓縮包約 240 MB，解開後更大）。
5. 音訊字幕需要包內的 `GtaSub.asi` 音訊探針與可攜式 Python 執行環境；少了它們就只會有原生對白替換。

## 安裝步驟

1. 到 [GitHub Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) 下載 `GtaNativeSub-0.5.0-scarlett-6AF783D4.zip` 並解壓（SHA256：`f6f1244e00a7c77b865b12c299a4697a8cf8450a796e0b729202c0c72dfc7ef4`）。
2. 在解壓資料夾按住 Shift + 右鍵 →「在此處開啟 PowerShell 視窗」，先跑**預演**。安裝程式會自動偵測啟動器、載入器目錄與遊戲執行檔（涵蓋 VODKA、LarpCity、VIctory、AmericasLauncher、ScriptHook VI、VISE、ViceHook、AudacityHook 與一般代理 ASI 載入器），驗證版本與檔案完整性，並列出將寫入的路徑，不會複製任何檔案：

```powershell
.\installer\install.ps1 -DryRun
```

3. 確認目標無誤後正式安裝：

```powershell
.\installer\install.ps1
```

若自動偵測找不到，可明確指定（`plugins\` 給 VISE、`mods\` 給 ViceHook / LARP、`mods\GtaNativeSub\` 給 ScriptHook VI）：

```powershell
.\installer\install.ps1 -RunnerPath "<runner 目錄>" -GamePath "<遊戲目錄>" -LoaderDirectory plugins
```

完整啟動器相容表、環境變數與衝突排查見 [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)。

4. 啟動遊戲後按 **F8**，看得到面板、對白字幕變成中文即安裝成功。想確認音訊字幕橋接有沒有啟動，可查看 `<loader>\GtaNativeSub.log` 中的 `loader=...`、`profile=...`、`translation map loaded` 與 `caption bridge started`。

> 也可以手動複製，但目錄結構必須保持：`GtaSub.asi` 與 `GtaNativeSub.asi` 同層，`GtaNativeSub\` 與它們同層。

```text
<loader>\
  GtaNativeSub.asi
  GtaSub.asi
  GtaNativeSub\  config.ini / data\zh-Hans.nsr / profiles\ / runtime\ / tools\ / gamesub\ / worker_assets\
```

**升級／解除安裝**（都要先關遊戲；預設只預演，加 `-Execute` 才會實際執行）：

```powershell
.\installer\reinstall.ps1 -Execute
.\installer\uninstall.ps1 -Execute
# 自動偵測失敗時可補 -RunnerPath / -GamePath / -LoaderDirectory
```

解除安裝會先做逐檔 SHA-256 校驗備份，再只把本模組的檔案移到資源回收桶，不會動到其他模組。

## 遊戲內怎麼用

按 **F8** 開關面板；`Tab` / `Shift+Tab` 切頁、`↑` `↓` 選項目、`←` `→` 調數值（長按連續調整，鬆手即停）、`Enter` 確認或進入細節頁、`Esc` 返回或關閉面板。

常見用法：

- **只在右側顯示警用無線電**：「分類」→ 選「警用無線電」按 `Enter` → 把「顯示位置」改為 `right`，其餘分類視需要關閉；「位置」頁可調側欄寬度與邊距。
- **介面想看繁體、字幕維持簡體**：「面板」→「顯示語言」選 `繁體中文`，「翻譯語言」保持 `简体中文 (zh-Hans)`。
- **F8 跟遊戲按鍵衝突**：「面板」→「選單快捷鍵」按 `Enter`，再按新鍵（Esc 取消）。
- **檢查新版**：「更新」→「立即檢查更新」，再分別對模組與譯文庫選「是／否」。

面板開啟時只攔截自己會用到的按鍵（方向鍵、Enter、Esc、Backspace、Tab 與目前快捷鍵），WASD 與打字照常傳給遊戲。

## 示範圖

| 音訊字幕效果（模擬畫面） | 設定面板 · 分類頁 |
| --- | --- |
| <img src="docs/images/demo-overlay-captions.png" width="440" alt="音訊字幕示意：頂部電台、左右警用無線電、底部原生對白字幕"> | <img src="docs/images/panel-categories.png" width="440" alt="設定面板分類頁"> |
| **分類樣式頁**：開關、位置、字號與三色 | **更新頁**：手動檢查模組與譯文庫版本 |
| <img src="docs/images/panel-style.png" width="440" alt="分類樣式頁"> | <img src="docs/images/panel-update.png" width="440" alt="更新頁"> |

> 以上為外掛自身繪製程式在離線預覽中搭配模擬畫面與範例譯文產生，**並非實機遊戲截圖**。

## 翻譯來源

**簡體中文譯文不是本專案原創**，來自開源社群專案 **LocalizationPlus**：[Veyra-LocalizationPlus](https://github.com/liusihang/Veyra-LocalizationPlus) 與 [GTAVI-LocalizationPlus-Translations](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations)。本版取自上游提交 `f202392936c87b61f980f1346de8f85219060a0e`（打包修訂 `2026.12.27-f2023929`），本專案只把譯文與音訊 cue 包成索引，未改寫譯文。

譯文資料採 **CC BY-SA 4.0**（見 [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md)），轉載或改編須署名 **LocalizationPlus translation contributors** 並以相同許可發布。遊戲對白、歌詞、名稱等第三方原文仍歸 Rockstar Games / Take-Two Interactive 等權利人所有。

## 貢獻者、參考函式庫與授權

- 貢獻者：[`CONTRIBUTORS.md`](CONTRIBUTORS.md)（作者與維護者：任由天明 `@renyoutianming`；LocalizationPlus 譯文貢獻者；以及下列第三方元件作者）。
- 呼叫與參考的函式庫：[`docs/REFERENCES.md`](docs/REFERENCES.md)（VISE C ABI，MIT；MinHook，BSD 2-Clause；GtaSub.asi／AudioProbe v2，GPL-3.0；Python 3.12 embeddable，PSF；Win32／GDI+）。
- 本專案程式碼與文件：**GNU GPL v3.0-only**（[`LICENSE`](LICENSE)）；第三方元件依各自授權，見 [`NOTICE.txt`](NOTICE.txt)。

啟動器相容矩陣與自動偵測說明見 [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)；完整設定鍵、日誌排障、profile 或原始碼建置說明請見簡體中文完整技術手冊 [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md)。

> 本模組與 Rockstar Games / Take-Two Interactive 無關，不含遊戲檔案或繞過防盜版的內容，請勿用於多人或反作弊環境。

# GtaNativeSub

[简体中文](README.md) · [English](README.en.md) · **繁體中文** · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md)

把《Grand Theft Auto VI》（Scarlett 版，`game_scarlett_master.exe`，PE 時間戳 `0x6AF783D4`）的**原生對白字幕**替換成譯文——直接改遊戲自己渲染的字串，而不是在畫面上另外疊一層 HUD 字幕。

目前版本：**v0.4.9** → [下載發布包](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest)

> 本專案是單人模式的文字替換 mod，與 Rockstar Games、Take-Two Interactive 沒有關聯，也不包含遊戲本體或遊戲資源檔；請勿在多人遊戲或反作弊環境中使用。

## 檢查更新

「更新」頁簽可**手動**檢查本 Mod 與翻譯庫版本（啟動時不會自動聯網）：

| 檢查對象 | 本機版本 | 遠端版本 | 更新內容 |
| --- | --- | --- | --- |
| 本 Mod | `GtaNativeSub\NOTICE.txt` 首行版本 | 本倉庫 `releases/latest` 的 tag 與 zip（含 SHA256） | 替換 `GtaNativeSub.asi` 與隨包檔案，保留使用者 `config.ini` |
| 翻譯庫 | `data\<locale>.nsr` 內的 `source_commit` / `subtitle_revision` | LocalizationPlus `releases/latest` 的 tag 與 `pack.<locale>.zip` | 重建 `data\<locale>.nsr`；zh-Hans 另重建 `worker_assets\gtasub_subs.pack.sqlite` |

- 按 Enter 執行「立即檢查更新」，對本 Mod 與翻譯庫分別彈出「是，立即下載 / 否，取消」確認頁（Esc 取消）。
- 下載僅限 GitHub HTTPS 並核驗 SHA256；為避免覆寫執行中的檔案，會先暫存於 `updates\downloads` 並**等遊戲結束後自動安裝**，舊檔備份於 `updates\backup`。
- 譯文仍來自 [LocalizationPlus](#翻譯來源)（CC BY-SA 4.0，署名 LocalizationPlus translation contributors）；離線時僅於狀態列顯示錯誤，不影響已安裝檔案。

## 示範

| 自繪音訊字幕（模擬畫面） | 設定面板 · 通用頁 |
| --- | --- |
| <img src="docs/images/demo-overlay-captions.png" width="440" alt="自繪音訊字幕示意：頂部電台、左右側面警用無線電、底部原生對白字幕"> | <img src="docs/images/panel-general.png" width="440" alt="設定面板通用頁（簡體中文）"> |
| **分類頁**：六個分類的開關與「位置 · 字號」摘要 | **分類樣式頁**：顯示開關、位置、字號、說話人 / 正文 / 描邊三色 |
| <img src="docs/images/panel-categories.png" width="440" alt="設定面板分類頁"> | <img src="docs/images/panel-style.png" width="440" alt="分類樣式頁（英文介面）"> |
| **更新頁**：本 Mod 與翻譯庫版本、檢查按鈕與狀態 | **確認頁**：是 / 否，由使用者決定是否下載 |
| <img src="docs/images/panel-update.png" width="440" alt="設定面板更新頁"> | <img src="docs/images/panel-update-confirm.png" width="440" alt="更新確認頁"> |

> 以上為示範圖，由外掛自身的繪製程式（`src/overlay.cpp`）在離線預覽程式中以模擬遊戲畫面與範例譯文產生，**並非實機遊戲截圖**；徽章版本 0.4.9，介面分別展示簡體中文與英文（`menu_language` 支援 12 種語言）。

## 翻譯來源

**簡體中文譯文不是本專案原創**，來自開源社群專案 **LocalizationPlus**：

| 專案 | 網址 |
| --- | --- |
| Veyra-LocalizationPlus | <https://github.com/liusihang/Veyra-LocalizationPlus> |
| GTAVI-LocalizationPlus-Translations | <https://github.com/liusihang/GTAVI-LocalizationPlus-Translations> |

- **來源版本**：上游提交 `f202392936c87b61f980f1346de8f85219060a0e`（短哈希 `f2023929`），打包修訂 `2026.12.27-f2023929`。
- **本專案的處理**：`tools/build_translation_map.py` 將上游譯文包成唯讀索引 `data/zh-Hans.nsr`（收錄 1,266,671 條已審定簡體中文記錄）；`worker_assets/` 的音訊字幕 cue 資料同樣衍生自此譯文來源。譯文由 LocalizationPlus 貢獻者翻譯與校對，本專案未改寫內容。
- **許可與署名**：譯文資料採 **CC BY-SA 4.0**（見 [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md)），轉載 / 改編須保留署名（**LocalizationPlus translation contributors**）並以相同許可發布；貢獻者僅就自己享有權利的原創部分授權。
- **不在許可範圍**：遊戲對白、歌詞、名稱等第三方原始內容仍歸 Rockstar Games / Take-Two Interactive 等權利人，不在本專案 GPL / CC 授權之內。
- **其他語言**：倉庫不分發簡體中文（`zh-Hans.nsr`）以外的譯文庫；面板「翻譯語言」只列出 `data\*.nsr` 中實際存在的檔案。

## 用途與原理

GtaNativeSub 是一個 ASI 外掛，由相容 VISE 的宿主載入（Vodka 系 runner 的 `plugins\`，或 ViceHook / LARP 的原生 `mods\`）。它分為兩部分：

1. **原生字幕替換**：hook 遊戲的字幕文字函式，命中譯文索引（`data\*.nsr`）時替換回傳字串或第三個參數，未命中則原樣回傳。因此原生字體、描邊、時間軸與「說話人: 文字」格式完全不變。
2. **音訊字幕橋接**：電台主持人、歌詞、路人閒聊與警察調度沒有原生對白字幕。隨包的可攜式 Python worker（`tools\native_subtitles_worker.py`）讀取未修改的 `GtaSub.asi` 音訊探針寫出的 `AudioProbe.state / .speech / .lookups`，用 `worker_assets\` 的 cue 資料解析成字幕。預設（`caption_render=overlay`）由外掛以原生對白風格自繪（粗體、粗描邊、柔和陰影、無背景條、說話人獨立上色）；`caption_render=native` 則交回遊戲 `subtitle_add` 與字幕管理器排隊。

所有設定都能在遊戲內即時調整並寫回 `config.ini`：按 **F8**（可自訂）或從暫停選單的 **GtaNativeSub 字幕設定** 進入。

## 功能

- **文字層替換**：不疊 HUD、不重複顯示，保留原生排版。
- **六個字幕分類**（對應譯文庫分區）：廣播和播客、音樂和歌詞、NPC對話、警用無線電、零英里：基地和軍用無線電、警務報道補充。
- **每個分類獨立設定**：顯示開關、位置（`bottom` 原生位置 / `top` 頂部 / `left` 左側 / `right` 右側窄欄）、字號（60–180%）與說話人 / 正文 / 描邊三色。
- **四個位置範圍可調**：`top_y`、`bottom_y`、`side_y`、`side_width`、`side_inset`（皆為視窗尺寸百分比）。
- **說話人前綴**：電台用目前電台名，警用語音用 調度員 / 空中調度 / 警員；歌詞與路人閒聊不加前綴。
- **自繪設定面板**（GDI+ 分層視窗），介面支援 **12 種語言**（zh-Hans / zh-Hant / en / ja / ko / ru / es / pt / fr / de / it / pl），`menu_language=auto` 跟隨目前譯文庫語言；顯示語言與翻譯語言互不影響。
- **翻譯語言即時切換**：在面板「翻譯語言」列循環 `data\*.nsr` 內所有譯文庫，立即生效並寫回 `locale` / `database`。
- **可自訂面板快捷鍵**：預設 **F8**。面板開啟時安裝低層鍵盤鉤子（`WH_KEYBOARD_LL`），**只吞面板自己用到的按鍵**（方向鍵、Enter、Esc、Backspace、Tab、目前快捷鍵；重綁快捷鍵時才吞全部），WASD、打字等按鍵照常傳給遊戲；長按調整時**鬆手即停**。
- **安全回退**：建置不符、首字節校驗失敗、文字解析失敗或未命中譯文時都保留原文並寫入日誌。
- **可安裝可卸載**：安裝 / 卸載 / 重裝腳本預設為預演模式，逐檔 SHA-256 校驗，卸載是移到資源回收筒。

## 環境需求

| 項目 | 需求 |
| --- | --- |
| 系統 | Windows 10/11 x64 |
| 載入器 | 相容 VISE 的宿主（Vodka 系 runner，裝到 `plugins\`），或 ViceHook / LARP 原生 `mods\`（`install.ps1 -LoaderDirectory mods`） |
| 遊戲 | `<遊戲目錄>\game\game_scarlett_master.exe`，PE 時間戳需與 `profiles` 內的 profile 一致 |
| 宿主能力 | `hooks`（字幕替換必需）；`keyboard`、`pause_menu` 用於面板與暫停選單入口。面板與預設音訊字幕由外掛自繪，不依賴宿主 `overlay_draw` |
| 字型 | 遊戲需具備中文字形，否則譯文顯示為方塊 |

## 安裝

從 [Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) 下載 `GtaNativeSub-0.4.9-scarlett-6AF783D4.zip`，然後在解壓後的目錄執行：

```powershell
# 先預演：校驗載入器、遊戲版本與發布包完整性，列出將寫入的路徑
.\installer\install.ps1 -RunnerPath "<runner 目錄>" -GamePath "<遊戲目錄>" -DryRun

# 安裝到 VISE runner 的 plugins\ 目錄
.\installer\install.ps1 -RunnerPath "<runner 目錄>" -GamePath "<遊戲目錄>"

# 或安裝到 ViceHook / LARP 的 mods\ 目錄
.\installer\install.ps1 -RunnerPath "<runner 目錄>" -GamePath "<遊戲目錄>" -LoaderDirectory mods
```

安裝後的目錄結構（相對於載入器目錄）：

```text
<loader>\
  GtaNativeSub.asi
  GtaSub.asi                      音訊探針（寫出 AudioProbe.*）
  GtaNativeSub\
    config.ini  NOTICE.txt  LICENSE  LICENSE-TRANSLATIONS.md
    data\zh-Hans.nsr              譯文索引（約 275 MB）
    profiles\*.ini                遊戲 build profile
    runtime\                      可攜式 Python 3.12 執行環境
    tools\native_subtitles_worker.py
    gamesub\probe_*.py
    worker_assets\                gtasub_subs.pack.sqlite、catalog.vsc、probe_map.sqlite、radio_stations.json
```

外掛依 ASI 所在目錄定位設定、譯文庫、profile 與 `AudioProbe.*`，所以此結構不可更改，`GtaSub.asi` 必須與 `GtaNativeSub.asi` 放在同一層。

卸載：`.\installer\uninstall.ps1 -RunnerPath "<runner>"`（預演），加 `-Execute` 才會校驗備份後移到資源回收筒。升級：`.\installer\reinstall.ps1 -RunnerPath "<runner>" -GamePath "<遊戲>" -Execute`。

## 遊戲內面板操作

| 按鍵 | 作用 |
| --- | --- |
| `Tab` / `Shift+Tab` | 在四個頁籤間切換：通用 → 分類 → 位置 → 面板（每頁記住游標位置） |
| `↑` / `↓` | 選擇條目（循環） |
| `←` / `→` | 調整數值或切換開關；分類列上循環位置；樣式頁調整位置、字號與三色。長按連續調整，鬆手立即停止 |
| `Enter` | 確認 / 執行；在分類列開啟該分類的樣式頁（顯示開關、位置、字號、說話人 / 正文 / 描邊色）；在快捷鍵列開始捕獲新按鍵 |
| `Esc` / `Backspace` | 樣式頁：返回分類列表；捕獲中：取消捕獲；任一主頁籤：關閉面板並釋放鍵盤鉤子 |
| 目前快捷鍵（預設 `F8`） | 開關面板 |

分類列直接顯示「位置 · 字號」摘要（如 `頂部 · 100%`）；三個顏色列左側有顏色預覽方塊。

## 設定檔

`<loader>\GtaNativeSub\config.ini`，完整鍵位說明與排障請看簡體中文完整手冊 [`README.md`](README.md)（“配置文件”“日志与排障”章節）。常用鍵：

- 全域：`enabled`、`fuzzy`、`fuzzy_threshold`、`fuzzy_margin`、`allow_any_caller`、`log_matches`、`bridge`、`caption_render`、`locale`、`database`、`menu_language`、`menu_hotkey`
- 各分類（`radio` / `music` / `npc` / `police` / `military` / `police_report`）：`show_<類別>`、`pos_<類別>`、`scale_<類別>`、`speaker_color_<類別>`、`text_color_<類別>`、`outline_color_<類別>`
- 位置範圍：`top_y`、`bottom_y`、`side_y`、`side_width`、`side_inset`

## 從原始碼建置

需要 Visual Studio C++ x64 工具鏈（`vswhere` 能找到 `vcvars64.bat`）。倉庫只追蹤原始碼、腳本、測試、文件與小型第三方原始碼；大體積的資料與執行環境（`data\*.nsr` 約 275 MB、`worker_assets\` 約 290 MB、`runtime\` 約 22 MB）只隨 Release 壓縮包分發，建置前請從發布包複製到相同路徑（或用 `tools\build_translation_map.py` 重新生成譯文索引）。

```powershell
.\build.ps1 -Test          # 編譯 + 單元測試 + 八組整合測試
.\build.ps1                # 只編譯
.\build.ps1 -TestOnly      # 只跑測試
.\installer\package.ps1    # 打包 dist\GtaNativeSub-<版本>-scarlett-6AF783D4.zip
.\runtime\python.exe tests\test_bridge.py   # 音訊字幕 worker 測試
```

編譯選項 `/std:c++17 /O2 /MT /W4`，靜態連結 CRT。

## 呼叫與參考的函式庫

完整表格（含連結與許可）見 [`docs/REFERENCES.md`](docs/REFERENCES.md)：

| 元件 | 作者 / 來源 | 許可 | 用途 |
| --- | --- | --- | --- |
| VISE 公共 C ABI（`vise.h`，ABI 1.8） | letilav0 | MIT | 宿主能力表：`hooks`、`keyboard`、`pause_menu`、日誌 |
| MinHook | Tsuda Kageyu 及貢獻者 | BSD 2-Clause | ViceHook 側指令重定位 hook |
| GtaSub.asi（AudioProbe v2，來自 GtaSub-Native） | k1447266100-alt 及貢獻者 | GPL-3.0 | 原樣分發的音訊探針；ASI 載入方式亦參考該專案 |
| Python 3.12 embeddable 執行環境 | Python Software Foundation | PSF License | 執行音訊字幕 worker（內建 sqlite3） |
| 譯文資料 | LocalizationPlus 譯文貢獻者（liusihang/Veyra-LocalizationPlus、liusihang/GTAVI-LocalizationPlus-Translations） | CC BY-SA 4.0 | 簡體中文譯文與衍生 cue 資料 |
| Win32 / GDI+ | Microsoft | 系統元件 | 低層鍵盤鉤子、分層視窗、GDI+ 繪製、檔案映射、行程管理 |
| MSVC C++ 工具鏈 | Microsoft | — | 編譯 |

## 貢獻者

完整名單見 [`CONTRIBUTORS.md`](CONTRIBUTORS.md)：

- **任由天明（[@renyoutianming](https://github.com/renyoutianming)）**：作者與維護者，外掛程式碼、建置 / 安裝 / 打包腳本、測試、文件與發布。
- **WorkBuddy（TeleAgent）**：AI 編程助手，協助 0.4.x 面板與鍵盤鉤子、整合測試、打包與多語言文件。
- **LocalizationPlus 譯文貢獻者**：簡體中文譯文資料（CC BY-SA 4.0）。
- **k1447266100-alt（GtaSub-Native）**、**Tsuda Kageyu（MinHook）**、**letilav0（VISE ABI 標頭）**、**Python Software Foundation**：上述第三方元件。

## 許可

- 專案自有程式碼與文件：**GNU GPL v3.0-only** — [`LICENSE`](LICENSE)
- 社群譯文資料：**CC BY-SA 4.0** — [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md)
- 第三方元件依其各自許可 — [`NOTICE.txt`](NOTICE.txt)、[`docs/REFERENCES.md`](docs/REFERENCES.md)

## 已知限制（摘要）

- 原生**對白**字幕的位置與字號仍由遊戲控制，可調整的只有音訊字幕。
- 音訊橋接需要 `GtaSub.asi` 與 `GtaNativeSub.asi` 同目錄執行。
- 自訂快捷鍵不支援組合鍵；方向鍵、Enter、Esc、Backspace、Tab 為面板保留鍵。
- 若低層鍵盤鉤子被安全軟體攔截，面板仍可操作但按鍵會同時傳給遊戲，建議改從暫停選單進入。
- 目前字幕包只產出 `radio` / `music` / `npc` / `police` 四種 kind，`military` 與 `police_report` 的設定已就緒，待字幕包更新後即可生效。

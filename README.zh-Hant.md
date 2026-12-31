# GtaNativeSub（GTA VI 原生字幕）

[簡體中文](README.md) · [English](README.en.md) · **繁體中文** · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Polski](README.pl.md)

> 目前版本 **v0.5.3** · [下載發布包](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [GTA6-Mods 介紹頁](https://gta6-mods.fr/zh/gtavi-nativesubtitles/) · [字幕語言與完成度](docs/LANGUAGES.md)

給《GTA VI》PC 非官方移植版（Scarlett）使用的字幕模組：**把遊戲原生對白字幕替換成你選擇的語言，並替電台、音樂歌詞、路人閒聊、警察調度等原本沒有字幕的音訊補上字幕**。

自 0.5.3 起附帶一個多語言「字幕安裝管理器」，可以安裝／更新／修復／卸載模組，並在 5 種已發布字幕語言之間選擇、下載與切換。

## 0.5.3 更新

- **移除 VISE 安裝方式**：安裝器不再辨識或寫入 VISE 的 `plugins\`，只安裝到 `mods\`（ViceHook / OpenSix / 6Mods / LARP）以及 ScriptHook VI／代理載入點。VODKA 這類 runner 即使殘留 `vise_core.dll` 和 `plugins\`，也不會再把模組裝到不會被載入的目錄。
- **修正 6Mods / OpenSix 安裝後沒有字幕**：6Mods 只複製資料檔案、會跳過全部 `.py`；發布包新增 `worker_assets\worker_bundle.txt`，音訊字幕 worker 會自動改用這個 bundle，F8 面板與音訊字幕都能正常運作。
- **多語言字幕**：支援 5 種已發布的 LocalizationPlus 語言包（簡體中文、繁體中文、Русский、한국어、Português (Brasil)），完成度見下表。
- **新增字幕安裝管理器**（`管理.bat` / `Manager.bat`，12 種介面語言）：偵測遊戲與模組、安裝／更新／修復／卸載、選擇與切換字幕語言、匯入本機語言包。
- **遊戲內面板精簡為四個頁籤**（通用／分類／位置／面板）：**移除「更新」頁**，更新改由管理器或 `Update.bat` 完成。
- **音訊字幕來源標註**：每條音訊字幕都依來源顯示 `說話人: 內容` 格式的本地化標籤（電台名／歌詞／路人／警員／調度員／空中調度）；每個分類可在樣式頁單獨開關「來源標註」。
- **預設面板設定**：廣播預設在頂部；歌詞、NPC 對話、警用無線電預設在底部原生對白上方；六類均顯示、來源標註開啟；疊加模式、`F8`、介面語言跟隨字幕語言、字號 100%、說話人／正文／描邊為紫／白／黑。
- **重寫全部語言 README**：共 12 種語言，見頁面頂端連結。

## 字幕語言與完成度

資料來源：LocalizationPlus 上游 **v1.5.0** 發布索引（產生於 2026-12-29，提交 `6388ba88`）。完整參考集為 **1,266,723** 條字幕。

| 語言 | 代碼 | 整體完成度 | 廣播／播客 | 音樂／歌詞 | NPC 對話 | 警用無線電 | 說明 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| 簡體中文 | `zh-Hans` | **100%** | 100% | 100% | 100% | 100% | 隨安裝包內建，安裝後即可使用 |
| 繁體中文 | `zh-Hant` | **100%** | 100% | 100% | 100% | 100% | 在管理器中下載／匯入 |
| Русский | `ru` | **99.96%** | 100% | 100% | 99.39% | 99.99% | 缺 503 條 NPC、58 條警頻 |
| 한국어 | `ko` | **97.14%** | 100% | 0% | 100% | 100% | 尚無歌詞字幕 |
| Português (Brasil) | `pt-BR` | **97.14%** | 99.89% | 0% | 100% | 100% | 尚無歌詞字幕；缺 2 條 NPC、38 條電台 |

- 整體完成度依上游索引的 `approved / 1,266,723` 計算；實際 `data\*.nsr` 只會寫入原文與譯文都非空的 cue，記錄數會略有差異（簡體中文為 1,266,671 條；52 條音樂 cue 在上游缺原文，音訊字幕包仍會收錄）。
- `ko` / `pt-BR` 的上游語言包暫未收錄歌詞，因此「音樂和歌詞」分類沒有字幕；其餘分類可用。
- 上游語種註冊表還開放了 `es`、`es-419`、`ja`、`fr`、`de`、`ar`、`fa`，但目前**沒有發布包**，完成度為 0%，可向上游社群貢獻。
- 管理器的「字幕語言」頁會即時讀取同一份資料，顯示每種語言的完成度、缺少的分類與是否包含歌詞。詳見 [docs/LANGUAGES.md](docs/LANGUAGES.md)。

## 安裝前準備

1. **Windows 10/11 x64**，且已裝好可正常進遊戲的《GTA VI》PC 非官方移植版（本版對應 Scarlett：`game\game_scarlett_master.exe`，PE 時間戳 `0x6AF783D4`）。
2. **可用的 ASI 載入器**（安裝器會自動辨識；**VISE `plugins\` 安裝方式已移除**）：
   - **ViceHook 3.x**：`<runner>\mods\ViceHook.dll`（VODKA 等 runner 會自動載入它，再由它載入同目錄的 `.asi`；6Mods 也安裝到這裡）；
   - **OpenSix**：`xinput1_4.dll` 代理 + `mods\`；
   - **ScriptHook VI**：`mods\GtaNativeSub\`；
   - 或帶代理 DLL 的一般 ASI 載入器（需要 `-AllowUnknownLoader` 或已有代理 DLL）。
3. **遊戲建置**：本版 profile 對應 PE 時間戳 `0x6AF783D4`，或包含相同 `subtitle_add` 16 位元組開頭序言；安裝器會驗證。
4. **目標語言字形**：遊戲字型需能顯示目標語言（中文需要中文字形，俄語／韓語／葡萄牙語同樣需要對應字形），否則會顯示方框。
5. 安裝前**關閉遊戲與啟動器**；磁碟預留約 600 MB 以上。每多安裝一種字幕語言，約需再增加 280 MB（`data\<locale>.nsr`）與 235 MB（音訊字幕包，建置時會暫時佔用更多空間）。
6. 音訊字幕依賴包內的 `GtaSub.asi`、可攜式 Python 執行環境與 `worker_assets\` 字幕包；缺少時只會有原生對白替換。

## 安裝

### 推薦：字幕安裝管理器

1. 從 [GitHub Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) 下載 `GtaNativeSub-0.5.3-scarlett-6AF783D4.zip` 並解壓縮（校驗值見 Release 附件／包內 `SHA256SUMS.txt`）。
2. 連按兩下解壓目錄裡的 **`管理.bat`** 或 **`Manager.bat`**，開啟「GtaNativeSub 字幕管理器」。
3. **Mod 管理**頁：管理器會自動尋找遊戲目錄、啟動器與 `mods\GtaNativeSub`，顯示安裝狀態。點擊「安裝 Mod」；已安裝時按鈕會變成「更新 Mod」或「修復 Mod」，也可以「卸載 Mod」。每項操作都會先備份並校驗。
4. **字幕語言**頁：選擇要使用的語言 →「安裝／更新語言」。管理器會從 LocalizationPlus 上游下載 `pack.<locale>.zip`（約 130 MB，支援系統代理或 `config.ini` 的 `[update] proxy`），校驗 SHA-256，產生 `data\<locale>.nsr` 與對應語言的音訊字幕包，並自動設為目前語言。
   - 網路慢或無法連線 GitHub 時，可以先用代理／瀏覽器下載 `pack.<locale>.zip`，再用「從本機語言包安裝…」匯入。
   - 已安裝的語言可以隨時「設為目前語言」切換，無需重新下載。
   - 簡體中文的 `.nsr` 與音訊包已隨安裝包內建，首次安裝無需連網。
5. 啟動遊戲，按 **F8** 開啟面板；完成度、日誌與目前語言也會在管理器中顯示。

> **6Mods 使用者**：可以直接用 6Mods 安裝新的發布包（它會把 `worker_assets\worker_bundle.txt` 一併裝上），也可以用管理器／安裝腳本安裝到 `mods\`。兩種方式都只會載入作用中 `mods\` 目錄裡的這一份。
>
> **舊版／VISE 清理**：如果以前用舊安裝器把模組裝進了 `plugins\` 並出現「按 F8 沒反應」，重新執行管理器／安裝器安裝到 `mods\` 即可；舊副本可以執行
> `.\installer\uninstall.ps1 -RunnerPath "<runner>" -LoaderDirectory plugins -Execute` 清理（會先做校驗備份再進資源回收筒），或加 `-All` 清理所有副本。管理器與安裝器不會自動刪除非作用中目錄裡的舊副本。**VISE `plugins\` 安裝方式已移除，不再作為自動偵測／安裝目標。**

### 命令列安裝（進階使用者／無圖形介面環境）

`安裝.bat` / `Install.bat` 仍是 12 語言主控台安裝精靈；`install.ps1`、`reinstall.ps1`、`uninstall.ps1` 是對應的命令列入口（更新／卸載預設只預演，加 `-Execute` 才會執行）：

```powershell
# 只預演，不寫入檔案
.\installer\install.ps1 -RunnerPath "<runner 目錄>" -GamePath "<遊戲目錄>" -DryRun

# 無人值守安裝／更新到作用中的 mods 目錄
.\installer\install.ps1 -RunnerPath "<runner 目錄>" -GamePath "<遊戲目錄>" -Yes

# 更新或修復（保留 config.ini 設定）
.\installer\reinstall.ps1 -RunnerPath "<runner 目錄>" -GamePath "<遊戲目錄>" -Execute

# 卸載作用中載入器裡的副本
.\installer\uninstall.ps1 -RunnerPath "<runner 目錄>" -Execute
```

自動偵測不會再把 `plugins\` 當作安裝點；顯式 `-LoaderDirectory mods` 可用於手動指定 `mods\`（或其它自訂目錄，但不保證會被載入）。成功時輸出 `INSTALL_OK|...`、`REINSTALL_OK|...`、`UNINSTALL_OK|...`。

## 遊戲內使用

按 **F8** 開關面板，`Tab` / `Shift+Tab` 切換頁籤，`↑` `↓` 選取列，`←` `→` 調整數值，`Enter` 確認或進入詳細頁，`Esc` 返回或關閉。

四個頁籤：**通用／分類／位置／面板**。分類頁可為六類音訊字幕分別設定顯示開關、來源標註、位置、字號與說話人／正文／描邊顏色；位置頁可調頂部／底部／側面範圍；面板頁可改介面語言、選單快速鍵、顯示語言與「翻譯語言」。

- 面板開啟時只攔截它自己用到的按鍵（方向鍵、Enter、Esc、Backspace、Tab 與目前快速鍵），WASD 與打字照常傳給遊戲。
- **來源標註**：廣播主持人顯示電台名（未知時為「電台」），歌詞顯示「歌詞」，路人閒聊顯示「路人」，警用無線電依角色顯示「調度員」「空中調度」或「警員」；標籤跟隨目前字幕語言本地化，並與原生對白一樣顯示為 `說話人: 內容`。在分類樣式頁可以逐類關閉「來源標註」；「顯示開關」仍控制整個分類是否顯示。
- **預設面板設定**：廣播頂部；歌詞、NPC 對話、警用無線電底部（原生對白上方）；六類均顯示、來源標註開啟；`caption_render=overlay`、`menu_language=auto`、`menu_hotkey=F8`、字號 100%、說話人／正文／描邊 `#D9A6FF` / `#FFFFFF` / `#000000`。所有變更立即生效並寫回 `config.ini`。
- **翻譯語言**列會在 `data\*.nsr` 之間熱切換原生字幕文字；音訊字幕包則跟隨管理器上次「設為目前語言」的選擇。為了同時切換兩者，建議用管理器切換字幕語言。
- **更新不在遊戲內面板中**：請在管理器的「Mod 管理」頁更新，或關閉遊戲後執行包內的 `Update.bat` / `更新.bat`；詳見「更新／修復／卸載」。

## 字幕語言如何運作

- **原生對白字幕**：`data\<locale>.nsr` 是唯讀文字索引；外掛掛接遊戲的 `subtitle_add` 並依目前語言替換文字，比對不到就保留原文。字型、描邊、顯示時間與「說話人: 內容」格式仍由遊戲控制。
- **音訊字幕**（電台／播客、音樂歌詞、附近路人、警察調度）：`worker_assets\gtasub_subs.pack.sqlite` 提供 cue 資料。管理器為所選語言產生 `worker_assets\packs\gtasub_subs.<locale>.pack.sqlite`，並切換 `worker_assets\gtasub_subs.pack.sqlite`；`ko`/`pt-BR` 沒有歌詞 cue，所以不會出現歌詞。
- **6Mods / OpenSix 佈局**：6Mods 會跳過 `.py`，但會複製 `worker_assets\worker_bundle.txt`；worker 佈局日誌會寫 `caption bridge: worker layout=bundle`，音訊字幕照常啟動。
- **音訊字幕來源標註**：「歌詞／路人／警員／調度員／空中調度／電台」等來源標籤依目前字幕語言（`config.ini` 的 `locale`）本地化，切換翻譯語言後下一條字幕即生效；電台名保持遊戲內原名。每個分類的來源標註可在分類樣式頁單獨開關。
- 語言包與中繼資料由 `installer\languages.json` 描述；`tools\install_language.py` 負責下載／校驗／建置／啟用。手動安裝或本機匯入都走同一路徑。

## 更新／修復／卸載

- **管理器**：Mod 管理頁的「更新 Mod」「修復 Mod」「卸載 Mod」會呼叫安裝器，完成後重新整理狀態並顯示日誌。
- **線上更新**：包內 `Update.bat` / `更新.bat`（安裝後還有 `<loader>\GtaNativeSub\update.bat`）查詢 GitHub 最新版本，校驗 SHA-256 後啟動新包精靈；無法直連時加 `-Proxy http://127.0.0.1:7890`。**更新不在遊戲內面板中**（0.5.3 起已移除更新頁）；遊戲內只保留字幕與字幕樣式設定。
- **代理**：在 `config.ini` 的 `[update] proxy=` 填入代理位址後，管理器的更新與語言包下載、以及在線安裝都會使用它；`Update.bat` 使用 `-Proxy` 或環境變數／系統代理。
- **備份**：更新／卸載前先做逐檔案 SHA-256 校驗備份到 `<loader>\.disabled\GtaNativeSub-...`，再送進資源回收筒；`config.ini` 在更新時保留並補齊新預設項。
- **多語言保留**：透過管理器或 `Update.bat` 更新／修復時，已安裝的其它字幕語言（`data\*.nsr`）、各語言音訊包與下載快取都會保留，目前語言維持不變；內建簡體中文資料與 `packs\gtasub_subs.zh-Hans.pack.sqlite` 會更新至新版本。
- **舊副本**：安裝器只會操作作用中 `mods\` 副本；舊 `plugins\` 副本需顯式 `-LoaderDirectory plugins` 或 `-All` 清理。

## 日誌與排錯

日誌：`<runner>\mods\GtaNativeSub.log`（ViceHook / OpenSix / 6Mods 佈局；VISE 安裝已不再支援）。音訊 worker 日誌：`mods\GtaNativeSub\bridge_worker.log`。

- **F8 沒反應／面板不出現**：先確認 `<runner>\mods\GtaNativeSub.log` 是否出現並有 `GtaNativeSub 0.5.3 loader=...`。沒有日誌表示模組沒被載入——檢查 `mods\ViceHook.dll` 或 `xinput1_4.dll` 代理是否存在，以及是不是還裝在舊 `plugins\` 裡。管理器／安裝器現在只安裝到 `mods\`。
- **有面板但沒有字幕**：看日誌有沒有 `caption bridge: worker layout=...` 與 `caption bridge started`。6Mods 佈局應出現 `layout=bundle`；若出現 `caption bridge not started: missing ...`，表示發布包缺少 `worker_assets\worker_bundle.txt` 或 `runtime\python.exe`。
- **`calls=0`**：表示目前工作階段還沒有呼叫到原生 `subtitle_add`。開車、聽電台、逛衣櫃時出現 `calls=0` 是正常的；觸發劇情對白／過場後再看。對白期間仍為 0 才需要排查 profile／其它 hook。暫時設定 `log_matches=1` 可看逐條 `MATCH`/`MISS`。
- **音訊字幕缺失**：確認 `mods\GtaSub.asi` 與 `AudioProbe.*` 存在；查看 `bridge_worker.log` 的 `[worker] init` / `emit` / `ticks=`。若 `ko` / `pt-BR` 沒有歌詞字幕，是上游語言包不含 `music`，不是故障。
- **語言包下載失敗**：在 `config.ini` 的 `[update]` 段設定 `proxy=http://127.0.0.1:7890`（依你的代理修改），或使用「從本機語言包安裝…」匯入 `pack.<locale>.zip`。管理器也會讀取系統代理。
- **出現方框**：遊戲字型缺少目標語言字形；請換用支援該語言的字型／語言包。
- 完整設定項、profile、安裝器細節與排錯見 [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md) 與 [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)。

## 翻譯來源與授權

- 譯文與音訊 cue 資料來自 **LocalizationPlus**：[`liusihang/GTAVI-LocalizationPlus-Translations`](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations) 與 [`liusihang/Veyra-LocalizationPlus`](https://github.com/liusihang/Veyra-LocalizationPlus)。本版使用上游 **v1.5.0**（提交 `6388ba88d137e9e74c540c3f509a315f77d9c8ef`，2026-12-29）；簡體中文／繁體中文／Русский／한국어／Português (Brasil) 的完成度與缺少項目見 [docs/LANGUAGES.md](docs/LANGUAGES.md)。
- 譯文依 **CC BY-SA 4.0** 授權，署名 **LocalizationPlus translation contributors**；遊戲對白、歌詞、名稱等第三方原文仍歸 Rockstar Games / Take-Two Interactive 等原權利人所有。詳見 [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md)。
- 本專案程式碼與文件：**GNU GPL v3.0-only**（[`LICENSE`](LICENSE)）；第三方元件作者與授權見 [`NOTICE.txt`](NOTICE.txt)、[`CONTRIBUTORS.md`](CONTRIBUTORS.md) 與 [`docs/REFERENCES.md`](docs/REFERENCES.md)。

## 原始碼、測試與文件

```powershell
.\build.ps1 -Test                 # 編譯 + 單元測試 + 整合測試（含 worker bundle 佈局）
.\installer\package.ps1           # 產生發布包（需先建置；自動產生 worker_bundle.txt 並寫入 SHA256SUMS）
.\runtime\python.exe tests\test_bridge.py --python .\runtime\python.exe
.\runtime\python.exe tests\test_language_manager.py
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_installer.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_manager.ps1
```

原始碼結構：`src/`（C++ 外掛）、`installer/`（安裝器與管理器）、`tools/`（worker、建置與語言工具）、`gamesub/`（探針解析）、`profiles/`、`tests/`、`docs/`。本模組與 Rockstar Games / Take-Two Interactive 無關，不分發遊戲檔案或繞過防盜版的內容，請勿用於多人或反作弊環境。

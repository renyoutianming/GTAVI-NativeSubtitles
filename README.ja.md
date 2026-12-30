# GtaNativeSub

[简体中文](README.md) · [English](README.en.md) · [繁體中文](README.zh-Hant.md) · **日本語** · [한국어](README.ko.md) · [Русский](README.ru.md)

『Grand Theft Auto VI』（Scarlett、`game_scarlett_master.exe`、PE タイムスタンプ `0x6AF783D4`）の**ネイティブ対話字幕**を、HUD を上から重ねるのではなくゲーム自身が描画するテキストごと翻訳に置き換える ASI プラグインです。

現在のバージョン：**v0.4.9** → [リリースをダウンロード](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest)

> シングルプレイ専用のテキスト置換 MOD です。Rockstar Games / Take-Two Interactive とは無関係で、ゲーム本体やゲームリソースは含みません。マルチプレイやアンチチート環境では使用しないでください。

## 更新の確認

「更新」タブでは**手動で**本 Mod と翻訳データのバージョンを確認できます（起動時の自動通信はありません）。

| 確認対象 | ローカル版 | リモート版 | 更新内容 |
| --- | --- | --- | --- |
| 本 Mod | `GtaNativeSub\NOTICE.txt` のバージョン | 本リポジトリの `releases/latest`（zip + SHA256） | `GtaNativeSub.asi` 等を差し替え、`config.ini` は保持 |
| 翻訳データ | `data\<locale>.nsr` の `source_commit` / `subtitle_revision` | LocalizationPlus `releases/latest` の `pack.<locale>.zip` | `data\<locale>.nsr` を再生成（zh-Hans は音声字幕パックも再生成） |

- Enter で「更新を確認」し、Mod と翻訳それぞれに「はい、ダウンロード / いいえ、キャンセル」の確認画面が出ます（Esc でキャンセル）。
- ダウンロードは GitHub HTTPS のみ・SHA256 検証付き。ゲーム実行中はファイルを上書きせず `updates\downloads` に退避し、**ゲーム終了後に自動インストール**します（旧ファイルは `updates\backup` にバックアップ）。
- 訳文は [LocalizationPlus](#翻訳元) のコミュニティ翻訳（CC BY-SA 4.0、署名 LocalizationPlus translation contributors）です。オフライン時は状態行にエラーを表示するだけで既存ファイルは変更しません。

## スクリーンショット

| 自前描画の音声字幕（模擬画面） | 設定パネル · 一般タブ |
| --- | --- |
| <img src="docs/images/demo-overlay-captions.png" width="440" alt="音声字幕の例：上部ラジオ、左右に警察無線、下部にネイティブ対話字幕"> | <img src="docs/images/panel-general.png" width="440" alt="設定パネル一般タブ（簡体字中国語）"> |
| **カテゴリタブ**：6 分類のスイッチと「配置 · 文字サイズ」要約 | **スタイル画面**：表示・配置・文字サイズ・話者 / 本文 / 縁取りの 3 色 |
| <img src="docs/images/panel-categories.png" width="440" alt="設定パネルのカテゴリタブ"> | <img src="docs/images/panel-style.png" width="440" alt="カテゴリのスタイル画面（英語 UI）"> |
| **更新タブ**：両方のバージョン・確認ボタン・状態 | **確認画面**：ダウンロード前にはい / いいえを選択 |
| <img src="docs/images/panel-update.png" width="440" alt="更新タブ"> | <img src="docs/images/panel-update-confirm.png" width="440" alt="更新確認画面"> |

> これらはプラグイン自身の描画コード（`src/overlay.cpp`）をオフラインのプレビュー用ハーネスで実行し、模擬ゲーム画面とサンプル翻訳で生成した**デモ画像であり、実機のゲーム截图ではありません**。バッジは 0.4.9、UI は簡体字中国語と英語を表示（`menu_language` は 12 言語対応）。

## 翻訳元

**簡体字中国語の翻訳は本プロジェクトのオリジナルではありません。** オープンソースコミュニティの **LocalizationPlus** が提供しています。

| プロジェクト | URL |
| --- | --- |
| Veyra-LocalizationPlus | <https://github.com/liusihang/Veyra-LocalizationPlus> |
| GTAVI-LocalizationPlus-Translations | <https://github.com/liusihang/GTAVI-LocalizationPlus-Translations> |

- **取得元リビジョン**：上游コミット `f202392936c87b61f980f1346de8f85219060a0e`（短縮 `f2023929`）、パック改訂 `2026.12.27-f2023929`。
- **本プロジェクトの加工**：`tools/build_translation_map.py` が上游翻訳を読み取り専用インデックス `data/zh-Hans.nsr`（承認済み簡体字中国語 1,266,671 件）にまとめます。`worker_assets/` の音声キャプション用 cue データも同じ翻訳元から派生しています。訳文そのものは LocalizationPlus の貢献者が翻訳・校正したもので、本プロジェクトは書き換えていません。
- **ライセンスとクレジット**：翻訳データは **CC BY-SA 4.0**（[`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md)）。再配布・翻案には **LocalizationPlus translation contributors** の表示と同一ライセンスが必要です。貢献者は自身が権利を持つオリジナル部分についてのみ許諾します。
- **対象外**：ゲームの対白・歌詞・名称など第三者の元テキストは Rockstar Games / Take-Two Interactive 等の権利者のもので、本プロジェクトの GPL / CC 許諾には含まれません。
- **他言語**：本リポジトリは簡体字中国語（`zh-Hans.nsr`）以外の翻訳ライブラリを配布しません。パネルの「翻訳言語」行は `data\*.nsr` に実際に存在するファイルだけを一覧します。

## 用途と仕組み

VISE 互換のホスト（Vodka 系 runner の `plugins\`、または ViceHook / LARP の `mods\`）から読み込まれる ASI プラグインで、役割は 2 つです。

1. **ネイティブ字幕の置換**：ゲームの字幕テキスト関数をフックし、翻訳インデックス（`data\*.nsr`）に一致すれば戻り値または第 3 引数を翻訳に差し替えます。一致しない場合やビルド・プロファイルが合わない場合は原文のまま返すので、ゲーム標準のフォント・縁取り・表示時間・「話者: テキスト」形式はそのまま保たれます。
2. **音声キャプションブリッジ**：ラジオ司会、歌詞、近くの歩行者の雑談、警察無線には対話字幕がありません。同梱のポータブル Python ワーカー（`tools\native_subtitles_worker.py`）が、未改変の `GtaSub.asi` オーディオプローブの出力 `AudioProbe.state / .speech / .lookups` を読み、`worker_assets\` のキュー データから字幕を生成します。デフォルト（`caption_render=overlay`）ではプラグインがネイティブ対話風（太字・太い縁取り・柔らかい影・背景バーなし・話者名は別色）に自前描画し、`caption_render=native` ではゲームの `subtitle_add` と字幕マネージャーにキューとして渡します。

設定はゲーム内で即時変更でき `config.ini` に保存されます。**F8**（変更可能）またはポーズメニューの **GtaNativeSub 字幕設定** から開きます。

## 特徴

- **テキスト置換**：HUD の重ね描きや二重表示なし。ネイティブのタイポグラフィを維持。
- **6 つの字幕カテゴリ**（翻訳ライブラリの区分に対応）：ラジオ・ポッドキャスト、音楽・歌詞、NPC 会話、警察無線、マイルゼロ（基地・軍用無線）、警察レポート補足。
- **カテゴリごとの設定**：表示 ON/OFF、配置（`bottom` ネイティブ位置 / `top` / `left` / `right` サイド列）、文字サイズ（60–180%）、話者・本文・縁取りの 3 色。
- **配置範囲の調整**：`top_y`、`bottom_y`、`side_y`、`side_width`、`side_inset`（ウィンドウサイズに対する %）。
- **話者プレフィックス**：ラジオは局名、警察は 指令 / 航空指令 / 警察官。歌詞と歩行者雑談には付きません。
- **自前描画の設定パネル**（GDI+ レイヤードウィンドウ）、UI は **12 言語**（zh-Hans / zh-Hant / en / ja / ko / ru / es / pt / fr / de / it / pl）。`menu_language=auto` は現在の翻訳ライブラリのロケールに追従し、表示言語と翻訳言語は独立です。
- **翻訳ライブラリのライブ切替**：パネルの「翻訳言語」行で `data\*.nsr` の全ライブラリを循環し、その場で有効化して `locale` / `database` を書き戻します。
- **ホットキー変更**：デフォルト **F8**。パネル表示中は低レベルキーボードフック（`WH_KEYBOARD_LL`）を設置し、**パネルが使うキーだけ**（矢印、Enter、Esc、Backspace、Tab、現在のホットキー。新ホットキー取得中は全キー）を消費します。WASD や文字入力などはゲームにそのまま届きます。長押し調整は**キーを離した瞬間に停止**します。
- **安全なフォールバック**：ビルド不一致、先頭バイト検証失敗、解析失敗、未翻訳の場合は原文を表示しログに理由を残します。
- **検証付きインストーラー**：インストール / アンインストール / 再インストールは既定でドライラン、ファイルごとの SHA-256 検証、削除はごみ箱へ。

## 動作環境

| 項目 | 要件 |
| --- | --- |
| OS | Windows 10/11 x64 |
| ローダー | VISE 互換ホスト（Vodka 系 runner の `plugins\`）、または ViceHook / LARP のネイティブ `mods\`（`-LoaderDirectory mods`） |
| ゲーム | `<ゲーム>\game\game_scarlett_master.exe`、PE タイムスタンプが同梱プロファイルと一致すること |
| ホスト機能 | `hooks`（置換に必須）。`keyboard` と `pause_menu` でパネルとポーズメニュー項目が有効に。パネルと既定の音声字幕はプラグインが自前描画し、ホストの `overlay_draw` に依存しません |
| フォント | ゲームに中国語グリフが必要（無い場合は □ 表示になります） |

## インストール

[Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) から `GtaNativeSub-0.4.9-scarlett-6AF783D4.zip` を取得し、展開先で実行します。

```powershell
# まずドライラン：ローダー・ゲームビルド・パッケージ整合性を検証し、書き込み先を表示
.\installer\install.ps1 -RunnerPath "<runner フォルダ>" -GamePath "<ゲームフォルダ>" -DryRun

# VISE runner の plugins\ にインストール
.\installer\install.ps1 -RunnerPath "<runner フォルダ>" -GamePath "<ゲームフォルダ>"

# ViceHook / LARP の mods\ にインストール
.\installer\install.ps1 -RunnerPath "<runner フォルダ>" -GamePath "<ゲームフォルダ>" -LoaderDirectory mods
```

インストール後の配置（ローダーフォルダ基準）：

```text
<loader>\
  GtaNativeSub.asi
  GtaSub.asi                      オーディオプローブ（AudioProbe.* を出力）
  GtaNativeSub\
    config.ini  NOTICE.txt  LICENSE  LICENSE-TRANSLATIONS.md
    data\zh-Hans.nsr              翻訳インデックス（約 275 MB）
    profiles\*.ini                ゲームビルド用プロファイル
    runtime\                      ポータブル Python 3.12 ランタイム
    tools\native_subtitles_worker.py
    gamesub\probe_*.py
    worker_assets\                gtasub_subs.pack.sqlite / catalog.vsc / probe_map.sqlite / radio_stations.json
```

プラグインは ASI フォルダを基準に設定・翻訳・プロファイル・`AudioProbe.*` を探すため、この構造は変更できません。`GtaSub.asi` は `GtaNativeSub.asi` と同じ階層に置く必要があります。

アンインストール：`.\installer\uninstall.ps1 -RunnerPath "<runner>"`（プレビュー）、`-Execute` でバックアップ検証後にごみ箱へ移動。アップグレード：`.\installer\reinstall.ps1 -RunnerPath "<runner>" -GamePath "<ゲーム>" -Execute`。

## パネル操作

| キー | 動作 |
| --- | --- |
| `Tab` / `Shift+Tab` | 4 つのタブを切替：一般 → カテゴリ → 配置 → パネル（タブごとにカーソル位置を記憶） |
| `↑` / `↓` | 行を選択（循環） |
| `←` / `→` | 値の調整・トグル。カテゴリ行では配置を循環、スタイル画面では配置・文字サイズ・3 色を調整。長押しで連続変更、離すと即停止 |
| `Enter` | 決定。カテゴリ行ではスタイル画面（表示・配置・文字サイズ・話者色 / 本文色 / 縁取り色）を開く。ホットキー行ではキー取得を開始 |
| `Esc` / `Backspace` | スタイル画面ではカテゴリ一覧へ戻る。キー取得中は取得を中止。トップ階層ではパネルを閉じてフックを解放 |
| 現在のホットキー（既定 `F8`） | パネルの開閉 |

カテゴリ行には「配置 · 文字サイズ」の要約（例 `トップ · 100%`）が表示され、色の行にはカラースウォッチが付きます。

## 設定

`<loader>\GtaNativeSub\config.ini`。全キーの詳細・トラブルシューティング・テストは簡体字中国語の完全マニュアル [`README.md`](README.md) を参照してください。主なキー：

- 全体：`enabled`、`fuzzy`、`fuzzy_threshold`、`fuzzy_margin`、`allow_any_caller`、`log_matches`、`bridge`、`caption_render`、`locale`、`database`、`menu_language`、`menu_hotkey`
- カテゴリ別（`radio` / `music` / `npc` / `police` / `military` / `police_report`）：`show_<cat>`、`pos_<cat>`、`scale_<cat>`、`speaker_color_<cat>`、`text_color_<cat>`、`outline_color_<cat>`
- 配置範囲：`top_y`、`bottom_y`、`side_y`、`side_width`、`side_inset`

## ソースからビルド

Visual Studio C++ x64 ツールチェーンが必要です（`vswhere` が `vcvars64.bat` を見つけられること）。リポジトリにはソース・スクリプト・テスト・ドキュメント・小規模な第三者ソースのみが含まれ、大きなデータとランタイム（`data\*.nsr` 約 275 MB、`worker_assets\` 約 290 MB、`runtime\` 約 22 MB）はリリース ZIP にのみ同梱されます。ビルド前にリリース ZIP から同じパスへコピーするか、`tools\build_translation_map.py` で翻訳インデックスを再生成してください。

```powershell
.\build.ps1 -Test          # ビルド + 単体テスト + 8 グループの統合テスト
.\build.ps1                # ビルドのみ
.\build.ps1 -TestOnly      # テストのみ
.\installer\package.ps1    # dist\GtaNativeSub-<version>-scarlett-6AF783D4.zip を生成
.\runtime\python.exe tests\test_bridge.py   # 音声ブリッジ worker のテスト
```

コンパイルオプションは `/std:c++17 /O2 /MT /W4`、CRT は静的リンクです。

## 使用・参照しているライブラリ

詳細な表（リンクとライセンス）は [`docs/REFERENCES.md`](docs/REFERENCES.md) を参照してください。

| コンポーネント | 作者 / 出典 | ライセンス | 用途 |
| --- | --- | --- | --- |
| VISE パブリック C ABI（`vise.h`、ABI 1.8） | letilav0 | MIT | ホスト機能テーブル：`hooks`、`keyboard`、`pause_menu`、ログ |
| MinHook | Tsuda Kageyu ほか | BSD 2-Clause | ViceHook 側の命令再配置フック |
| GtaSub.asi（AudioProbe v2、GtaSub-Native 由来） | k1447266100-alt ほか | GPL-3.0 | 無改変で同梱するオーディオプローブ。ASI ロード方式の参考元でもあります |
| Python 3.12 embeddable ランタイム | Python Software Foundation | PSF License | 音声キャプション worker の実行（sqlite3 内蔵） |
| 翻訳データ | LocalizationPlus 翻訳貢献者（liusihang/Veyra-LocalizationPlus、liusihang/GTAVI-LocalizationPlus-Translations） | CC BY-SA 4.0 | 簡体字中国語の翻訳と派生キュー データ |
| Win32 / GDI+ | Microsoft | システムコンポーネント | 低レベルキーボードフック、レイヤードウィンドウ、GDI+ 描画、ファイルマッピング、プロセス管理 |
| MSVC C++ ツールチェーン | Microsoft | — | ビルド |

## 貢献者

完全なリストは [`CONTRIBUTORS.md`](CONTRIBUTORS.md) を参照してください。

- **任由天明（[@renyoutianming](https://github.com/renyoutianming)）**：作者・メンテナー。プラグイン実装、ビルド / インストール / パッケージスクリプト、テスト、ドキュメント、リリース。
- **WorkBuddy（TeleAgent）**：AI コーディングアシスタント。0.4.x のパネルとキーボードフック、統合テスト、パッケージング、多言語ドキュメントを共同作業。
- **LocalizationPlus 翻訳貢献者**：簡体字中国語の翻訳データ（CC BY-SA 4.0）。
- **k1447266100-alt（GtaSub-Native）**、**Tsuda Kageyu（MinHook）**、**letilav0（VISE ABI ヘッダー）**、**Python Software Foundation**：上記の第三者コンポーネント。

## ライセンス

- プロジェクトのコードとドキュメント：**GNU GPL v3.0-only** — [`LICENSE`](LICENSE)
- コミュニティ翻訳データ：**CC BY-SA 4.0** — [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md)
- 第三者コンポーネントはそれぞれのライセンスに従います — [`NOTICE.txt`](NOTICE.txt)、[`docs/REFERENCES.md`](docs/REFERENCES.md)

## 既知の制限（要約）

- ネイティブ**対話**字幕の位置と文字サイズはゲーム側の制御のままで、調整できるのは音声キャプションのみです。
- 音声ブリッジには `GtaSub.asi` が `GtaNativeSub.asi` と同じフォルダで動作している必要があります。
- カスタムホットキーは同時押し非対応。矢印、Enter、Esc、Backspace、Tab はパネル予約キーです。
- 低レベルキーボードフックがセキュリティソフトに遮断された場合、パネルは操作できますがキーがゲームにも届きます。その場合はポーズメニューから開いてください。
- 現行の字幕パックが出力する種別は `radio` / `music` / `npc` / `police` の 4 種のみで、`military` と `police_report` は設定のみ先行実装されています。

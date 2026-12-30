# GTAVI-NativeSubtitles（GtaNativeSub）

[简体中文](README.md) · [English](README.en.md) · [繁體中文](README.zh-Hant.md) · **日本語** · [한국어](README.ko.md) · [Русский](README.ru.md)

> 現在のバージョン：**v0.5.2** · [リリースをダウンロード](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [GTA6-Mods 紹介ページ](https://gta6-mods.fr/zh/gtavi-nativesubtitles/)

『Grand Theft Auto VI』**非公式 PC 移植版**向けの簡体字中国語ローカライズ MOD です。ゲームのネイティブ対話字幕を訳文に差し替えるのに加え、もともと字幕のないラジオ司会・歌詞・歩行者の雑談・警察無線にも字幕を付けます。

## 何ができるようになるか

| 対象 | 効果 |
| --- | --- |
| **ネイティブ対話字幕** | HUD を上から重ねるのではなく、ゲーム自身が描画する文字列を差し替えます。ゲーム標準のフォント・縁取り・表示時間・「話者: テキスト」形式はそのままです。訳文が見つからない場合やビルドが合わない場合は原文を表示し、文字化けやクラッシュを起こしません。 |
| **音声キャプション** | ラジオ司会、歌詞、近くの歩行者の雑談、警察無線が対話字幕と同じスタイルで表示されます。ラジオは局名（例 `Afrobank FM: …`）、警察は `調度員` / `空中調度` / `警員` の接頭辞付き。歌詞と歩行者には接頭辞を付けません。 |
| **6 分類ごとの設定** | 訳文ライブラリの 6 分類（ラジオ・ポッドキャスト／音楽・歌詞／NPC 会話／警察無線／マイルゼロ：基地・軍用無線／警察レポート補足）ごとに**表示 ON/OFF、配置、文字サイズ（60–180%）、話者・本文・縁取りの 3 色**を個別設定できます。配置は下部（ネイティブ位置）・上部・左右の細いサイド列から選べ、中央の視界を邪魔しません。4 つの配置エリアの位置範囲も調整可能です。 |
| **ゲーム内設定パネル** | **F8**（変更可）またはポーズメニューから開きます。タブは 一般 → カテゴリ → 配置 → パネル → 更新 の 5 つ。変更は即時反映され `config.ini` に保存されるため再起動は不要です。パネル UI は **12 言語**に対応し、UI 言語と訳文言語は独立しています。 |
| **更新チェック** | 「更新」タブで MOD 本体と訳文ライブラリの新版を**手動**確認し、更新するかどうかを個別に選べます。ダウンロードは SHA256 検証付きで、ゲーム終了後に自動インストールされます（旧ファイルはバックアップ、`config.ini` は保持）。 GitHub に直接接続できない場合はプロキシを使えます。独立した `Update.bat` でも更新できます（下記参照）。 |

**導入前に確認しておきたい範囲**

- ネイティブ**対話**字幕の位置と文字サイズはゲーム側が管理するため、この MOD では変更できません。自由に配置・配色・サイズを変えられるのは上記 6 分類の**音声キャプション**です。
- 同梱される訳文は**簡体字中国語**のみ（LocalizationPlus 提供、約 126.6 万件）です。パネルを日本語に切り替えても**字幕の訳文が日本語になるわけではありません**。訳文を変えるには「翻訳言語」行で `data\` 内に追加した別の `.nsr` を選ぶ必要があります。
- 特定のゲームビルドとローダーに紐づきます。ゲーム本体やアンチピラシー回避コードは含まれず、シングルプレイ専用です。

## 動作環境・前提条件

1. **Windows 10/11 x64** で、起動可能な**非公式 PC 移植版『GTA VI』**が導入済みであること（本リリースは Scarlett 対応：`game\game_scarlett_master.exe`、PE タイムスタンプ `0x6AF783D4`）。
2. **ASI ローダー**（本 MOD は ASI プラグインのため、いずれかのローダーが必要です。セットアップウィザードが自動認識します）：VISE（[VISE 導入方法](https://gta6-mods.fr/zh/vise-vi-script-extender/)、Vodka 系ランナーの `plugins\`）、ViceHook / LARP / AudacityHook（`mods\`）、ScriptHook VI（`mods\GtaNativeSub\`）、または汎用の ASI プロキシローダー。一覧は [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md) を参照してください。
3. **ゲームフォントに中国語グリフがあること**。無い場合は訳文が □ 表示になります。
4. インストール前に**ゲームとランナーを終了**させること。空き容量は約 600 MB（ZIP 約 240 MB、展開後は更大）。
5. 音声キャプションには同梱の `GtaSub.asi` 音声プローブとポータブル Python ランタイムが必要です。無い場合はネイティブ対話字幕の置換のみ動作します。

## インストール手順

1. [Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) から `GtaNativeSub-0.5.2-scarlett-6AF783D4.zip` を入手して展開します（SHA256：`4ea203100c287c63e13fbd907325bf22cb68c6db6ebd58d990e3d792ee3ab7c7`）。
2. **展開先フォルダの `Install.bat` をダブルクリックします。** セットアップウィザードは Windows の言語で表示され（簡体字／繁体字中国語、英語、日本語、韓国語、ロシア語、スペイン語、ポルトガル語、フランス語、ドイツ語、イタリア語、ポーランド語）、次を自動検出します。

   - **ゲームフォルダー**：実行中のプロセス、Windows の最近使ったプログラム、各ランチャーの設定ファイル（例：VODKA の `launcher-config.json`）、ショートカット、Steam／Epic／Rockstar のライブラリ、よくあるフォルダー名、および時間制限付きの全ドライブ検索；
   - **インストール先**：VISE の `plugins\`、ViceHook／LARP の `mods\`、ScriptHook VI の `mods\GtaNativeSub\`、またはゲームフォルダー内のプロキシ DLL；
   - **インストール済みの GtaNativeSub**：0.4.x ～ 0.5.x の旧バージョンをすべて認識します（旧形式のインストール記録やレジストリも含む）。

   ウィザードは検出結果を一覧表示し、インストール前チェック（パッケージの完全性、ゲームビルド、空き容量、書き込み権限、ゲームが終了しているか）を行い、**確認後にのみコピーを開始します**。どの項目も手動でフォルダーを選び直せます。

3. ファイルを書き込まずにインストール先を確認したいときはプレビューを実行します：

```powershell
.\installer\install.ps1 -DryRun
```

   自動検出が正しくない場合はパスを明示してください（`plugins` は VISE、`mods` は ViceHook / LARP、`mods\GtaNativeSub` は ScriptHook VI）：

```powershell
.\installer\install.ps1 -RunnerPath "<runner フォルダ>" -GamePath "<ゲーム フォルダ>" -LoaderDirectory plugins
```

   無人実行（スクリプト、一括展開）では `-Yes` を付けると検出結果をそのまま採用します：`.\installer\install.ps1 -Yes`。

ランチャー別の対応表・環境変数・競合対策は [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md) を参照してください。

4. ゲームを起動して **F8** を押します。パネルが開き、対話字幕が中国語になっていれば導入完了です。音声キャプションが動いているかは `<loader>\GtaNativeSub.log` の `loader=...`、`profile=...`、`translation map loaded`、`caption bridge started` で確認できます。

> 手動コピーも可能ですが、次の配置を保ってください。`GtaSub.asi` は `GtaNativeSub.asi` と同じ階層、`GtaNativeSub\` はその隣に置きます。

```text
<loader>\
  GtaNativeSub.asi
  GtaSub.asi
  GtaNativeSub\  config.ini / data\zh-Hans.nsr / profiles\ / runtime\ / tools\ / gamesub\ / worker_assets\
```

**アップデート／修復／アンインストール**（事前にゲームを終了）：

- もう一度 `Install.bat` をダブルクリックします。ウィザードはインストール済みのコピーを見つけると、「新しいバージョンに更新（設定を保持）」「修復」「別のフォルダーへ移動」「アンインストール」を提示します。複数インストールされている場合は、対象を選びます。
- MOD フォルダー内の `GtaNativeSub\uninstall.bat` は MOD と一緒にインストールされるアンインストーラーなので、配布パッケージを削除した後も使えます。
- コマンドライン（既定はプレビューのみ、実際に実行するには `-Execute` を付与）：

```powershell
.\installer\reinstall.ps1 -Execute   # 更新または修復
.\installer\uninstall.ps1 -Execute   # アンインストール。-All で全コピーを一括削除
# 自動検出できない場合は -RunnerPath / -LoaderDirectory を追加
```

更新とアンインストールは、ファイルごとに SHA256 を検証したバックアップを作成してから、この MOD のファイルだけをごみ箱へ移動します。更新時は `config.ini` の設定を保持し、新バージョンで追加されたオプションは既定値で補われます。フォルダー内のこの MOD 以外のファイル（例：別途インストールした `GtaSub\`）は事前に確認するので、他の MOD に触れることはありません。

**オンライン更新（推奨）**：パッケージフォルダーの `Update.bat`（中国語で「更新」という名前の bat ファイルも同じ）をダブルクリックします。インストール後は MOD フォルダー内の `GtaNativeSub\update.bat` も使えます。GitHub の最新版を照会してインストール済みバージョンと比較し、リリース ZIP（約 240 MB）をダウンロードして GitHub 公開の SHA-256 と照合し、新しいパッケージのセットアップウィザードを起動して更新を完了します。主なスイッチ：
```bat
Update.bat                      :: 新しいバージョンをダウンロードしてセットアップを起動
Update.bat -Check               :: 新しいバージョンがあるかだけ確認
Update.bat -Proxy http://127.0.0.1:7890   :: GitHub がブロックされている環境でプロキシを使う
Update.bat -DownloadOnly        :: 先にダウンロードし、ゲーム終了後に Update.bat -Apply で適用
```

`-Proxy` を指定しない場合、`HTTPS_PROXY` / `HTTP_PROXY` 環境変数や Windows のシステムプロキシが自動的に使われます。パッケージ全体ではなくこの小さなアップデータだけを入手したい場合は、[Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) ページの `GtaNativeSub-Updater-<バージョン>.zip` をダウンロードしてください。ゲーム内の「更新」タブもプロキシに対応しています：`<ローダーフォルダー>\GtaNativeSub\config.ini` 末尾の `[update]` セクションで `proxy=` にプロキシアドレス（例 `http://127.0.0.1:7890`）を設定します。再起動は不要です。

## ゲーム内での操作

**F8** でパネルの開閉。`Tab` / `Shift+Tab` でタブ切替、`↑` `↓` で行選択、`←` `→` で値の変更（長押しで連続調整、離すと即停止）、`Enter` で決定・詳細ページへ、`Esc` で戻る・閉じる、です。

よく使う操作：

- **警察無線だけを右側に表示**：「カテゴリ」→「警察無線」で `Enter` →「表示位置」を `right` に変更。不要な分類はオフにします。幅や端からの余白は「配置」タブで調整できます。
- **パネルを日本語、字幕は簡体字のまま**：「パネル」→「表示言語」を `日本語`、「翻訳言語」は `简体中文 (zh-Hans)` のままにします。
- **F8 がゲームと競合する**：「パネル」→「ホットキー」で `Enter` → 新しいキーを押します（`Esc` でキャンセル）。
- **新版を確認する**：「更新」→「更新を確認」で、MOD と訳文それぞれに「はい／いいえ」を選びます。

パネル表示中に消費するのはパネル自身が使うキー（矢印・Enter・Esc・Backspace・Tab・現在のホットキー）だけなので、WASD や文字入力はそのままゲームに届きます。

## デモ画像

| 音声キャプション（模擬画面） | 設定パネル · カテゴリ タブ |
| --- | --- |
| ゲーム内スクリーンショット：中国語の会話字幕と F8 設定パネル |
| --- |
| <img src="docs/images/ingame-panel-zh-Hans.jpg" width="640" alt="ゲーム内スクリーンショット：GTA VI の画面に重なった中国語会話字幕と GtaNativeSub 設定パネル"> |

| <img src="docs/images/demo-overlay-captions.png" width="440" alt="音声キャプション例：上部ラジオ、左右に警察無線、下部にネイティブ対話字幕"> | <img src="docs/images/panel-categories.png" width="440" alt="設定パネルのカテゴリ タブ"> |
| **カテゴリ スタイル画面**：表示・配置・文字サイズ・3 色 | **更新タブ**：MOD と訳文の手動チェック |
| <img src="docs/images/panel-style.png" width="440" alt="カテゴリ スタイル画面"> | <img src="docs/images/panel-update.png" width="440" alt="更新タブ"> |

> 上の画像はゲーム内で撮影した実際のスクリーンショットです（パネルはバージョン 0.4.9 のもので、以降のバージョンもレイアウトは同じで、右上のバージョン表示はインストール済みバージョンに従います）。下の画像はプラグイン自身の描画コードで模擬ゲーム画面とサンプル訳文を使って生成した**デモ画像であり、実機スクリーンショットではありません**。

## 翻訳元

**簡体字中国語の訳文は本プロジェクトのオリジナルではありません。** オープンソースの **LocalizationPlus**（[Veyra-LocalizationPlus](https://github.com/liusihang/Veyra-LocalizationPlus)／[GTAVI-LocalizationPlus-Translations](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations)）によるものです。本リリースは上流コミット `f202392936c87b61f980f1346de8f85219060a0e`（パック改訂 `2026.12.27-f2023929`）を使用し、本プロジェクトは索引へのパッケージングのみを行い訳文は書き換えていません。

訳文データは **CC BY-SA 4.0**（[`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md)）。再配布・翻案には **LocalizationPlus translation contributors** のクレジット表示と同一ライセンスが必要です。ゲームの対話・歌詞・名称など第三者の元テキストは Rockstar Games / Take-Two Interactive 等の権利者に帰属します。

## 貢献者・参照ライブラリ・ライセンス

- 貢献者：[`CONTRIBUTORS.md`](CONTRIBUTORS.md)（作者・メンテナー：任由天明 `@renyoutianming`、LocalizationPlus 訳文貢献者、下記サードパーティ作者）。
- 使用・参照ライブラリ：[`docs/REFERENCES.md`](docs/REFERENCES.md)（VISE C ABI／MIT、MinHook／BSD 2-Clause、GtaSub.asi・AudioProbe v2／GPL-3.0、Python 3.12 embeddable／PSF、Win32・GDI+）。
- プロジェクトのコードとドキュメント：**GNU GPL v3.0-only**（[`LICENSE`](LICENSE)）。サードパーティは各自のライセンスに従います（[`NOTICE.txt`](NOTICE.txt)）。

ランチャー互換表と自動検出の詳細は [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)、全設定キー・ログの見方・プロファイル・ソースビルドは簡体字中国語の詳細マニュアル [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md) を参照してください。

> Rockstar Games / Take-Two Interactive とは無関係な、シングルプレイ専用のテキスト置換 MOD です。ゲーム本体やアンチピラシー回避コードは含みません。マルチプレイ・アンチチート環境では使用しないでください。

# GtaNativeSub（GTA VI ネイティブ字幕）

[简体中文](README.md) · [English](README.en.md) · [繁體中文](README.zh-Hant.md) · **日本語** · [한국어](README.ko.md) · [Русский](README.ru.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Polski](README.pl.md)

> 現在のバージョン **v0.5.3** · [リリースをダウンロード](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [GTA6-Mods 紹介ページ](https://gta6-mods.fr/zh/gtavi-nativesubtitles/) · [字幕言語と完了度](docs/LANGUAGES.md)

GTA VI PC 非公式移植版（Scarlett）向けの字幕 Mod です。**ゲームのネイティブ対話字幕を選択した言語に置き換え、もともと字幕のないラジオ、歌詞、通行人の雑談、警察無線に字幕を追加します。**

0.5.3 から、Mod のインストール／更新／修復／アンインストールと、5 つの公開済み字幕言語の選択・ダウンロード・切り替えができる多言語の「字幕マネージャー」を同梱しています。

## 0.5.3 の更新内容

- **VISE インストール方式を削除**：インストーラーは VISE の `plugins\` を検出・書き込みしなくなり、`mods\`（ViceHook / OpenSix / 6Mods / LARP）と ScriptHook VI／プロキシローダーのみにインストールします。VODKA などの runner に `vise_core.dll` や `plugins\` が残っていても、読み込まれない場所へ Mod を入れることはなくなりました。
- **6Mods / OpenSix インストールで字幕が出ない不具合を修正**：6Mods はデータファイルだけをコピーし `.py` をすべてスキップします。リリースに `worker_assets\worker_bundle.txt` を追加し、音声字幕 worker がその bundle に自動フォールバックするため、F8 パネルと音声字幕が動作します。
- **多言語字幕**：公開済みの LocalizationPlus 言語パック 5 種（簡体字中国語、繁体字中国語、Русский、한국어、Português (Brasil)）に対応。完了度は下表のとおりです。
- **字幕マネージャーを追加**（`Manager.bat` / `管理.bat`、12 言語の UI）：ゲームと Mod の検出、インストール／更新／修復／アンインストール、字幕言語の選択と切り替え、ローカル言語パックのインポートができます。
- **ゲーム内パネルを 4 つのタブに整理**（一般／カテゴリ／位置／パネル）：**「更新」タブは廃止**し、更新はマネージャーまたは `Update.bat` で行います。
- **音声字幕の出典ラベル**：すべての音声字幕に、出典に応じたローカライズ済みラベル（放送局名／歌詞／通行人／警察官／通信指令員／航空管制）を `話者: 本文` 形式で表示します。各カテゴリのスタイルページで「出典ラベル」を個別にオン／オフできます。
- **既定のパネル設定**：ラジオは既定で上部、歌詞・NPC 会話・警察無線は既定で下部（ネイティブ対話の上）です。6 カテゴリすべて表示・出典ラベル有効、オーバーレイモード、`F8`、表示言語は字幕言語に追従、文字サイズ 100%、話者／本文／縁取りは紫／白／黒。
- **全言語の README を書き直し**：12 言語を用意しました。ページ上部のリンクから選べます。

## 字幕言語と完了度

出典：LocalizationPlus 上流の **v1.5.0** リリースインデックス（2026-12-29 生成、コミット `6388ba88`）。完全な参照セットは **1,266,723** 件の字幕です。

| 言語 | コード | 全体の完了度 | ラジオ／ポッドキャスト | 音楽／歌詞 | NPC 会話 | 警察無線 | 備考 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| 簡体字中国語 | `zh-Hans` | **100%** | 100% | 100% | 100% | 100% | パッケージに同梱、すぐに使用可能 |
| 繁体字中国語 | `zh-Hant` | **100%** | 100% | 100% | 100% | 100% | マネージャーでダウンロード／インポート |
| Русский | `ru` | **99.96%** | 100% | 100% | 99.39% | 99.99% | NPC 503 件、警察無線 58 件が不足 |
| 한국어 | `ko` | **97.14%** | 100% | 0% | 100% | 100% | 歌詞字幕は未収録 |
| Português (Brasil) | `pt-BR` | **97.14%** | 99.89% | 0% | 100% | 100% | 歌詞字幕は未収録。NPC 2 件、ラジオ 38 件が不足 |

- 全体の完了度は上流インデックスの `approved / 1,266,723` で計算しています。実際の `data\*.nsr` には原文と訳文が両方空でない cue だけが書き込まれるため、記録数は少し異なります（簡体字中国語は 1,266,671 件。音楽 cue のうち 52 件は上流で原文が空ですが、音声字幕パックには収録されます）。
- `ko` / `pt-BR` の上流言語パックは歌詞を収録していないため、「音楽と歌詞」の分類に字幕はありません。その他の分類は利用できます。
- 上流の言語レジストリでは `es`、`es-419`、`ja`、`fr`、`de`、`ar`、`fa` も募集されていますが、**公開パックはまだありません**（完了度 0%）。上流コミュニティへの貢献が必要です。
- マネージャーの「字幕言語」ページは同じデータを読み込み、各言語の完了度、不足分類、歌詞の有無を表示します。詳細は [docs/LANGUAGES.md](docs/LANGUAGES.md) を参照してください。

## 必要な環境

1. **Windows 10/11 x64** に、正常に起動できる GTA VI PC 非公式移植版がインストールされていること（本版は Scarlett 向け：`game\game_scarlett_master.exe`、PE タイムスタンプ `0x6AF783D4`）。
2. **対応する ASI ローダー**（インストーラーが自動検出。**VISE の `plugins\` インストール方式は削除済み**）：
   - **ViceHook 3.x**：`<runner>\mods\ViceHook.dll`（VODKA などの runner が自動で読み込み、同じフォルダーの `.asi` を読み込みます。6Mods もここへインストールします）；
   - **OpenSix**：`xinput1_4.dll` プロキシ + `mods\`；
   - **ScriptHook VI**：`mods\GtaNativeSub\`；
   - またはプロキシ DLL を使う汎用 ASI ローダー（`-AllowUnknownLoader` が必要、または既存のプロキシ DLL があること）。
3. **ゲームビルド**：本版のプロファイルは PE タイムスタンプ `0x6AF783D4`、または同一の `subtitle_add` 16 バイトプロローグに対応します。インストーラーが検証します。
4. **対象言語のグリフ**：ゲームフォントが対象言語を表示できる必要があります（中国語は中国語グリフ、ロシア語／韓国語／ポルトガル語もそれぞれ対応フォントが必要）。ない場合は四角（豆腐）になります。
5. インストール前に**ゲームとランチャーを終了**し、ディスクに 600 MB 以上の空きを用意してください。字幕言語を 1 つ追加するごとに、約 280 MB（`data\<locale>.nsr`）と 235 MB（音声字幕パック、構築中はさらに一時領域）が必要です。
6. 音声字幕は同梱の `GtaSub.asi`、ポータブル Python ランタイム、`worker_assets\` の字幕パックに依存します。これらがない場合はネイティブ対話字幕の置き換えだけが動作します。

## インストール

### 推奨：字幕マネージャー

1. [GitHub Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) から `GtaNativeSub-0.5.3-scarlett-6AF783D4.zip` をダウンロードして展開します（チェックサムはリリースの添付ファイル／パッケージ内の `SHA256SUMS.txt` を参照）。
2. 展開したフォルダーの **`Manager.bat`** または **`管理.bat`** をダブルクリックして「GtaNativeSub 字幕マネージャー」を開きます。
3. **Mod** タブ：マネージャーがゲームフォルダー、ランナー、`mods\GtaNativeSub` を自動検出し、インストール状態を表示します。「Mod をインストール」を押します。インストール済みの場合は「Mod を更新」または「Mod を修復」に変わり、「Mod をアンインストール」も選べます。どの操作も先にバックアップと検証を行います。
4. **字幕言語**タブ：使う言語を選んで「言語をインストール / 更新」を押します。マネージャーは LocalizationPlus 上流から `pack.<locale>.zip`（約 130 MB、システムプロキシまたは `config.ini` の `[update] proxy` に対応）をダウンロードし、SHA-256 を検証して `data\<locale>.nsr` と対応する音声字幕パックを生成し、現在の言語に設定します。
   - ネットワークが遅い、または GitHub に接続できない場合は、プロキシ／ブラウザーで `pack.<locale>.zip` をダウンロードし、「ローカル言語パックからインストール…」でインポートしてください。
   - インストール済みの言語は「現在の言語に設定」でいつでも切り替えられ、再ダウンロードは不要です。
   - 簡体字中国語の `.nsr` と音声パックはパッケージに同梱されているため、最初のインストールはオフラインでも可能です。
5. ゲームを起動し、**F8** を押してパネルを開きます。完了度、ログ、現在の言語もマネージャーに表示されます。

> **6Mods ユーザー**：新しいリリースパッケージは 6Mods 自身でもインストールできます（`worker_assets\worker_bundle.txt` もコピーされます）。マネージャー／インストーラーで `mods\` に入れることもできます。どちらも有効な `mods\` 内の 1 コピーだけを読み込みます。
>
> **旧版／VISE のクリーンアップ**：以前のインストーラーが `plugins\` に Mod を入れ、F8 を押しても何も起きなかった場合は、マネージャー／インストーラーで `mods\` にインストールしてください。古いコピーは
> `.\installer\uninstall.ps1 -RunnerPath "<runner>" -LoaderDirectory plugins -Execute` で削除できます（検証付きバックアップ後にごみ箱へ）。すべてのコピーを消すには `-All` を付けます。マネージャー／インストーラーは非アクティブなコピーを自動では削除しません。**VISE の `plugins\` インストール方式は削除され、自動検出／インストール対象ではなくなりました。**

### コマンドライン（上級者／GUI のない環境）

`Install.bat` / `安装.bat` は引き続き 12 言語のコンソールセットアップウィザードです。`install.ps1`、`reinstall.ps1`、`uninstall.ps1` がコマンドライン入口です（更新／アンインストールは既定でプレビューのみ、`-Execute` で実行）：

```powershell
# プレビューのみ（ファイルを書き込まない）
.\installer\install.ps1 -RunnerPath "<runner フォルダー>" -GamePath "<ゲームフォルダー>" -DryRun

# 無人インストール／更新（有効な mods フォルダーへ）
.\installer\install.ps1 -RunnerPath "<runner フォルダー>" -GamePath "<ゲームフォルダー>" -Yes

# 更新または修復（config.ini の設定を保持）
.\installer\reinstall.ps1 -RunnerPath "<runner フォルダー>" -GamePath "<ゲームフォルダー>" -Execute

# 有効なローダー内のコピーをアンインストール
.\installer\uninstall.ps1 -RunnerPath "<runner フォルダー>" -Execute
```

自動検出は `plugins\` をインストール先に選びません。`-LoaderDirectory mods` で `mods\` を明示できます（または別のカスタムフォルダー。ただし読み込まれる保証はありません）。成功時は `INSTALL_OK|...`、`REINSTALL_OK|...`、`UNINSTALL_OK|...` を出力します。

## ゲーム内での使い方

**F8** でパネルを開閉します。`Tab` / `Shift+Tab` でページ切替、`↑` `↓` で行選択、`←` `→` で値の変更、`Enter` で決定または詳細へ、`Esc` で戻る／閉じる。

4 つのタブは **一般／カテゴリ／位置／パネル** です。カテゴリページでは 6 種類の音声字幕ごとに表示スイッチ、出典ラベル、位置、文字サイズ、話者／本文／縁取りの色を設定できます。位置ページでは上／下／側面の範囲を調整でき、パネルページでは UI 言語、メニューホットキー、表示言語、「翻訳言語」を変更できます。

- パネルを開いている間、必要なキー（矢印キー、Enter、Esc、Backspace、Tab、現在のホットキー）だけを奪います。WASD や文字入力は通常どおりゲームに届きます。
- **出典ラベル**：ラジオのホストには放送局名（不明時は「ラジオ」）、歌詞には「歌詞」、通行人の雑談には「通行人」、警察無線には役割に応じて「通信指令員」「航空管制」「警察官」を表示します。ラベルは現在の字幕言語に合わせてローカライズされ、ネイティブ対話と同じく `話者: 本文` 形式で表示されます。カテゴリのスタイルページでカテゴリごとに「出典ラベル」をオフにできます。「表示スイッチ」は引き続きカテゴリ全体の表示を制御します。
- **既定のパネル設定**：ラジオは上部、歌詞・NPC 会話・警察無線は下部（ネイティブ対話の上）です。6 カテゴリすべて表示・出典ラベル有効、`caption_render=overlay`、`menu_language=auto`、`menu_hotkey=F8`、文字サイズ 100%、話者／本文／縁取り `#D9A6FF` / `#FFFFFF` / `#000000`。変更はすべて即座に反映され、`config.ini` に書き戻されます。
- **翻訳言語**の行は `data\*.nsr` の間でネイティブ字幕テキストを即時に切り替えます。音声字幕パックはマネージャーで最後に「現在の言語に設定」した言語に従います。両方を一緒に切り替えるにはマネージャーを使ってください。
- **更新はゲーム内パネルにありません**：マネージャーの「Mod」ページで更新するか、ゲームを終了してパッケージ内の `Update.bat` / `更新.bat` を実行してください。詳しくは「更新／修復／アンインストール」を参照してください。

## 字幕言語のしくみ

- **ネイティブ対話字幕**：`data\<locale>.nsr` は読み取り専用のテキストインデックスです。プラグインがゲームの `subtitle_add` をフックし、現在の言語でテキストを置き換えます。一致しない場合は原文を残します。フォント、縁取り、表示時間、`話者: 本文` の形式はゲーム側が管理します。
- **音声字幕**（ラジオ／ポッドキャスト、歌詞、近くの通行人、警察無線）：`worker_assets\gtasub_subs.pack.sqlite` が cue データを持ちます。マネージャーは選択した言語用に `worker_assets\packs\gtasub_subs.<locale>.pack.sqlite` を生成し、`worker_assets\gtasub_subs.pack.sqlite` を切り替えます。`ko`/`pt-BR` には歌詞 cue がないため、歌詞は表示されません。
- **6Mods / OpenSix レイアウト**：6Mods は `.py` を飛ばしますが `worker_assets\worker_bundle.txt` はコピーします。worker のログに `caption bridge: worker layout=bundle` と出て、音声字幕は通常どおり開始します。
- **音声字幕の出典ラベル**：「歌詞／通行人／警察官／通信指令員／航空管制／ラジオ」などの出典ラベルは現在の字幕言語（`config.ini` の `locale`）に合わせてローカライズされ、翻訳言語を切り替えると次の字幕から反映されます。放送局名はゲーム内の元の名前のままです。カテゴリごとの出典ラベルは、そのカテゴリのスタイルページで個別にオン／オフできます。
- 言語パックとメタデータは `installer\languages.json` で記述されます。`tools\install_language.py` がダウンロード／検証／構築／有効化を担当し、手動インストールやローカルインポートも同じ経路を使います。

## 更新／修復／アンインストール

- **マネージャー**：Mod タブの「Mod を更新」「Mod を修復」「Mod をアンインストール」はインストーラーを呼び出し、完了後に状態を更新してログを表示します。
- **オンライン更新**：パッケージ内の `Update.bat` / `更新.bat`（インストール後は `<loader>\GtaNativeSub\update.bat`）が GitHub の最新リリースを照会し、SHA-256 を検証して新しいパッケージのウィザードを起動します。直結できない場合は `-Proxy http://127.0.0.1:7890` を付けます。**更新はゲーム内パネルにありません**（0.5.3 で更新タブを廃止）。ゲーム内には字幕と字幕スタイルの設定だけが残ります。
- **プロキシ**：`config.ini` の `[update] proxy=` にプロキシを設定すると、マネージャーの更新と言語パックのダウンロード、オンラインインストールで使用されます。`Update.bat` は `-Proxy` または環境変数／システムプロキシを使用します。
- **バックアップ**：更新／アンインストール前にファイルごとの SHA-256 検証付きバックアップを `<loader>\.disabled\GtaNativeSub-...` に作成し、その後ごみ箱へ送ります。更新時は `config.ini` を保持し、新しい既定値を追加します。
- **多言語の保持**：マネージャーまたは `Update.bat` で更新／修復すると、インストール済みの他の字幕言語（`data\*.nsr`）、各言語の音声パック、ダウンロードキャッシュが保持され、現在の言語も変わりません。内蔵の簡体字中国語データと `packs\gtasub_subs.zh-Hans.pack.sqlite` は新しいバージョンに更新されます。
- **古いコピー**：インストーラーは有効な `mods\` のコピーだけを操作します。古い `plugins\` のコピーは `-LoaderDirectory plugins` または `-All` で明示的に削除してください。

## ログとトラブルシューティング

ログ：`<runner>\mods\GtaNativeSub.log`（ViceHook / OpenSix / 6Mods レイアウト。VISE インストールは非対応）。音声 worker のログ：`mods\GtaNativeSub\bridge_worker.log`。

- **F8 が反応しない／パネルが出ない**：まず `<runner>\mods\GtaNativeSub.log` が存在し、`GtaNativeSub 0.5.3 loader=...` が記録されているか確認します。ログがなければ Mod が読み込まれていません。`mods\ViceHook.dll` または `xinput1_4.dll` プロキシがあるか、古い `plugins\` にだけ入っていないかを確認してください。マネージャー／インストーラーは現在 `mods\` にのみインストールします。
- **パネルは出るが字幕が出ない**：ログに `caption bridge: worker layout=...` と `caption bridge started` があるか確認します。6Mods レイアウトなら `layout=bundle` になるはずです。`caption bridge not started: missing ...` の場合は、パッケージに `worker_assets\worker_bundle.txt` または `runtime\python.exe` がありません。
- **`calls=0`**：現在のセッションでゲームのネイティブ `subtitle_add` がまだ呼ばれていないことを意味します。運転中、ラジオを聴いているとき、クローゼットの中では `calls=0` で正常です。ストーリーの対話やカットシーンを発生させてから再確認してください。対話中も 0 のままの場合にのみ profile や他の hook を調べます。一時的に `log_matches=1` を設定すると、すべての `MATCH` / `MISS` が記録されます。
- **音声字幕が出ない**：`mods\GtaSub.asi` と `AudioProbe.*` があるか確認し、`bridge_worker.log` の `[worker] init` / `emit` / `ticks=` を確認します。`ko` / `pt-BR` に歌詞字幕がないのは、上流パックに `music` がないためで、不具合ではありません。
- **言語パックのダウンロードに失敗する**：`config.ini` の `[update]` セクションに `proxy=http://127.0.0.1:7890`（自分のプロキシに合わせる）を設定するか、「ローカル言語パックからインストール…」で `pack.<locale>.zip` をインポートしてください。マネージャーはシステムプロキシも読みます。
- **文字が四角になる**：ゲームフォントに対象言語のグリフがありません。対応するフォント／言語パックに切り替えてください。
- 設定項目、profile、インストーラーの詳細、トラブルシューティングは [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md) と [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md) を参照してください。

## 翻訳元とライセンス

- 翻訳と音声 cue データは **LocalizationPlus** に由来します：[`liusihang/GTAVI-LocalizationPlus-Translations`](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations) と [`liusihang/Veyra-LocalizationPlus`](https://github.com/liusihang/Veyra-LocalizationPlus)。本版は上流 **v1.5.0**（コミット `6388ba88d137e9e74c540c3f509a315f77d9c8ef`、2026-12-29）を使用しています。簡体字中国語／繁体字中国語／Русский／한국어／Português (Brasil) の完了度と不足項目は [docs/LANGUAGES.md](docs/LANGUAGES.md) を参照してください。
- 翻訳は **CC BY-SA 4.0** でライセンスされ、**LocalizationPlus translation contributors** に帰属します。ゲームの対話、歌詞、名称などの第三者原文は Rockstar Games / Take-Two Interactive などの権利者に帰属します。詳細は [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md) を参照してください。
- 本プロジェクトのコードとドキュメントは **GNU GPL v3.0-only**（[`LICENSE`](LICENSE)）です。第三者の作者とライセンスは [`NOTICE.txt`](NOTICE.txt)、[`CONTRIBUTORS.md`](CONTRIBUTORS.md)、[`docs/REFERENCES.md`](docs/REFERENCES.md) を参照してください。

## ソースコード、テスト、ドキュメント

```powershell
.\build.ps1 -Test                 # ビルド + 単体テスト + 統合テスト（worker bundle レイアウトを含む）
.\installer\package.ps1           # リリース生成（ビルド後。worker_bundle.txt を生成し SHA256SUMS に記録）
.\runtime\python.exe tests\test_bridge.py --python .\runtime\python.exe
.\runtime\python.exe tests\test_language_manager.py
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_installer.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_manager.ps1
```

構成：`src/`（C++ プラグイン）、`installer/`（インストーラーとマネージャー）、`tools/`（worker、ビルド、言語ツール）、`gamesub/`（プローブ解析）、`profiles/`、`tests/`、`docs/`。本 Mod は Rockstar Games / Take-Two Interactive とは無関係で、ゲームファイルやアンチタンパー回避を含まず、マルチプレイやアンチチート環境での使用は禁止です。

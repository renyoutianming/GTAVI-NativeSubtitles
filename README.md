# GtaNativeSub（GTA VI 原生字幕）

**简体中文** · [English](README.en.md) · [繁體中文](README.zh-Hant.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Polski](README.pl.md)

> 当前版本 **v0.5.3** · [下载发布包](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [GTA6-Mods 介绍页](https://gta6-mods.fr/zh/gtavi-nativesubtitles/) · [字幕语言与完成度](docs/LANGUAGES.md)

给 GTA VI PC 非官方移植版（Scarlett）用的字幕 Mod：**把游戏原生对白字幕替换成你选择的语言，并给电台、音乐歌词、路人闲聊、警察调度等原本没有字幕的音频补上字幕**。

0.5.3 起附带一个多语言「字幕安装管理器」，可以安装/更新/修复/卸载 Mod，并在 5 种已发布字幕语言之间选择、下载与切换。

## 0.5.3 更新

- **移除 VISE 安装方式**：安装器不再识别或写入 VISE 的 `plugins\`，只安装到 `mods\`（ViceHook / OpenSix / 6Mods / LARP）以及 ScriptHook VI / 代理加载点。VODKA 这类 runner 即使残留 `vise_core.dll` 和 `plugins\`，也不会再把 Mod 装到不会被加载的目录。
- **修复 6Mods / OpenSix 安装后没有字幕**：6Mods 只复制数据文件、会跳过全部 `.py`；发布包新增 `worker_assets\worker_bundle.txt`，音频字幕 worker 自动回退到该 bundle，F8 面板和音频字幕都能正常工作。
- **多语言字幕**：支持 5 种已发布的 LocalizationPlus 语言包（简体中文、繁體中文、Русский、한국어、Português (Brasil)），完成度见下表。
- **新增字幕安装管理器**（`管理.bat` / `Manager.bat`，12 种界面语言）：检测游戏与 Mod、安装/更新/修复/卸载、选择与切换字幕语言、导入本地语言包。
- **游戏内面板精简为四个页签**（通用 / 分类 / 位置 / 面板）：**移除「更新」页**，更新改由管理器或 `Update.bat` 完成。
- **音频字幕来源标注**：每条音频字幕都按来源显示 `说话人: 内容` 格式的本地化标签（电台名 / 歌词 / 路人 / 警员 / 调度员 / 空中调度）；每个分类可在样式页单独开关「来源标注」。
- **默认面板设置**：广播默认在顶部；歌词、NPC 对话、警用无线电默认在底部原生对白上方；六类均显示、来源标注开启；叠加模式、`F8`、界面语言跟随字幕语言、字号 100%、说话人/正文/描边为紫/白/黑。
- **全部语言 README 重写**：共 12 种语言，见页面顶部链接。

## 字幕语言与完成度

数据来源：LocalizationPlus 上游 **v1.5.0** 发布索引（生成于 2026-12-29，提交 `6388ba88`）。完整参考集为 **1,266,723** 条字幕。

| 语言 | 代码 | 总体完成度 | 广播/播客 | 音乐/歌词 | NPC 对话 | 警用无线电 | 说明 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| 简体中文 | `zh-Hans` | **100%** | 100% | 100% | 100% | 100% | 随安装包内置，开箱可用 |
| 繁體中文 | `zh-Hant` | **100%** | 100% | 100% | 100% | 100% | 在管理器中下载/导入 |
| Русский | `ru` | **99.96%** | 100% | 100% | 99.39% | 99.99% | 缺 503 条 NPC、58 条警频 |
| 한국어 | `ko` | **97.14%** | 100% | 0% | 100% | 100% | 暂无歌词字幕 |
| Português (Brasil) | `pt-BR` | **97.14%** | 99.89% | 0% | 100% | 100% | 暂无歌词字幕；缺 2 条 NPC、38 条电台 |

- 总完成度按上游索引的 `approved / 1,266,723` 计算；实际 `data\*.nsr` 只写入原文与译文都非空的 cue，记录数会略有差异（简体中文为 1,266,671 条；52 条音乐 cue 在上游缺原文，音频字幕包仍会收录）。
- `ko` / `pt-BR` 的上游语言包暂未收录歌词，因此「音乐和歌词」分类没有字幕；其余分类可用。
- 上游语种注册表还开放了 `es`、`es-419`、`ja`、`fr`、`de`、`ar`、`fa`，但目前**没有发布包**，完成度为 0%，可向上游社区贡献。
- 管理器的「字幕语言」页会实时读取同一份数据，显示每种语言的完成度、缺失分类与是否包含歌词。详见 [docs/LANGUAGES.md](docs/LANGUAGES.md)。

## 前置条件

1. **Windows 10/11 x64**，已装好可正常进游戏的 GTA VI PC 非官方移植版（本版针对 Scarlett：`game\game_scarlett_master.exe`，PE 时间戳 `0x6AF783D4`）。
2. **可用的 ASI 加载器**（安装器自动识别；**VISE `plugins\` 安装方式已移除**）：
   - **ViceHook 3.x**：`<runner>\mods\ViceHook.dll`（VODKA 等 runner 会自动加载它，再由它加载同目录的 `.asi`；6Mods 也安装到这里）；
   - **OpenSix**：`xinput1_4.dll` 代理 + `mods\`；
   - **ScriptHook VI**：`mods\GtaNativeSub\`；
   - 或带代理 DLL 的普通 ASI 加载器（需要 `-AllowUnknownLoader` 或已有代理 DLL）。
3. **游戏构建**：本版 profile 针对 PE 时间戳 `0x6AF783D4`，或包含相同 `subtitle_add` 16 字节序言；安装器会校验。
4. **目标语言字形**：游戏字体需能显示目标语言（中文需要中文字形，俄语/韩语/葡萄牙语同样需要对应字形），否则会显示方块。
5. 安装前**关闭游戏和启动器**；磁盘预留约 600 MB 以上。每多安装一种字幕语言，约需再增加 280 MB（`data\<locale>.nsr`）和 235 MB（音频字幕包，构建时临时占用更多）。
6. 音频字幕依赖包内的 `GtaSub.asi`、便携 Python 运行时与 `worker_assets\` 字幕包；缺它时仅原生对白替换生效。

## 安装

### 推荐：字幕安装管理器

1. 从 [GitHub Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) 下载 `GtaNativeSub-0.5.3-scarlett-6AF783D4.zip` 并解压（校验值见 Release 附件 / 包内 `SHA256SUMS.txt`）。
2. 双击解压目录里的 **`管理.bat`** 或 **`Manager.bat`**，打开「GtaNativeSub 字幕管理器」。
3. **Mod 管理**页：管理器会自动查找游戏目录、启动器和 `mods\GtaNativeSub`，显示安装状态。点击「安装 Mod」；已安装时按钮会变成「更新 Mod」或「修复 Mod」，也可以「卸载 Mod」。每项操作都会先备份并校验。
4. **字幕语言**页：选择要使用的语言 →「安装 / 更新语言」。管理器会从 LocalizationPlus 上游下载 `pack.<locale>.zip`（约 130 MB，支持系统代理或 `config.ini` 的 `[update] proxy`），校验 SHA-256，生成 `data\<locale>.nsr` 与对应语言的音频字幕包，并自动设为当前语言。
   - 网络慢或无法连接 GitHub 时，可以先用代理/浏览器下载 `pack.<locale>.zip`，再用「从本地语言包安装…」导入。
   - 已安装的语言可以随时「设为当前语言」切换，无需重新下载。
   - 简体中文的 `.nsr` 与音频包已随安装包内置，首次安装无需联网。
5. 启动游戏，按 **F8** 打开面板；完成度、日志与当前语言也会在管理器中显示。

> **6Mods 用户**：可以直接用 6Mods 安装新的发布包（它会把 `worker_assets\worker_bundle.txt` 一起装上），也可以用管理器/安装脚本安装到 `mods\`。两种方式都只会加载活动 `mods\` 目录里的这一份。
>
> **旧版 / VISE 清理**：如果以前用旧安装器把 Mod 装进了 `plugins\` 并出现「按 F8 没反应」，重新运行管理器/安装器安装到 `mods\` 即可；旧副本可以运行
> `.\installer\uninstall.ps1 -RunnerPath "<runner>" -LoaderDirectory plugins -Execute` 清理（会先做校验备份再进回收站），或加 `-All` 清理所有副本。管理器与安装器不会自动删除非活动目录里的旧副本。**VISE `plugins\` 安装方式已移除，不再作为自动检测/安装目标。**

### 命令行安装（高级用户 / 无 GUI 环境）

`安装.bat` / `Install.bat` 仍是 12 语言控制台安装向导；`install.ps1`、`reinstall.ps1`、`uninstall.ps1` 是对应的命令行入口（更新/卸载默认只预演，加 `-Execute` 才执行）：

```powershell
# 只预演，不写文件
.\installer\install.ps1 -RunnerPath "<runner 目录>" -GamePath "<游戏目录>" -DryRun

# 无人值守安装/更新到活动 mods 目录
.\installer\install.ps1 -RunnerPath "<runner 目录>" -GamePath "<游戏目录>" -Yes

# 更新或修复（保留 config.ini 设置）
.\installer\reinstall.ps1 -RunnerPath "<runner 目录>" -GamePath "<游戏目录>" -Execute

# 卸载活动加载器里的副本
.\installer\uninstall.ps1 -RunnerPath "<runner 目录>" -Execute
```

自动检测不会再把 `plugins\` 作为安装点；显式 `-LoaderDirectory mods` 可用于手动指定 `mods\`（或其它自定义目录，但不保证被加载）。成功时输出 `INSTALL_OK|...`、`REINSTALL_OK|...`、`UNINSTALL_OK|...`。

## 游戏内使用

按 **F8** 开关面板，`Tab` / `Shift+Tab` 切页，`↑` `↓` 选行，`←` `→` 改值，`Enter` 确认或进入详情，`Esc` 返回或关闭。

四个页签：**通用 / 分类 / 位置 / 面板**。分类页可为六类音频字幕分别设置显示开关、来源标注、位置、字号与说话人/正文/描边颜色；位置页可调顶部/底部/侧面范围；面板页可改界面语言、菜单快捷键、显示语言与「翻译语言」。

- 面板打开时只拦截它自己用到的按键（方向键、Enter、Esc、Backspace、Tab 和当前快捷键），WASD 与打字照常传给游戏。
- **来源标注**：广播主持人显示电台名（未知时「电台」），歌词显示「歌词」，路人闲聊显示「路人」，警用无线电按角色显示「调度员」「空中调度」或「警员」；标签跟随当前字幕语言本地化，并与原生对白一样显示为 `说话人: 内容`。在分类样式页可以逐类关闭「来源标注」；「显示开关」仍控制整个分类是否显示。
- **默认面板设置**：广播顶部；歌词、NPC 对话、警用无线电底部（原生对白上方）；六类均显示、来源标注开启；`caption_render=overlay`、`menu_language=auto`、`menu_hotkey=F8`、字号 100%、说话人/正文/描边 `#D9A6FF` / `#FFFFFF` / `#000000`。所有改动立即生效并写回 `config.ini`。
- **翻译语言**行会在 `data\*.nsr` 之间热切换原生字幕文本；音频字幕包则跟随管理器上次「设为当前语言」的选择。为了同时切换两者，建议用管理器切换字幕语言。
- **更新不在游戏内面板中**：请在管理器的「Mod 管理」页更新，或关闭游戏后运行包内的 `Update.bat` / `更新.bat`；详见「更新 / 修复 / 卸载」。

## 字幕语言如何工作

- **原生对白字幕**：`data\<locale>.nsr` 是只读文本索引；插件挂钩游戏的 `subtitle_add` 并按当前语言替换文本，命中不了就保留原文。字体、描边、时长和 `说话人: 内容` 格式仍由游戏控制。
- **音频字幕**（电台/播客、音乐歌词、附近路人、警察调度）：`worker_assets\gtasub_subs.pack.sqlite` 提供 cue 数据。管理器为所选语言生成 `worker_assets\packs\gtasub_subs.<locale>.pack.sqlite` 并切换 `worker_assets\gtasub_subs.pack.sqlite`；`ko`/`pt-BR` 没有歌词 cue，所以歌词不会出现。
- **6Mods / OpenSix 布局**：6Mods 跳过 `.py`，但会复制 `worker_assets\worker_bundle.txt`；worker 布局日志会写 `caption bridge: worker layout=bundle`，音频字幕照常启动。
- **音频字幕来源标注**：「歌词 / 路人 / 警员 / 调度员 / 空中调度 / 电台」等来源标签按当前字幕语言（`config.ini` 的 `locale`）本地化，切换翻译语言后下一条字幕即生效；电台名保持游戏内原名。每个分类的来源标注可在分类样式页单独开关。
- 语言包与元数据由 `installer\languages.json` 描述；`tools\install_language.py` 负责下载/校验/构建/激活。手动安装或本地导入都走同一路径。

## 更新 / 修复 / 卸载

- **管理器**：Mod 管理页的「更新 Mod」「修复 Mod」「卸载 Mod」会调用安装器，完成后刷新状态并显示日志。
- **在线更新**：包内 `Update.bat` / `更新.bat`（安装后还有 `<loader>\GtaNativeSub\update.bat`）查询 GitHub 最新版本，校验 SHA-256 后启动新包向导；无法直连时加 `-Proxy http://127.0.0.1:7890`。**更新不在游戏内面板中**（0.5.3 起已移除更新页）；游戏内只保留字幕与字幕样式设置。
- **代理**：在 `config.ini` 的 `[update] proxy=` 填代理地址后，管理器的更新与语言包下载、以及在线安装会使用它；`Update.bat` 使用 `-Proxy` 或环境变量 / 系统代理。
- **备份**：更新/卸载前先做逐文件 SHA-256 校验备份到 `<loader>\.disabled\GtaNativeSub-...`，再送回收站；`config.ini` 在更新时保留并补齐新默认项。
- **多语言保留**：通过管理器或 `Update.bat` 更新/修复时，已安装的其它字幕语言（`data\*.nsr`）、各语言音频包与下载缓存都会保留，当前语言保持不变；内置简体中文数据与 `packs\gtasub_subs.zh-Hans.pack.sqlite` 会刷新到新版本。
- **旧副本**：安装器只操作活动 `mods\` 副本；旧 `plugins\` 副本需显式 `-LoaderDirectory plugins` 或 `-All` 清理。

## 日志与排障

日志：`<runner>\mods\GtaNativeSub.log`（ViceHook / OpenSix / 6Mods 布局；VISE 安装已不再支持）。音频 worker 日志：`mods\GtaNativeSub\bridge_worker.log`。

- **F8 没反应 / 面板不出现**：先确认 `<runner>\mods\GtaNativeSub.log` 是否出现并有 `GtaNativeSub 0.5.3 loader=...`。没有日志说明 Mod 没被加载——检查 `mods\ViceHook.dll` 或 `xinput1_4.dll` 代理是否存在，以及是不是还装在了旧 `plugins\` 里。管理器/安装器现在只安装到 `mods\`。
- **有面板但没有字幕**：看日志有没有 `caption bridge: worker layout=...` 与 `caption bridge started`。6Mods 布局应出现 `layout=bundle`；若出现 `caption bridge not started: missing ...`，说明发布包缺 `worker_assets\worker_bundle.txt` 或 `runtime\python.exe`。
- **`calls=0`**：表示当前会话还没有调用到原生 `subtitle_add`。开车、听电台、逛衣柜时出现 `calls=0` 是正常的；触发剧情对白/过场后再看。对白期间仍为 0 才需要排查 profile/其它 hook。临时设 `log_matches=1` 可看逐条 `MATCH`/`MISS`。
- **音频字幕缺失**：确认 `mods\GtaSub.asi` 与 `AudioProbe.*` 存在；查看 `bridge_worker.log` 的 `[worker] init` / `emit` / `ticks=`。若 `ko` / `pt-BR` 没有歌词字幕，是上游语言包不含 `music`，不是故障。
- **语言包下载失败**：在 `config.ini` 的 `[update]` 段设置 `proxy=http://127.0.0.1:7890`（按你的代理改），或使用「从本地语言包安装…」导入 `pack.<locale>.zip`。管理器也会读取系统代理。
- **出现方块**：游戏字体缺目标语言字形；请换用支持该语言的字体/语言包。
- 完整配置项、profile、安装器细节与排障见 [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md) 与 [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)。

## 翻译来源与许可

- 译文与音频 cue 数据来自 **LocalizationPlus**：[`liusihang/GTAVI-LocalizationPlus-Translations`](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations) 与 [`liusihang/Veyra-LocalizationPlus`](https://github.com/liusihang/Veyra-LocalizationPlus)。本版使用上游 **v1.5.0**（提交 `6388ba88d137e9e74c540c3f509a315f77d9c8ef`，2026-12-29）；简体中文/繁體中文/Русский/한국어/Português (Brasil) 的完成度与缺失项见 [docs/LANGUAGES.md](docs/LANGUAGES.md)。
- 译文按 **CC BY-SA 4.0** 授权，署名 **LocalizationPlus translation contributors**；游戏对白、歌词、名称等第三方原文仍归 Rockstar Games / Take-Two Interactive 等原权利人所有。详见 [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md)。
- 本项目代码与文档：**GNU GPL v3.0-only**（[`LICENSE`](LICENSE)）；第三方组件作者与许可见 [`NOTICE.txt`](NOTICE.txt)、[`CONTRIBUTORS.md`](CONTRIBUTORS.md) 与 [`docs/REFERENCES.md`](docs/REFERENCES.md)。

## 源码、测试与文档

```powershell
.\build.ps1 -Test                 # 编译 + 单元测试 + 集成测试（含 worker bundle 布局）
.\installer\package.ps1           # 生成发布包（需先构建；自动生成 worker_bundle.txt 并写入 SHA256SUMS）
.\runtime\python.exe tests\test_bridge.py --python .\runtime\python.exe
.\runtime\python.exe tests\test_language_manager.py
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_installer.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_manager.ps1
```

源码结构：`src/`（C++ 插件）、`installer/`（安装器与管理器）、`tools/`（worker、构建与语言工具）、`gamesub/`（探针解析）、`profiles/`、`tests/`、`docs/`。本 Mod 与 Rockstar Games / Take-Two Interactive 无关联，不分发游戏文件或绕过反盗版的内容，请勿用于多人或反作弊环境。

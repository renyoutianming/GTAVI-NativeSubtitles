# GTAVI-NativeSubtitles（GtaNativeSub）

**简体中文** · [English](README.en.md) · [繁體中文](README.zh-Hant.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md)

> 当前版本 **v0.5.2** · [下载发布包](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [GTA6-Mods 介绍页](https://gta6-mods.fr/zh/gtavi-nativesubtitles/)

给 GTA VI PC 非官方移植版用的中文本地化 Mod：**把游戏原生对白字幕替换成简体中文，并给电台、歌词、路人闲聊、警察调度等原本没有字幕的音频补上字幕**。

## 能做到什么程度

| 内容 | 效果 |
| --- | --- |
| **原生对白字幕** | 直接替换游戏自己要显示的字串，不额外叠一层 HUD。游戏的字体、描边、显示时长、`说话人: 内容` 格式全部保留；查不到译文或构建不匹配时自动显示原文，不会乱码或崩掉。 |
| **音频字幕** | 电台主持人、音乐歌词、附近路人、警察调度会显示成原生对白风格的字幕；电台带电台名前缀（如 `Afrobank FM: …`），警用语音带 `调度员` / `空中调度` / `警员` 前缀，歌词和路人不加前缀。 |
| **分类自定义** | 按译文库六个分类（广播和播客、音乐和歌词、NPC对话、警用无线电、零英里：基地和军用无线电、警务报道补充）分别设置：**显示开关、位置、字号（60–180%）、说话人/正文/描边颜色**。位置可选底部原生字幕位、顶部、左侧或右侧贴边窄栏（不挡画面中央），四个位置的范围也能调。 |
| **游戏内面板** | 按 **F8**（可改成别的键）或在暂停菜单进入，五个页签：通用 / 分类 / 位置 / 面板 / 更新。改任何一项立即生效并自动写回 `config.ini`，无需重启。面板语言支持 12 种语言，且「面板显示语言」与「译文语言」互不干扰。 |
| **检查更新** | 「更新」页可手动检查本 Mod 与翻译库是否有新版，**由你选择是/否**；下载校验 SHA256，游戏退出后自动安装并备份旧文件，保留你的 `config.ini`。无法直连 GitHub 时可以走代理，也可以用独立的 `Update.bat` 更新（见下文）。 |

**边界（先确认是否适合你）**

- 原生**对白**字幕的位置和字号由游戏控制，Mod 只改文字；可自由摆放、调色、调字号的是上面那六类**音频字幕**。
- 随包只提供**简体中文**译文库（约 126.6 万条，来自 LocalizationPlus）；面板支持 12 种界面语言，但不等于自带 12 种译文。
- 仅适配下方列出的特定游戏构建与加载器，不含游戏本体或任何破解/绕防篡改组件，仅供单机使用。

## 前置条件

1. **Windows 10/11 x64**，且已装好可正常进游戏的 GTA VI PC 非官方移植版（本版针对 Scarlett：`game\game_scarlett_master.exe`，PE 时间戳 `0x6AF783D4`）。
2. **ASI 加载器**（本 Mod 是 ASI 插件，必须由这类加载器载入，安装向导会自动识别）：VISE（[VISE 安装说明](https://gta6-mods.fr/zh/vise-vi-script-extender/)，Vodka 系 runner 的 `plugins\`）、ViceHook / LARP / AudacityHook（`mods\`）、ScriptHook VI（`mods\GtaNativeSub\`），或只有代理 DLL 的普通 ASI 加载器。完整列表见 [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)。
3. **游戏自带中文字形**，否则译文会显示成方块。
4. 安装前**关闭游戏和启动器**，磁盘预留约 600 MB（压缩包约 240 MB，解压安装后更多）。
5. 音频字幕依赖包内的 `GtaSub.asi` 探针与随包 Python 运行时；缺它时仅原生对白替换生效。

## 安装步骤

1. 从 [GitHub Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) 下载 `GtaNativeSub-0.5.2-scarlett-6AF783D4.zip` 并解压（SHA256：`4ea203100c287c63e13fbd907325bf22cb68c6db6ebd58d990e3d792ee3ab7c7`）。
2. **双击解压目录里的 `安装.bat`（或 `Install.bat`）**。安装向导按系统语言显示（简体 / 繁体中文、英语、日语、韩语、俄语、西班牙语、葡萄牙语、法语、德语、意大利语、波兰语），自动查找：

   - **游戏目录**：运行中的进程、Windows 最近运行记录、各启动器的配置文件（例如 VODKA 的 `launcher-config.json`）、快捷方式、Steam / Epic / Rockstar 库、常见目录名，以及限时全盘搜索；
   - **可用的安装点**：VISE 的 `plugins\`、ViceHook / LARP / OpenSix 的 `mods\`、ScriptHook VI 的 `mods\GtaNativeSub\`、游戏目录里的代理 DLL；如果 runner 根目录的代理 DLL 是 OpenSix 或存在 `mods\ViceHook.dll`，向导会优先把 `mods\` 标为当前实际生效的加载点，残留的 VISE `plugins\` 不会被误选；
   - **已安装的 GtaNativeSub**：0.4.x ～ 0.5.x 的旧版本都能识别（包括旧版安装记录和注册表记录）。

   向导先列出找到的结果并做操作前检查（安装包完整性、游戏版本、磁盘空间、写权限、游戏是否已关闭），**确认后才开始复制**；每一项都可以改为手动选择或浏览文件夹。

3. 想先看看会写到哪里，可以只预演（不写入任何文件）：

```powershell
.\installer\install.ps1 -DryRun
```

   自动检测不对时显式指定即可（VISE 用 `plugins`，ViceHook / LARP 用 `mods`，ScriptHook VI 用 `mods\GtaNativeSub`）：

```powershell
.\installer\install.ps1 -RunnerPath "<runner 目录>" -GamePath "<游戏目录>" -LoaderDirectory plugins
```

   无人值守（脚本、批量部署）时加 `-Yes` 接受检测结果：`.\installer\install.ps1 -Yes`。

完整兼容矩阵、环境变量和冲突排查见 [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)。

4. 启动游戏，按 **F8** 打开面板；能打开面板且对白字幕变成中文即安装成功。想确认音频字幕是否在运行，可看日志里的 `loader=...`、`profile=...`、`translation map loaded`、`caption bridge: worker layout=...` 和 `caption bridge started`：VISE 看 `<runner>\plugins\GtaNativeSub.log`，ViceHook / OpenSix / 6Mods 看 `<runner>\mods\GtaNativeSub.log`。6Mods 布局会走随包的 `worker_assets\worker_bundle.txt`（`layout=bundle`），不需要手动补 `tools\*.py`。

> **VODKA + ViceHook / 6Mods 用户注意**：VODKA 机器上可能同时留着 `vise_core.dll` 和 `plugins\`，但当前实际加载的是 `mods\`。修复后的 `安装.bat` / `install.ps1 -Yes` 会自动更新 `mods\`；如果之前用旧安装器装进了 `plugins\` 并出现「按 F8 没反应、整个 Mod 不生效」，重新运行 `安装.bat` 即可（旧的 `plugins\` 副本可用 `.\installer\uninstall.ps1 -LoaderDirectory plugins -Execute` 清理）。6Mods 0.6.0 安装会复制 `worker_assets\worker_bundle.txt`，所以音频字幕也能正常启动。

> 也可以手动复制，但必须保持这个相对结构，`GtaSub.asi` 与 `GtaNativeSub.asi` 同级，`GtaNativeSub\` 与它们同级：

```text
<loader>\
  GtaNativeSub.asi
  GtaSub.asi
  GtaNativeSub\  config.ini / data\zh-Hans.nsr / profiles\ / runtime\ / tools\ / gamesub\ / worker_assets\
```

**更新 / 修复 / 卸载**（都要先关游戏）：

- 再次双击 `安装.bat`：向导发现已安装的版本后，会提供「更新到新版本（保留设置）」「修复」「移动到其他目录」「卸载」几个选项；装了多份时会让你选择要操作哪一份。
- Mod 目录里的 `GtaNativeSub\uninstall.bat` 是随 Mod 一起安装的卸载程序，删掉安装包后也随时能用。
- 命令行（默认只预演，加 `-Execute` 才真正执行）：

```powershell
.\installer\reinstall.ps1 -Execute   # 更新或修复
.\installer\uninstall.ps1 -Execute   # 卸载；-All 一次卸载所有副本
# 未自动检测到时可补 -RunnerPath / -LoaderDirectory
```

更新和卸载都会先做逐文件 SHA-256 校验的备份，再把本 Mod 的文件移到回收站；更新时 `config.ini` 里的设置会保留，新版本新增的选项按默认值补上。目录里不属于本 Mod 的文件（例如单独安装的 `GtaSub\`）会先询问，不会误删其他 Mod。

**在线更新（推荐）**：不用手动找新版本，双击包目录里的 `Update.bat`（或 `更新.bat`；装好以后 Mod 目录里的 `GtaNativeSub\update.bat` 也可以）。它会查询 GitHub 上的最新版本，和本机已安装的版本对比，下载发布包（约 240 MB）并与 GitHub 公布的 SHA-256 比对，然后启动新包的安装向导完成更新。常用参数：

```bat
Update.bat                      :: 有新版本就下载并启动安装向导
Update.bat -Check               :: 只看看有没有新版本
Update.bat -Proxy http://127.0.0.1:7890   :: 无法直连 GitHub 时走代理
Update.bat -DownloadOnly        :: 先下载，关掉游戏后 Update.bat -Apply 再安装
```

不指定 `-Proxy` 时会自动使用 `HTTPS_PROXY` / `HTTP_PROXY` 环境变量或 Windows 系统代理。只想下载这个小小的更新脚本、不下载整个发布包时，在 [Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) 页面下载 `GtaNativeSub-Updater-<版本>.zip` 即可。游戏内「更新」页同样可以走代理：编辑 `<加载器目录>\GtaNativeSub\config.ini`，在末尾的 `[update]` 段把 `proxy=` 填成你的代理地址（例如 `http://127.0.0.1:7890`），不用重启游戏。

## 游戏内怎么用

按 **F8** 开关面板，用 `Tab` / `Shift+Tab` 切页，`↑` `↓` 选行，`←` `→` 改值（长按连续调，松手即停），`Enter` 确认或进入详情页，`Esc` 返回或关闭面板。

几个常用例子：

- **只想在右侧看警用无线电**：「分类」→ 选中「警用无线电」按 `Enter` → 把「显示位置」改到 `right`，其他分类按需关掉；「位置」页可调侧栏宽度和边距。
- **想让面板显示英文但译文仍是简体中文**：「面板」→「显示语言」选 English，「翻译语言」保持 `简体中文 (zh-Hans)`。
- **F8 和游戏冲突**：「面板」→「菜单快捷键」按 `Enter`，再按新键绑定；Esc 取消。
- **检查新版本**：「更新」→「立即检查更新」，再对 Mod 和翻译库分别选「是」或「否」。

面板打开时只拦截它自己要用的键（方向键、Enter、Esc、Backspace、Tab 和当前快捷键），WASD 与打字照常传给游戏。

## 演示

| 实机画面：游戏内对白字幕 + F8 设置面板（简体中文） |
| --- |
| <img src="docs/images/ingame-panel-zh-Hans.jpg" width="640" alt="实机截图：GTA VI 画面中的中文对白字幕与 GtaNativeSub 设置面板"> |

> 上图为玩家实机截图（画面中的面板来自 0.4.9 版，之后的版本面板布局相同，右上角版本号随版本更新）。下面的图由插件自身的渲染代码在离线预览程序中生成，使用模拟的游戏画面与示例译文，**不是实机截图**。

| 音频字幕效果（模拟画面） | 设置面板 · 分类页 |
| --- | --- |
| <img src="docs/images/demo-overlay-captions.png" width="440" alt="音频字幕示意：顶部电台、左右警用无线电、底部原生对白字幕"> | <img src="docs/images/panel-categories.png" width="440" alt="设置面板分类页"> |
| **分类样式页**：开关、位置、字号与三色 | **更新页**：手动检查 Mod 与翻译库版本 |
| <img src="docs/images/panel-style.png" width="440" alt="分类样式页"> | <img src="docs/images/panel-update.png" width="440" alt="更新页"> |

## 翻译来源

**简体中文译文不是本项目原创**，来自开源社区项目 **LocalizationPlus**：[Veyra-LocalizationPlus](https://github.com/liusihang/Veyra-LocalizationPlus) 与 [GTAVI-LocalizationPlus-Translations](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations)。本版取自上游提交 `f202392936c87b61f980f1346de8f85219060a0e`（打包修订 `2026.12.27-f2023929`），本项目只把译文与音频 cue 打包成索引，未改写译文内容。

译文按 **CC BY-SA 4.0** 授权（见 [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md)），转载或改编须署名 **LocalizationPlus translation contributors** 并以相同许可发布。游戏对白、歌词、名称等第三方原文仍归 Rockstar Games / Take-Two Interactive 等原权利人所有。

## 贡献者、参考库与许可

- 贡献者名单：[`CONTRIBUTORS.md`](CONTRIBUTORS.md)（作者与维护者：任由天明 `@renyoutianming`；LocalizationPlus 译文贡献者；以及下述第三方组件作者）。
- 调用与参考的库：[`docs/REFERENCES.md`](docs/REFERENCES.md)（VISE C ABI，MIT；MinHook，BSD 2-Clause；GtaSub.asi / AudioProbe v2，GPL-3.0；Python 3.12 embeddable，PSF；Win32 / GDI+）。
- 本项目代码与文档：**GNU GPL v3.0-only**（[`LICENSE`](LICENSE)）；第三方组件按各自许可，见 [`NOTICE.txt`](NOTICE.txt)。

启动器兼容矩阵与自动探测说明见 [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)；逐项配置键、日志排障、profile 或源码构建见完整技术手册 [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md)。

> 本 Mod 与 Rockstar Games / Take-Two Interactive 无关联，不分发游戏文件或绕过反盗版的内容，请勿用于多人或反作弊环境。

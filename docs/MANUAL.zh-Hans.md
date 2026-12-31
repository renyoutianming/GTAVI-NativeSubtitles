# GtaNativeSub 完整技术手册（简体中文）

> 这是从 README 归档的详细参考手册，面向需要逐项查配置、排障、profile 或源码构建的进阶用户。日常安装与使用请看 [README.md](../README.md)，启动器适配与自动探测见 [COMPATIBILITY.md](COMPATIBILITY.md)。文内相对路径（如 `docs/images/`、`installer\`）均以仓库根目录为基准。

**简体中文** · [English](../README.en.md) · [繁體中文](../README.zh-Hant.md) · [日本語](../README.ja.md) · [한국어](../README.ko.md) · [Русский](../README.ru.md)

> 下载：[GitHub Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · 贡献者：[`CONTRIBUTORS.md`](../CONTRIBUTORS.md) · 调用与参考的库：[`docs/REFERENCES.md`](REFERENCES.md) · 翻译来源：[LocalizationPlus](#翻译来源)

把 **游戏原生字幕** 的文本替换成简体中文，而不是在画面上另叠一层 HUD 字幕。

插件以 ASI 形式加载，挂钩游戏内部的字幕文本函数：命中译文库就替换返回值 / 第三个参数，未命中则原样返回游戏文本。因此原生字幕的字体、描边、时间轴、说话人格式全部保持不变。

0.4.0 起附带**音频字幕桥**：内置的便携 Python worker 读取同目录 `GtaSub.asi`（AudioProbe）写出的 `AudioProbe.state / .speech / .lookups`，把**电台主持人、音乐歌词、附近路人闲聊、警察调度**解析成字幕，再经游戏原生 `subtitle_add` 入队显示，同样使用游戏自带的字幕渲染。

0.4.1 起设置面板改由插件**自绘**（GDI+ 分层窗口）：不再调用宿主 `overlay_draw`，样式与布局统一；同时把 worker 日志写入 `GtaNativeSub\bridge_worker.log`，并在面板状态行显示桥接计数，另修复非空间化调度/电台语音（`partial=0`、距离 `-1`，只出现在 AudioProbe lookup 中）的字幕解析。0.4.1 曾把「游戏未调用 `subtitle_add`（因此字幕管理器未被捕获）」时的音频字幕画在独立的底部覆盖层条里，实机与游戏原生字幕重叠。

0.4.2 起音频字幕**只走游戏原生字幕**：真实游戏中游戏对白不走 `subtitle_add`，插件因此改为从游戏自身解析字幕管理器——profile 新增 `[subtitle]`（管理器 getter `0x022D3360` 与全局槽 `0x0AB83DC8`，正是 VISE 核心校验的 `SubtitleData` 地址）——每条字幕先取管理器，再经原始 `subtitle_add` 入队；没有可用管理器时直接丢弃并记日志，不再绘制独立的覆盖层字幕条。音频字幕由此与对白字幕共用同一套原生渲染与行队列，格式、位置一致且不会重叠。

0.4.3 起音频字幕补上**说话人标记**，与原生对白字幕一致（原生对白形如「雪莉: 芝麻菜，安静！」）：电台主持人台词前缀当前电台名（如 `Afrobank FM: …`，电台未知时用 `电台: …`），警察调度按角色前缀 `调度员` / `空中调度` / `警员`（未知时用 `警察`）；音乐歌词与路人闲聊不加上前缀。合成后的文本（`说话人: 文本`）直接送入原生 `subtitle_add`，因此显示风格与对白完全相同。

0.4.4 起音频字幕默认改由插件自绘成**原生对白风格**（粗体字、粗描边、柔和阴影、无背景条，说话人独立上色，颜色贴合原生对白），并可在 设置面板调整字号与配色、切换 `caption_render=overlay|native`（`native` 即回到 0.4.3 的原生 `subtitle_add` 入队方式）。默认 `overlay` 模式不需要解析字幕管理器。

0.4.5 起音频字幕设置**按翻译库分类组织**，与译文库的六个分区一一对应：**广播和播客**、**音乐和歌词**、**NPC对话**、**警用无线电**、**零英里：基地和军用无线电**、**警务报道补充**。每个分类可以单独开关显示（`show_<类别>`）并选择摆放位置（`pos_<类别>`：`bottom` 原生字幕位置 / `top` 顶部 / `left` 左侧 / `right` 右侧）；左右侧面使用贴着屏幕边缘的窄栏并自动换行（约占宽度 26%），不会盖住画面中央；不同位置的分类可同时显示，同一位置的分类排队显示。全局字号 `caption_scale` 与三色 `speaker_color / text_color / outline_color` 保留；0.4.4 的 `caption_x / caption_y` 由分类位置预设取代。

0.4.6 起在 0.4.5 的分类体系上继续细化：**四个位置的大致范围可调**（`top_y` 顶部纵向位置、`bottom_y` 底部纵向位置、`side_y` 侧面垂直位置、`side_width` 侧面栏最大宽度、`side_inset` 侧面距屏幕边缘的留白，均为窗口宽高的百分比，设置面板「位置范围」分区实时调整）；**每个分类拥有独立的显示开关、位置、字号与三色**（`show_<类别>`、`pos_<类别>`、`scale_<类别>`、`speaker_color_<类别>`、`text_color_<类别>`、`outline_color_<类别>`），在 设置面板的分类列表按 Enter 进入该分类的详情页逐项调整，不同分类互不影响；**设置面板语言随字幕库语言自适应**（`locale=zh-Hans` 显示简体中文，`en-US` 显示 English，另支持 zh-Hant / ja / ko / ru / es / pt / fr / de / it / pl，未知语言回退英文），也可用 `menu_language` 手动指定或保留 `auto` 跟随字幕库。0.4.4/0.4.5 的全局 `caption_scale` / `speaker_color` / `text_color` / `outline_color` 仍作为缺省回退读取，首次保存后迁移为各分类键并移除旧键。

0.4.7 起设置面板的默认快捷键改为 **F8**，并支持**自定义快捷键**：在「面板 → 菜单快捷键」行按 Enter 进入捕获（显示「按新键…」），再按任意可绑定按键即生效并写回 `menu_hotkey`（F1–F24、A–Z、0–9、小键盘、空格、Insert/Delete/Home/End/PageUp/PageDown 等；鼠标键、纯修饰键、方向键、Enter、Esc、Backspace、Tab 保留；Esc 取消捕获）。面板打开期间插件安装低层键盘钩子（`WH_KEYBOARD_LL`）**屏蔽会与面板冲突的按键**（见 0.4.9），修饰键与 Ctrl/Alt 组合（Alt+F4、Alt+Tab 等）以及游戏不在前台时照常放行，面板一关闭立即卸载钩子。显示语言与翻译语言分离：「显示语言」（`menu_language`）只决定面板文字（`auto` 跟随当前译文库，或手动 12 种），「翻译语言」行则在插件目录 `data\*.nsr` 的所有译文库之间循环选择，热切换当前生效的译文索引并把 `locale` / `database` 写回 `config.ini`，无需重启。

0.4.8 起修复 0.4.7 的输入与面板问题并重整面板：**只吞面板自己用到的按键**（方向键、Enter、Esc、Backspace、Tab、当前快捷键；重绑快捷键时吞全部按键），WASD、打字等其余按键照常传给游戏；低层钩子不再把 `lparam` 指针当成按键重复标志，Enter 打开分类样式页、Esc/快捷键/「关闭面板」退出都恢复正常；按键重复改由真实的按住状态驱动并记录松开事件，**长按方向键连续调整时松手即停**。面板重整为五个短页面（**通用 / 分类 / 位置 / 面板 / 更新**），用 Tab / Shift+Tab 切换，每页都能以 100% 比例完整显示而不再整体缩小；分类行一眼可见「位置 · 字号」，按 Enter 进入该分类的样式页即可调整**显示开关、位置、字号大小、说话人颜色、正文颜色、描边颜色**（这些设置全部保留，没有被移除）；Esc 在样式页返回分类列表，在主页面关闭面板，暂停菜单进入时会正确退回暂停菜单条目。

0.4.9 起在游戏内设置面板新增第 5 个页签 **更新**，可以**检查本 Mod 与翻译库的版本并选择是否更新**：
- 「立即检查更新」同时查询本仓库的 GitHub Releases（`renyoutianming/GTAVI-NativeSubtitles/releases/latest`）与译文上游 **LocalizationPlus** 的 Releases（`liusihang/GTAVI-LocalizationPlus-Translations/releases/latest`），分别与本地 `NOTICE.txt` 版本和 `data\*.nsr` 元数据内记录的 `source_commit` / `subtitle_revision` 对比，并在面板内显示「本地 → 远端」。
- 「更新本 Mod」「更新翻译库」只有在检测到新版本时才可进入 **是 / 否 确认页**（Esc 取消），不会自动下载或覆盖任何文件。
- 选择「是」后由随包 Python 运行时下载对应 release 资产并校验 **SHA256**；为不破坏正在运行的游戏，资产先暂存到 `GtaNativeSub\updates\downloads`，同时写入 `pending.json`、`apply_update.bat` 与后台等待进程，**等游戏退出后自动安装**（旧文件备份到 `updates\backup`，用户 `config.ini` 原样保留）。（历史说明：0.5.3 已从游戏内面板移除「更新」页，以下更新方式改由管理器与 `Update.bat` 提供。）
- 不会在启动游戏时自动联网；离线或 GitHub 不可达时只在「更新状态」行提示错误，已安装文件保持不变。

> 当前版本 **0.5.3**。附带一个已静态核验的构建 profile（`game_scarlett_master.exe`，PE 时间戳 `0x6AF783D4`）和一个按 `subtitle_add` 函数序言自动匹配的签名 profile（0.5.0 起），是否可用取决于你的游戏构建与所装加载器。
>
> 0.5.3 起：**移除 VISE `plugins\` 安装方式**，安装器 / 管理器只支持 `mods\`（ViceHook / OpenSix / 6Mods / LARP）、ScriptHook VI 与代理加载点；新增 **GtaNativeSub 字幕安装管理器**（`管理.bat` / `Manager.bat`，12 种界面语言）与 **5 种已发布字幕语言**（zh-Hans / zh-Hant / ru / ko / pt-BR，完成度见 [`LANGUAGES.md`](LANGUAGES.md)）。6Mods/OpenSix 缺 `.py` 时音频字幕桥改用 `worker_assets\worker_bundle.txt`。
>
> 0.5.3 的游戏内面板精简为 **四个页签**（通用 / 分类 / 位置 / 面板）：**移除「更新」页**（更新改由管理器或 `Update.bat` 完成）；音频字幕新增本地化的**来源标注**（`说话人: 内容`：电台名 / 歌词 / 路人 / 调度员 / 空中调度 / 警员），每个分类可在样式页单独开关「来源标注」；默认广播在顶部，歌词、NPC 对话与警用无线电在底部原生对白上方，六类默认显示、来源标注开启。

## 演示

| 自绘音频字幕（模拟画面，0.4.9 版演示） | 设置面板 · 通用页（0.4.9 版，旧五页签） |
| --- | --- |
| <img src="images/demo-overlay-captions.png" width="440" alt="自绘音频字幕示意：顶部电台、左右侧面警用无线电、底部原生对白字幕"> | <img src="images/panel-general.png" width="440" alt="设置面板通用页（简体中文，0.4.9）"> |
| **分类页**：六个分类的开关与「位置 · 字号」摘要 | **分类样式页**：显示开关、来源标注、位置、字号、说话人/正文/描边三色（0.5.3 新增来源标注行） |
| <img src="images/panel-categories.png" width="440" alt="设置面板分类页"> | <img src="images/panel-style.png" width="440" alt="分类样式页（英文界面）"> |

### 实机截图

| 游戏内对白字幕 + F8 设置面板（简体中文） |
| --- |
| <img src="images/ingame-panel-zh-Hans.jpg" width="640" alt="实机截图：GTA VI 画面中的中文对白字幕与 GtaNativeSub 设置面板"> |

> 实机截图与演示图来自 0.4.9 版（当时为五个页签，含已移除的更新页与更新确认页）；0.5.3 的面板为四个页签（通用 / 分类 / 位置 / 面板），并新增了分类样式页的「来源标注」开关，旧图中的更新页仅作历史演示，不再存在于当前界面。右上角徽章显示实际安装的版本（0.5.2 起徽章、`VISE_PLUGIN_ENTRY` 版本与 `NOTICE.txt` 同出于 `src/version.h`）。上面几张演示图由插件自身的渲染代码（`src/overlay.cpp`）在离线预览程序中生成，使用模拟的游戏画面与示例译文，**不是实机游戏截图**；界面分别展示简体中文与英文（`menu_language` 支持 12 种语言）。

## 翻译来源

**译文不是本项目原创**，来自开源社区项目 **LocalizationPlus**：

| 项目 | 地址 | 用途 |
| --- | --- | --- |
| Veyra-LocalizationPlus | <https://github.com/liusihang/Veyra-LocalizationPlus> | 译文主仓库（Veyra 译文工程） |
| GTAVI-LocalizationPlus-Translations | <https://github.com/liusihang/GTAVI-LocalizationPlus-Translations> | 译文、术语与校对数据 |

- **来源版本**：上游 **v1.5.0** 发布（提交 `6388ba88d137e9e74c540c3f509a315f77d9c8ef`，2026-12-29）。已发布 5 种语言包：简体中文、繁體中文、Русский、한국어、Português (Brasil)；各语言完成度与缺失项见 [`LANGUAGES.md`](LANGUAGES.md)。
- **本项目的加工**：`tools/build_translation_map.py` 把上游 `pack.<locale>.zip` 构建为只读索引 `data/<locale>.nsr`（简体中文当前收录 1,266,671 条记录）；`tools/build_full_pack.py` 构建所选语言的音频字幕 cue 包；`tools/install_language.py` 负责下载/校验/构建/激活。译文内容本身由 LocalizationPlus 贡献者翻译与校对，本项目未改写译文。
- **许可与署名**：译文数据按 **CC BY-SA 4.0** 授权（见 [`LICENSE-TRANSLATIONS.md`](../LICENSE-TRANSLATIONS.md)），转载或改编必须保留署名（**LocalizationPlus translation contributors**）并以相同许可发布；贡献者仅对其享有权利的原创部分授予许可。
- **不在许可范围**：游戏对白、歌词、名称等第三方原始内容（含索引中对应的原文）权利归 Rockstar Games / Take-Two Interactive 等原权利人所有，不在本项目 GPL / CC 许可之内。
- **其他语言**：安装包内置简体中文（`zh-Hans.nsr` + 音频包）；繁體中文/俄语/韩语/巴西葡语可在管理器的「字幕语言」页由官方包构建安装，或从本地 `pack.<locale>.zip` 导入。上游开放但未发布的 `es`、`es-419`、`ja`、`fr`、`de`、`ar`、`fa` 目前没有可用语言包；面板「翻译语言」只列出 `data\*.nsr` 中实际存在的文件。

---

## 检查更新

**0.5.3 起游戏内面板不再提供「更新」页**，游戏内只保留字幕与字幕样式设置；更新与语言包下载都在管理器或包内更新脚本中完成：

- **管理器（推荐）**：打开 `Manager.bat` / `管理.bat`。在「Mod 管理」页点击「更新 Mod」「修复 Mod」或「卸载 Mod」——管理器会调用随包安装器，保留 `config.ini` 与已安装的其它字幕语言，完成后刷新状态并显示日志；在「字幕语言」页安装/更新/切换语言包（下载官方 `pack.<locale>.zip` 并校验 SHA-256，或导入本地包）。
- **包内 `Update.bat` / `更新.bat`**（安装后还有 `<loader>\GtaNativeSub\update.bat`）：查询 GitHub Releases 最新版本，下载发布包（约 240 MB）并校验 GitHub 公布的 SHA-256，校验通过后启动新包向导（校验备份、保留 `config.ini` 与语言资产）；游戏运行中只下载，关闭游戏后再安装。详见下文「在线更新」。
- **代理**：管理器会读取 `config.ini` 的 `[update] proxy=`（例如 `http://127.0.0.1:7890`）用于更新与语言包下载；`Update.bat` 使用 `-Proxy`、`HTTPS_PROXY` / `HTTP_PROXY` 环境变量或 Windows 系统代理。游戏内面板不再联网检查更新。
- **译文归属**：翻译内容仍来自 [LocalizationPlus](#翻译来源)（CC BY-SA 4.0，署名 LocalizationPlus translation contributors），本功能只负责检查与获取上游发布包，不改写译文。
- **历史说明**：0.4.9–0.5.2 的面板曾有「更新」页（手动确认后下载、退出游戏后由随包 Python 应用；旧日志在 `updates\checker.log` / `updates\applied.log`）；0.5.3 已移除该页与相关界面。

## 目录

- [演示](#演示)
- [翻译来源](#翻译来源)
- [检查更新](#检查更新)
- [特性](#特性)
- [环境要求](#环境要求)
- [安装](#安装)
- [卸载](#卸载)
- [重装 / 升级](#重装--升级)
- [游戏内设置菜单](#游戏内设置菜单)
- [配置文件](#配置文件)
- [日志与排障](#日志与排障)
- [从源码构建](#从源码构建)
- [目录结构](#目录结构)
- [兼容性与 profile](#兼容性与-profile)
- [测试](#测试)
- [译文库](#译文库)
- [已知限制](#已知限制)
- [安全提示与免责声明](#安全提示与免责声明)
- [许可与致谢](#许可与致谢)

---

## 特性

- **原生字幕替换**：修改字幕文本本身，不是外挂 HUD；字体、描边、显示时长、说话人姓名都沿用游戏原生表现。
- **音频字幕桥**：电台主持人、音乐歌词、附近路人、警察调度都会被识别并显示为原生对白风格字幕，并自动带上说话人前缀（电台名 / 调度员 / 空中调度 / 警员）；按翻译库分类（广播和播客 / 音乐和歌词 / NPC对话 / 警用无线电 / 零英里：基地和军用无线电 / 警务报道补充）分别设置**显示开关、位置（底部原生 / 顶部 / 左侧 / 右侧侧面窄栏）、字号与说话人/正文/描边配色**，并可在 F8 面板调整四个位置的大致范围（顶部/底部纵向位置、侧面垂直位置、侧面宽度与边距）；面板语言自动跟随字幕库语言（支持 zh-Hans / zh-Hant / en / ja / ko / ru / es / pt / fr / de / it / pl，可手动指定），也可在面板「翻译语言」行直接切换 `data\*.nsr` 里的其他译文库并热生效；也可切回原生字幕队列（`caption_render=native`）；由附带的 `GtaSub.asi` 探针 + 便携 Python worker 识别，`bridge=0` 可整体关闭。音频字幕的语言跟随管理器激活的 `worker_assets\gtasub_subs.pack.sqlite`；6Mods 布局下 worker 从 `worker_assets\worker_bundle.txt` 启动。
- **字幕安装管理器**：`管理.bat` / `Manager.bat` 打开 WinForms 管理器（12 种界面语言），支持 Mod 安装 / 更新 / 修复 / 卸载、5 种字幕语言的下载/本地导入/切换、代理与日志查看；`installer\languages.json` 保存语言元数据与完成度。
- **安全回退**：构建不匹配、首字节校验失败、文本解析失败、未命中译文，任一步不通过都保留原文，并在日志里写明原因。
- **译文索引**：`NSR` 索引支持精确匹配、规范化匹配（标点/空白/大小写差异）、说话人变体匹配和可选模糊匹配。
- **运行期可调**：游戏内按 F8（默认，可在面板「菜单快捷键」行自定义）打开设置面板，或从暂停菜单条目进入；开关与调参立即生效并写回 `config.ini`，无需重启。面板打开时按键由钩子拦截不会传给游戏（见「游戏内设置菜单」）。
- **可安装可卸载**：安装前校验加载器、游戏构建、发布包完整性，复制后逐个校验 SHA-256；更新与卸载先做校验备份再送入回收站。`uninstall.ps1` / `reinstall.ps1` 默认只**预演**，必须加 `-Execute` 才真正改动文件；管理器与 `安装.bat` 向导都在确认后才写入。
- **构建即测试**：`build.ps1 -Test` 编译插件并跑单元测试与九组端到端集成测试（含 `--bridge-bundle` 的 6Mods 布局）。

## 环境要求

| 项目 | 要求 |
| --- | --- |
| 系统 | Windows 10/11 x64 |
| 加载器 | `mods\` 加载点：ViceHook 3.x / OpenSix / 6Mods / LARP（`mods\ViceHook.dll` 或 `xinput1_4.dll` 代理）；ScriptHook VI（`mods\GtaNativeSub\`）；或任意代理 DLL ASI 加载器（0.5.0 起无宿主自举）。**VISE `plugins\` 安装方式已移除**；VISE ABI 仅用于兼容 ViceHook 提供的 VISE 宿主。管理器/安装器按当前实际生效的加载器自动识别，也可用 `-LoaderDirectory mods` 指定 |
| 游戏 | `<游戏目录>\game\game_scarlett_master.exe`，且 PE 时间戳与 `profiles` 中的 profile 一致 |
| 宿主能力 | 字幕 hook 必需；`keyboard`（面板快捷键与面板按键）与 `pause_menu`（暂停菜单入口）用于设置菜单，缺失只影响界面，不影响替换。设置面板和音频字幕（默认 `caption_render=overlay`）均由插件自绘的分层窗口渲染，不依赖宿主 `overlay_draw` |
| 字体 | 游戏需具备目标语言字形（中文需要中文字形；俄语/韩语/葡萄牙语同理），否则译文显示为方块 |

安装位置在活动加载器目录（0.5.3 起为 **`<runner>\mods\`**，因为 `*.asi` 由该目录加载）：

```text
<loader>\GtaNativeSub.asi
<loader>\GtaSub.asi                 音频探针（写 AudioProbe.state/.speech/.lookups）
<loader>\GtaNativeSub\
    config.ini  data\zh-Hans.nsr  profiles\*.ini  install.json
    runtime\       便携 Python 3.12 运行时
    tools\           native_subtitles_worker.py、update_checker.py、install_language.py、build_translation_map.py、build_full_pack.py 等
    gamesub\       探针解析模块（probe_speech / probe_music / probe_catalog / probe_state）
    worker_assets\ 字幕包（gtasub_subs.pack.sqlite）、catalog.vsc、probe_map.sqlite、radio_stations.json、worker_bundle.txt、packs\（按语言缓存的音频包）
    installer\      setup/engine/discover/ui/update/manager.ps1、languages.json、manager-i18n\、i18n\
```

插件按 ASI 所在目录定位自己的配置、译文库、profile 与 `AudioProbe.*`，所以这段相对结构不能改；`GtaSub.asi` 必须和 `GtaNativeSub.asi` 放在同一层。`worker_assets\worker_bundle.txt` 是与 `tools\` + `gamesub\` 等价的 Python zipapp worker：安装器布局优先用 `.py` 文件，6Mods 等只复制数据文件的安装布局会自动改用 bundle（`caption bridge: worker layout=bundle`）。

## 安装

发布包解压后的结构：

```text
GtaNativeSub-0.5.3-scarlett-6AF783D4/
  Manager.bat  管理.bat                             字幕安装管理器（推荐；转交 installer\manager.ps1）
  Install.bat  Uninstall.bat  安装.bat  卸载.bat     控制台向导，转交给 installer\setup.ps1
  Update.bat  更新.bat                               在线更新，转交给 installer\update.ps1
  GtaNativeSub.asi
  GtaSub.asi            音频探针（AudioProbe，原样分发）
  GtaNativeSub\
    config.ini  NOTICE.txt  LICENSE  LICENSE-TRANSLATIONS.md
    data\zh-Hans.nsr
    profiles\*.ini
    runtime\            便携 Python 3.12 运行时
    tools\native_subtitles_worker.py  update_checker.py  install_language.py  build_translation_map.py  build_full_pack.py
    gamesub\probe_*.py
    worker_assets\      gtasub_subs.pack.sqlite / catalog.vsc / probe_map.sqlite / radio_stations.json / worker_bundle.txt
  installer\
    manager.ps1  manager-i18n\*.json  languages.json   字幕安装管理器与语言元数据
    setup.ps1  engine.ps1  discover.ps1  ui.ps1     控制台安装向导（安装 / 更新 / 修复 / 移动 / 卸载）
    install.ps1  uninstall.ps1  reinstall.ps1      命令行入口
    i18n\*.json                                     12 种界面语言
    Install.bat  Uninstall.bat  Update.bat  update-in-folder.bat  安装.bat  卸载.bat  重装.bat  更新.bat
    UPDATER-README.*.txt                            独立更新包里的说明文字
  source\            完整源码副本（src / gamesub / tools / tests / third_party / build.ps1 / installer）
  SHA256SUMS.txt
```

### 字幕安装管理器（推荐）

双击包目录里的 `管理.bat` 或 `Manager.bat`，打开 **GtaNativeSub 字幕管理器**（界面语言默认跟随 Windows，可在右上角切换 12 种语言）：

1. **Mod 管理**：自动检测游戏、runner 和 `mods\GtaNativeSub`，显示当前 Mod 版本、加载器与字幕语言；「安装 Mod」/「更新 Mod」/「修复 Mod」/「卸载 Mod」会调用同一套安装器并在下方日志框显示输出。所有操作都先确认、先备份。
2. **字幕语言**：读取 `installer\languages.json`，列出 5 种已发布语言及完成度（zh-Hans 100%、zh-Hant 100%、ru 99.96%、ko 97.14%、pt-BR 97.14%）；「安装 / 更新语言」下载上游 `pack.<locale>.zip` 并构建 NSR + 音频包，「从本地语言包安装…」可离线导入，「设为当前语言」在已安装语言间切换。详细数据见 [`LANGUAGES.md`](LANGUAGES.md)。
3. **设置与关于**：界面语言、下载代理提示、版本与上游信息。`config.ini` 的 `[update] proxy=` 会用于下载语言包。

管理器在发布包根目录（`<pkg>\installer\manager.ps1`）和已安装目录（`<mods>\GtaNativeSub\installer\manager.ps1`）都能运行；每安装一种新语言约需额外 280 MB（NSR）与 235 MB（音频包），构建时临时占用更多磁盘。

![GtaNativeSub 字幕管理器（0.5.3，简体中文，已安装布局）](images/manager-zh-Hans.png)

> 截图：0.5.3 管理器在已安装环境中的「Mod 管理」页（实测显示 Mod 0.5.3、当前字幕语言 zh-Hans、游戏与启动器路径）；「字幕语言」页显示 5 种语言的完成度与安装/切换操作。

### 控制台安装向导

双击包目录里的 `安装.bat`（或 `Install.bat`）。向导按 Windows 显示语言选择界面语言（简体 / 繁体中文、英语、日语、韩语、俄语、西班牙语、葡萄牙语、法语、德语、意大利语、波兰语；启动时输入 `L` 可改），然后：

1. **扫描**：游戏目录（命令行参数 → 环境变量 → 运行中进程 → Windows 最近运行记录 → 启动器配置文件如 VODKA 的 `launcher-config.json` → 快捷方式 → Steam / Epic / Rockstar 库 → 常见目录名 → 限时全盘搜索）、可用的加载点（ViceHook / OpenSix / 6Mods / LARP 的 `mods\`、ScriptHook VI `mods\GtaNativeSub\`、代理 DLL）和已安装的 GtaNativeSub（0.4.x ～ 0.5.x 的安装记录、注册表记录、全盘 `GtaNativeSub.asi`）。
2. **判断活动加载器**：如果存在 `mods\ViceHook.dll`，或 runner 根目录的代理 DLL 版本信息是 OpenSix / ViceHook，`mods\` 标为 `active loader` 并优先。**`plugins\` 不再作为安装目标**；残留的 `vise_core.dll` / `plugins\` 不会让安装器把文件装到不会被加载的目录。若只有旧 VISE `plugins\` 而没有任何受支持的加载点，向导会报告“未找到支持的加载器”。已存在的旧安装不会压过实际生效的加载器；显式 `-LoaderDirectory` 始终优先。
3. **显示结果**：游戏、启动器与加载器候选（按活动加载器与证据打分排序，已安装的位置会标注版本）。
4. **选择**：只有一个候选时直接使用；多个候选时列出编号让你选，也可以浏览文件夹或手动输入路径。
5. **操作前检查**：发布包完整性、加载器、游戏版本（PE 时间戳 `0x6AF783D4` 或函数序言）、磁盘空间、目录写权限、游戏与启动器已关闭、PowerShell 版本。
6. **操作摘要**：要做什么、写到哪个目录、备份放在哪里，确认 `Y` 后才执行。
7. **执行**：逐文件复制并校验 SHA-256（库文件 → `GtaSub.asi` → `GtaNativeSub.asi` 最后写入，失败自动回滚），写入 `install.json`（schema 2：每个文件的路径 / SHA-256 / 大小）和注册表 `HKCU\Software\GtaNativeSub\Installs`，并把卸载程序复制到 `<loader>\GtaNativeSub\uninstall.bat`。

命令行同样可用（`install.ps1`、`uninstall.ps1`、`reinstall.ps1` 是 `setup.ps1` 的薄封装，参数原样转交）：

```powershell
# 先看预演：会校验加载器、游戏构建、发布包完整性，并列出将写入的路径
.\installer\install.ps1 -RunnerPath "<Vodka 目录>" -GamePath "<游戏目录>" -DryRun

# 确认无误后正式安装（自动选择活动加载器：ViceHook / OpenSix / 6Mods → mods；VISE plugins 已移除）
.\installer\install.ps1 -RunnerPath "<Vodka 目录>" -GamePath "<游戏目录>"

# 显式指定 ViceHook / LARP 原生 mods 目录（自动检测不正确时使用）
.\installer\install.ps1 -RunnerPath "<Vodka 目录>" -GamePath "<游戏目录>" -LoaderDirectory mods

# 无人值守：接受自动检测到的默认选择
.\installer\install.ps1 -Yes
```

无人值守模式（`-Yes`、输入被重定向或 `-NonInteractive`）下，所有询问都取默认值；遇到必须由人决定的情况（多个候选、未校验的游戏版本、非本 Mod 的文件）会直接停止并说明原因，不会猜测。常用开关：

| 参数 | 作用 |
| --- | --- |
| `-Action Auto\|Install\|Update\|Repair\|Uninstall` | 要做的操作；`Auto` 按已安装状态决定（未安装→安装，已安装→更新 / 修复菜单） |
| `-RunnerPath` / `-GamePath` / `-LoaderDirectory` | 显式指定启动器目录、游戏目录、加载器目录 |
| `-SearchRoot "<目录>"` | 只扫描该目录（跳过注册表 / 进程 / 快捷方式等机器级线索） |
| `-Language en\|zh-Hans\|zh-Hant\|ja\|ko\|ru\|es\|pt-BR\|fr\|de\|it\|pl` | 界面语言 |
| `-DryRun` / `-Yes` / `-NoPause` | 只预演 / 接受默认选择 / 结束时不等待回车 |
| `-AllowUnknownLoader` / `-AllowUnknownGame` / `-AllowDowngrade` | 允许未知加载器目录 / 未校验的游戏版本 / 降级安装 |
| `-BackupDirectory` / `-KeepBackups <n>` | 备份位置 / 固定保留的备份数量（默认不自动清理，交互模式下超过 3 份会询问） |
| `-IncludeLogs` / `-IncludeLegacyGtaSub` | 卸载时一并处理日志 / 非本 Mod 写入的旧 `GtaSub\` |
| `-All` | 卸载时移除找到的全部副本 |

日志写到 `%LOCALAPPDATA%\GtaNativeSub\logs\setup-<时间>.log`。成功时输出哨兵 `INSTALL_OK|<asi 路径>`、`REINSTALL_OK|<备份目录>`、`UNINSTALL_OK|<备份目录>`，失败时退出码为 1。

### 6Mods / OpenSix 安装

6Mods（OpenSix 生态）把 Mod 装到 `<runner>\mods\`，由 `mods\ViceHook.dll`（或 OpenSix 代理）加载同目录 `.asi`。它按 `skip_script` / `skip_source` / `skip_archive` 跳过全部 `.py`、`installer\` 和普通压缩包，所以只复制数据文件；发布包因此带 `worker_assets\worker_bundle.txt`（Python zipapp）。插件在 `.py` 布局不完整时自动用 bundle 启动音频字幕 worker，无需手动补 `tools\` / `gamesub\`。

如果之前用旧安装器装进了 `plugins\`（但当前实际加载的是 `mods\`），F8 会完全没反应而日志也不会出现。重新运行管理器/安装器，它会更新 `mods\`；旧副本可用 `.\installer\uninstall.ps1 -RunnerPath "<runner>" -LoaderDirectory plugins -Execute` 清理。6Mods 安装不含 `installer\`、`uninstall.bat`、`tools\update_checker.py`、`tools\install_language.py`，游戏内「更新」页与管理器语言安装在这种布局下不完整；需要这些功能时用发布包管理器/安装器安装到 `mods\`，或让 6Mods 管理更新。安装器不会自动删除另一加载点的旧副本，必要时用 `-All` 或显式 `-LoaderDirectory` 清理。

## 卸载

```powershell
# 预演：列出将被移除的路径（只涉及 GtaNativeSub 自己的文件）
.\installer\uninstall.ps1 -RunnerPath "<Vodka 目录>"

# 执行：校验备份 → 送入回收站
.\installer\uninstall.ps1 -RunnerPath "<Vodka 目录>" -Execute

# 装在 mods 目录 / 一次卸载所有副本
.\installer\uninstall.ps1 -RunnerPath "<Vodka 目录>" -LoaderDirectory mods -Execute
.\installer\uninstall.ps1 -All -Execute
```

安装后 Mod 目录里自带卸载程序，删除安装包后仍可使用：双击 `<loader>\GtaNativeSub\uninstall.bat`，或 `powershell -ExecutionPolicy Bypass -File "<loader>\GtaNativeSub\uninstall.ps1" -Execute`。

可选参数：

| 参数 | 作用 |
| --- | --- |
| `-Execute` | 真正执行；不加只预演 |
| `-LoaderDirectory` | 显式指定加载器目录；不传时操作当前活动加载器（`mods\`）；旧 VISE 副本可用 `-LoaderDirectory plugins` 显式清理 |
| `-BackupDirectory` | 指定备份目录，默认 `<loader>\.disabled\GtaNativeSub-<版本>-uninstall-backup-<时间戳>` |
| `-KeepBackups <n>` | 保留最近 n 份备份，其余送入回收站 |
| `-IncludeLogs` | 一并处理 `<loader>\GtaNativeSub.log` |
| `-IncludeLegacyGtaSub` | 一并移除非本 Mod 写入的旧 `GtaSub\`（否则交互时询问、无人值守时保留） |

移除范围：`GtaNativeSub.asi`、`GtaNativeSub\`、`GtaSub.asi`、安装记录 `install.json` 中列出的文件，以及探针写出的 `AudioProbe.aim / .log / .lookups / .speech / .state`；有安装记录时旧版附带的 `runner\GtaSub\` 也视为本 Mod 所有。

流程：先做逐文件 SHA-256 校验的备份（备份内附 `nsr-backup.json` 记录原路径），备份成功后才把原目标删除到**回收站**（不是永久删除），最后清除注册表记录并输出 `UNINSTALL_OK|<备份目录>`。游戏/启动器运行中会拒绝执行。

## 更新 / 修复 / 移动

```powershell
# 预演
.\installer\reinstall.ps1 -RunnerPath "<Vodka 目录>" -GamePath "<游戏目录>"

# 执行：校验备份旧安装 → 清理 → 安装新包（mods 加载器加 -LoaderDirectory mods）
.\installer\reinstall.ps1 -RunnerPath "<Vodka 目录>" -GamePath "<游戏目录>" -Execute

# 同版本重装（修复被改动或缺失的文件）
.\installer\setup.ps1 -Action Repair -Yes
```

`reinstall.ps1` 是 `setup.ps1 -Action Update` 的封装：先确认新包载荷完整（含音频桥运行时与 `GtaSub.asi`，缺文件就拒绝动旧安装），再把旧版本文件逐个校验备份到 `<loader>\.disabled\GtaNativeSub-<旧版本>-to-<新版本>-backup-<时间戳>`，移入回收站，安装新包，然后**合并 `config.ini`**：保留你改过的每一行，新版本新增的键 / 节按默认值追加；若新包安装失败，自动从备份恢复旧版本。旧版本是 0.4.x 的安装记录（文件名列表）或没有记录也同样处理。**多语言资产会保留**：非 `zh-Hans` 的 `data\*.nsr`、`worker_assets\packs\`、`worker_assets\cache\` 从备份恢复；当前语言不是 `zh-Hans` 时恢复旧的 active 音频包并同步 `packs\gtasub_subs.<locale>.pack.sqlite`，同时把 `packs\gtasub_subs.zh-Hans.pack.sqlite` 刷新为新包内置版本。成功输出 `REINSTALL_OK|<备份目录>`。

「移动到其他目录」在向导菜单里选择即可：先在新位置安装并校验，再卸载旧位置（旧位置的备份保留）。

### 在线更新（`Update.bat`）

`Update.bat` / `更新.bat`（安装后为 `<loader>\GtaNativeSub\update.bat`）不需要先手动下载新包：

1. 请求 `https://api.github.com/repos/renyoutianming/GTAVI-NativeSubtitles/releases/latest`，读取最新版本号、发布日期、资产名、大小和 GitHub 公布的 SHA-256 `digest`；
2. 列出本机已安装的 GtaNativeSub（安装记录、注册表记录、常见启动器目录与限时磁盘搜索；解压后的安装包目录不算安装）及其版本；
3. 已是最新则直接结束；否则下载 `GtaNativeSub-<版本>-scarlett-6AF783D4.zip` 到 `%LOCALAPPDATA%\GtaNativeSub\updates\`，显示进度，校验大小与 SHA-256（不符则删除并报错）；
4. 解压到 `updates\package-<版本>\`，启动其中的 `installer\setup.ps1 -Action Update`（未安装时为 `-Action Install`），由向导完成校验备份、保留 `config.ini` 的更新；游戏运行中只下载，提示关闭游戏后用 `-Apply` 安装。

| 参数 | 作用 |
| --- | --- |
| `-Proxy http://127.0.0.1:7890` | 通过 HTTP 代理访问 GitHub（仅支持 `http://` / `https://` 前缀） |
| `-Check` | 只显示最新版本与是否有更新，不下载 |
| `-DownloadOnly` | 只下载并校验 |
| `-Apply` | 安装此前下载的包；此时 GitHub 不可达也可用本地已有的最新包 |
| `-All` | 更新本机所有副本（默认只更新找到的那一份，多份时由安装向导选择） |
| `-RunnerPath` / `-LoaderDirectory` / `-Language` / `-Yes` / `-NoPause` | 转交给安装向导 |

未指定 `-Proxy` 时依次使用环境变量 `HTTPS_PROXY` / `https_proxy` / `HTTP_PROXY` / `http_proxy` / `ALL_PROXY` / `all_proxy`，都没有则使用 Windows 系统代理。只下载 URL 主机为 `github.com`、`objects.githubusercontent.com`、`release-assets.githubusercontent.com` 的资产。日志在 `%LOCALAPPDATA%\GtaNativeSub\logs\setup-*.log`。

Releases 页面另附 `GtaNativeSub-Updater-<版本>.zip`（约 100 KB）：只含 `Update.bat`、`update.ps1`、探测库和 12 种语言文案，方便无法直连 GitHub 的用户先拿到更新脚本。

## 游戏内设置菜单

两个入口：

- 游戏中按 **F8**（默认，可在面板中自定义）开关面板；
- 暂停菜单中选择 **GtaNativeSub 字幕设置**（宿主提供 `pause_menu` 能力时出现）。

| 按键 | 作用 |
| --- | --- |
| Tab / Shift+Tab | 在四个页面间切换：通用 → 分类 → 位置 → 面板（每页记住上次光标位置） |
| ↑ / ↓ | 在当前页面选择条目（循环） |
| ← / → | 调整数值、切换开关；在分类行上循环切换位置（底部原生 / 顶部 / 左侧 / 右侧）；在分类样式页调整来源标注、位置、字号与三种颜色。按住不放会连续调整，**松手立即停止** |
| Enter | 确认 / 执行；在分类行上打开该分类的样式页（显示开关 / 来源标注 / 位置 / 字号 / 三色）；样式页的「返回分类列表」回到分类页；在快捷键行开始捕获；维护项直接执行 |
| Esc、Backspace | 在分类样式页：返回分类列表；在快捷键捕获中：取消捕获（面板保持打开）；在任意主页面：关闭面板并释放按键 |
| 当前快捷键（默认 F8） | 开关面板；面板关闭时按下立即打开（旧默认键 F9 不再响应） |

| 页面 | 条目 | 对应配置 | 说明 |
| --- | --- | --- | --- |
| 通用 | 启用字幕替换 | `enabled` | 关闭后 hook 保持安装但直通，不再替换 |
| 通用 | 模糊匹配 | `fuzzy` | 关闭后只做精确/规范化/说话人变体匹配 |
| 通用 | 模糊阈值 | `fuzzy_threshold` | 0.80–1.00，步进 0.01 |
| 通用 | 模糊容差 | `fuzzy_margin` | 0.00–0.25，步进 0.01；与次优候选的最小差距 |
| 通用 | 允许任意调用方 | `allow_any_caller` | 仅诊断用；`text_lookup` 型 profile 未枚举调用方时才需要 |
| 通用 | 匹配日志 | `log_matches` | 记录每次命中/未命中，会写出字幕原文 |
| 通用 | 字幕显示方式 | `caption_render` | `自定义叠加 Overlay`（默认，插件自绘原生风格字幕，按分类位置显示）或 `原生队列 Native`（走游戏 `subtitle_add`，分类位置不生效） |
| 分类 | 广播和播客 / 音乐和歌词 / NPC对话 / 警用无线电 / 零英里：基地和军用无线电 / 警务报道补充（6 行） | `show_<类别>` / `label_<类别>` / `pos_<类别>` / `scale_<类别>` / `*_color_<类别>` | 每行显示分类开关与「位置 · 字号」摘要；←→ 循环切换该分类的位置，Enter 进入该分类的样式页：显示该分类（开关）、来源标注（开关，默认开）、显示位置、字号大小（60–180%，步进 5）、说话人颜色、正文颜色、描边颜色（左右键循环预设色板）、返回分类列表。颜色行在数值左侧带色块预览；不同分类互不影响 |
| 位置 | 顶部位置 | `top_y` | 顶部字幕上边缘距窗口顶部的百分比，0–40，默认 7 |
| 位置 | 底部位置 | `bottom_y` | 底部（原生位置）字幕下边缘距窗口顶部的百分比，55–98，默认 88 |
| 位置 | 侧面垂直位置 | `side_y` | 左侧/右侧字幕的垂直中心百分比，10–90，默认 52 |
| 位置 | 侧面最大宽度 | `side_width` | 左侧/右侧窄栏的最大宽度（窗口宽度百分比），12–50，默认 26 |
| 位置 | 侧面边距 | `side_inset` | 左侧/右侧窄栏距屏幕边缘的留白（窗口宽度百分比），0–20，默认 3 |
| 面板 | 显示语言 | `menu_language` | `自动`（跟随当前译文库 `locale`）或手动指定：简体中文 / 繁體中文 / English / 日本語 / 한국어 / Русский / Español / Português / Français / Deutsch / Italiano / Polski；只影响面板文字，不改变译文 |
| 面板 | 翻译语言 | `locale` / `database` | 循环选择插件目录 `data\*.nsr` 中发现的所有译文库（显示为「语言名 (locale)」，如 `简体中文 (zh-Hans)`、`English (en-US)`）；按 ←→ 立即切换生效的译文索引并把 `locale` / `database` 写回 `config.ini`，切换失败自动回滚旧库 |
| 面板 | 菜单快捷键 | `menu_hotkey` | 显示当前开关面板的按键（默认 `F8`）；按 Enter 进入捕获（行内显示「按新键…」），再按可绑定按键即完成绑定；Esc 取消捕获，方向键 / Enter / Esc / Backspace / Tab / 纯修饰键 / 鼠标键等保留键被忽略 |
| 面板 | 重新加载词库 | — | 重新读取当前 `database` 指向的译文库，换词库文件后不必重启 |
| 面板 | 恢复默认设置 | — | 恢复默认值（保留当前译文库 `locale` / `database`）并写回配置 |
| 面板 | 关闭菜单 | — | 等同 Esc，关闭面板并释放按键 |
面板由插件自绘（深色圆角卡片，`GtaNativeSub\overlay.cpp`，GDI+ 分层窗口），标题右侧显示版本徽章；顶部依次为加载器/构建标识、hook 状态与词库记录数、音频桥状态行（worker PID、当前模式与叠加/原生/隐藏/失败计数）、四个页面标签（当前页高亮，右侧有 `Tab` 提示）与底部按键提示；配置或 profile 出错时直接显示原因。面板拆成四个短页面后每一页都能以 100% 比例完整显示，不再因条目过多被整体缩小。**更新不在游戏内面板中**：0.5.3 已移除更新页，更新请用管理器或 `Update.bat`。面板文字语言由 `menu_language` 决定：默认 `auto` 时跟随当前生效译文库的 `locale`（例如 `zh-Hans` 显示简体中文、`zh-Hant` 繁体中文、`en-US` English、`ja-JP` 日本語），支持 12 种语言（zh-Hans / zh-Hant / en / ja / ko / ru / es / pt / fr / de / it / pl），未知 `locale` 回退英文。「显示语言」只改变面板文字；「翻译语言」切换的是译文库本身（`locale` / `database`），两者互不影响：`menu_language=auto` 时切换译文库，面板语言会随之变成新库的语言，若已手动固定显示语言则保持不变。

面板快捷键默认 **F8**，在「面板 → 菜单快捷键」按 Enter 后按新键即可更改（Esc 取消，方向键 / Enter / Esc / Backspace / Tab / 纯修饰键 / 鼠标键等保留），新键立即生效并写回 `menu_hotkey`，旧键随即失效。面板打开期间插件安装低层键盘钩子（`WH_KEYBOARD_LL`）把发往游戏窗口的按键先交给面板：**只吞面板自己会响应的键**——方向键、Enter、Esc、Backspace、Tab、当前快捷键，以及重绑快捷键捕获期间的任意按键（避免候选键和保留键漏进游戏）；WASD、字母、空格等其余按键照常传给游戏。修饰键与 Ctrl/Alt 组合（Alt+F4、Alt+Tab、Ctrl+… 快捷键）以及游戏窗口不在前台时照常放行；只有按下被吞掉的键，其松开事件才会一并吞掉；面板关闭（或插件卸载）时立即卸载钩子。按键重复由真实的按住状态计算（而不是消息位），松手即清空按住状态，因此长按方向键调整时不会在松手后继续。若钩子安装失败（例如被安全软件拦截），按键会照常传给游戏，面板功能不受影响但可能仍会与游戏冲突，此时建议改为从暂停菜单进入。

改动**立即生效**（下一次字幕调用即用新值），写回 `config.ini` 时按行替换，保留注释与未知键。

音频字幕的显示方式：默认 `caption_render=overlay`，每条字幕带独立的来源标注（说话人）与正文，由插件自绘为原生对白风格的非背景条字幕——每个分类各用自己的 `speaker_color_<类别>`、`text_color_<类别>`、`outline_color_<类别>` 与 `scale_<类别>`。**来源标注**默认开启（`label_<类别>=1`）：广播主持人显示电台名（未知时本地化的「电台」），歌词显示「歌词」，路人闲聊显示「路人」，警用无线电按角色显示「调度员」「空中调度」或「警员」（未知时「警察」）；标签按当前字幕语言（`locale`）本地化，格式与原生对白一致（`说话人: 内容`）。在分类样式页可按分类关闭「来源标注」（`label_<类别>=0`），此时该分类只显示正文；`show_<类别>=0` 仍会隐藏整个分类。位置按**分类**决定（`pos_<类别>`）：`bottom` 对应原生字幕位置（底部居中，位于对白字幕上方，底边在 `bottom_y`% 高度），`top` 为顶部居中（上边缘在 `top_y`% 高度），`left` / `right` 为贴近左右屏幕边缘的窄栏（垂直中心在 `side_y`% 高度，距边缘 `side_inset`% 宽度，最大宽度 `side_width`% 窗口宽度并自动换行，不盖住画面中央）；不同位置的分类可同时显示，同一位置的分类排队显示。分类显示开关 `show_<类别>` 关闭后，该分类字幕在自绘与原生两种模式下都不会出现（日志记 `category <名称> disabled`）。F8 面板里调整任意一项会立即重绘正在显示的字幕并写回配置；把某个分类改了位置后，正在显示的字幕也会立刻迁到新位置。切换为 `caption_render=native` 时回到 0.4.3 的方式：由 profile `[subtitle]` 的 getter/槽位（或真实 `subtitle_add` 调用捕获到的管理器）解析游戏字幕管理器，再调用原始 `subtitle_add` 入队，文本合成 `说话人: 文本`（如 `调度员: 嫌犯体型魁梧，为亚裔女性。`、`Afrobank FM: 只放劲歌…`、`歌词: …`、`路人: …`）；解析不到管理器或调用异常时丢弃该条并记日志。

**默认面板设置（0.5.3）**：广播在顶部；歌词、NPC 对话、警用无线电在底部（原生对白上方）；六类均显示、来源标注全部开启；`caption_render=overlay`、`menu_language=auto`、`menu_hotkey=F8`、`top_y=7`、`bottom_y=88`、字号 100%、说话人/正文/描边 `#D9A6FF` / `#FFFFFF` / `#000000`。这些值都可在面板里实时调整，或手动写入 `config.ini` 后重启生效。

> 说明：原生对白字幕本身的行位置/字号仍由游戏控制，未做修改；可定制的是音频字幕（电台/音乐/路人/警频）。

## 配置文件

`<loader>\GtaNativeSub\config.ini`：

```ini
[settings]
enabled=1
locale=zh-Hans
database=data\zh-Hans.nsr
fuzzy=1
fuzzy_threshold=0.92
fuzzy_margin=0.03
allow_any_caller=0
log_matches=0
bridge=1
caption_render=overlay
menu_language=auto
menu_hotkey=F8
top_y=7
bottom_y=88
side_y=52
side_width=26
side_inset=3
show_radio=1
label_radio=1
pos_radio=top
scale_radio=100
speaker_color_radio=#D9A6FF
text_color_radio=#FFFFFF
outline_color_radio=#000000
show_music=1
label_music=1
pos_music=bottom
scale_music=100
speaker_color_music=#D9A6FF
text_color_music=#FFFFFF
outline_color_music=#000000
show_npc=1
label_npc=1
pos_npc=bottom
scale_npc=100
speaker_color_npc=#D9A6FF
text_color_npc=#FFFFFF
outline_color_npc=#000000
show_police=1
label_police=1
pos_police=bottom
scale_police=100
speaker_color_police=#D9A6FF
text_color_police=#FFFFFF
outline_color_police=#000000
show_military=1
label_military=1
pos_military=bottom
scale_military=100
speaker_color_military=#D9A6FF
text_color_military=#FFFFFF
outline_color_military=#000000
show_police_report=1
label_police_report=1
pos_police_report=bottom
scale_police_report=100
speaker_color_police_report=#D9A6FF
text_color_police_report=#FFFFFF
outline_color_police_report=#000000
```

| 键 | 默认 | 说明 |
| --- | --- | --- |
| `enabled` | `1` | 总开关 |
| `locale` | `zh-Hans` | BCP-47 语言标记，必须与译文库元数据一致；面板「翻译语言」行切换译文库时同步更新 |
| `database` | `data\zh-Hans.nsr` | 相对路径以 `GtaNativeSub\` 为基准；面板「翻译语言」行切换译文库时同步更新 |
| `fuzzy` | `1` | 是否允许模糊匹配 |
| `fuzzy_threshold` | `0.92` | 模糊相似度下限，0.80–1.00 |
| `fuzzy_margin` | `0.03` | 与次优候选的差距下限，0.00–0.25 |
| `allow_any_caller` | `0` | 仅诊断用 |
| `log_matches` | `0` | 诊断日志，会记录字幕原文与译文 |
| `bridge` | `1` | 音频字幕桥（电台/音乐/路人/警频）开关；仅启动时读取，改后需重启游戏 |
| `caption_render` | `overlay` | 音频字幕显示方式：`overlay` 插件自绘原生风格（按分类位置显示、不需要字幕管理器）；`native` 走游戏 `subtitle_add` 队列（分类位置忽略，`show_*` 仍生效） |
| `menu_language` | `auto` | 显示语言（面板文字）：`auto` 跟随当前译文库 `locale`；或 `zh-Hans` / `zh-Hant` / `en` / `ja` / `ko` / `ru` / `es` / `pt` / `fr` / `de` / `it` / `pl`；不影响译文 |
| `menu_hotkey` | `F8` | 开关设置面板的快捷键，如 `F8`、`K`、`Insert`、`Num5`；面板「菜单快捷键」行修改后写回 |
| `top_y` | `7` | 顶部位置：顶部字幕上边缘距窗口顶部的百分比（0–40） |
| `bottom_y` | `88` | 底部位置：底部字幕下边缘距窗口顶部的百分比（55–98） |
| `side_y` | `52` | 侧面垂直位置：左/右字幕垂直中心百分比（10–90） |
| `side_width` | `26` | 侧面最大宽度：左/右窄栏最大宽度占窗口宽度的百分比（12–50） |
| `side_inset` | `3` | 侧面边距：左/右窄栏距屏幕边缘的百分比（0–20） |
| `show_<类别>` | `1` | 各分类是否显示（`1` 显示，`0` 隐藏并丢弃该分类字幕） |
| `label_<类别>` | `1` | 该分类是否显示来源标注（`1` 显示 `说话人: 内容`，`0` 只显示正文）；标签按当前字幕语言本地化；分类样式页「来源标注」行修改后写回 |
| `pos_<类别>` | `top` / `bottom` / `bottom` / `bottom` / `bottom` / `bottom` | 各分类位置（按 radio / music / npc / police / military / police_report 顺序）：`bottom` 原生字幕位置（底部居中）、`top` 顶部居中、`left` 左侧窄栏、`right` 右侧窄栏；0.5.3 起音乐歌词默认在底部原生对白上方 |
| `scale_<类别>` | `100` | 该分类字号缩放百分比（60–180） |
| `speaker_color_<类别>` / `text_color_<类别>` / `outline_color_<类别>` | `#D9A6FF` / `#FFFFFF` / `#000000` | 该分类的说话人 / 正文 / 描边颜色，`#RRGGBB` |

手工改配置需重启游戏生效；游戏内菜单修改立即生效（`bridge` 不在菜单里）。`menu_hotkey` 接受 `F1`–`F24`、`A`–`Z`、`0`–`9`、`Num0`–`Num9`、`Space`、`Insert`、`Delete`、`Home`、`End`、`PageUp`、`PageDown`、`Pause`、`PrintScreen`、`CapsLock`、`NumLock`、`ScrollLock`、`Num*`、`Num+`、`Num-`、`Num.`、`Num/`、常见符号键或 `VK_xx`；鼠标键、纯修饰键、方向键、Enter、Esc、Backspace、Tab 为保留键，写入会报配置错误。`*_color_<类别>` 若写成不在预设色板里的自定义 `#RRGGBB`，面板里第一次按左右键会进入预设色板。0.4.5 及更早的全局 `caption_scale` / `speaker_color` / `text_color` / `outline_color` 只在对应分类键缺失时作为回退值，保存后自动迁移并移除旧键。

## 日志与排障

日志：`<loader>\GtaNativeSub.log`（追加写入）。

| 日志 | 含义 |
| --- | --- |
| `GtaNativeSub 0.5.3 loader=ViceHook ...` | 插件已加载（版本号与 `NOTICE.txt` 一致），记录实际宿主（ViceHook / OpenSix / VISE ABI 宿主 / Standalone）、镜像基址、大小、时间戳 |
| `profile=... kind=subtitle_add ...` | 选中哪个 profile、hook 类型、RVA、编码 |
| `translation map loaded: records=...` | 译文库加载成功及记录数 |
| `native subtitle hook installed` | hook 安装成功 |
| `subtitle manager source: getter_rva=0x... slot_rva=0x...` | profile `[subtitle]` 解析到的管理器来源（缺失/越界时另有 `ignored` 日志） |
| `caption manager: getter=... slot=... initial=0x...` | 桥接启动时管理器查找结果（`initial=0x0` 表示当时槽位尚空，之后每条字幕会重新解析） |
| `caption bridge: worker layout=files\|bundle path=...` | worker 采用的布局：`files` = `tools\native_subtitles_worker.py` + `gamesub\`；`bundle` = `worker_assets\worker_bundle.txt`（6Mods 等只复制数据文件的安装） |
| `caption bridge started: pid=... state=... queue=... worker_log=...` | 音频字幕 worker 已启动（日志在 `GtaNativeSub\bridge_worker.log`） |
| `caption bridge not started: missing ...` | 桥接缺少运行时/数据文件，按提示补装；worker 缺失时会同时提示 `.py` 与 `worker_assets\worker_bundle.txt` 路径 |
| `bridge caption #N kind=... category=... dur=... source=overlay speaker="..." text="..."` | 默认自绘模式下的一条音频字幕已交给插件覆盖层（按该分类配置的位置/配色绘制；`kind` 为 music / radio / npc / police，`category` 为翻译库分类键：radio / music / npc / police / military / police_report） |
| `caption bridge: category <名称> disabled; skipped=... kind=...` | 该分类在设置里被关闭，字幕被丢弃（不会进入自绘或原生队列；仅在首条及每 50 条记录一次） |
| `bridge caption #N kind=radio dur=... source=native manager=0x... ret=... speaker="..." text="..."` | `caption_render=native` 时某条音频字幕已原生入队（`ret` 为 `subtitle_add` 返回值；实际送入游戏的是 `说话人: 文本`，`speaker` 为空时即 `text`） |
| `caption bridge: dropped caption (no native subtitle manager) failed=... kind=... speaker="..." text="..."` | 仅原生模式：解析不到字幕管理器，字幕被丢弃（仅在首条及每 50 条记录一次） |
| `caption bridge: implausible subtitle manager pointer ... ignored` | 取到的管理器指针明显无效（如空槽/未初始化），按无管理器处理 |
| `stats calls=... ... \| bridge overlay=... native=... failed=...` | 周期性统计，含音频桥自绘/原生/失败计数（面板状态行同步显示） |
| `status: hook active    map ... records ...` | 面板状态行 |
| `hook expected-byte check failed at RVA=...` | 目标函数首字节与 profile 不符（多为游戏更新） |
| `no profile for this build: ...` | 没有匹配当前构建的 profile |
| `settings saved: enabled=... \| caption overlay menu_language=auto menu_hotkey=F8 top=... bottom=... side=... side_width=... side_inset=...` 与 `caption category <名称>: show=... label=... position=... scale=... speaker=... text=... outline=...` | 菜单改动（含位置范围、显示语言、菜单快捷键、各分类显示/来源标注/位置/字号/配色、渲染方式）已写回配置 |
| `translation library switched: locale=... database=... records=...` | 面板「翻译语言」切换译文库成功：新索引已原子替换生效并写回 `config.ini` |
| `translation library switch failed: locale=... database=...` | 新译文库加载失败：已回滚到旧库并保持原来的 `locale` / `database` |
| `settings panel: keyboard registered (hotkey F8)` | 面板快捷键（显示当前 `menu_hotkey`）随宿主键盘能力注册成功 |
| `bridge_worker.log` 中 `[worker HH:MM:SS] init ...` / `emit kind=...` / `ticks=... captions=...` | worker 启动、产出字幕与 15 秒心跳摘要；`parent process exited` 表示插件退出后 worker 自行停止 |
| 周期性 `stats calls=... replaced=... unmatched=...` | 统计，判断是否真的在替换 |

常见问题：

- **字幕没变化**：先看 `stats`。`calls` 为 0 表示当前会话还没有调用到 `subtitle_add`：如果只是在开车、听电台、逛衣柜或训练器里（没有剧情对白/过场/电话等原生对白），这是正常的，触发一次剧情对白后再看；若对白期间仍是 0，才需要排查 profile/RVA 或其它模块的 hook 冲突。`calls` 有值但 `replaced` 恒为 0，多为未命中译文或调用方被过滤；临时把 `config.ini` 的 `log_matches=1` 打开可看到逐条 `MATCH` / `MISS`。当前构建的 `subtitle_add`（`game+0x27F76F0`）与字幕管理器（`game+0xAB83DC8`）已由 ViceHook 自身的 pattern 日志独立验证，不需要为 `calls=0` 改 profile。
- **没有音频字幕**：确认 `<loader>\GtaSub.asi` 存在，进游戏后同目录出现 `AudioProbe.state / .speech / .lookups`；再看 `GtaNativeSub.log` 里有没有 `caption bridge: worker layout=...`、`caption bridge started`、`bridge caption #... source=overlay`（默认）或 `source=native`（原生模式）与 `stats ... | bridge overlay=... native=... failed=...`，以及 `GtaNativeSub\bridge_worker.log` 的 `[worker] init` / `emit` / `ticks=` 心跳。若出现 `caption bridge not started: missing ...`，按提示确认是安装器布局（`tools\` + `gamesub\`）还是 6Mods 布局（`worker_assets\worker_bundle.txt`）；6Mods 的发布包应已包含 bundle。若日志出现 `category <名称> disabled`，说明该分类在面板「分类」页里被关闭，重新打开即可。自绘模式下若字幕出现但位置/颜色不对，按 F8 到「位置」页调范围，到「分类」页用 ←→ 改位置、按 Enter 进入该分类样式页调字号与三色；原生模式下 `native` 为 0 而 `failed` 增长时看 `dropped caption` 与 `manager=` 日志：多为管理器槽为空/指针异常（profile `[subtitle]` 与当前游戏构建不符）；worker 心跳正常但无 `emit` 时，多为当前播放的音乐/电台条目不在字幕包中（如尚未收录的歌曲）或尚未到首句台词时间。
- **出现方块**：游戏字体缺目标语言字形；请换用支持该语言的字体或语言包。
- **按 F8 没反应 / 面板不出现**：先确认插件是否真的被加载——按下面的「日志位置」检查。没有 `GtaNativeSub.log` 或日志里只有旧会话，说明装到了不会被当前加载器读取的目录（常见于 VODKA + ViceHook/6Mods 机器上残留的 `plugins\`）；用管理器/安装器重装到 `mods\`。然后确认没有改过 `menu_hotkey`（「面板 → 菜单快捷键」行显示当前键名，日志 `settings panel: keyboard registered (hotkey ...)` 也会写出）；按了被保留的键（方向键/Enter/Esc/Backspace/Tab/修饰键/鼠标键）不会被绑定。日志出现 `settings panel: keyboard is unavailable` 表示宿主未提供 `keyboard` 能力，面板绘制不再依赖宿主 `overlay_draw`。
- **日志位置**：0.5.3 起只支持 `mods\` 安装，日志在 `<runner>\mods\GtaNativeSub.log`；旧 `plugins\GtaNativeSub.log` 只属于已移除的 VISE 安装方式。VODKA 的 `launcher.log` 会写 `Mod GtaNativeSub: left to ViceHook.dll`、`Mod GtaNativeSub loaded` 等加载记录，可据此判断。`-LoaderDirectory plugins` 仅用于显式清理旧副本，不再作为安装目标。
- **语言安装/切换失败**：管理器调用 `tools\install_language.py`；检查 `<modroot>\installer\languages.json`、`runtime\python.exe`、`tools\build_translation_map.py`、`tools\build_full_pack.py` 是否存在（安装器布局齐全；6Mods 布局请先改用安装器安装）。下载失败可在 `config.ini` 的 `[update] proxy=` 设置代理，或使用「从本地语言包安装…」导入 `pack.<locale>.zip`。`ko`/`pt-BR` 暂无歌词字幕属于上游语言包范围。
- **按了面板快捷键但游戏里也触发了操作，或面板打不开**：面板打开时会安装键盘钩子，只拦截面板自己使用的按键（方向键、Enter、Esc、Backspace、Tab、当前快捷键）并交给面板，其余按键照常传给游戏；若钩子安装失败（安全软件拦截等）按键仍会传给游戏。若菜单快捷键与游戏内常用键冲突，可在面板里换一个键。
- **面板里 Enter/Esc 没反应、长按松手还在动**：这是 0.4.7 的已知问题（钩子误把指针位当作重复标志），0.4.8 已修复：按住状态与松开事件分别跟踪，松手立即停止；若仍遇到请查看日志里 `overlay: keyboard capture hook installed` / `failed` 记录。
- **「翻译语言」行只有一项 / 切不动**：插件只列出 `GtaNativeSub\data\*.nsr` 中的译文库，请确认其他语言的 `.nsr` 文件已放进 `data` 目录且文件头元数据带正确的 `locale`。

## 从源码构建

需要 Visual Studio C++ x64 工具链（`vswhere` 能定位到 `vcvars64.bat`）。

```powershell
# 编译 + 单元测试 + 九组集成测试（含 6Mods bundle 布局与音频字幕桥端到端）
.\build.ps1 -Test

# 只编译
.\build.ps1

# 只跑单元测试
.\build.ps1 -TestOnly

# 组装发布包（需先构建；会生成 worker_assets\worker_bundle.txt 并写入 SHA256SUMS；已存在同名 zip 会拒绝）
.\installer\package.ps1

# 音频 worker 与语言安装工具测试
.\runtime\python.exe tests\test_bridge.py
.\runtime\python.exe tests\test_language_manager.py
.\runtime\python.exe tests\test_update_checker.py
.\runtime\python.exe tests\test_build_translation_map.py
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_installer.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_manager.ps1
```

产物：`dist\GtaNativeSub.asi`；发布包：`dist\GtaNativeSub-<版本>-scarlett-6AF783D4.zip`。`build.ps1` 在 repo 已有 `runtime\`、`worker_assets\` 时会自动生成 `worker_assets\worker_bundle.txt` 供 `--bridge-bundle` 测试；`installer\package.ps1` 会把它生成到发布包的 `GtaNativeSub\worker_assets\` 并加入校验清单。

构建参数：`/std:c++17 /O2 /MT /W4`，静态链接运行库，无外部依赖（MinHook 已内置在 `third_party`）。

发布包含 `source\` 完整源码副本与 `SHA256SUMS.txt`（ASI、`GtaSub.asi`、config、译文库、profile、runtime、worker、语言工具、管理器、语言元数据、字幕包与 worker bundle 等关键文件的校验值）。

## 目录结构

```text
src/
  plugin.cpp      加载器入口、hook 安装、字幕文本替换、工作线程、音频桥接入
  bridge.cpp      启动便携 Python worker、tail caption_queue.jsonl、解析游戏字幕管理器并调用原始 subtitle_add
  menu.cpp        游戏内设置面板模型（四个页签：通用/分类/位置/面板 + 分类样式页及来源标注开关）、快捷键捕获与当前热键、译文库选择、暂停菜单入口（界面由 overlay 自绘）
  i18n.h/.cpp     12 种语言的菜单文案，按字幕库 locale 自动选择
  overlay.h/.cpp  GDI+ 分层窗口：设置面板、按分类位置自绘的音频字幕（底部/顶部/左右窄栏，多位置并行显示）、测试诊断接口
  config.cpp      配置读写、profile 选择与校验、快捷键名解析、data\*.nsr 译文库发现
  text_index.cpp  NSR 译文索引（精确/规范化/说话人/模糊匹配）
  update.h/.cpp   GitHub Releases 版本检查与下载器桥接（0.4.9–0.5.2 的游戏内更新页使用；0.5.3 已从面板移除更新入口，保留供旧接口/测试兼容）
gamesub/          音频探针解析模块（probe_speech / probe_music / probe_catalog / probe_state）
runtime/          便携 Python 3.12 运行时（含 sqlite3，随包分发）
worker_assets/    字幕包 gtasub_subs.pack.sqlite、catalog.vsc、probe_map.sqlite、radio_stations.json（不入库，随包分发）
tools/            native_subtitles_worker.py（音频字幕 worker）、update_checker.py（版本检查与两阶段更新器）、install_language.py（多语言包下载/构建/激活）、build_worker_bundle.py（打成 6Mods 可复制的 worker_bundle.txt zipapp）、inspect_game.py、build_translation_map.py、build_full_pack.py
data/             译文库（默认 zh-Hans.nsr；其他语言由管理器安装，见译文库一节）
profiles/         每个游戏构建一个 .ini（身份 + 函数 RVA + 首字节 + 调用方）
tests/
  test_text_index.cpp     索引与匹配单元测试
  test_integration.cpp    九组端到端集成测试（真实 ASI + 伪造 VISE 宿主，含 --bridge / --bridge-bundle / --overlay-caption / --menu / --no-manager）
  test_bridge.py          音频 worker 端到端测试（music/radio/npc/police/dispatch 与说话人标签、bundle zipapp）
  test_language_manager.py 多语言包 NSR/音频包构建、激活、status 与本地导入测试
  test_manager.ps1        字幕管理器自检（12 语言 i18n、catalog、状态检测）
  test_installer.ps1      安装/卸载/重装夹具测试（临时目录，不碰真实游戏）
  test_build_translation_map.py  译文库构建测试
  test_update_checker.py         版本检查、SHA256 校验、下载与两阶段安装单元测试（离线）
installer/        manager.ps1（WinForms 字幕管理器）、manager-i18n/、languages.json、setup/install/uninstall/reinstall/package 脚本与 bat 包装
third_party/      MinHook、VISE 公共头文件、gtaSub（AudioProbe 探针 GtaSub.asi）
```

## 兼容性与 profile

profile 描述"在哪个构建里、挂钩哪个函数、怎么校验"：

```ini
[identity]
build=*                      ; 宿主报告的构建名，* 表示只靠时间戳匹配
coff_timestamp=0x6AF783D4
image_size=0x00000000

[hook]
kind=subtitle_add            ; 或 text_lookup
rva=0x027F76F0
expected=41 56 56 57 55 53 48 83 EC 20 4D 89 C6 89 D5 48
arguments=3
encoding=utf8_ptr

[callers]
rvas=                        ; text_lookup 需要调用方列表；subtitle_add 可留空

[subtitle]                   ; 可选：音频字幕桥解析游戏字幕管理器的地址
manager_getter_rva=0x022D3360   ; uint64_t (*)(void)，返回管理器指针
manager_slot_rva=0x0AB83DC8     ; 全局槽 *(uint64_t*)，getter 为空时的兜底
```

三个条件同时成立才会挂钩：PE 时间戳匹配、函数首字节与 `expected` 一致、调用方 RVA 命中；`image_size=0` 表示不固定镜像大小（游戏小幅更新时只要首字节未变仍可挂钩，加载时另有 RVA 边界检查）。任一不满足都保留原文并在日志说明。

跨启动器兜底 profile 为 `profiles/scarlett_signature.ini`：写 `coff_timestamp=*`、`rva=auto`，只有当 `expected` 的 16 字节序言在运行中镜像的可执行节里**唯一命中**时才启用，且安装钩子前会再校验一次该字节序列。它的优先级低于精确时间戳 profile；命中后不填写 `[subtitle]` 的管理器 RVA，音频字幕自动走 overlay 路径（也是默认渲染方式）。这样即使某个分支重编译游戏或游戏再次更新导致时间戳 / 镜像大小变化，只要 `subtitle_add` 序言未改就仍可工作；若序言也变了，则必须为该构建新增 profile，不要关闭签名校验。

安装器还会把 `<游戏目录>\game\game_scarlett_master.exe` 的时间戳与 profile 再比对一次，并固定使用文件名 `profiles\game_scarlett_master_6AF783D4.ini`。因此**适配新构建时，除新增 profile 外，还要同步更新安装器里的文件名与发布包命名**。

新增构建的完整流程见 [`docs/PROFILE.md`](PROFILE.md)。

## 测试

| 测试 | 覆盖内容 |
| --- | --- |
| `tests/test_text_index.cpp` | NSR 索引解析、精确/规范化/说话人/模糊匹配、歧义处理 |
| `test_integration.exe`（默认） | 宿主加载、hook 安装、命中替换、未命中回退 |
| `--bad-profile` | 构建不匹配时拒绝挂钩且不改动原文 |
| `--subtitle-add` | 字幕入队函数第三参数替换与回退 |
| `--menu` | F8 打开自绘面板（F9 不再打开；中文文案，徽章显示当前版本号，**四个页面标签「通用\|分类\|位置\|面板」**，面板中不存在「更新」页）；打开时输入捕获已生效、关闭后释放；**吞键策略**（面板打开时方向键/Enter/Esc/Backspace/Tab/F8 吞掉，WASD/K/空格/F1 放行；捕获新快捷键时任意键都吞；关闭后不吞）；**按键松开即停**（按住 → 重复 → 抬起后继续发送带 REPEAT 的过期事件也不改变数值，`held=` 状态跟踪）；Tab / Shift+Tab 切页并记住各页光标；通用页开关实时生效；位置页五项范围调整（`top_y/bottom_y/side_y/side_width/side_inset`）；分类页摘要「位置 · 字号」与 ←→ 位置切换，Enter 进入样式页（显示开关、来源标注、位置、字号、说话人/正文/描边颜色）实时生效并回写 `config.ini`（含 `label_<类别>`）、不影响其他分类，Esc 从样式页只返回分类列表，返回行同样可用，配置回写保留注释/未知键；面板页显示语言循环、翻译语言切换 en-US / zh-Hans（译文索引、实际文本、`locale`/`database` 与自动面板语言同步）、快捷键捕获（保留键含 Tab 被忽略、捕获中全吞、Esc 取消、改绑 `K` 后吞键策略跟随、F8 失效而 `K` 开关面板、再改回 `F8` 并写回）；重新加载、恢复默认设置、关闭面板行；暂停菜单进入与 Esc 退出、关闭后停止显示 |
| `--menu-en` | 字幕库 `locale=en-US` 时面板自动显示英文（标题、四个标签、通用/分类/位置/面板页文案、分类摘要 `Top · 100%`、底部提示，默认快捷键 F8、翻译语言显示 `English (en-US)`），分类样式页英文文案与色块，Esc 返回分类列表；手动切换显示语言为简体/繁體中文并回到 `auto` 后恢复英文，校验 `menu_language` 写回；再在「翻译语言」行把译文库切到 zh-Hans（面板随 `auto` 变中文、实际译文变中文、`locale/database` 写回）并切回 en-US |
| `--bridge` | `caption_render=native` 且不调用真实 `subtitle_add` 模拟实机：桥接经 profile `[subtitle]` getter 解析假管理器，真实启动便携 Python worker，写入探针夹具后依次收到 music / radio / NPC / police 四类原生字幕，校验管理器、入队参数与队列的 `speaker` 字段（默认 zh-Hans：电台名、`歌词: `、`路人: `、`警员: ` / `调度员: ` 等来源前缀） |
| `--bridge-bundle` | 6Mods 布局（只有 `runtime\` + `worker_assets\`，没有 `tools\` / `gamesub\`）：bridge 回退到 `worker_assets\worker_bundle.txt`（zipapp），日志出现 `worker layout=bundle`，仍能产出音频字幕 |
| `--no-manager` | 原生模式 + 管理器 getter/槽位均为空：worker 产出的 radio / music / dispatch 字幕被直接丢弃（`dropped caption (no native subtitle manager)`），不调用 `subtitle_add`、不绘制覆盖层字幕条，`bridge_worker.log` 正常生成 |
| `--overlay-caption` | 默认自绘模式：从 `config.ini` 读取位置范围、各分类独立的显示开关/**来源标注开关**/位置/字号/三色并校验生效（含旧版全局 `caption_scale/speaker_color/text_color/outline_color` 作为缺省回退、radio/police 独立覆盖、music 隐藏、radio 左侧、police 右侧等；并验证 `label_<类别>=0` 时该分类不显示来源前缀而其它分类仍显示）；无需字幕管理器（getter/槽位为 0），worker 产出的 radio / police 字幕进入自绘渲染器（日志 `source=overlay`、带独立说话人），被隐藏分类的 music 字幕被跳过并记录 `category music disabled`，`subtitle_add` 始终未被调用 |
| `tests/test_bridge.py` | 音频 worker 端到端：电台主持人、音乐歌词、附近路人、警用调度字幕、非空间化调度语音（lookup 流与 pack 兜底）；校验默认 zh-Hans 来源标签（电台名 / `调度员` / `警员` / `空中调度` / `歌词` / `路人`）以及按 `config.ini` locale 或 `--locale` 切换 12 种语言标签、切换语言后下一 tick 生效 |
| `tests/test_installer.ps1` | 安装拒绝覆盖、重装做校验备份并清理旧版 GtaSub、卸载移除目标、`-LoaderDirectory mods` 安装/卸载；VODKA + ViceHook/OpenSix 双目录时自动选 `mods\`（不误删其它 mod、不覆盖旧 `plugins\` 副本）、纯 VISE 不再安装、显式 `-LoaderDirectory` 优先；更新/修复保留已安装语言与当前语言音频包 |
| `tests/test_manager.ps1` | 管理器文件与 i18n 卫生、12 种界面语言键集/占位符、`-ListOnly` 状态与 catalog、`-SelfTest`、已安装副本布局、WinForms GUI 自动关闭烟雾测试 |
| `tests/test_language_manager.py` | 多语言包构建/下载校验/激活/状态/本地导入，及官方 ko 语言包集成（无包时自动跳过） |
| `tests/test_build_translation_map.py` | NSR 构建：精确/规范化/说话人变体、HTML 实体、嵌套 `<locale>/*.sqlite` 与旧平铺布局 |
| `tests/test_update_checker.py` | 版本检查、SHA256 校验、下载与两阶段安装、嵌套语言包更新音频包、Mod 更新保留当前语言资产（离线） |

集成测试用一个伪造的 VISE 宿主加载真实 ASI，覆盖 ABI 检查、hook、绘制回调与配置往返。安装器测试全部在 `.temp` 下的临时目录里进行；它同样受"游戏/启动器运行中禁止操作"的限制，跑之前先关掉启动器。

## 译文库

`data/zh-Hans.nsr` 约 275 MB，超过 GitHub 单文件 100 MB 限制，因此**不进仓库**。0.5.3 的简体中文 NSR 与音频包基于上游 v1.5.0 构建（记录 1,266,671 条）；其它语言由管理器通过 `tools\install_language.py` 从上游 `pack.<locale>.zip` 构建到 `data\<locale>.nsr` 与 `worker_assets\packs\gtasub_subs.<locale>.pack.sqlite`。

获取方式：

1. 从 Release 页面下载发布包，取其中的 `GtaNativeSub\data\zh-Hans.nsr`；
2. 或用 `tools\build_translation_map.py` 从上游 v1.5.0 语言包（`pack.<locale>.zip` 解压出的 `<locale>/*.sqlite`，[liusihang/GTAVI-LocalizationPlus-Translations](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations)，提交 `6388ba88`，CC BY-SA 4.0）自行生成，详见[翻译来源](#翻译来源)与 [`LANGUAGES.md`](LANGUAGES.md)。

放回 `data\zh-Hans.nsr` 后再打包即可。

## 已知限制

- **更新需手动触发且不在游戏内面板**：0.5.3 已移除游戏内更新页，更新请用管理器「Mod 管理」页或包内 `Update.bat` / `更新.bat`（安装后为 `<loader>\GtaNativeSub\update.bat`）；两者都需要联网（可设代理）。游戏运行中不能覆盖正在使用的 `GtaNativeSub.asi` 与 `.nsr`：管理器/安装器会拒绝执行，`Update.bat` 会等待游戏退出后再安装。更新/修复会做校验备份并保留 `config.ini` 与已安装的其它字幕语言；语言包与音频包重建约需额外磁盘空间与时间，首次更新前建议保留备份。
- **0.4.8 快捷键、按键吞噬与长按重复的实机表现待确认**：四页签、分类样式页（含来源标注开关）、吞键策略（只吞面板用到的键、捕获时全吞）、松手即停、面板内改键与译文库热切换均通过集成测试（伪造 VISE 宿主）验证；真实游戏中钩子是否被其他软件拦截、与宿主自身快捷键的先后顺序取决于运行环境。`--no-manager` / `--overlay-caption` 等夹具测试中 `hook=1` 表示 `WH_KEYBOARD_LL` 安装成功。
- **0.4.6 位置范围与分类样式的视觉表现待实机确认**：五项位置范围（`top_y/bottom_y/side_y/side_width/side_inset`）、每分类独立的开关/位置/字号/三色以及显示语言均已通过集成测试验证加载、实时生效与写回；默认底部 88%、顶部 7%、侧面中心 52%、侧面宽度上限 26%、边距 3%，若与实际画面观感不合可在 F8 面板「位置范围」与各分类详情页直接微调（无需重启）。
- **分类与字幕包数据的对应**：当前字幕包（`worker_assets\gtasub_subs.pack.sqlite`）只产出 `radio` / `music` / `npc` / `police` 四种 `kind`，因此面板里「零英里：基地和军用无线电」（`military`）与「警务报道补充」（`police_report`）目前对应匹配 `kind=military/mile_zero/...` 与 `kind=police_report/...` 的字幕；现有探针数据未把这两类细分出来，它们的开关与位置设置已就绪，后续字幕包/DLC 若产出对应 `kind` 即可直接生效。
- **原生对白字幕的位置/字号不可调**：可定制位置与配色的是音频字幕；游戏对白字幕仍由游戏自身排版，插件未改动其字体/位置。`overlay` 模式下音频字幕不再占用原生对白字幕行，因此不会再与对白重叠；`native` 模式仍与对白共用行队列（播放对白时可能顺延）。
- **来源标注与语言**：电台主持人使用 `worker_assets\radio_stations.json` 里的电台名（如 `Afrobank FM`、`Leonida Jazz Radio`，游戏原名）；歌词、路人、警用无线电分别使用本地化的「歌词」「路人」「调度员」「空中调度」「警员」标签（未知时回退「电台」「警察」），按当前字幕语言（`config.ini` 的 `locale`）切换；格式与原生对白一致（`说话人: 内容`）。每个分类可在样式页用「来源标注」开关（`label_<类别>`）单独关闭；`show_<类别>` 关闭整个分类。电台名不翻译；若电台状态尚未同步且条目没有归属电台，则回退为本地化的「电台」。
- **自绘字幕与原生对白可能同时出现**：`overlay` 模式下 `bottom` 位置的字幕块底边对齐 `bottom_y`（默认 88%，位于 90% 左右的原生对白行上方），`top` 在 `top_y`（默认 7%）处，左右侧面在 `side_y`（默认 52%）处、距边 `side_inset`（默认 3%）贴边；对白字幕仍在游戏底部原生行，两者同时播放时都可见。0.5.3 默认：广播和播客在顶部，音乐歌词、NPC 对话、警用无线电在底部（原生对白上方）；若觉得拥挤可在 F8 面板「分类」页用 ←→ 改位置、在「位置」页调范围。
- **字幕包未收录的歌曲**：当前播放曲目若不在 `worker_assets` 的 `track_data(cat='music')` 中（例如部分电台曲目），不会产生歌词字幕；这属于数据覆盖范围，需等字幕包更新。
- **真实电台主持人台词**：只有当前电台处于 `radio_stations.json` 且流号命中电台 cue 时才会显示；其余环境广播/调度语音按警频调度处理（`kind=police`）。
- **音频字幕依赖探针**：`GtaSub.asi` 必须在 `GtaNativeSub.asi` 同目录运行并写出 `AudioProbe.*`；只装 `GtaNativeSub.asi` 时音频桥会记录缺少状态文件并跳过。
- **6Mods / OpenSix 布局的能力边界**：6Mods 只复制数据文件，不复制 `installer\`、`tools\*.py` 与 `gamesub\*.py`；音频字幕由随包 `worker_assets\worker_bundle.txt` 兜底，但管理器的语言安装/更新、随 Mod 安装的 `uninstall.bat` 在这种布局下不完整（用 6Mods 或包内 `Update.bat` / `安装.bat` 管理）。安装器布局包含完整脚本，所有功能可用；游戏内面板本身不再提供更新入口。
- **多语言字幕范围**：上游 v1.5.0 有 5 种已发布语言；`ko` / `pt-BR` 暂不含歌词，`ru` 缺少量 NPC/警频。上游开放但未发布语言包的有 `es`、`es-419`、`ja`、`fr`、`de`、`ar`、`fa`；管理器会显示为未发布/0%。下载语言包需要联网或本地 `pack.<locale>.zip`。
- **VISE 安装方式已移除**：只使用 VISE `plugins\` 的旧布局不再支持安装；插件运行时仍兼容 ViceHook 提供的 VISE ABI 宿主。旧 `plugins\` 副本可按「旧 VISE 副本清理」显式清理。
- **只显示 8 米内路人闲聊**：可用环境变量 `GAMESUB_NPC_DIST` 调整（`<=0` 不限制）。
- **面板打开时的按键拦截范围**：只吞面板自己使用的按键（方向键、Enter、Esc、Backspace、Tab、当前快捷键；重绑快捷键捕获期间吞全部按键），其余按键（WASD、字母、空格等）照常传给游戏；仅当游戏窗口在前台且未按 Ctrl/Alt 时才吞（修饰键本身与 Alt+F4 / Alt+Tab / Ctrl+… 系统或游戏快捷键始终放行）；Win 键组合与输入法组字不在拦截范围内。若 `WH_KEYBOARD_LL` 安装失败（例如被安全软件拦截），面板仍可操作但按键会同时传给游戏，此时建议从暂停菜单进入。
- **自定义快捷键的限制**：可绑定 F1–F24、A–Z、0–9、小键盘、空格、Insert/Delete/Home/End/PageUp/PageDown、锁定键、符号键（不支持组合键）；鼠标键、纯修饰键、方向键、Enter、Esc、Backspace、Tab 为面板保留键，不能绑定。
- **构建绑定很紧**：profile 时间戳、游戏 exe、安装器固定文件名三者必须一致，游戏更新后需要同步更新。
- **显示语言与翻译语言**：显示语言（`menu_language`）支持 12 种界面语言，按 `locale` 前缀匹配（例如 `zh-CN`/`zh-SG` 归为简体、`zh-TW`/`zh-HK`/`zh-MO` 归为繁体，`pt-BR`/`pt-PT` 均用葡萄牙语，其余未知 `locale` 回退英文），只影响面板文字；翻译语言由 `locale` + `database` 决定，面板「翻译语言」行只在 `data\*.nsr` 已存在的译文库之间切换，不会联网下载或生成译文库；界面语言不会翻译字幕内容。
- **仅 x64 Windows**：MinHook 与 VISE ABI 宿主通道均依赖 x64 代码；音频桥依赖随包的 x64 Python 运行时。

## 安全提示与免责声明

- 本项目是**单人模式的文本替换 mod**，不提供任何多人游戏优势。
- 在带反作弊的多人环境（如 GTA Online）中使用任何修改都可能导致**封号**，请不要那样做。
- 使用前请自行确认当地法律与游戏服务条款；风险自负。
- 本项目与 Rockstar Games、Take-Two Interactive 无关联，未获其背书；不包含游戏本体或游戏资源文件。

## 许可与致谢

- **代码**：GNU GPL v3.0-only，见 [`LICENSE`](../LICENSE)。
- **译文数据**：CC BY-SA 4.0，转载/改编须保留署名并同样许可，见 [`LICENSE-TRANSLATIONS.md`](../LICENSE-TRANSLATIONS.md)。
- **第三方**：VISE 公共 ABI 头文件（MIT）、MinHook（BSD 2-Clause）许可文本在 `third_party/` 内；音频探针 `GtaSub.asi`（GtaSub-Native 项目，GPLv3，原样分发）见 [`third_party/gtaSub/`](../third_party/gtaSub/README.md)；便携 Python 3.12 运行时（Python Software Foundation License）见 `runtime/LICENSE.txt`。
- **上游与来源**：
  - ASI 加载方式与音频探针来自 [k1447266100-alt/GtaSub-Native](https://github.com/k1447266100-alt/GtaSub-Native)（`GtaSub.asi` 原样随包分发；旧 GtaSubNative 悬浮层不包含）；
  - 译文来源 [liusihang/Veyra-LocalizationPlus](https://github.com/liusihang/Veyra-LocalizationPlus)、[liusihang/GTAVI-LocalizationPlus-Translations](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations)。

**调用与参考的库**：系统级 API、第三方组件与参考项目的完整表格见 [`docs/REFERENCES.md`](REFERENCES.md)；**贡献者名单**（维护者、AI 编程助手、译文贡献者与上游项目）见 [`CONTRIBUTORS.md`](../CONTRIBUTORS.md)。

完整声明见 [`NOTICE.txt`](../NOTICE.txt)。

> AI生成

# 启动器与加载器兼容性

本 Mod 从 0.5.0 起改为**宿主无关**设计，目标是适配 [PortWatch VI](https://portwatch-vi.xyz/mods/) 上列出的绝大多数 Windows x64 启动器 / 运行器，而不是只支持某一个 runner 的固定目录。

## 四层兼容机制

| 层 | 做法 | 解决的问题 |
|---|---|---|
| 1. 多宿主入口 | `GtaNativeSub.asi` 同时支持 VISE ABI、以及所有导出 `scriptRegister` / `scriptWait` / `getGameBase` 的 GTA V 风格脚本钩子（`ViceHook.dll`、`AudacityHook.dll`、`ScriptHookVI.dll`、`shvi_core.dll`）；还会枚举进程内已加载模块寻找同名三导出 | 不同分支用不同钩子 DLL，甚至把钩子改名 |
| 2. 无宿主自举 | 若 2.5 秒内没有任何脚本宿主注册，工作线程自行枚举进程模块，用 16 字节函数序言定位游戏镜像，直接用 MinHook 安装字幕钩子；`scriptWait` 退化为 `Sleep` | 只有代理 DLL ASI 加载器（`xinput1_4.dll` / `dinput8.dll` / `winmm.dll` / `dxgi.dll`）或手动注入的启动器 |
| 3. 签名自动匹配 | `profiles/scarlett_signature.ini` 使用 `coff_timestamp=*` + `rva=auto`，扫描运行中镜像可执行节中**唯一**匹配的 `subtitle_add` 序言；常规精确 profile 仍优先 | 游戏更新或运行器重编译导致 PE 时间戳 / `SizeOfImage` 变化（如 2026-12-30 `0x0B06D000` → `0x0B073000`） |
| 4. 安装器自动探测 | `安装.bat` / `Install.bat` 启动多语言向导（`setup.ps1`），`install.ps1` / `reinstall.ps1` / `uninstall.ps1` 作为命令行入口自动发现游戏目录、runner、加载器目录和已有安装（游戏镜像按 PE 时间戳或函数序言验证）；支持环境变量与 `-SearchRoot`。加载点按**当前实际生效的加载器**排序：根目录代理 DLL 的版本信息是 OpenSix，或 `mods\ViceHook.dll` 存在时优先 `mods\`；纯 VISE（有 `vise_core.dll`/VISE 代理、没有 OpenSix/ViceHook 3.x）仍优先 `plugins\` | 59+ 启动器目录结构不一，游戏 exe 名称与路径不同；VODKA 等 runner 残留的 `vise_core.dll` / `plugins\` 会让旧逻辑把 Mod 装到不会被加载的目录 |

## 兼容矩阵

「加载位置」指 `GtaNativeSub.asi`、`GtaSub.asi` 与 `GtaNativeSub\` 资源目录三者并列的目录。

| 启动器 / 运行器家族 | 常见 runner 可执行文件 | 加载器与目录 | 识别到的宿主 | 状态 |
|---|---|---|---|---|
| VODKA / VODKA Continued / VODKA Launcher / Tequila / Kozaku | `vodka*.exe` | VISE `plugins\`（或旧 `mods\`） | VISE / ViceHook | 已验证（VODKA Continued + ViceHook） |
| VODKA Continued + ViceHook / OpenSix（含 6Mods 安装） | `vodka-continued.exe` | `mods\`（`mods\ViceHook.dll` 加载同目录 `.asi`；OpenSix 也直接把 `mods\` 作为 ASI 目录） | ViceHook（MinHook 自举；VISE 日志不再更新） | 已验证（VODKA Continued + ViceHook 0.38.1 + 6Mods 0.6.0） |
| LarpCity / Larp / larp-amd / LARPSLOP / CNF-Larp / Larp More Better | `larp*.exe`（常见 `bin\`） | `plugins\`（VISE）或 `mods\`（ViceHook / AudacityHook） | VISE / ViceHook / AudacityHook | 按宿主自动适配 |
| VIctory / ReVIctory / Darner / Scorpion AIO | `victory*.exe`、`revictory.exe`、`darner.exe` | `plugins\` / `mods\` / `VICTORY_MODS_DIR` / `%LOCALAPPDATA%\victory\mods` | VISE / ViceHook / ScriptHookVI | 按宿主自动适配 |
| AmericasLauncher / Ignition / VILauncher / ViceLauncher / MiniXS Launcher / LARP Launcher | 各自构建的 runner | `%LOCALAPPDATA%\AmericasLauncher\sources\<build>\plugins\` 等 | VISE | 支持探测 |
| ScriptHook VI 独立安装 | 任意上述 runner | `mods\GtaNativeSub\`（每个 Mod 一个子目录） | ScriptHookVI | 支持 |
| Aura / DILIH / Jaxe / Sousa / Vesper / Foxhound / JustCity / GIMZZY / Suspect | 各自 exe | `plugins\` 或 `mods\` | VISE / ViceHook | 按宿主自动适配 |
| 任意带代理 ASI 加载器的启动器 | 任意 | `plugins\` 或 `mods\` | 无（MinHook 自举） | 支持，需 `AllowUnknownLoader` 或已有代理 DLL |
| Linux / Proton（PengVIn、VIctory Linux 等） | ELF / `.so` | 不适用 | 不适用 | **不支持**：本包为 Windows x64 ASI + Python 运行时 |

> 「按宿主自动适配」表示代码与安装器已覆盖该路径，但未在该分支实机逐一验证；如果某个分支特有目录未被发现，用 `-RunnerPath` / `-GamePath` / `-LoaderDirectory` 显式指定即可。

## 安装方式

### 方式 A：安装向导（推荐，0.5.1 起）

解压后**双击包目录里的 `安装.bat`（或 `Install.bat`）**。向导界面有 12 种语言（简体 / 繁体中文、英语、日语、韩语、俄语、西班牙语、葡萄牙语、法语、德语、意大利语、波兰语），按 Windows 显示语言自动选择，启动时也可以改。它会把找到的结果列出来，经你确认后才写文件：

- **游戏目录**：命令行 `-GamePath` → 环境变量 `GTA6_GAME_PATH` / `GTAVI_GAME_PATH` → 运行中的 `game_scarlett_master.exe` 进程 → Windows 最近运行记录（MuiCache / Compatibility Assistant / Layers）→ 启动器配置文件（`%APPDATA%`、`%LOCALAPPDATA%`、`%ProgramData%`、`~/.config` 下的 json / ini / toml 等，例如 VODKA 的 `launcher-config.json`）→ 快捷方式 → Steam / Epic / Rockstar 库 → 常见目录名（含中文「游戏」、俄文 «Игры» 等）→ 限时全盘搜索（有深度与秒数上限，跳过系统目录）。
- **可安装的加载点**：VISE 的 `plugins\`、ViceHook / LARP 的 `mods\`、ScriptHook VI 的 `mods\GtaNativeSub\`、游戏目录里的代理 DLL（`xinput1_4.dll` / `version.dll` / `winmm.dll` / `dinput8.dll` / `dxgi.dll` 等）；按证据打分排序，`C:\Windows`、`Program Files` 等系统目录永远不会被当成加载器。
- **已安装的 GtaNativeSub**：`<loader>\GtaNativeSub\install.json`、注册表 `HKCU\Software\GtaNativeSub\Installs`、`GtaNativeSub.asi` 全盘搜索；兼容 0.4.x ～ 0.5.x 的旧版安装记录（schema 1，文件名列表）与「无记录」安装。

找到多份安装时向导会让你选要操作哪一份；无人值守模式（`-Yes`）取评分最高的一个。只想看看结果：`.\installer\install.ps1 -DryRun`。

只想看看结果：`.\installer\install.ps1 -DryRun`；限定扫描范围可加 `-SearchRoot "<目录>"`（只扫描该目录，跳过注册表 / 进程 / 快捷方式等机器级线索）。游戏目录可以用环境变量 `GTA6_GAME_PATH` / `GTAVI_GAME_PATH` 预先指定，启动器目录可以用 `VODKA_HOME` / `LARP_HOME` / `VICTORY_HOME` / `DARNER_HOME` / `GTA6_RUNNER_PATH` / `GTANATIVESUB_RUNNER` 指定。

### 方式 B：手动指定

```powershell
.\installer\install.ps1 -RunnerPath "<runner 目录>" -GamePath "<游戏目录>" -LoaderDirectory "<plugins 或 mods>"
```

- VISE：`-LoaderDirectory plugins`
- ViceHook / AudacityHook：`-LoaderDirectory mods`
- ScriptHook VI：`-LoaderDirectory "mods\GtaNativeSub"`
- 只有代理 ASI 加载器、没有上述钩子 DLL：加 `-AllowUnknownLoader`
- 游戏版本校验不通过但确认要装：交互模式下在提示里回答 Y，无人值守加 `-AllowUnknownGame`

### 方式 C：6Mods / OpenSix 安装（VODKA + ViceHook）

6Mods（OpenSix 生态）把 Mod 装到 runner 的 `mods\`，由 `mods\ViceHook.dll`（或 OpenSix 的 `xinput1_4.dll` 代理）加载同目录的 `.asi`。这类安装有两点和安装脚本不同：

- **6Mods 只复制数据文件**：它按 `skip_script` / `skip_source` / `skip_archive` 跳过全部 `.py`、`installer\` 和普通压缩包，因此 `tools\native_subtitles_worker.py` 与 `gamesub\` 不会被复制。发布包因此额外提供 `worker_assets\worker_bundle.txt`（Python zipapp，6Mods 会复制它）；插件发现 `.py` 布局不完整时会自动改用该 bundle 启动音频字幕 worker，日志写 `caption bridge: worker layout=bundle`。
- **加载点以实际生效者为准**：VODKA 机器上可能同时残留 `vise_core.dll`、`plugins\` 和旧的 `plugins\GtaNativeSub`，但当前实际加载的是 `mods\`。0.5.2 及其之前的安装器会误选 `plugins\`，导致 F8 没反应、整个 Mod 不生效；修复后的安装向导 / `install.ps1 -Yes` / `reinstall.ps1 -Execute -Yes` 会优先 `mods\`，也可以显式加 `-LoaderDirectory mods`。显式 `-LoaderDirectory plugins` 仍然有效。

6Mods 安装不包含 `installer\`、`uninstall.bat`、`tools\update_checker.py` 等脚本，所以游戏内「更新」页在这种布局下不可用；需要检查更新时请用包内 `Update.bat` / 6Mods 自身的更新，或用修复后的 `安装.bat` 改为安装器管理（它会更新 `mods\` 并补齐脚本）。安装器更新不会自动删除另一加载点里的旧副本；确认不再需要时可运行 `.\installer\uninstall.ps1 -LoaderDirectory plugins -Execute` 清理，或加 `-All` 一次处理所有副本。

### 更新、修复、移动与卸载

再运行一次 `安装.bat`，向导识别出已安装的版本后提供：**更新**（保留 `config.ini` 设置，新选项按默认值补上）、**修复**（同版本重装）、**移动到其他目录**、**卸载**。

**在线更新**（0.5.2 起）：双击包目录里的 `Update.bat`（或 `更新.bat`；安装后为 `<loader>\GtaNativeSub\update.bat`）会查询 GitHub 最新版本、与本机已安装版本对比、下载发布包并校验 SHA-256，再启动新包的安装向导。无法直连 GitHub 时用 `Update.bat -Proxy http://127.0.0.1:7890`，或事先设置 `HTTPS_PROXY` 环境变量；只想要更新脚本可在 Releases 页面下载 `GtaNativeSub-Updater-<版本>.zip`。游戏内「更新」页的代理在 `config.ini` 的 `[update]` 段设置（`proxy=`）。

命令行入口不变：

```powershell
.\installer\reinstall.ps1 -Execute   # 更新 / 修复，默认只预演
.\installer\uninstall.ps1 -Execute   # 卸载，默认只预演；-All 卸载所有副本
```

- 更新与卸载都会先把要移除的文件逐个复制并校验 SHA-256 到 `<loader>\.disabled\GtaNativeSub-<旧版本>-to-<新版本>-backup-<时间>`（卸载为 `...-uninstall-backup-<时间>`），成功后才把原文件移入回收站；安装失败时自动从备份恢复。
- 卸载程序随 Mod 一起安装在 `<loader>\GtaNativeSub\uninstall.bat`，删除安装包后仍然可用。
- 目录里不属于本 Mod 的文件（例如单独安装、没有安装记录的 `GtaSub\`）会先询问；无人值守时保留并提示，加 `-IncludeLegacyGtaSub` 才一并移除。
- 备份默认保留；交互模式下超过 3 份会询问是否清理，命令行用 `-KeepBackups <数量>` 固定保留数量（`0` = 不保留）。
- 无人值守参数：`-Yes`（接受默认选择）、`-DryRun`（只预演）、`-Language en|zh-Hans|...`、`-NoPause`；成功时输出哨兵 `INSTALL_OK|`、`REINSTALL_OK|<备份目录>`、`UNINSTALL_OK|<备份目录>`。

### 资源目录回退

即使 `GtaNativeSub.asi` 被启动器复制到别处，Mod 也会按顺序寻找 `GtaNativeSub\` 资源目录：环境变量 `GtaNativeSubRoot` → ASI 同目录 → ASI 上一级 → 上两级 → `%LOCALAPPDATA%\GtaNativeSub` → `%PROGRAMDATA%\GtaNativeSub`。日志优先写在 ASI 同目录的 `GtaNativeSub.log`，不可写时回退到 `%TEMP%\GtaNativeSub.log`。

音频字幕 worker 也按顺序寻找两种布局：`tools\native_subtitles_worker.py` + `gamesub\probe_speech.py`（安装器布局）→ `worker_assets\worker_bundle.txt`（6Mods / OpenSix 等只复制数据文件的布局，必要时兼容 `worker_assets\worker_bundle.zip`）。两种布局都要求 `runtime\python.exe`、`worker_assets\gtasub_subs.pack.sqlite` 与 `catalog.vsc` 存在；缺失日志会同时提示 `.py` 与 bundle 路径。

## 常见冲突与排查

- **`xinput1_4.dll` 冲突**：VISE 的 `xinput1_4.dll` 必须留在 runner exe 旁边，不要被其他加载器的同名代理覆盖。VODKA 0.9.1+ 的 `Install-VISE.cmd` 会把旧 `mods\*.asi` 安全迁移到 `plugins\`；迁移后请删除 `mods\` 里的旧副本，避免加载两次。
- **启动器里的 Mods 开关**：VODKA 0.7.0+ 的 **Mods → VISE** 管 `plugins\`，**Native mods** 管 `mods\`；两个开关互不相关。ScriptHook VI 只加载 `mods\<ModName>\<ModName>.asi`，散落在 `mods\` 根目录的 `.asi` 不会被加载。
- **日志确认启动成功**：查看 `<加载器目录>\GtaNativeSub.log`，应依次出现 `loader=...`、`profile=...`、`translation map loaded: records=...`、`caption bridge started: ...`。`loader=` 会显示实际宿主（`VISE` / `ViceHook` / `AudacityHook` / `ScriptHookVI` / `Standalone/MinHook`）。
- **若日志显示 `signature did not uniquely match`**：说明该分支重编译了游戏并改动了 `subtitle_add` 函数序言，需要为该构建新增 profile（见 [`PROFILE.md`](PROFILE.md)），不要强行跳过校验。
- **F8 面板打不开 / 整个 Mod 没反应**：先确认插件到底有没有被加载。看启动器日志（VODKA 在 `%APPDATA%\app.skuza.vodka\logs\launcher.log`）是否写有 `Mod GtaNativeSub: left to ViceHook.dll` 之类的记录，再看对应加载点有没有 `GtaNativeSub.log`：ViceHook / OpenSix / 6Mods 应看 `<runner>\mods\GtaNativeSub.log`，纯 VISE 才看 `<runner>\plugins\GtaNativeSub.log`。如果只有 `plugins\` 下有 Mod 文件而日志没有出现，说明装到了不会被加载的目录；用修复后的安装向导（会自动选有效加载点）重装，或 `.\installer\install.ps1 -RunnerPath "<runner>" -GamePath "<game>" -LoaderDirectory mods`。热键与输入冲突另见 [`MANUAL.zh-Hans.md`](MANUAL.zh-Hans.md)；部分菜单（Kerosene、VISE Menu、ScriptHookVI trainer）也有自己的热键，可在游戏内 F8 面板改绑。

## 能力边界

- 仍要求 Windows 10/11 x64 与 GTA VI 1.0.2.1 对应的游戏镜像（PE 时间戳 `0x6AF783D4`，或包含完全一致的 `subtitle_add` 16 字节序言）。
- 音频字幕桥依赖随包的 `GtaSub.asi` 与 Python 3.12 运行时；同时安装其他音频字幕类 Mod 可能争用同一个探针状态文件。
- 不修改游戏本体文件，不含绕过反盗版的内容，仅供单机使用。

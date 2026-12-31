# 启动器与加载器兼容性

本 Mod 是 GTA VI PC 移植版的 ASI 插件。**0.5.3 起只支持 `mods\` 加载点（ViceHook / OpenSix / 6Mods / LARP）以及 ScriptHook VI、代理 DLL 等 ASI 加载方式；VISE `plugins\` 安装方式已移除。** 本文说明自动探测规则、兼容矩阵和常见冲突。

## 三层兼容机制

| 层 | 做法 | 解决的问题 |
|---|---|---|
| 1. 多宿主入口 | `GtaNativeSub.asi` 同时支持 VISE ABI 与所有导出 `scriptRegister` / `scriptWait` / `getGameBase` 的 GTA V 风格脚本钩子（`ViceHook.dll`、`AudacityHook.dll`、`ScriptHookVI.dll`、`shvi_core.dll`）；并枚举进程内已加载模块寻找同名三导出 | 不同 runner 用不同钩子 DLL，甚至改名。VISE ABI 头文件仍用于兼容 ViceHook 提供的 VISE 宿主，但**不再有 VISE `plugins\` 安装方式** |
| 2. 无宿主自举 | 若 2.5 秒内没有脚本宿主注册，工作线程自行枚举进程模块，用 16 字节函数序言定位游戏镜像，直接用 MinHook 安装字幕钩子；`scriptWait` 退化为 `Sleep` | 只有代理 DLL ASI 加载器（`xinput1_4.dll` / `dinput8.dll` / `winmm.dll` / `dxgi.dll`）或手动注入的启动器 |
| 3. 签名自动匹配 | `profiles/scarlett_signature.ini` 使用 `coff_timestamp=*` + `rva=auto`，扫描运行中镜像可执行节中**唯一**匹配的 `subtitle_add` 序言；常规精确 profile 仍优先 | 游戏更新或运行器重编译导致 PE 时间戳 / `SizeOfImage` 变化（如 2026-12-30 `0x0B06D000` → `0x0B073000`） |
| 4. 安装器 / 管理器自动探测 | `Manager.bat` / `管理.bat` 打开多语言字幕管理器；`安装.bat` 启动控制台向导；`install.ps1` / `reinstall.ps1` / `uninstall.ps1` 是命令行入口。自动发现游戏目录、runner、`mods\` 加载点和已有安装（游戏镜像按 PE 时间戳或函数序言验证），支持环境变量与 `-SearchRoot` | 启动器目录结构不一、游戏 exe 名称与路径不同；残留的 VISE 文件会误导旧安装器 |

## 加载点规则（0.5.3）

安装器 / 管理器只把 Mod 装到实际会被加载的目录：

1. **`<runner>\mods\`**（默认，`kind=asi`）：ViceHook 3.x（`mods\ViceHook.dll` 加载同目录 `.asi`）、OpenSix（`xinput1_4.dll` 加载 `mods\`）、6Mods、LARP 等。检测到 `mods\ViceHook.dll` 或根目录代理 DLL 版本信息含 `OpenSix` / `ViceHook` 时标为 `active loader` 并优先。
2. **`<runner>\mods\GtaNativeSub\`**（`kind=shvi`）：检测到 `mods\ScriptHookVI` 目录或 `mods\ScriptHookVI.dll` 时。
3. **游戏目录里的代理 DLL**（`kind=game`）或 **runner 根代理**（`kind=root`，仅当没有 `mods\` / `plugins\` 时）。
4. **其它包含 `.asi` 的 collection 目录**（仅作后备）。

不再生成 `plugins\` 目标：即使根目录仍有 `vise_core.dll`、`xinput1_4.dll` 或 `plugins\` 下的旧 `GtaNativeSub`，自动检测也**不会**安装到 `plugins\`。如果 runner 只有 VISE `plugins\` 而没有任何受支持的 mods / 代理加载器，安装会停止并提示“未找到支持的加载器”，不会写入不会被加载的目录。

显式 `-LoaderDirectory mods` 可指定相对目录；手动路径仍可传入但 Mod 不保证被加载器读取。旧 VISE 副本不会被自动删除，清理方式见下文。

## 兼容矩阵

| 启动器 / 运行器家族 | 常见 runner 可执行文件 | 加载位置 | 识别到的宿主 | 状态 |
|---|---|---|---|---|
| VODKA / VODKA Continued / VODKA Launcher / Tequila / Kozaku | `vodka*.exe` | `mods\`（`mods\ViceHook.dll` 或 OpenSix 代理） | ViceHook / OpenSix / Standalone MinHook | 已验证（VODKA Continued + ViceHook 0.38.1 + 6Mods 0.6.0） |
| LarpCity / Larp / larp-amd / LARPSLOP / CNF-Larp / Larp More Better | `larp*.exe`（常见 `bin\`） | `mods\` | ViceHook / AudacityHook / VISE ABI 宿主 | 按宿主自动适配 |
| VIctory / ReVIctory / Darner / Scorpion AIO | `victory*.exe`、`revictory.exe`、`darner.exe` | `mods\` / `VICTORY_MODS_DIR` / `%LOCALAPPDATA%\victory\mods` | ViceHook / ScriptHookVI | 按宿主自动适配 |
| AmericasLauncher / Ignition / VILauncher / ViceLauncher / MiniXS Launcher / LARP Launcher | 各自构建的 runner | 各自 `mods\` 或代理 DLL | ViceHook / OpenSix / Standalone | 支持探测，按实际目录为准 |
| 6Mods / OpenSix（任意 runner） | 任意 | `mods\`（6Mods 会把发布包数据文件装到这里） | ViceHook / OpenSix | 已验证（6Mods 0.6.0；worker 走 `worker_bundle.txt`） |
| ScriptHook VI 独立安装 | 任意上述 runner | `mods\GtaNativeSub\` | ScriptHookVI | 支持 |
| 任意带代理 ASI 加载器的启动器 | 任意 | 游戏目录或 runner 根（`xinput1_4.dll` / `dinput8.dll` / `winmm.dll` / `dxgi.dll` / `version.dll`） | 无（MinHook 自举） | 支持，需 `-AllowUnknownLoader` 或已有代理 DLL |
| 仅 VISE `plugins\` 的旧布局 | 任意 | `plugins\` | VISE | **不再支持安装**：请改用带有 `mods\` 的 ViceHook/OpenSix；旧副本按下方清理 |
| Linux / Proton（PengVIn、VIctory Linux 等） | ELF / `.so` | 不适用 | 不适用 | **不支持**：本包为 Windows x64 ASI + Python 运行时 |

> “按宿主自动适配”表示代码与安装器已覆盖该路径，但未在该分支实机逐一验证；如果某个目录未被发现，用 `-RunnerPath` / `-GamePath` / `-LoaderDirectory` 显式指定。

## 安装方式

### 方式 A：字幕安装管理器（推荐）

解压发布包后双击 **`管理.bat`**（或 `Manager.bat`），打开多语言「GtaNativeSub 字幕管理器」：

- **Mod 管理**：自动检测游戏、runner、`mods\` 加载点和已安装版本；安装 / 更新 / 修复 / 卸载，操作前确认并备份。未安装时显示「未安装」。
- **字幕语言**：读取 `installer\languages.json`，列出 5 种已发布语言与完成度；安装/更新语言（下载上游 `pack.<locale>.zip` 或从本地包导入）并切换当前语言。语言工具是 `tools\install_language.py`。
- **设置与关于**：界面语言（12 种）、代理提示、版本与上游信息。

管理器可以放在发布包根目录运行，也可以从已安装的 `<loader>\GtaNativeSub\installer\manager.ps1` 运行；它兼容两种目录布局。

### 方式 B：控制台向导与命令行

`安装.bat` / `Install.bat` 仍启动 12 语言控制台向导（适合无 GUI 环境）：

```powershell
.\installer\install.ps1 -RunnerPath "<runner 目录>" -GamePath "<游戏目录>" -DryRun
.\installer\install.ps1 -RunnerPath "<runner 目录>" -GamePath "<游戏目录>" -Yes
.\installer\reinstall.ps1 -RunnerPath "<runner 目录>" -GamePath "<游戏目录>" -Execute
.\installer\uninstall.ps1 -RunnerPath "<runner 目录>" -Execute
```

- 自动检测只选择受支持的 `mods\` / ScriptHook VI / 代理加载点；不会再选 `plugins\`。
- `-LoaderDirectory mods` 仅在需要显式指定时使用；`-AllowUnknownLoader` 用于手动指定未知加载器目录。
- 手动复制时保持：`GtaSub.asi` 与 `GtaNativeSub.asi` 同级，`GtaNativeSub\` 与它们同级。

### 方式 C：6Mods / OpenSix 安装

6Mods（OpenSix 生态）把 Mod 装到 `<runner>\mods\`，由 `mods\ViceHook.dll`（或 OpenSix 的 `xinput1_4.dll` 代理）加载同目录 `.asi`。这类安装注意：

- **6Mods 只复制数据文件**：它按 `skip_script` / `skip_source` / `skip_archive` 跳过全部 `.py`、`installer\` 和普通压缩包，因此 `tools\native_subtitles_worker.py` 与 `gamesub\` 不会被复制。发布包因此额外提供 `worker_assets\worker_bundle.txt`（Python zipapp，6Mods 会复制它）；插件发现 `.py` 布局不完整时自动改用该 bundle 启动音频字幕 worker，日志写 `caption bridge: worker layout=bundle`。
- **加载点以实际生效者为准**：VODKA 机器上可能同时残留 `vise_core.dll`、`plugins\` 和旧的 `plugins\GtaNativeSub`，但当前实际加载的是 `mods\`。0.5.3 的安装器 / 管理器只安装到 `mods\`；旧的 `plugins\` 副本不会自动删除，可按下方清理。
- 6Mods 安装不包含 `installer\`、`uninstall.bat`、`tools\update_checker.py`、`tools\install_language.py` 等脚本，所以管理器的语言安装/更新在这种布局下不完整；需要这些功能时，用发布包里的管理器/安装器安装到 `mods\`，或让 6Mods 管理更新。游戏内面板本身不提供更新入口（更新统一由管理器或 `Update.bat` 完成）。6Mods 布局仍可正常显示原生与音频字幕（由 `worker_bundle.txt` 保障）。

## 旧 VISE 副本清理

旧版安装器可能把文件装到 `<runner>\plugins\`。这些文件不会被 ViceHook / OpenSix 加载，但会留在磁盘上。清理方式（先关游戏与启动器）：

```powershell
# 先预览
.\installer\uninstall.ps1 -RunnerPath "<runner 目录>" -LoaderDirectory plugins

# 执行：逐文件 SHA-256 校验备份到 plugins\.disabled，再送入回收站
.\installer\uninstall.ps1 -RunnerPath "<runner 目录>" -LoaderDirectory plugins -Execute

# 或清理所有副本（含 mods 与旧 plugins）
.\installer\uninstall.ps1 -All -Execute
```

`plugins\` 里的其它 Mod 不会被改动。清理后请确认 `mods\GtaNativeSub` 是新的安装版本，并保留原来的 `config.ini` 设置（如需要，可从备份恢复）。

## 资源目录回退

即使 `GtaNativeSub.asi` 被启动器复制到别处，Mod 也会按顺序寻找 `GtaNativeSub\` 资源目录：环境变量 `GtaNativeSubRoot` → ASI 同目录 → ASI 上一级 → 上两级 → `%LOCALAPPDATA%\GtaNativeSub` → `%PROGRAMDATA%\GtaNativeSub`。日志优先写在 ASI 同目录的 `GtaNativeSub.log`，不可写时回退到 `%TEMP%\GtaNativeSub.log`。

音频字幕 worker 按顺序寻找两种布局：`tools\native_subtitles_worker.py` + `gamesub\probe_speech.py`（安装器布局）→ `worker_assets\worker_bundle.txt`（6Mods / OpenSix 等只复制数据文件的布局，必要时兼容 `worker_assets\worker_bundle.zip`）。两种布局都要求 `runtime\python.exe`、`worker_assets\gtasub_subs.pack.sqlite` 与 `catalog.vsc` 存在；缺失日志会同时提示 `.py` 与 bundle 路径。

## 常见冲突与排查

- **旧 `plugins\GtaNativeSub` 残留**：它不会被加载，可能造成“明明装过却没反应”的错觉；按上文清理后再看 `mods\GtaNativeSub.log`。
- **`xinput1_4.dll` 代理冲突**：runner 根目录的 `xinput1_4.dll` 只应由当前选择的一个加载器占用。VISE / ViceHook / OpenSix 的代理不要混放；如果你用 OpenSix/6Mods，保留其 `xinput1_4.dll` 并把 Mod 装在 `mods\`。
- **启动器里的 Mods 开关**：VODKA / 6Mods 可能分开控制原生 mods 与插件目录；确认 `mods\ViceHook.dll` 与 `mods\GtaNativeSub.asi` 都处于启用状态。ScriptHook VI 只加载 `mods\<ModName>\<ModName>.asi`，散落在 `mods\` 根目录的 `.asi` 不会被加载。
- **日志确认启动成功**：查看 `<runner>\mods\GtaNativeSub.log`，应依次出现 `GtaNativeSub 0.5.3 loader=...`、`profile=...`、`translation map loaded: records=...`、`caption bridge: worker layout=...`、`caption bridge started`。`loader=` 会显示实际宿主（`VICE`/`ViceHook`/`OpenSix`/`Standalone/MinHook` 等）。
- **若日志显示 `signature did not uniquely match`**：该分支重编译了游戏并改动了 `subtitle_add` 函数序言，需要新增 profile（见 [`PROFILE.md`](PROFILE.md)），不要强行跳过校验。
- **F8 面板打不开 / 整个 Mod 没反应**：先确认插件是否被加载。看启动器日志（VODKA 在 `%APPDATA%\app.skuza.vodka\logs\launcher.log`）是否写有 `Mod GtaNativeSub: left to ViceHook.dll` 之类的记录，再看 `mods\GtaNativeSub.log` 是否出现。若没有，确认 `mods\ViceHook.dll` / `xinput1_4.dll` 和 `mods\GtaNativeSub.asi` 是否在活动目录；不要再看旧 `plugins\`。
- **有面板但没有音频字幕**：看日志是否有 `caption bridge: worker layout=...` 和 `caption bridge started`；若为 `caption bridge not started: missing ...`，安装器布局需 `tools\` 与 `gamesub\`，6Mods 布局需 `worker_assets\worker_bundle.txt`。`ko` / `pt-BR` 暂无歌词字幕属于上游数据范围，不是故障。

## 能力边界

- 仍要求 Windows 10/11 x64 与 GTA VI 1.0.2.1 对应的游戏镜像（PE 时间戳 `0x6AF783D4`，或包含完全一致的 `subtitle_add` 16 字节序言）。
- 音频字幕桥依赖随包的 `GtaSub.asi` 与 Python 3.12 运行时；同时安装其他音频字幕类 Mod 可能争用同一个探针状态文件。
- VISE `plugins\` 安装方式已移除；仅依赖 VISE 的旧布局不再支持，但仍可使用 ViceHook 提供的 VISE 兼容宿主（如 VODKA + ViceHook）。
- 不修改游戏本体文件，不含绕过反防篡改的内容，仅供单机使用。

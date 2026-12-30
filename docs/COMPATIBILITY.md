# 启动器与加载器兼容性

本 Mod 从 0.5.0 起改为**宿主无关**设计，目标是适配 [PortWatch VI](https://portwatch-vi.xyz/mods/) 上列出的绝大多数 Windows x64 启动器 / 运行器，而不是只支持某一个 runner 的固定目录。

## 四层兼容机制

| 层 | 做法 | 解决的问题 |
|---|---|---|
| 1. 多宿主入口 | `GtaNativeSub.asi` 同时支持 VISE ABI、以及所有导出 `scriptRegister` / `scriptWait` / `getGameBase` 的 GTA V 风格脚本钩子（`ViceHook.dll`、`AudacityHook.dll`、`ScriptHookVI.dll`、`shvi_core.dll`）；还会枚举进程内已加载模块寻找同名三导出 | 不同分支用不同钩子 DLL，甚至把钩子改名 |
| 2. 无宿主自举 | 若 2.5 秒内没有任何脚本宿主注册，工作线程自行枚举进程模块，用 16 字节函数序言定位游戏镜像，直接用 MinHook 安装字幕钩子；`scriptWait` 退化为 `Sleep` | 只有代理 DLL ASI 加载器（`xinput1_4.dll` / `dinput8.dll` / `winmm.dll` / `dxgi.dll`）或手动注入的启动器 |
| 3. 签名自动匹配 | `profiles/scarlett_signature.ini` 使用 `coff_timestamp=*` + `rva=auto`，扫描运行中镜像可执行节中**唯一**匹配的 `subtitle_add` 序言；常规精确 profile 仍优先 | 游戏更新或运行器重编译导致 PE 时间戳 / `SizeOfImage` 变化（如 2026-12-30 `0x0B06D000` → `0x0B073000`） |
| 4. 安装器自动探测 | `install.ps1` / `reinstall.ps1` / `uninstall.ps1` 自动发现 runner、加载器目录和游戏镜像（按 PE 时间戳或函数序言验证）；支持环境变量与 `-SearchRoot` | 59+ 启动器目录结构不一，游戏 exe 名称与路径不同 |

## 兼容矩阵

「加载位置」指 `GtaNativeSub.asi`、`GtaSub.asi` 与 `GtaNativeSub\` 资源目录三者并列的目录。

| 启动器 / 运行器家族 | 常见 runner 可执行文件 | 加载器与目录 | 识别到的宿主 | 状态 |
|---|---|---|---|---|
| VODKA / VODKA Continued / VODKA Launcher / Tequila / Kozaku | `vodka*.exe` | VISE `plugins\`（或旧 `mods\`） | VISE / ViceHook | 已验证（VODKA Continued + ViceHook） |
| LarpCity / Larp / larp-amd / LARPSLOP / CNF-Larp / Larp More Better | `larp*.exe`（常见 `bin\`） | `plugins\`（VISE）或 `mods\`（ViceHook / AudacityHook） | VISE / ViceHook / AudacityHook | 按宿主自动适配 |
| VIctory / ReVIctory / Darner / Scorpion AIO | `victory*.exe`、`revictory.exe`、`darner.exe` | `plugins\` / `mods\` / `VICTORY_MODS_DIR` / `%LOCALAPPDATA%\victory\mods` | VISE / ViceHook / ScriptHookVI | 按宿主自动适配 |
| AmericasLauncher / Ignition / VILauncher / ViceLauncher / MiniXS Launcher / LARP Launcher | 各自构建的 runner | `%LOCALAPPDATA%\AmericasLauncher\sources\<build>\plugins\` 等 | VISE | 支持探测 |
| ScriptHook VI 独立安装 | 任意上述 runner | `mods\GtaNativeSub\`（每个 Mod 一个子目录） | ScriptHookVI | 支持 |
| Aura / DILIH / Jaxe / Sousa / Vesper / Foxhound / JustCity / GIMZZY / Suspect | 各自 exe | `plugins\` 或 `mods\` | VISE / ViceHook | 按宿主自动适配 |
| 任意带代理 ASI 加载器的启动器 | 任意 | `plugins\` 或 `mods\` | 无（MinHook 自举） | 支持，需 `AllowUnknownLoader` 或已有代理 DLL |
| Linux / Proton（PengVIn、VIctory Linux 等） | ELF / `.so` | 不适用 | 不适用 | **不支持**：本包为 Windows x64 ASI + Python 运行时 |

> 「按宿主自动适配」表示代码与安装器已覆盖该路径，但未在该分支实机逐一验证；如果某个分支特有目录未被发现，用 `-RunnerPath` / `-GamePath` / `-LoaderDirectory` 显式指定即可。

## 安装方式

### 方式 A：自动探测（推荐）

解压包后，在包目录打开 PowerShell：

```powershell
# 先预演，不写任何文件
.\installer\install.ps1 -DryRun

# 确认目标无误后正式安装
.\installer\install.ps1
```

也可双击 `installer\安装.bat`。自动探测会依次检查：

1. 环境变量 `VODKA_HOME`、`LARP_HOME`、`VICTORY_HOME`、`DARNER_HOME`、`GTA6_RUNNER_PATH`、`GTANATIVESUB_RUNNER`、`GTA6_GAME_PATH`；
2. `%LOCALAPPDATA%\AmericasLauncher\sources\*` 以及 `VODKA` / `larp` / `LarpCity` / `victory` / `darner` / `ScarlettLauncher` / `ViceLauncher` / `VILauncher` / `Ignition` 等常见目录；
3. `bin\`、`engine\`、`runtime\`、`runner\` 等 runner 子目录；
4. 运行器旁或上两级目录中的 `game_scarlett_master.exe`（以 PE 时间戳 `0x6AF783D4` 或 `subtitle_add` 函数序言校验）。

如果找到多个候选，取 loader 标记最多的一个；要限定范围可加 `-SearchRoot "<启动器目录>"`。

### 方式 B：手动指定

```powershell
.\installer\install.ps1 -RunnerPath "<runner 目录>" -GamePath "<游戏目录>" -LoaderDirectory "<plugins 或 mods>"
```

- VISE：`-LoaderDirectory plugins`
- ViceHook / AudacityHook：`-LoaderDirectory mods`
- ScriptHook VI：`-LoaderDirectory "mods\GtaNativeSub"`
- 只有代理 ASI 加载器、没有上述钩子 DLL：加 `-AllowUnknownLoader`

升级用 `.\installer\reinstall.ps1`（自动备份后清理重装），卸载用 `.\installer\uninstall.ps1`（先备份再移入回收站），两者同样支持免参数自动探测。

### 资源目录回退

即使 `GtaNativeSub.asi` 被启动器复制到别处，Mod 也会按顺序寻找 `GtaNativeSub\` 资源目录：环境变量 `GtaNativeSubRoot` → ASI 同目录 → ASI 上一级 → 上两级 → `%LOCALAPPDATA%\GtaNativeSub` → `%PROGRAMDATA%\GtaNativeSub`。日志优先写在 ASI 同目录的 `GtaNativeSub.log`，不可写时回退到 `%TEMP%\GtaNativeSub.log`。

## 常见冲突与排查

- **`xinput1_4.dll` 冲突**：VISE 的 `xinput1_4.dll` 必须留在 runner exe 旁边，不要被其他加载器的同名代理覆盖。VODKA 0.9.1+ 的 `Install-VISE.cmd` 会把旧 `mods\*.asi` 安全迁移到 `plugins\`；迁移后请删除 `mods\` 里的旧副本，避免加载两次。
- **启动器里的 Mods 开关**：VODKA 0.7.0+ 的 **Mods → VISE** 管 `plugins\`，**Native mods** 管 `mods\`；两个开关互不相关。ScriptHook VI 只加载 `mods\<ModName>\<ModName>.asi`，散落在 `mods\` 根目录的 `.asi` 不会被加载。
- **日志确认启动成功**：查看 `<加载器目录>\GtaNativeSub.log`，应依次出现 `loader=...`、`profile=...`、`translation map loaded: records=...`、`caption bridge started: ...`。`loader=` 会显示实际宿主（`VISE` / `ViceHook` / `AudacityHook` / `ScriptHookVI` / `Standalone/MinHook`）。
- **若日志显示 `signature did not uniquely match`**：说明该分支重编译了游戏并改动了 `subtitle_add` 函数序言，需要为该构建新增 profile（见 [`PROFILE.md`](PROFILE.md)），不要强行跳过校验。
- **F8 面板打不开**：见 [`MANUAL.zh-Hans.md`](MANUAL.zh-Hans.md) 中的热键与输入冲突说明；部分菜单（Kerosene、VISE Menu、ScriptHookVI trainer）也有自己的热键，可在游戏内 F8 面板改绑。

## 能力边界

- 仍要求 Windows 10/11 x64 与 GTA VI 1.0.2.1 对应的游戏镜像（PE 时间戳 `0x6AF783D4`，或包含完全一致的 `subtitle_add` 16 字节序言）。
- 音频字幕桥依赖随包的 `GtaSub.asi` 与 Python 3.12 运行时；同时安装其他音频字幕类 Mod 可能争用同一个探针状态文件。
- 不修改游戏本体文件，不含绕过反盗版的内容，仅供单机使用。

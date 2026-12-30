# 调用与参考的库 / Libraries, APIs & References

本文档说明 GtaNativeSub 运行和构建时**实际调用**的库与系统 API，以及**设计上参考**的项目。每个条目的许可文本都保存在仓库内对应位置；完整来源声明见 [`NOTICE.txt`](../NOTICE.txt)。

This document lists the libraries and system APIs GtaNativeSub **actually calls** at build time and runtime, plus the projects **referenced** in its design. License texts live next to each component in this repository; the full provenance statement is in [`NOTICE.txt`](../NOTICE.txt).

## 1. 运行时依赖 / Runtime dependencies

| 名称 / Name | 版本 / 来源 / Source | 许可 / License | 调用方式与用途 / How it is used |
| --- | --- | --- | --- |
| **GtaSub.asi**（AudioProbe v2） | [GtaSub-Native](https://github.com/k1447266100-alt/GtaSub-Native)，原样分发于 [`third_party/gtaSub/`](../third_party/gtaSub/) | GPL-3.0 | 随宿主加载，hook 游戏的语音/电台查询并写出 `AudioProbe.state / .speech / .lookups / .aim`；GtaNativeSub 的 Python worker 读取这些文件生成音频字幕。 |
| **VISE 宿主 ABI** | 公共头 [`third_party/vise/vise.h`](../third_party/vise/vise.h)，ABI 1.8 | MIT（letilav0） | 插件通过 `VISE_*` 导出函数表获取宿主能力：`hooks`（字幕函数挂钩）、`keyboard`（面板按键）、`pause_menu`（暂停菜单入口）、`log` 等。宿主能力缺失时只降级界面，不影响文本替换；未使用宿主 `overlay_draw`。 |
| **VISE / ViceHook 加载器** | Vodka、ViceHook、LARP（由用户安装） | 各自许可 | 加载 `GtaNativeSub.asi` 与 `GtaSub.asi`；本仓库不包含加载器本体。 |
| **Python 3.12 embeddable runtime** | [`runtime/`](../runtime/)（仅发布包，仓库不跟踪） | PSF License（`runtime/LICENSE.txt`） | 便携解释器运行 `tools/native_subtitles_worker.py`（音频字幕 worker，内含 `sqlite3` 读取 `worker_assets/`）与 `tools/update_checker.py`（版本检查与两阶段更新器，使用标准库 `urllib.request` / `json` / `hashlib` / `zipfile` / `subprocess` / `struct` / `ctypes`）。 |
| **译文库 `data/*.nsr`** | 发布包内 `data/zh-Hans.nsr`（约 275 MB，仓库不跟踪，可用 `tools/build_translation_map.py` 重新生成） | CC BY-SA 4.0（`LICENSE-TRANSLATIONS.md`） | 插件内存映射读取的二进制译文索引；支持精确、规范化、说话人变体与模糊匹配。 |

## 2. 编译期依赖 / Build-time dependencies

| 名称 / Name | 来源 / Source | 许可 / License | 用途 / Use |
| --- | --- | --- | --- |
| **MinHook** | [`third_party/minhook/`](../third_party/minhook/)（源码内置） | BSD 2-Clause（Tsuda Kageyu） | ViceHook 侧指令重定位 hook，用于挂钩 `subtitle_add` 等函数；静态编译进 `GtaNativeSub.asi`。 |
| **MSVC 工具链** | Visual Studio C++ x64（`vswhere` 定位 `vcvars64.bat`） | Microsoft | 编译选项 `/std:c++17 /O2 /MT /W4`，静态链接 CRT，无额外运行时 DLL 依赖。 |

## 3. 调用的 Windows 系统 API / Windows APIs used

| API / 组件 | 用途 / Purpose |
| --- | --- |
| `SetWindowsHookExW(WH_KEYBOARD_LL)` + `CallNextHookEx` | 设置面板打开期间的低层键盘钩子：只吞面板自己使用的按键，松手时成对吞掉释放事件，面板关闭即卸载。 |
| `GetAsyncKeyState` | 安装钩子时初始化按键按住状态，避免长按热键打开面板时把重复误判为新的按下。 |
| `GetTickCount64` | 导航键长按 40 ms 节流与按键回声去重。 |
| `GetForegroundWindow` / `GetWindowThreadProcessId` | 仅当游戏窗口在前台时拦截按键；Alt+Tab / Alt+F4 等组合放行。 |
| GDI+（`GdiplusStartup`、`Graphics` / `GraphicsPath`、`LinearGradientBrush`、圆角矩形与渐变画刷、`Font` / `DrawString`、描边 `Pen`） | 自绘设置面板与原生风格音频字幕（粗体、粗描边、柔和阴影、无背景条，`src/overlay.cpp`）。 |
| 分层窗口 `UpdateLayeredWindow` / `CreateWindowExW`（`WS_EX_LAYERED` / `WS_EX_TRANSPARENT` / `WS_EX_TOPMOST` / `WS_EX_NOACTIVATE` / `WS_EX_TOOLWINDOW`） | 透明点击穿透的叠加窗口承载 GDI+ 绘制，不抢焦点。 |
| Win32 文件/内存映射（`CreateFileW`、`CreateFileMappingW`、`MapViewOfFile`） | 读取约 275 MB 的 `.nsr` 译文库、profile 与 `AudioProbe.*` 状态文件。 |
| `CreateProcessW` / `CreateJobObjectW` / `AssignProcessToJobObject` | 启动并管理随包 Python worker 进程：stdout/stderr 重定向到 `bridge_worker.log`，插件卸载或退出时结束工作进程；`src/update.cpp` 亦用 `CreateProcessW` + `WaitForSingleObject` 在后台线程调用 `tools/update_checker.py`。 |
| `OpenProcess` / `GetExitCodeProcess`（更新器 Python `ctypes`） | 等待游戏进程退出后再安装已校验的更新包，避免覆盖正在使用的 `GtaNativeSub.asi` 与 `data\*.nsr`。 |
| 线程与同步（`CreateThread`、`InitializeCriticalSection` / `EnterCriticalSection`、`Interlocked*`） | 初始化与设置面板画线程、日志与菜单互斥。 |
| 导入库 `gdiplus.lib` / `user32.lib` / `gdi32.lib` | `#pragma comment(lib, ...)` 显式链接（`src/overlay.cpp`）；其余为 MSVC 默认的 `kernel32.lib` 等系统导入库。 |

## 4. 参考的设计与实现 / Referenced projects & designs

| 项目 / 项目文档 | 参考内容 / What was referenced |
| --- | --- |
| [k1447266100-alt/GtaSub-Native](https://github.com/k1447266100-alt/GtaSub-Native) | ASI 加载方式、`AudioProbe` 文件格式（`.state/.speech/.lookups/.aim`）与音频字幕的整体思路；其 `GtaSub.asi` 被原样复用为探针（旧 `GtaSubNative.exe` 悬浮层不包含）。 |
| [liusihang/Veyra-LocalizationPlus](https://github.com/liusihang/Veyra-LocalizationPlus)、[liusihang/GTAVI-LocalizationPlus-Translations](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations) | 简体中文译文数据来源（提交 `f2023929`，打包修订 `2026.12.27-f2023929`）；本项目用 `tools/build_translation_map.py` 生成 `.nsr` 索引，并用同一来源派生 `worker_assets` 的字幕 cue 数据。0.4.9 起「更新」页手动查询该仓库 `releases/latest` 对比译文版本，并由用户确认后获取 `pack.<locale>.zip` 重建索引。 |
| [renyoutianming/GTAVI-NativeSubtitles](https://github.com/renyoutianming/GTAVI-NativeSubtitles) Releases API | 0.4.9 起「更新」页手动查询本仓库 `releases/latest`，对比 `NOTICE.txt` 版本与资产 SHA256 digest，由用户确认后下载；0.5.2 起独立更新脚本 `Update.bat` 同样只请求该 API 与 release 资产域名，并支持 `-Proxy` / `[update] proxy` 代理。 |
| [TsudaKageyu/minhook](https://github.com/TsudaKageyu/minhook) | hook 库源码与许可（BSD 2-Clause）。 |
| VISE 公共 ABI（letilav0） | `third_party/vise/vise.h` 定义的宿主能力表与版本规则。 |
| Rockstar Games 原生字幕行为观察 | 原生对白字幕的字体/描边/说话人格式（`说话人: 文本`）作为自绘音频字幕的视觉基准；未使用任何游戏资源文件。 |

## 5. 明确未使用 / Explicitly not used

- 未调用宿主 `overlay_draw`：0.4.1 起设置面板与音频字幕全部由插件自绘（GDI+ 分层窗口）。
- 未链接、未捆绑任何游戏 DLL、游戏可执行文件或游戏资源；profile 仅包含静态分析得到的地址与校验信息。
- 无后台联网或自动更新：译文库热切换只在本地 `data/*.nsr` 之间进行；0.4.9 起只有玩家在「更新」页主动点击「立即检查更新」/「是，立即下载」时才请求 GitHub HTTPS（`api.github.com` 与 GitHub release 资产域名），并校验 SHA256；`Update.bat` 也只在用户运行时访问 GitHub。
- 未包含 GtaSub-Native 的旧悬浮层（`GtaSubNative.exe`、`GameSub/`）。

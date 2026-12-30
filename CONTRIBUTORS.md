# 贡献者 / Contributors

本文件列出对 GtaNativeSub 有直接贡献的人与项目。第三方组件与参考实现的许可文本见 [`docs/REFERENCES.md`](docs/REFERENCES.md) 与 [`NOTICE.txt`](NOTICE.txt)。

This file lists the people and projects that contributed to GtaNativeSub. License texts of third-party components and reference implementations are in [`docs/REFERENCES.md`](docs/REFERENCES.md) and [`NOTICE.txt`](NOTICE.txt).

## 项目维护 / Project maintainers

| 角色 / Role | 名称 / Name | 贡献 / Contributions |
| --- | --- | --- |
| 作者、维护者 / Author & maintainer | **任由天明** ([@renyoutianming](https://github.com/renyoutianming)) | 项目发起与维护；插件源码（字幕替换 hook、音频字幕桥、设置面板与低层键盘钩子）；构建、安装、卸载、重装、在线更新、打包脚本；单元与集成测试；文档与发布。 |
| AI 编程助手 / AI coding assistant | **WorkBuddy**（TeleAgent） | 结对实现与审查：0.4.x 面板与分类样式、键盘输入状态机与钩子修复、集成测试、打包部署与多语言文档。 |

## 译文与社区 / Translations & community

| 贡献 / Contribution | 署名 / Credit | 许可 / License |
| --- | --- | --- |
| 简体中文译文数据（`data/zh-Hans.nsr`，1,266,671 条）与术语/校对 | **LocalizationPlus 译文贡献者** — 上游仓库 [liusihang/Veyra-LocalizationPlus](https://github.com/liusihang/Veyra-LocalizationPlus)、[liusihang/GTAVI-LocalizationPlus-Translations](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations)，提交 `f2023929` | CC BY-SA 4.0（见 [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md)） |
| 音频字幕包的 cue 数据（`worker_assets/`） | 由上述译文来源派生 | 同上；游戏原始文本不在此许可范围内 |
| 面板界面、安装向导与更新程序的 12 种语言文案 | 本项目自有代码，WorkBuddy 协助翻译与校验 | GPL-3.0-only |

## 上游项目与第三方库 / Upstream projects & third-party libraries

| 项目 / Project | 作者 / Author | 用途 / Use | 许可 / License |
| --- | --- | --- | --- |
| [GtaSub-Native](https://github.com/k1447266100-alt/GtaSub-Native)（`GtaSub.asi`，AudioProbe v2） | k1447266100-alt 及贡献者 | 音频探针：把游戏语音/电台查询写入 `AudioProbe.*`；VISE/ViceHook 的 ASI 加载方式亦参考该项目。`GtaSub.asi` 原样分发。 | GPL-3.0（[`third_party/gtaSub/LICENSE`](third_party/gtaSub/LICENSE)） |
| [MinHook](https://github.com/TsudaKageyu/minhook) | Tsuda Kageyu 及贡献者 | ViceHook 侧指令重定位 hook（`third_party/minhook/`）。 | BSD 2-Clause |
| VISE 公共 C ABI 头（`third_party/vise/vise.h`） | letilav0 | 插件与 VISE 宿主之间的唯一 ABI 边界。 | MIT |
| Python 3.12 embeddable 运行时（`runtime/`） | Python Software Foundation | 运行音频字幕 worker（`tools/native_subtitles_worker.py`），内置 sqlite3。 | PSF License（`runtime/LICENSE.txt`） |
| MSVC / Windows SDK | Microsoft | C++17 编译（`/std:c++17 /O2 /MT /W4`），以及 Win32 / GDI+ 系统 API。 | 系统组件，不随仓库分发源码 |

## 如何贡献 / How to contribute

1. Fork 本仓库并从 `main` 建分支；
2. 改动后运行 `.\build.ps1 -Test`（编译 + 单元测试 + 八组集成测试）与 `python tests\test_bridge.py`（音频桥）；
3. 在 Pull Request 中说明改动点、测试结果与是否需要更新 `README` / `NOTICE` / 版本号；
4. 提交即表示同意以 GPL-3.0-only 授权你的代码贡献；译文贡献按 CC BY-SA 4.0 并保留署名。

1. Fork the repository and branch off `main`.
2. Run `.\build.ps1 -Test` (build + unit tests + eight integration test groups) and `python tests\test_bridge.py` (audio bridge).
3. Describe the change, test results, and whether `README` / `NOTICE` / version bumps are needed in the pull request.
4. By submitting you agree to license code contributions under GPL-3.0-only; translation contributions are CC BY-SA 4.0 with attribution retained.

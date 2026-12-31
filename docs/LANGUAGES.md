# 字幕语言与完成度 / Subtitle languages and completion

数据来源：**LocalizationPlus** 上游仓库
[`liusihang/GTAVI-LocalizationPlus-Translations`](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations)
的 **v1.5.0** 发布索引（`index.json`，生成时间 `2026-12-29T02:10:59Z`，
上游提交 `6388ba88d137e9e74c540c3f509a315f77d9c8ef`）。
本页数字由 `installer/languages.json` 保存，管理器与安装包直接读取该文件。

## 参考库规模

| 分类 | 参考条数 |
| --- | ---: |
| 广播和播客（`radio`） | 33,728 |
| 音乐和歌词（`music`） | 36,213 |
| NPC 对话（`npc`） | 82,134 |
| 警用无线电（`police_unified`） | 1,114,648 |
| **合计** | **1,266,723** |

## 已发布语言包（5 种）

| 语言 | 代码 | 总体完成度 | 广播/播客 | 音乐/歌词 | NPC 对话 | 警用无线电 | 说明 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| 简体中文 | `zh-Hans` | **100%** | 100% | 100% | 100% | 100% | 维护完整；随安装包内置 |
| 繁體中文 | `zh-Hant` | **100%** | 100% | 100% | 100% | 100% | 维护完整；可在管理器中安装 |
| Русский | `ru` | **99.96%** | 100% | 100% | 99.39%（缺 503） | 99.99%（缺 58） | 可在管理器中安装 |
| 한국어 | `ko` | **97.14%** | 100% | 0%（未收录） | 100% | 100% | 暂无歌词字幕；可在管理器中安装 |
| Português (Brasil) | `pt-BR` | **97.14%** | 99.89%（缺 38） | 0%（未收录） | 100%（缺 2） | 100% | 暂无歌词字幕；可在管理器中安装 |

> 总体完成度按上游索引的 `approved / 1,266,723` 计算。`ko` 与 `pt-BR` 的上游发布包
> 只包含广播/播客、NPC 对话与警用无线电，因此音乐歌词分类为 0%；
> `ru` 已有完整歌词；`zh-Hans` / `zh-Hant` 四类齐全。
> NSR 索引只写入 `src` 与译文都非空的 cue。上游每个含歌词的语言包都有 52 条音乐 cue
> 只有译文、没有原文，因此不会写入 NSR，但音频字幕包仍会收录。实际记录数为：
> zh-Hans 1,266,671（音频包 1,266,723）、zh-Hant 1,266,671（1,266,723）、
> ru 1,266,110（1,266,162）、ko 1,230,510（1,230,510，无歌词）、
> pt-BR 1,230,470（1,230,470，无歌词）。

## 尚未发布语言包（开放社区贡献）

上游语种注册表还开放了以下语言，但当前 v1.5.0 **没有可下载的发布包**，完成度为 0%：

- `es` — Español
- `es-419` — Español (Latinoamérica)
- `ja` — 日本語
- `fr` — Français
- `de` — Deutsch
- `ar` — العربية
- `fa` — فارسی

这些语言需要社区贡献并通过上游构建/发布后才会出现在管理器的可安装列表中。
贡献方式见上游仓库的 [CONTRIBUTING.md](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations/blob/main/CONTRIBUTING.md)。

## 本 Mod 如何使用这些语言

- **原生对白字幕**：把译文构建为 `GtaNativeSub\data\<locale>.nsr`，插件按 `config.ini`
  的 `locale` / `database` 加载；游戏内 F8 面板的「翻译语言」可以在已安装的
  `data\*.nsr` 之间切换。
- **音频字幕（电台、歌词、路人、警频）**：由 `worker_assets\gtasub_subs.pack.sqlite`
  提供 cue 数据。管理器在安装语言时会根据上游 `pack.<locale>.zip` 生成对应语言的
  `worker_assets\packs\gtasub_subs.<locale>.pack.sqlite`，并把选中的语言写入
  `worker_assets\gtasub_subs.pack.sqlite`；因此音频字幕也会跟随管理器选择的语言。
  `ko` / `pt-BR` 没有歌词 cue，歌词字幕不会出现；其余分类正常。
- **来源标注（`说话人: 内容`）**：音频字幕的来源标签跟随当前字幕语言（`config.ini`
  的 `locale`）本地化，例如 zh-Hans 的 `歌词` / `路人` / `警员` / `调度员` / `空中调度`，
  English 的 `Lyrics` / `Passerby` / `Officer` / `Dispatcher` / `Air dispatch`，
  한국어 的 `가사` / `행인` / `경찰관` / `상황실` / `항공 관제`；电台名保持游戏内原名。
  切换翻译语言后下一条字幕即使用新语言标签。每个分类可在样式页用「来源标注」开关
  （`label_<category>`）单独关闭。
- **默认语言**：安装包内置简体中文（`zh-Hans`）的 `.nsr` 与音频包，无需联网即可使用。
  其他语言可在管理器的「字幕语言」页从上游下载（经代理/系统代理，SHA256 校验），
  或用「从本地语言包安装…」导入 `pack.<locale>.zip`。
- **手动安装**：把上游 `pack.<locale>.zip` 解压后，其 `<locale>/*.sqlite` 目录可交给
  `tools/install_language.py --pack <zip>` 处理；脚本会构建 NSR 与音频包并更新
  `config.ini`，避免手动改路径。
- **更新时保留**：通过管理器/安装器更新、修复 Mod，或使用游戏内更新器时，已安装的
  其它字幕语言（`data\<locale>.nsr`）、各语言音频包（`worker_assets\packs\`）、
  下载缓存与当前语言都会保留；新包只替换内置的简体中文数据并把 `packs\gtasub_subs.zh-Hans.pack.sqlite`
  刷新到新版本。

## 复现方法

```powershell
# 查看随包的元数据
Get-Content .\installer\languages.json -Raw

# 直接下载官方语言包并安装到已安装的 Mod（经代理；示例：俄语）
.\runtime\python.exe .\tools\install_language.py --root "<loader>\mods\GtaNativeSub" `
  --locale ru --download --proxy http://127.0.0.1:7890 --activate --json

# 或者用本地已下载的 pack.ru.zip（不做官方哈希校验，适合离线/自建包）
.\runtime\python.exe .\tools\install_language.py --root "<loader>\mods\GtaNativeSub" `
  --locale ru --pack ".\pack.ru.zip" --activate --json

# 查看已安装语言与当前语言；只切换已安装语言（不下载/不重建）
.\runtime\python.exe .\tools\install_language.py --root "<loader>\mods\GtaNativeSub" --status --json
.\runtime\python.exe .\tools\install_language.py --root "<loader>\mods\GtaNativeSub" --locale zh-Hans --activate-only --json
```

`--catalog` 省略时脚本会依次查找同级的 `installer\languages.json` 与可执行文件目录的
`installer\languages.json`；在已安装目录中通常无需显式传入。`--activate` 会让所选语言
同时成为原生字幕语言（`config.ini` 的 `locale` / `database`）与音频字幕语言
（active `worker_assets\gtasub_subs.pack.sqlite`）。

上游发布页与校验文件：

- 最新发布：<https://github.com/liusihang/GTAVI-LocalizationPlus-Translations/releases/latest>
- 索引：`index.json`、校验：`SHA256SUMS.txt`

译文内容按 **CC BY-SA 4.0** 授权，署名 **LocalizationPlus translation contributors**；
游戏原文、歌词等第三方内容归原权利人所有。详见 [`LICENSE-TRANSLATIONS.md`](../LICENSE-TRANSLATIONS.md)。

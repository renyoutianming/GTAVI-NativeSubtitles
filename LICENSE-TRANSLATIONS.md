# Licensing / 许可说明

This repository uses strong copyleft licensing for its own code and community-contributed text.

本仓库对自有代码与社区原创译文采用相应的共享许可。

| Material / 内容 | License / 许可 |
| --- | --- |
| Project-authored software, scripts, GitHub workflows and documentation / 项目自有代码、脚本、工作流及文档 | **GNU GPL v3.0-only** — [LICENSE](LICENSE) |
| Original text contributed by community translators, including their original translations and community glossary entries / 贡献者拥有权利的原创译文及社区术语内容 | **Creative Commons Attribution-ShareAlike 4.0 International (CC BY-SA 4.0)** — [legal code](https://creativecommons.org/licenses/by-sa/4.0/legalcode.en) |

Under CC BY-SA 4.0, redistribution and adaptations of licensed translations require attribution and share-alike licensing. Contributors grant this license **only for rights they hold** in their original contributions; a translation made with AI assistance follows the same rule to the extent the contribution is copyrightable.

CC BY-SA 4.0 要求对获授权内容的再分发及改编保留署名，并按相同方式共享。贡献者仅对自己享有权利的原创部分授予许可；使用 AI 辅助翻译时同样以实际享有的权利为限。

**Third-party source material is excluded.** Game dialogue, transcripts, lyrics, names, and other third-party source/reference text within `catalog/`, `worksheets/`, `glossary/official/`, generated language packs, and related data remain subject to their respective rights holders. Neither license grants rights to that underlying material.

**第三方原始内容不在授权范围内。** `catalog/`、`worksheets/`、`glossary/official/`、生成的语言包及相关资料中涉及的游戏对白、听写原文、歌词、名称和其他第三方内容，仍归各自权利人管理。上述许可不对这些原始内容授予额外权利。

## 译文来源 / Translation source

本仓库随发布包分发的简体中文译文数据（`GtaNativeSub\data\zh-Hans.nsr`，以及由同一来源派生的 `worker_assets\` 音频字幕 cue 数据）来源于以下开源社区项目，并非本仓库原创：

The Simplified Chinese translation data shipped in the release package (`GtaNativeSub\data\zh-Hans.nsr`, and the `worker_assets\` audio cue data derived from the same source) originates from the following open-source community projects and is **not** original content of this repository:

| 来源 / Source | 地址 / URL |
| --- | --- |
| liusihang/Veyra-LocalizationPlus | <https://github.com/liusihang/Veyra-LocalizationPlus> |
| liusihang/GTAVI-LocalizationPlus-Translations | <https://github.com/liusihang/GTAVI-LocalizationPlus-Translations> |

- 上游提交 / upstream commit: `f202392936c87b61f980f1346de8f85219060a0e`
- 打包修订 / pack revision: `2026.12.27-f2023929`
- 署名 / attribution: **LocalizationPlus translation contributors**
- 生成方式 / produced by: `tools/build_translation_map.py` → `data/zh-Hans.nsr`（1,266,671 条已审定记录 / approved records）

再分发与改编须按 CC BY-SA 4.0 保留上述署名并同样许可；游戏原文、歌词与名称等第三方原始内容不在此授权范围内。Redistribution and adaptations must retain the attribution above under CC BY-SA 4.0; third-party source text such as game dialogue, lyrics and names is excluded.

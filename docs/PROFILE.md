# 为新的游戏构建制作 profile

`profiles/` 里每个 `.ini` 描述一件事：**在什么样的游戏镜像里，挂钩哪个函数，怎么确认没认错函数**。

游戏更新后 PE 时间戳会变，旧 profile 不再匹配，插件会保留原文并在日志里说明原因。此时需要为本构建补一个 profile，整个过程不需要改代码。

## 三个必须同时成立的条件

| 条件 | 来源 | 作用 |
| --- | --- | --- |
| PE 时间戳 + 镜像大小 | 可执行文件头 | 确认是同一个构建 |
| 函数首字节（`expected`） | 目标函数入口 | 确认该 RVA 处确实还是那个函数（防止更新后误钩） |
| 调用方 RVA（`callers`） | 调用该函数的字幕代码 | `text_lookup` 型必需，避免动到菜单/UI 文本 |

任一条件不满足：不挂钩，保留原文，日志写明是哪一条。

## 步骤

### 1. 读取构建身份

```powershell
python tools\inspect_game.py "D:\Games\Grand Theft Auto V\GTA5.exe"
```

输出包含 `timestamp`、`image_size` 和节表，可用来确认镜像结构。

### 2. 确认要钩的函数

在反汇编器（IDA / Ghidra / x64dbg）里定位字幕相关函数，二选一：

- **`subtitle_add`（推荐）**：字幕入队函数，签名形如 `int f(void* manager, uint32_t duration, const char* utf8_text)`，第三个参数就是要替换的文本。它本身只服务字幕，不需要调用方过滤。
- **`text_lookup`**：通用的文本查表函数，返回 `const char*` 或 `const char16_t*`。因为菜单、道具名也会走它，必须配 `callers`（字幕调用点的返回地址 RVA），否则会替换到不该替换的地方。

判断要点：`subtitle_add` 的第三参数是文本指针、第二参数是时长（毫秒级）；`text_lookup` 返回文本指针而不写入出参。

### 3. 生成 profile

```powershell
python tools\inspect_game.py "D:\Games\Grand Theft Auto V\GTA5.exe" `
  --build game_scarlett_master `
  --kind subtitle_add `
  --rva 0x027F76F0 `
  --arguments 3 `
  --encoding utf8_ptr `
  --output profiles\game_scarlett_master_6AF783D4.ini
```

工具会写入：

- `[identity]`：`build`、`coff_timestamp`、`image_size`（取自镜像本体）；
- `[hook]`：`kind`、`rva`、`expected`（从镜像里读出的前 8–32 字节）、`arguments`、`encoding`；
- `[callers]`：按 `--callers` 填写的返回地址 RVA。

`--build` 建议用可执行文件名，`*` 表示只靠时间戳匹配。生成的 `.ini` 已存在时需加 `--force` 覆盖。

### 4. 取调用方 RVA（仅 `text_lookup`）

1. 在调试器里给目标函数下断点；
2. 游戏中触发一句字幕；
3. 命中断点后取调用栈上一层的返回地址，减去镜像基址，得到 RVA；
4. 把若干条字幕调用点的 RVA 用逗号或空格填入 `[callers] rvas=`。

`subtitle_add` 型可以留空，表示该函数的所有调用都允许。

### 5. 本地校验

```powershell
# 编译并跑全部测试
.\build.ps1 -Test

# 安装/卸载/重装夹具测试（会受“游戏或启动器运行中禁止操作”限制，跑前先关启动器）
.\tests\test_installer.ps1
```

集成测试里的 `--bad-profile` 用例专门验证“构建不匹配时不挂钩”，可作为模板参考。

### 6. 实机验证

把新 profile 放到 `<runner>\plugins\GtaNativeSub\profiles\`（或放进仓库 `profiles/` 后重新打包再安装），启动游戏，看 `<runner>\plugins\GtaNativeSub.log`：

```text
profile=game_scarlett_master_6AF783D4.ini kind=subtitle_add lookup_rva=0x27f76f0 ...
native subtitle hook installed; fuzzy=1 threshold=0.920 margin=0.030 any_caller=0
stats calls=1204 replaced=1187 ...
```

`replaced` 应该随字幕推进增长；`calls` 增长而 `replaced` 为 0，说明命中了函数但没匹配到译文，检查 `locale`、译文库与 `log_matches` 输出。

### 7. 同步安装器（适配新构建时必做）

安装器为了“装错版本”直接失败，写死了三处与构建相关的内容，换构建时要一起改：

| 位置 | 内容 |
| --- | --- |
| `installer/install.ps1` | 游戏 exe 路径 `game/game_scarlett_master.exe`、profile 文件名 `game_scarlett_master_6AF783D4.ini` |
| `installer/package.ps1` | 发布包名后缀 `-scarlett-6AF783D4` |
| `tests/test_installer.ps1` | 夹具里引用的 profile 文件名 |

安装时会再读一次游戏 exe 的 PE 时间戳与 profile 对比，两者不一致直接拒绝安装——这是故意的，避免把旧构建的 hook 地址用到新构建上。

## 字段速查

| 字段 | 取值 | 说明 |
| --- | --- | --- |
| `identity.build` | 字符串或 `*` | VISE 报告的构建名；`*` 表示只靠时间戳 |
| `identity.coff_timestamp` | `0x` 十六进制 | 必填，0 不接受 |
| `identity.image_size` | `0x` 十六进制或留空 | 留空表示不校验 |
| `hook.kind` | `text_lookup` / `subtitle_add` | 决定替换返回值还是第三参数 |
| `hook.rva` | `0x` 十六进制 | 函数入口相对镜像基址的偏移 |
| `hook.expected` | 8–32 个十六进制字节 | 首字节校验 |
| `hook.arguments` | 1–4 | `text_lookup` 的参数个数；`subtitle_add` 固定 3 |
| `hook.encoding` | `utf8_ptr` / `utf16_ptr` | `subtitle_add` 固定 `utf8_ptr` |
| `callers.rvas` | 逗号/空格分隔的 RVA | `text_lookup` 未填时需 `allow_any_caller=1`，仅诊断用 |

## 排查

| 日志 | 原因 |
| --- | --- |
| `no profile for this build` | 没有匹配时间戳/大小的 profile，或 profile 字段非法 |
| `hook expected-byte check failed at RVA=...` | `rva` 对了但函数变了，或 `rva` 写错 |
| `hook RVA is outside target image` | `rva` 超出镜像范围 |
| `text_lookup profile has no subtitle callers` | 缺 `[callers]` 且未开启 `allow_any_caller` |
| `VISE register_hook failed: ...` | 宿主不支持 hooks 能力，或该函数首指令无法搬迁（日志会说明） |

> AI生成

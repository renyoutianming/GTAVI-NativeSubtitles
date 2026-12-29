# GtaNativeSub

**简体中文** · [**English**](README.en.md) · [繁體中文](README.zh-Hant.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md)

Replace the **native dialogue subtitles** of *Grand Theft Auto VI* (Scarlett, build `game_scarlett_master.exe` PE timestamp `0x6AF783D4`) with translations — by changing the text the game itself renders, not by drawing a second HUD on top of it.

Current release: **v0.4.8** → [Download the release package](https://github.com/renyoutianming/GtaNativeSub/releases/latest)

> This is a single-player text-replacement mod. It is not affiliated with or endorsed by Rockstar Games or Take-Two Interactive, ships no game executable or game resource files, and must not be used in multiplayer / anti-cheat environments.

## Purpose — what it does and why

GtaNativeSub is an **ASI plugin** loaded by a VISE-compatible host (Vodka-style runner `plugins\`, or ViceHook / LARP `mods\`). It has two halves:

1. **Native subtitle replacement.** The plugin hooks the game's subtitle text function and swaps the returned text (or the third argument) with the matching entry from a packed translation index (`data\*.nsr`). When a line is not in the index, or the build/profile does not match, the original game text is returned untouched. Because only the text changes, the native font, outline, timing and `Speaker: text` format stay exactly as shipped by the game.
2. **Audio caption bridge.** Radio hosts, song lyrics, nearby pedestrian chatter and police dispatch have no native dialogue subtitles. A bundled portable Python worker (`tools\native_subtitles_worker.py`) reads the `AudioProbe.state / .speech / .lookups` files written by the unmodified `GtaSub.asi` audio probe, resolves them against packed cue data (`worker_assets\`), and turns them into captions. By default (`caption_render=overlay`) the plugin draws them itself in a native-dialogue style — bold text, thick outline, soft shadow, no background bar, separately coloured speaker name — or with `caption_render=native` queues them through the game's own `subtitle_add` and subtitle manager.

Everything is configurable in-game without restarting: press **F8** (rebindable) or pick **GtaNativeSub 字幕设置** in the pause menu.

## Features

- **Text-level replacement**: no HUD overlay, no duplicate subtitle line; native typography preserved.
- **Six caption categories** mirroring the translation library: Radio & podcasts, Music & lyrics, NPC dialogue, Police radio, Mile Zero (base & military radio), Police report supplement.
- **Per-category control**: show/hide, placement (`bottom` native position / `top` / `left` / `right` side column), font scale (60–180%) and speaker / text / outline colours — each category independently.
- **Adjustable placement ranges**: top Y, bottom Y, side Y, side column max width and edge inset, all as percentages of the game window.
- **Speaker prefixes** matching native dialogue: station name for radio hosts, dispatcher / air dispatch / officer for police radio; lyrics and pedestrian chatter have no prefix.
- **Self-drawn settings panel** (GDI+ layered window) localised into **12 languages**: zh-Hans, zh-Hant, en, ja, ko, ru, es, pt, fr, de, it, pl. `menu_language=auto` follows the active translation library's locale; display language and translation language are independent.
- **Live translation library switch**: cycle every `data\*.nsr` found next to the plugin and apply it on the fly (`locale` / `database` written back to `config.ini`).
- **Custom panel hotkey**: default **F8**, rebindable in the panel; while the panel is open a low-level keyboard hook (`WH_KEYBOARD_LL`) swallows **only** the keys the panel consumes (arrows, Enter, Esc, Backspace, Tab, current hotkey; every key while capturing a new hotkey) so WASD, typing and other keys still reach the game. Releases stop long-press repeats immediately.
- **Safe fallbacks everywhere**: wrong build, failed first-byte check, unparsable text, missing translation — the original text is shown and the reason is logged.
- **Verified installer / uninstaller / reinstaller** (dry-run by default, SHA-256 per file, Recycle Bin on removal) and a reproducible build with tests.

## Requirements

| Item | Requirement |
| --- | --- |
| OS | Windows 10/11 x64 |
| Loader | A VISE-compatible host (e.g. a Vodka-style runner, installs to `plugins\`), or a ViceHook / LARP native `mods\` directory (`install.ps1 -LoaderDirectory mods`) |
| Game | `<game>\game\game_scarlett_master.exe` whose PE timestamp matches the bundled profile |
| Host capabilities | `hooks` (required for subtitle replacement); `keyboard` and `pause_menu` enable the in-game panel and pause-menu entry. The panel and default overlay captions are drawn by the plugin itself and do not rely on host `overlay_draw`. |
| Fonts | The game must provide Chinese glyphs, otherwise translated lines show as boxes |

## Install

Download `GtaNativeSub-0.4.8-scarlett-6AF783D4.zip` from [Releases](https://github.com/renyoutianming/GtaNativeSub/releases/latest) and either:

```powershell
# Dry run first: verifies loader, game build, package integrity and lists target paths
.\installer\install.ps1 -RunnerPath "<runner directory>" -GamePath "<game directory>" -DryRun

# Install into a VISE runner's plugins\ directory
.\installer\install.ps1 -RunnerPath "<runner directory>" -GamePath "<game directory>"

# Or into a ViceHook / LARP mods\ directory
.\installer\install.ps1 -RunnerPath "<runner directory>" -GamePath "<game directory>" -LoaderDirectory mods
```

or copy manually so the layout below ends up next to the loader DLL:

```text
<loader>\
  GtaNativeSub.asi
  GtaSub.asi                      audio probe (writes AudioProbe.*)
  GtaNativeSub\
    config.ini  NOTICE.txt  LICENSE  LICENSE-TRANSLATIONS.md
    data\zh-Hans.nsr              translation index (~275 MB)
    profiles\*.ini                game-build profiles
    runtime\                      portable Python 3.12 runtime
    tools\native_subtitles_worker.py
    gamesub\probe_*.py
    worker_assets\                gtasub_subs.pack.sqlite, catalog.vsc, probe_map.sqlite, radio_stations.json
```

The plugin locates its config, translation index, profile and `AudioProbe.*` relative to the ASI folder, so this layout must be kept and `GtaSub.asi` must sit beside `GtaNativeSub.asi`.

Uninstall with `.\installer\uninstall.ps1 -RunnerPath "<runner>"` (preview) and add `-Execute` to back up, verify and move only GtaNativeSub's files to the Recycle Bin. Upgrade with `.\installer\reinstall.ps1 -RunnerPath "<runner>" -GamePath "<game>" -Execute`.

## Using the in-game panel

Open with **F8** (default, rebindable) or the **GtaNativeSub 字幕设置** pause-menu entry.

| Key | Action |
| --- | --- |
| `Tab` / `Shift+Tab` | Switch between the four tabs: General → Categories → Placement → Panel (each tab remembers its cursor) |
| `↑` / `↓` | Select a row (wraps) |
| `←` / `→` | Adjust a value or toggle; on a category row cycles its placement; in the style page adjusts placement, font size and the three colours. Hold to repeat, release stops at once |
| `Enter` | Confirm; on a category row opens its style page; on the hotkey row starts capturing a new key; runs maintenance actions |
| `Esc` / `Backspace` | In a style page: back to the category list; while capturing: cancel capture; on any top-level tab: close the panel and release the keyboard hook |
| Current hotkey (default `F8`) | Toggle the panel |

The **Categories** tab shows each category with its switch and a `placement · font size` summary (e.g. `Top · 100%`); `Enter` opens the style page with show switch, position, font size and speaker / text / outline colours (colour rows preview a swatch).

## Configuration

`<loader>\GtaNativeSub\config.ini` (all settings can also be changed live from the panel and are written back line by line, keeping comments and unknown keys):

```ini
[settings]
enabled=1
fuzzy=1
fuzzy_threshold=0.92
fuzzy_margin=0.03
allow_any_caller=0
log_matches=0
locale=zh-Hans
database=data\zh-Hans.nsr
bridge=1
caption_render=overlay
menu_language=auto
menu_hotkey=F8
```

Per-category keys: `show_<category>`, `pos_<category>` (`bottom|top|left|right`), `scale_<category>` (60–180), `speaker_color_<category>`, `text_color_<category>`, `outline_color_<category>`, with categories `radio`, `music`, `npc`, `police`, `military`, `police_report`. Placement ranges: `top_y`, `bottom_y`, `side_y`, `side_width`, `side_inset`.

The full Chinese manual in [`README.md`](README.md) documents every key, the complete panel reference, logging, troubleshooting, profile details and tests.

## Build from source

Requires Visual Studio C++ x64 (`vswhere` must find `vcvars64.bat`). The repository tracks source, scripts, tests, docs and small third-party sources; the large binaries and data (`data\*.nsr` ≈ 275 MB, `worker_assets\` ≈ 290 MB, `runtime\` ≈ 22 MB) are distributed only inside the release ZIP.

```powershell
# 1. Get the large assets from the release ZIP (GtaNativeSub\data, worker_assets, runtime)
#    and place them at the same paths in the repository root.
#    Alternatively regenerate the translation index (~275 MB) with:
#      runtime\python.exe tools\build_translation_map.py ...

.\build.ps1 -Test          # compile + unit tests + 8 integration test groups
.\build.ps1                # compile only
.\build.ps1 -TestOnly      # run tests only
.\installer\package.ps1    # assemble dist\GtaNativeSub-<version>-scarlett-6AF783D4.zip
.\runtime\python.exe tests\test_bridge.py   # audio bridge worker tests
```

Output: `dist\GtaNativeSub.asi` and the release ZIP. Flags: `/std:c++17 /O2 /MT /W4`, static CRT, no external runtime DLLs beyond Windows and the bundled Python runtime.

## Libraries, APIs and references

GtaNativeSub calls or references the following (full table with links and licenses in [`docs/REFERENCES.md`](docs/REFERENCES.md)):

| Component | Author / Source | License | Role |
| --- | --- | --- | --- |
| VISE public C ABI (`vise.h`, ABI 1.8) | letilav0 | MIT | Host capability table (`hooks`, `keyboard`, `pause_menu`, logging) |
| MinHook | Tsuda Kageyu and contributors | BSD 2-Clause | Instruction-relocating hooks on the ViceHook path |
| GtaSub.asi (AudioProbe v2) from GtaSub-Native | k1447266100-alt and contributors | GPL-3.0 | Unmodified audio probe; also the reference for ASI loading |
| Python 3.12 embeddable runtime | Python Software Foundation | PSF License | Runs the audio caption worker (sqlite3 built in) |
| Translation data | LocalizationPlus contributors (liusihang/Veyra-LocalizationPlus, liusihang/GTAVI-LocalizationPlus-Translations) | CC BY-SA 4.0 | Simplified Chinese translations and derived cue data |
| Win32 / GDI+ | Microsoft | System components | Low-level keyboard hook, layered windows, GDI+ text/shape drawing, file mapping, process management |
| MSVC C++ toolchain | Microsoft | — | Build (`/std:c++17 /O2 /MT /W4`) |

## Contributors

See [`CONTRIBUTORS.md`](CONTRIBUTORS.md) for the complete list. Highlights:

- **任由天明 ([@renyoutianming](https://github.com/renyoutianming))** — author and maintainer: plugin code, build/install/package scripts, tests, docs, releases.
- **WorkBuddy (TeleAgent)** — AI coding assistant: pairing on the 0.4.x panel and keyboard hook, integration tests, packaging and multilingual documentation.
- **LocalizationPlus translation contributors** — Simplified Chinese translation data (CC BY-SA 4.0).
- **k1447266100-alt (GtaSub-Native)**, **Tsuda Kageyu (MinHook)**, **letilav0 (VISE ABI header)**, **Python Software Foundation** — third-party components listed above.

## License

- Project code and documentation: **GNU GPL v3.0-only** — [`LICENSE`](LICENSE).
- Community translation data: **CC BY-SA 4.0** — [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md).
- Third-party components keep their own licenses — [`NOTICE.txt`](NOTICE.txt), [`docs/REFERENCES.md`](docs/REFERENCES.md).

## Known limitations (short)

- Native **dialogue** subtitle position and font size remain controlled by the game; only audio captions can be placed, scaled and coloured.
- `GtaSub.asi` must run next to `GtaNativeSub.asi` for the audio bridge; without it audio captions are skipped with a log entry.
- Custom hotkeys do not support key combinations; arrows, Enter, Esc, Backspace and Tab are reserved for the panel.
- Build-specific profile: after a game update the profile and installer file names must be updated.
- If the low-level keyboard hook is blocked (e.g. by security software), the panel still works but keys also reach the game — use the pause-menu entry instead.
- Full overlay/overlay-caption behaviour has been validated with integration tests and fixture hosts; real-game hook interaction (other overlays, anti-cheat-free single-player only) depends on your environment.

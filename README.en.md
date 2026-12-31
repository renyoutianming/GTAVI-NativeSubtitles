# GTAVI-NativeSubtitles (GtaNativeSub)

[**简体中文**](README.md) · **English** · [繁體中文](README.zh-Hant.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md)

> Current version **v0.5.2** · [Download the release ZIP](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [GTA6-Mods page](https://gta6-mods.fr/zh/gtavi-nativesubtitles/)

A Simplified Chinese localisation mod for the **unofficial PC port of GTA VI**. It replaces the game's native dialogue subtitles with translated text and adds captions for audio that has no dialogue subtitles at all — radio hosts, song lyrics, nearby pedestrians and police dispatch.

## What it actually gives you

| Area | Result |
| --- | --- |
| **Native dialogue subtitles** | Replaces the string the game itself renders — no second HUD stacked on top. The game's font, outline, timing and `Speaker: text` format stay untouched. If a line isn't in the translation index, or the game build doesn't match, the original English text is shown instead. |
| **Audio captions** | Radio hosts, lyrics, pedestrian chatter and police dispatch appear in the same native-dialogue style. Radio lines carry the station name (e.g. `Afrobank FM: …`); police lines carry `Dispatcher` / `Air Dispatch` / `Officer` (Chinese labels from the translation library); lyrics and pedestrians have no prefix. |
| **Per-category control** | Six categories matching the translation library — Radio & podcasts, Music & lyrics, NPC dialogue, Police radio, Mile Zero (base & military radio), Police report supplement — each with its own **show/hide switch, placement, font scale (60–180%) and speaker / text / outline colours**. Placement options are bottom (native position), top, or a narrow column on the left/right edge that keeps the centre of the screen clear; the bounds of all four zones are adjustable too. |
| **In-game settings panel** | Press **F8** (rebindable) or use the pause-menu entry. Five tabs: General → Categories → Placement → Panel → Updates. Every change applies immediately and is saved to `config.ini` — no restart. The panel supports **12 interface languages**, and the panel language is independent of the translation library in use. |
| **Update checker** | The Updates tab checks the mod and the translation library **manually**; you choose Yes or No for each. Downloads are verified with SHA256 and installed after you exit the game, with old files backed up and your `config.ini` preserved. If GitHub cannot be reached directly, a proxy can be used, and the standalone `Update.bat` updates the mod as well (see below). |

**Know the limits before installing**

- Native **dialogue** subtitle position and font size are controlled by the game, not by this mod. Only the six **audio caption** categories above can be repositioned, recoloured and resized.
- Only the **Simplified Chinese** translation library ships in the release (~1.27 million approved lines from LocalizationPlus). The 12 panel languages are interface translations, not bundled subtitle translations.
- This build is tied to a specific game build and loader (below). No game files, no piracy bypass; single-player use only.

## Before you install

1. **Windows 10/11 x64** with a working **unofficial PC port of GTA VI**. This release targets Scarlett (`game\game_scarlett_master.exe`, PE timestamp `0x6AF783D4`).
2. An **ASI loader** (the mod is an ASI plugin and needs one; the setup wizard detects it automatically): VISE ([VISE setup](https://gta6-mods.fr/zh/vise-vi-script-extender/), `plugins\` of Vodka-style runners), ViceHook / LARP / AudacityHook (`mods\`), ScriptHook VI (`mods\GtaNativeSub\`), or any plain ASI proxy loader. Full list in [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md).
3. **Chinese glyphs in the game fonts** — without them translated lines appear as empty boxes.
4. **Close the game and launcher first**, and leave ~600 MB free (the ZIP is ~240 MB).
5. Audio captions require the bundled `GtaSub.asi` audio probe and the bundled portable Python runtime. Without them, native dialogue replacement still works.

## Installation

1. Download `GtaNativeSub-0.5.2-scarlett-6AF783D4.zip` from [Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) and extract it (SHA256: `4ea203100c287c63e13fbd907325bf22cb68c6db6ebd58d990e3d792ee3ab7c7`).
2. **Double-click `Install.bat`** in the extracted folder. The setup wizard speaks your Windows language (Simplified / Traditional Chinese, English, Japanese, Korean, Russian, Spanish, Portuguese, French, German, Italian, Polish) and looks for:

   - **The game folder**: running processes, Windows recent-program lists, launcher configuration files (for example VODKA's `launcher-config.json`), shortcuts, Steam / Epic / Rockstar libraries, common folder names and a time-limited disk search;
   - **Places it can install to**: the VISE `plugins\` folder, the ViceHook / LARP / OpenSix `mods\` folder, ScriptHook VI's `mods\GtaNativeSub\`, or a proxy DLL in the game folder. When the runner's proxy DLL is OpenSix or `mods\ViceHook.dll` exists, the wizard ranks `mods\` as the active loader and does not mistake a leftover VISE `plugins\` folder for the install target;
   - **Existing installs**: every release from 0.4.x to 0.5.x is recognised, including old install records and registry entries.

   The wizard lists what it found, runs its pre-flight checks (package integrity, game build, free space, write permission, game closed) and only starts copying **after you confirm**. Every item can be changed by picking a folder manually.

3. To see where files would go without writing anything, run a preview:

```powershell
.\installer\install.ps1 -DryRun
```

   If auto-detection gets it wrong, specify the paths explicitly (`plugins` for VISE, `mods` for ViceHook / LARP, `mods\GtaNativeSub` for ScriptHook VI):

```powershell
.\installer\install.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -LoaderDirectory plugins
```

   For unattended use (scripts, batch deployment) add `-Yes` to accept the detected defaults: `.\installer\install.ps1 -Yes`.

Full launcher matrix, environment variables and conflict notes: [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md).

4. Start the game and press **F8**. Seeing the panel and translated dialogue means the install is good. To confirm the audio caption bridge is running, check `loader=...`, `profile=...`, `translation map loaded`, `caption bridge: worker layout=...` and `caption bridge started` in `<runner>\plugins\GtaNativeSub.log` for VISE or `<runner>\mods\GtaNativeSub.log` for ViceHook / OpenSix / 6Mods. A 6Mods install uses the bundled `worker_assets\worker_bundle.txt` (`layout=bundle`); you do not need to copy `tools\*.py` by hand.

> **VODKA + ViceHook / 6Mods users**: a VODKA folder can still contain `vise_core.dll` and `plugins\` while the active loader is `mods\`. The fixed `Install.bat` / `install.ps1 -Yes` updates `mods\` automatically; if an older installer put the mod in `plugins\` and pressing F8 did nothing, run `Install.bat` again (the stale copy can be removed with `.\installer\uninstall.ps1 -LoaderDirectory plugins -Execute`). 6Mods 0.6.0 copies `worker_assets\worker_bundle.txt`, so the audio caption bridge starts there as well.

> Manual copying also works, but the layout must be preserved: `GtaSub.asi` sits beside `GtaNativeSub.asi`, and the `GtaNativeSub\` folder sits beside both.

```text
<loader>\
  GtaNativeSub.asi
  GtaSub.asi
  GtaNativeSub\  config.ini / data\zh-Hans.nsr / profiles\ / runtime\ / tools\ / gamesub\ / worker_assets\
```

**Update / repair / uninstall** (close the game first):

- Double-click `Install.bat` again: when the wizard finds an installed copy it offers *update to the new version (keeps your settings)*, *repair*, *move to another folder* and *uninstall*; with several copies installed it asks which one to work on.
- `GtaNativeSub\uninstall.bat` inside the mod folder is an uninstaller that ships with the mod, so it keeps working after the release package is gone.
- Command line (preview by default, add `-Execute` to apply):

```powershell
.\installer\reinstall.ps1 -Execute   # update or repair
.\installer\uninstall.ps1 -Execute   # uninstall; -All removes every copy
# Add -RunnerPath / -LoaderDirectory if auto-detection does not find them
```

Updates and uninstalls first create a SHA-256-verified backup and then move only this mod's files to the Recycle Bin; an update keeps your `config.ini` settings and adds new options with their defaults. Files in the folder that do not belong to this mod (for example a separately installed `GtaSub\`) are asked about first, so other mods are never touched.

**Online update (recommended)**: double-click `Update.bat` (or the file named with the Chinese word for "update") in the package folder; after installing, `GtaNativeSub\update.bat` inside the mod folder works too. It asks GitHub for the latest release, compares it with the installed version, downloads the release ZIP (about 240 MB), verifies it against the SHA-256 digest GitHub publishes and then starts the setup wizard of the new package. Common switches:
```bat
Update.bat                      :: download the new version and start the setup wizard
Update.bat -Check               :: only show whether a newer version exists
Update.bat -Proxy http://127.0.0.1:7890   :: use a proxy when GitHub is blocked
Update.bat -DownloadOnly        :: download now; after closing the game run Update.bat -Apply
```

Without `-Proxy` the `HTTPS_PROXY` / `HTTP_PROXY` environment variables and the Windows system proxy are used automatically. To download just this small updater instead of the whole package, take `GtaNativeSub-Updater-<version>.zip` from the [Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) page. The in-game Updates tab supports a proxy as well: edit `<loader folder>\GtaNativeSub\config.ini` and set `proxy=` in the `[update]` section at the end (for example `http://127.0.0.1:7890`); no restart is needed.

## Using the panel in game

**F8** toggles the panel. `Tab` / `Shift+Tab` switch tabs, `↑` `↓` select a row, `←` `→` change a value (hold to repeat, release stops immediately), `Enter` confirms or opens a detail page, `Esc` goes back or closes the panel.

Common tasks:

- **Police radio on the right side only**: Categories → select *Police radio* → `Enter` → set placement to `right`, and switch off the categories you don't want. Use the Placement tab for column width and edge margin.
- **English panel, Chinese subtitles**: Panel → *Display language* = English, leave *Translation language* at `简体中文 (zh-Hans)`.
- **F8 conflicts with the game**: Panel → *Menu hotkey* → `Enter`, then press a new key (`Esc` cancels).
- **Check for a new release**: Updates → *Check for updates*, then choose Yes or No separately for the mod and the translation library.

While the panel is open it only consumes the keys it uses (arrows, Enter, Esc, Backspace, Tab and the current hotkey); WASD and typing still reach the game.

## Preview images

| Audio captions (simulated frame) | Settings panel · Categories tab |
| --- | --- |
| In-game screenshot: Chinese dialogue subtitle and the F8 settings panel |
| --- |
| <img src="docs/images/ingame-panel-zh-Hans.jpg" width="640" alt="In-game screenshot: Chinese dialogue subtitles and the GtaNativeSub settings panel over the GTA VI game image"> |

| <img src="docs/images/demo-overlay-captions.png" width="440" alt="Audio captions: radio at top, police radio on both sides, native dialogue at bottom"> | <img src="docs/images/panel-categories.png" width="440" alt="Settings panel, Categories tab"> |
| **Category style page**: switch, position, size and three colours | **Updates tab**: manual check for mod and translation updates |
| <img src="docs/images/panel-style.png" width="440" alt="Category style page"> | <img src="docs/images/panel-update.png" width="440" alt="Updates tab"> |

> The picture above is a real screenshot taken in the game (the panel shown is from version 0.4.9; later versions use the same layout and the version badge in the top-right corner follows the installed version). The images below are **generated by the plugin's own rendering code** with a simulated game frame and sample translations — they are not in-game screenshots.

## Translation source

**The Simplified Chinese translation is not original work of this project.** It comes from the open-source community project **LocalizationPlus**: [Veyra-LocalizationPlus](https://github.com/liusihang/Veyra-LocalizationPlus) and [GTAVI-LocalizationPlus-Translations](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations). This release uses upstream commit `f202392936c87b61f980f1346de8f85219060a0e` (pack revision `2026.12.27-f2023929`); this project only packs the translations and derived audio cues into an index and does not rewrite them.

Translation data is licensed under **CC BY-SA 4.0** ([`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md)). Redistribution or adaptation must credit **LocalizationPlus translation contributors** and use the same license. Game dialogue, lyrics and names remain the property of Rockstar Games / Take-Two Interactive and other rights holders.

## Contributors, libraries and license

- Contributors: [`CONTRIBUTORS.md`](CONTRIBUTORS.md) (author & maintainer: 任由天明 `@renyoutianming`; LocalizationPlus translation contributors; third-party authors below).
- Libraries and APIs used or referenced: [`docs/REFERENCES.md`](docs/REFERENCES.md) (VISE C ABI, MIT; MinHook, BSD 2-Clause; GtaSub.asi / AudioProbe v2, GPL-3.0; Python 3.12 embeddable, PSF; Win32 / GDI+).
- Project code and docs: **GNU GPL v3.0-only** ([`LICENSE`](LICENSE)); third-party components keep their own licenses ([`NOTICE.txt`](NOTICE.txt)).

Launcher compatibility matrix and auto-detection details: [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md). For every config key, log message, profile detail and source-build command, see the full Chinese technical manual [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md).

> Unofficial single-player text-replacement mod, not affiliated with or endorsed by Rockstar Games or Take-Two Interactive. Ships no game files and no anti-piracy bypass; do not use in multiplayer or anti-cheat environments.

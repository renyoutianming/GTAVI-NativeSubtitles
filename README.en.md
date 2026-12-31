# GtaNativeSub (native GTA VI subtitles)

[简体中文](README.md) · **English** · [繁體中文](README.zh-Hant.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Polski](README.pl.md)

> Current version **v0.5.3** · [Download the release](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [GTA6-Mods page](https://gta6-mods.fr/en/gtavi-nativesubtitles/) · [Subtitle languages and completion](docs/LANGUAGES.md)

A subtitle mod for the unofficial GTA VI PC port (Scarlett): **it replaces the game's native dialogue subtitles with the language you choose and adds captions for radio, song lyrics, pedestrian chatter and police dispatch that originally had none.**

Since 0.5.3 it ships a multilingual **Subtitle Manager** that installs/updates/repairs/uninstalls the mod and lets you select, download and switch between five published subtitle languages.

## What's new in 0.5.3

- **VISE installation removed**: the installer no longer detects or writes to VISE's `plugins\`. It installs into `mods\` (ViceHook / OpenSix / 6Mods / LARP) or the ScriptHook VI / proxy-loader locations. A VODKA runner that still has `vise_core.dll` and `plugins\` is no longer offered `plugins\`, so the mod can no longer be installed where it is never loaded.
- **Fixed missing subtitles on 6Mods / OpenSix installs**: 6Mods copies data files only and skips every `.py`. The release now ships `worker_assets\worker_bundle.txt`; the audio caption worker falls back to that bundle, so the F8 panel and audio captions both work.
- **Multilingual subtitles**: five published LocalizationPlus language packs (Simplified Chinese, Traditional Chinese, Русский, 한국어, Português (Brasil)); completion is listed below.
- **New Subtitle Manager** (`Manager.bat` / `管理.bat`, 12 interface languages): detects the game and mod, installs/updates/repairs/uninstalls, selects and switches subtitle languages, and imports local language packs.
- **In-game panel reduced to four tabs** (General / Categories / Placement / Panel): the **Updates tab is removed**; updates are handled by the manager or `Update.bat`.
- **Audio caption source labels**: every audio caption now carries a localized source label in the native `Speaker: text` format (station name / lyrics / passerby / officer / dispatcher / air dispatch). Each category can switch its "Source label" on or off on its style page.
- **Default panel settings**: radio defaults to the top; lyrics, NPC dialogue and police radio default to the bottom above native dialogue; all six categories are shown with source labels on; overlay mode, `F8`, interface language following the subtitle language, 100% scale, and lavender / white / black speaker / text / outline colours.
- **All READMEs rewritten** in 12 languages; see the links at the top.

## Subtitle languages and completion

Source: LocalizationPlus upstream **v1.5.0** release index (generated 2026-12-29, commit `6388ba88`). The full reference set is **1,266,723** cues.

| Language | Code | Overall | Radio/podcasts | Music/lyrics | NPC dialogue | Police radio | Notes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| Simplified Chinese | `zh-Hans` | **100%** | 100% | 100% | 100% | 100% | Bundled with the package |
| Traditional Chinese | `zh-Hant` | **100%** | 100% | 100% | 100% | 100% | Download/import in the manager |
| Русский | `ru` | **99.96%** | 100% | 100% | 99.39% | 99.99% | Missing 503 NPC and 58 police cues |
| 한국어 | `ko` | **97.14%** | 100% | 0% | 100% | 100% | No song lyrics yet |
| Português (Brasil) | `pt-BR` | **97.14%** | 99.89% | 0% | 100% | 100% | No song lyrics; missing 2 NPC and 38 radio cues |

- Overall completion is `approved / 1,266,723` from the upstream index. The actual `data\*.nsr` stores only cues with non-empty source and translation, so record counts differ slightly (Simplified Chinese: 1,266,671; 52 music cues have no source text upstream, so the NSR skips them while the audio pack still includes them).
- The upstream `ko` / `pt-BR` packs do not include lyrics yet, so the "Music & lyrics" category has no captions; the other categories work.
- The upstream locale registry also opens `es`, `es-419`, `ja`, `fr`, `de`, `ar` and `fa`, but **no packs are published** yet (0% completion). Contributions go upstream.
- The manager's "Subtitle languages" tab reads the same data and shows completion, missing categories and whether lyrics are included. See [docs/LANGUAGES.md](docs/LANGUAGES.md) for details.

## Requirements

1. **Windows 10/11 x64** with the unofficial GTA VI PC port installed and playable (this build targets Scarlett: `game\game_scarlett_master.exe`, PE timestamp `0x6AF783D4`).
2. **A supported ASI loader** (detected automatically; **VISE `plugins\` installation is removed**):
   - **ViceHook 3.x**: `<runner>\mods\ViceHook.dll` (VODKA and similar runners load it and then the `.asi` files beside it; 6Mods installs here too);
   - **OpenSix**: `xinput1_4.dll` proxy + `mods\`;
   - **ScriptHook VI**: `mods\GtaNativeSub\`;
   - or a generic proxy-DLL ASI loader (needs `-AllowUnknownLoader` or an existing proxy DLL).
3. **Game build**: the profile targets PE timestamp `0x6AF783D4` or the identical 16-byte `subtitle_add` prologue; the installer verifies it.
4. **Glyphs for the target language**: the game font must be able to render it (Chinese needs CJK glyphs; Russian/Korean/Portuguese need their glyphs too), or captions show as boxes.
5. Close the game and launcher before installing; allow roughly 600 MB or more. Each extra subtitle language adds about 280 MB (`data\<locale>.nsr`) and 235 MB (audio pack), plus temporary build space.
6. Audio captions need the bundled `GtaSub.asi`, the portable Python runtime and `worker_assets\`; without them only native dialogue replacement works.

## Installation

### Recommended: the Subtitle Manager

1. Download `GtaNativeSub-0.5.3-scarlett-6AF783D4.zip` from [GitHub Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) and extract it (checksums are in the release asset list / `SHA256SUMS.txt` inside the package).
2. Double-click **`Manager.bat`** or **`管理.bat`** in the extracted folder to open the GtaNativeSub Subtitle Manager.
3. **Mod tab**: the manager finds the game folder, the runner and `mods\GtaNativeSub`, and shows the install state. Click "Install mod"; when installed the button becomes "Update mod" or "Repair mod", and "Uninstall mod" is available too. Every operation backs up first.
4. **Subtitle languages tab**: pick a language and click "Install / update language". The manager downloads `pack.<locale>.zip` from LocalizationPlus (about 130 MB; uses the system proxy or `[update] proxy` from `config.ini`), verifies SHA-256, builds `data\<locale>.nsr` and the matching audio caption pack, and activates the language.
   - On a slow or blocked GitHub connection, download `pack.<locale>.zip` with a proxy/browser and use "Install from local pack…".
   - Installed languages can be switched at any time with "Set as current language" without downloading again.
   - Simplified Chinese `.nsr` and audio pack are bundled, so the first install needs no network.
5. Start the game and press **F8**; completion, logs and the current language are also shown in the manager.

> **6Mods users**: you can install the new release package with 6Mods itself (it copies `worker_assets\worker_bundle.txt` too), or install into `mods\` with the manager/installer. Both load the single active copy in `mods\`.
>
> **Cleaning old / VISE copies**: if an older installer put the mod in `plugins\` and F8 did nothing, install to `mods\` with the manager/installer. Remove the old copy with `.\installer\uninstall.ps1 -RunnerPath "<runner>" -LoaderDirectory plugins -Execute` (verified backup first, then the Recycle Bin), or add `-All` to clean every copy. The manager/installer never deletes inactive copies automatically. **The VISE `plugins\` install method is removed and is no longer an automatic target.**

### Command line (advanced / no-GUI environments)

`Install.bat` / `安装.bat` remain the 12-language console wizard; `install.ps1`, `reinstall.ps1` and `uninstall.ps1` are the command-line entry points (update/uninstall preview by default; add `-Execute` to act):

```powershell
# Preview only
.\installer\install.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -DryRun

# Unattended install/update into the active mods folder
.\installer\install.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -Yes

# Update or repair (keeps config.ini settings)
.\installer\reinstall.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -Execute

# Uninstall the copy in the active loader
.\installer\uninstall.ps1 -RunnerPath "<runner folder>" -Execute
```

Automatic detection never chooses `plugins\` as an install target; `-LoaderDirectory mods` explicitly selects `mods\` (or another custom folder, though it is not guaranteed to be loaded). Success prints `INSTALL_OK|...`, `REINSTALL_OK|...` or `UNINSTALL_OK|...`.

## In game

Press **F8** to toggle the panel; `Tab` / `Shift+Tab` switch pages, `↑` / `↓` select a row, `←` / `→` change a value, `Enter` confirms or opens details, and `Esc` goes back or closes.

The four tabs are **General / Categories / Placement / Panel**. The Categories tab configures show, source label, position, font size and speaker/text/outline colours for each of the six audio caption categories; Placement adjusts top/bottom/side ranges; Panel sets the interface language, menu hotkey, display language and "Translation language".

- While the panel is open it only captures the keys it needs (arrows, Enter, Esc, Backspace, Tab and the current hotkey); WASD and typing still reach the game.
- **Source labels**: radio host lines show the station name (fallback "Radio"), lyrics show "Lyrics", pedestrian chatter shows "Passerby", and police-radio lines show "Dispatcher", "Air dispatch" or "Officer" by role. Labels are localized to the current subtitle language and use the native `Speaker: text` format. Each category's style page can switch "Source label" off independently; the "Show" switch still controls whether the whole category appears.
- **Default panel settings**: radio at the top; lyrics, NPC dialogue and police radio at the bottom (above native dialogue); all six categories shown with source labels on; `caption_render=overlay`, `menu_language=auto`, `menu_hotkey=F8`, 100% scale, speaker / text / outline `#D9A6FF` / `#FFFFFF` / `#000000`. Every change applies immediately and is written back to `config.ini`.
- The "Translation language" row hot-switches the native subtitle text among installed `data\*.nsr` files; the audio caption pack follows the manager's last "Set as current language" choice. Use the manager to switch both together.
- **Updates are not in the in-game panel**: update from the manager's Mod tab, or run `Update.bat` / `更新.bat` from the package after closing the game; see "Update / repair / uninstall".

## How subtitle languages work

- **Native dialogue subtitles**: `data\<locale>.nsr` is a read-only text index; the plugin hooks the game's `subtitle_add` and replaces the text for the active language, falling back to the original when nothing matches. Font, outline, duration and the `Speaker: text` format stay under the game's control.
- **Audio captions** (radio/podcasts, lyrics, nearby pedestrians, police dispatch): `worker_assets\gtasub_subs.pack.sqlite` holds the cue data. The manager builds `worker_assets\packs\gtasub_subs.<locale>.pack.sqlite` for the selected language and switches `worker_assets\gtasub_subs.pack.sqlite` to it; `ko`/`pt-BR` have no lyric cues, so lyrics do not appear.
- **6Mods / OpenSix layout**: 6Mods skips `.py` but copies `worker_assets\worker_bundle.txt`; the worker log says `caption bridge: worker layout=bundle` and audio captions still start.
- **Audio caption source labels**: labels such as "Lyrics", "Passerby", "Officer", "Dispatcher", "Air dispatch" and "Radio" are localized to the current subtitle language (`config.ini` `locale`) and update with the next caption after switching; station names stay as they are in the game. Each category's source label can be switched off on its style page.
- Language packs and metadata are described by `installer\languages.json`; `tools\install_language.py` handles download, verification, building and activation. Manual installation and local imports use the same path.

## Update / repair / uninstall

- **Manager**: "Update mod", "Repair mod" and "Uninstall mod" on the Mod tab call the installer, then refresh the state and show the log.
- **Online update**: `Update.bat` / `更新.bat` in the package (and `<loader>\GtaNativeSub\update.bat` after installation) query the latest GitHub release, verify SHA-256 and start the new package's wizard; use `-Proxy http://127.0.0.1:7890` when GitHub is blocked. **Updates are no longer in the in-game panel** (the Updates tab was removed in 0.5.3); the in-game panel only keeps subtitle and caption-style settings.
- **Proxy**: set `[update] proxy=` in `config.ini` and the manager's updates and language-pack downloads, as well as online installs, use it; `Update.bat` takes `-Proxy` or uses the environment / system proxy.
- **Backups**: updates/uninstalls first create a per-file SHA-256-verified backup under `<loader>\.disabled\GtaNativeSub-...`, then move files to the Recycle Bin; updates keep `config.ini` and append new defaults.
- **Language preservation**: updates/repairs through the manager or `Update.bat` keep other installed subtitle languages (`data\*.nsr`), their audio packs and the download cache, and keep the current language active; the bundled Simplified Chinese data and `packs\gtasub_subs.zh-Hans.pack.sqlite` are refreshed to the new version.
- **Old copies**: the installer only touches the active `mods\` copy; remove a legacy `plugins\` copy explicitly with `-LoaderDirectory plugins` or `-All`.

## Logs and troubleshooting

Log: `<runner>\mods\GtaNativeSub.log` (ViceHook / OpenSix / 6Mods layout; VISE installation is no longer supported). Worker log: `mods\GtaNativeSub\bridge_worker.log`.

- **F8 does nothing / no panel**: first check that `<runner>\mods\GtaNativeSub.log` exists and contains `GtaNativeSub 0.5.3 loader=...`. If there is no log, the mod was not loaded: check for `mods\ViceHook.dll` or the `xinput1_4.dll` proxy, and make sure it is not still installed only in the old `plugins\`. The manager/installer now installs to `mods\` only.
- **Panel appears but no captions**: look for `caption bridge: worker layout=...` and `caption bridge started`. A 6Mods layout should show `layout=bundle`; `caption bridge not started: missing ...` means the package lacks `worker_assets\worker_bundle.txt` or `runtime\python.exe`.
- **`calls=0`**: the current session has not called the game's native `subtitle_add` yet. `calls=0` is normal while driving, listening to the radio or in a wardrobe; trigger story dialogue / a cutscene and check again. Only if it stays 0 during dialogue should you investigate the profile or other hooks. Set `log_matches=1` temporarily to log every `MATCH` / `MISS`.
- **No audio captions**: confirm `mods\GtaSub.asi` and `AudioProbe.*` exist; check `bridge_worker.log` for `[worker] init` / `emit` / `ticks=`. `ko` / `pt-BR` have no lyric captions because the upstream pack has no `music`; that is not a fault.
- **Language pack download fails**: set `proxy=http://127.0.0.1:7890` (your proxy) in the `[update]` section of `config.ini`, or use "Install from local pack…" with `pack.<locale>.zip`. The manager also reads the system proxy.
- **Boxes instead of text**: the game font lacks glyphs for the target language; use a font/language that supports it.
- Full configuration, profiles, installer details and troubleshooting: [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md) and [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md).

## Translation sources and licence

- Translations and audio cue data come from **LocalizationPlus**: [`liusihang/GTAVI-LocalizationPlus-Translations`](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations) and [`liusihang/Veyra-LocalizationPlus`](https://github.com/liusihang/Veyra-LocalizationPlus). This build uses upstream **v1.5.0** (commit `6388ba88d137e9e74c540c3f509a315f77d9c8ef`, 2026-12-29); completion and gaps for Simplified Chinese, Traditional Chinese, Русский, 한국어 and Português (Brasil) are listed in [docs/LANGUAGES.md](docs/LANGUAGES.md).
- Translations are licensed under **CC BY-SA 4.0**, credited to **LocalizationPlus translation contributors**; game dialogue, lyrics, names and other third-party source text remain with their respective owners, including Rockstar Games / Take-Two Interactive. See [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md).
- This project's code and docs are **GNU GPL v3.0-only** ([`LICENSE`](LICENSE)); third-party authors and licences are in [`NOTICE.txt`](NOTICE.txt), [`CONTRIBUTORS.md`](CONTRIBUTORS.md) and [`docs/REFERENCES.md`](docs/REFERENCES.md).

## Source, tests and docs

```powershell
.\build.ps1 -Test                 # build + unit tests + integration tests (including worker bundle layout)
.\installer\package.ps1           # build the release (after building; generates worker_bundle.txt and SHA256SUMS)
.\runtime\python.exe tests\test_bridge.py --python .\runtime\python.exe
.\runtime\python.exe tests\test_language_manager.py
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_installer.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_manager.ps1
```

Layout: `src/` (C++ plugin), `installer/` (installer and manager), `tools/` (worker, build and language tools), `gamesub/` (probe parsing), `profiles/`, `tests/`, `docs/`. This mod is not affiliated with Rockstar Games or Take-Two Interactive, does not distribute game files or anti-tamper bypasses, and must not be used in multiplayer or anti-cheat environments.

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$fixture = Join-Path (Join-Path $repo '.temp') ('installer-fixture-' + [guid]::NewGuid().ToString('N'))
$package = "$fixture/package"
$game = "$fixture/game"
$runner = "$fixture/runner"
$modsRunner = "$fixture/mods-runner"
New-Item -ItemType Directory -Force -Path "$package/installer", "$package/GtaNativeSub/data",
    "$package/GtaNativeSub/profiles", "$package/GtaNativeSub/runtime", "$package/GtaNativeSub/tools",
    "$package/GtaNativeSub/gamesub", "$package/GtaNativeSub/worker_assets",
    "$runner/plugins/.disabled", "$runner/mods", "$modsRunner/plugins", "$modsRunner/mods", "$game/game" | Out-Null
Copy-Item "$repo/installer/*.ps1" "$package/installer/"
Copy-Item "$repo/dist/GtaNativeSub.asi" "$package/GtaNativeSub.asi"
Copy-Item "$repo/dist/GtaNativeSub.asi" "$game/game/game_scarlett_master.exe"
Set-Content -LiteralPath "$package/GtaSub.asi" -Value 'new-probe' -Encoding UTF8
Set-Content -LiteralPath "$package/GtaNativeSub/runtime/python.exe" -Value 'new-runtime' -Encoding UTF8
Set-Content -LiteralPath "$package/GtaNativeSub/tools/native_subtitles_worker.py" -Value 'new-worker' -Encoding UTF8
Set-Content -LiteralPath "$package/GtaNativeSub/gamesub/probe_speech.py" -Value 'new-speech' -Encoding UTF8
foreach ($name in @('gtasub_subs.pack.sqlite', 'catalog.vsc', 'probe_map.sqlite', 'radio_stations.json')) {
    Set-Content -LiteralPath "$package/GtaNativeSub/worker_assets/$name" -Value "new-$name" -Encoding UTF8
}
Set-Content -LiteralPath "$runner/xinput1_4.dll" -Value 'fixture-loader' -Encoding Ascii
Set-Content -LiteralPath "$runner/vise_core.dll" -Value 'fixture-vise' -Encoding Ascii
Set-Content -LiteralPath "$modsRunner/ViceHook.dll" -Value 'fixture-vicehook' -Encoding Ascii
foreach ($name in @('NOTICE.txt', 'LICENSE', 'LICENSE-TRANSLATIONS.md')) {
    Copy-Item "$repo/$name" "$package/GtaNativeSub/$name"
}
Set-Content -LiteralPath "$package/GtaNativeSub/config.ini" -Value 'new-config' -Encoding UTF8
Set-Content -LiteralPath "$package/GtaNativeSub/data/zh-Hans.nsr" -Value 'new-map' -Encoding UTF8
$stream = [IO.File]::OpenRead("$game/game/game_scarlett_master.exe")
$reader = [IO.BinaryReader]::new($stream)
$stream.Position = 0x3C; $pe = $reader.ReadUInt32()
$stream.Position = $pe + 8; $timestamp = $reader.ReadUInt32()
$stream.Position = $pe + 20; $optSize = $reader.ReadUInt16()
$stream.Position = $pe + 24 + $optSize + 8   # skip section Name[8]
$null = $reader.ReadUInt32()        # VirtualSize
$sectionVa = $reader.ReadUInt32()
$rawSize = $reader.ReadUInt32()
$rawPtr = $reader.ReadUInt32()
$stream.Position = $rawPtr
$sigBytes = ($reader.ReadBytes(16) | ForEach-Object { $_.ToString('x2') }) -join ' '
$reader.Dispose(); $stream.Dispose()
$profile = Get-Content "$repo/profiles/game_scarlett_master_6AF783D4.ini" -Raw
$profile = $profile -replace '(?m)^coff_timestamp=0x[0-9A-Fa-f]+', ('coff_timestamp=0x{0:X8}' -f $timestamp)
$profile = $profile -replace '(?m)^rva=0x[0-9A-Fa-f]+', ('rva=0x{0:X8}' -f $sectionVa)
$profile = $profile -replace '(?m)^expected=[0-9A-Fa-f ]+', ("expected=$sigBytes")
Set-Content -LiteralPath "$package/GtaNativeSub/profiles/game_scarlett_master_6AF783D4.ini" -Value $profile -Encoding UTF8
Copy-Item "$repo/profiles/scarlett_signature.ini" "$package/GtaNativeSub/profiles/"

Set-Content -LiteralPath "$runner/plugins/GtaNativeSub.asi" -Value 'old-asi' -Encoding UTF8
New-Item -ItemType Directory -Force -Path "$runner/plugins/GtaNativeSub", "$runner/GtaSub" | Out-Null
Set-Content -LiteralPath "$runner/plugins/GtaNativeSub/config.ini" -Value 'old-config' -Encoding UTF8
Set-Content -LiteralPath "$runner/GtaSub/legacy.txt" -Value 'legacy-subtitle' -Encoding UTF8
Set-Content -LiteralPath "$runner/plugins/GtaSub.asi" -Value 'legacy-asi' -Encoding UTF8
foreach ($name in @('AudioProbe.log', 'AudioProbe.lookups', 'AudioProbe.speech', 'AudioProbe.state')) {
    Set-Content -LiteralPath "$runner/plugins/$name" -Value 'legacy-probe' -Encoding UTF8
}

& "$package/installer/reinstall.ps1" -RunnerPath $runner -GamePath $game
if (-not (Test-Path "$runner/plugins/GtaNativeSub/config.ini")) { throw 'Dry run changed install' }
& "$package/installer/reinstall.ps1" -RunnerPath $runner -GamePath $game -Execute
if ((Get-Content "$runner/plugins/GtaNativeSub/config.ini" -Raw).Trim() -ne 'new-config') {
    throw 'Reinstall did not install new config'
}
foreach ($installed in @("$runner/plugins/GtaNativeSub/runtime/python.exe",
                         "$runner/plugins/GtaNativeSub/tools/native_subtitles_worker.py",
                         "$runner/plugins/GtaNativeSub/gamesub/probe_speech.py",
                         "$runner/plugins/GtaNativeSub/worker_assets/gtasub_subs.pack.sqlite")) {
    if (-not (Test-Path -LiteralPath $installed -PathType Leaf)) { throw "Reinstall did not install $installed" }
}
if ((Get-Content "$runner/plugins/GtaSub.asi" -Raw).Trim() -ne 'new-probe') {
    throw 'Reinstall did not install the audio probe ASI'
}
foreach ($legacy in @("$runner/GtaSub",
                      "$runner/plugins/AudioProbe.log", "$runner/plugins/AudioProbe.lookups",
                      "$runner/plugins/AudioProbe.speech", "$runner/plugins/AudioProbe.state")) {
    if (Test-Path -LiteralPath $legacy) { throw "Legacy subtitle file was not removed: $legacy" }
}
$backup = Get-ChildItem "$runner/plugins/.disabled" -Directory -Filter 'GtaNativeSub-reinstall-backup-*' |
    Select-Object -First 1
if (-not $backup) { throw 'Reinstall backup missing' }
if ((Get-Content (Join-Path $backup.FullName 'plugins/GtaNativeSub/config.ini') -Raw).Trim() -ne 'old-config') {
    throw 'Backup did not preserve old config'
}
if ((Get-Content (Join-Path $backup.FullName 'GtaSub/legacy.txt') -Raw).Trim() -ne 'legacy-subtitle') {
    throw 'Backup did not preserve legacy GtaSub'
}
if ((Get-Content (Join-Path $backup.FullName 'plugins/GtaSub.asi') -Raw).Trim() -ne 'legacy-asi') {
    throw 'Backup did not preserve the old probe ASI'
}
& "$package/installer/uninstall.ps1" -RunnerPath $runner -Execute
foreach ($target in @("$runner/plugins/GtaNativeSub.asi", "$runner/plugins/GtaNativeSub",
                      "$runner/plugins/GtaSub.asi")) {
    if (Test-Path -LiteralPath $target) { throw "Uninstall left target behind: $target" }
}

# ViceHook (mods folder) install: the same payload goes next to GtaNativeSub.asi in mods.
& "$package/installer/install.ps1" -RunnerPath $modsRunner -GamePath $game -LoaderDirectory 'mods'
if (-not (Test-Path "$modsRunner/mods/GtaNativeSub.asi")) { throw 'Mods install did not write the ASI' }
if (-not (Test-Path "$modsRunner/mods/GtaSub.asi")) { throw 'Mods install did not write the probe ASI' }
if (-not (Test-Path "$modsRunner/mods/GtaNativeSub/worker_assets/gtasub_subs.pack.sqlite")) {
    throw 'Mods install did not write the worker assets'
}
if (Test-Path "$modsRunner/plugins/GtaNativeSub.asi") { throw 'Mods install leaked into plugins' }
$manifest = Get-Content "$modsRunner/mods/GtaNativeSub/install.json" -Raw | ConvertFrom-Json
if ($manifest.loader -notmatch 'ViceHook' -or $manifest.version -ne '0.5.0') {
    throw "Mods install manifest is wrong: $($manifest.loader) / $($manifest.version)"
}
& "$package/installer/uninstall.ps1" -RunnerPath $modsRunner -LoaderDirectory 'mods' -Execute
if ((Test-Path "$modsRunner/mods/GtaNativeSub.asi") -or (Test-Path "$modsRunner/mods/GtaNativeSub") -or
    (Test-Path "$modsRunner/mods/GtaSub.asi")) {
    throw 'Mods uninstall left targets behind'
}

# Auto-discovery: only -SearchRoot is supplied; runner, game image and VISE
# plugins directory must all be resolved from the fixture layout.
& "$package/installer/install.ps1" -SearchRoot $runner -DryRun
& "$package/installer/install.ps1" -SearchRoot $runner
if (-not (Test-Path "$runner/plugins/GtaNativeSub.asi")) { throw 'Auto install did not write the ASI' }
$autoManifest = Get-Content "$runner/plugins/GtaNativeSub/install.json" -Raw | ConvertFrom-Json
if (-not $autoManifest.auto_detected -or $autoManifest.loader -notmatch 'VISE') {
    throw "Auto install manifest is wrong: auto=$($autoManifest.auto_detected) loader=$($autoManifest.loader)"
}
& "$package/installer/uninstall.ps1" -RunnerPath $runner -Execute
if (Test-Path "$runner/plugins/GtaNativeSub.asi") { throw 'Auto install uninstall left targets behind' }

# Signature-only game image: timestamp differs from profile but the
# subtitle_add prologue is present, so discovery must still accept it.
$sigGame = "$fixture/sig-game"
New-Item -ItemType Directory -Force -Path "$sigGame/game" | Out-Null
Copy-Item "$game/game/game_scarlett_master.exe" "$sigGame/game/game_scarlett_master.exe"
$bytes = [IO.File]::ReadAllBytes("$sigGame/game/game_scarlett_master.exe")
$bytes[$pe + 8] = $bytes[$pe + 8] -bxor 0x01
[IO.File]::WriteAllBytes("$sigGame/game/game_scarlett_master.exe", $bytes)
& "$package/installer/install.ps1" -RunnerPath $runner -GamePath $sigGame -DryRun
Write-Host 'INSTALLER_FIXTURE_TEST_OK'

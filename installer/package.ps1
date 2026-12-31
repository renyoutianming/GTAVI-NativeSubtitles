[CmdletBinding()]
param([string]$Version)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$dist = Join-Path $repo 'dist'
$asi = Join-Path $dist 'GtaNativeSub.asi'
if (-not (Test-Path -LiteralPath $asi -PathType Leaf)) { throw 'Build GtaNativeSub.asi first.' }
if (-not $Version) {
    $first = Get-Content -LiteralPath (Join-Path $repo 'NOTICE.txt') -TotalCount 1
    if ($first -match '([0-9]+\.[0-9]+\.[0-9]+)') { $Version = $Matches[1] }
}
if (-not $Version) { throw 'Version could not be determined.' }
$audioProbe = Join-Path $repo 'third_party/gtaSub/GtaSub.asi'
if (-not (Test-Path -LiteralPath $audioProbe -PathType Leaf)) { throw 'Missing third_party/gtaSub/GtaSub.asi.' }
$bridgeAssets = @('gtasub_subs.pack.sqlite', 'catalog.vsc', 'probe_map.sqlite', 'radio_stations.json')
foreach ($name in $bridgeAssets) {
    if (-not (Test-Path -LiteralPath "$repo/worker_assets/$name" -PathType Leaf)) {
        throw "Missing worker asset: worker_assets/$name"
    }
}
if (-not (Test-Path -LiteralPath "$repo/runtime/python.exe" -PathType Leaf)) {
    throw 'Missing bundled Python runtime: runtime/python.exe'
}
$packageName = "GtaNativeSub-$Version-scarlett-6AF783D4"
$package = Join-Path "$repo/.temp/release" $packageName
$zip = Join-Path $dist "$packageName.zip"
if (Test-Path -LiteralPath $package) { throw "Release staging already exists: $package" }
if (Test-Path -LiteralPath $zip) { throw "Release ZIP already exists: $zip" }

New-Item -ItemType Directory -Force -Path "$package/GtaNativeSub/data", "$package/GtaNativeSub/profiles",
    "$package/GtaNativeSub/runtime", "$package/GtaNativeSub/tools", "$package/GtaNativeSub/gamesub",
    "$package/GtaNativeSub/worker_assets", "$package/installer", "$package/source" | Out-Null
Copy-Item -LiteralPath $asi -Destination "$package/GtaNativeSub.asi"
Copy-Item -LiteralPath $audioProbe -Destination "$package/GtaSub.asi"
foreach ($name in @('config.ini', 'NOTICE.txt', 'LICENSE', 'LICENSE-TRANSLATIONS.md')) {
    Copy-Item -LiteralPath (Join-Path $repo $name) -Destination "$package/GtaNativeSub/$name"
}
Copy-Item -LiteralPath "$repo/data/zh-Hans.nsr" -Destination "$package/GtaNativeSub/data/zh-Hans.nsr"
Copy-Item -Path "$repo/profiles/*.ini*" -Destination "$package/GtaNativeSub/profiles/"
Copy-Item -Path "$repo/installer/*.ps1" -Destination "$package/installer/"
Copy-Item -Path "$repo/installer/*.bat" -Destination "$package/installer/"
Copy-Item -LiteralPath "$repo/installer/languages.json" -Destination "$package/installer/languages.json"
New-Item -ItemType Directory -Force -Path "$package/installer/manager-i18n" | Out-Null
Copy-Item -Path "$repo/installer/manager-i18n/*.json" -Destination "$package/installer/manager-i18n/"
# Translations for the setup wizard (one JSON per language, UTF-8).
New-Item -ItemType Directory -Force -Path "$package/installer/i18n" | Out-Null
Copy-Item -Path "$repo/installer/i18n/*.json" -Destination "$package/installer/i18n/"
# Double-click entries at the package root: they only forward to installer\setup.ps1 / update.ps1.
$zhInstall = [string][char]0x5B89 + [char]0x88C5
$zhRemove = [string][char]0x5378 + [char]0x8F7D
$zhUpdate = [string][char]0x66F4 + [char]0x65B0
$zhManager = [string][char]0x7BA1 + [char]0x7406
foreach ($name in @('Install.bat', 'Uninstall.bat', 'Update.bat', "$zhInstall.bat", "$zhRemove.bat", "$zhUpdate.bat")) {
    $text = Get-Content -LiteralPath "$repo/installer/$name" -Raw
    $text = $text.Replace('%~dp0setup.ps1', '%~dp0installer\setup.ps1').Replace('%~dp0update.ps1', '%~dp0installer\update.ps1')
    [IO.File]::WriteAllText((Join-Path $package $name), $text.Replace("`r`n", "`n").Replace("`n", "`r`n"), [Text.ASCIIEncoding]::new())
}
# The subtitle manager entry points already prefer installer\manager.ps1 when
# they are started from the package root, so they are copied verbatim.
foreach ($name in @('Manager.bat', "$zhManager.bat")) {
    $text = Get-Content -LiteralPath "$repo/installer/$name" -Raw
    [IO.File]::WriteAllText((Join-Path $package $name), $text.Replace("`r`n", "`n").Replace("`n", "`r`n"), [Text.ASCIIEncoding]::new())
}
# Audio caption bridge: portable Python runtime, worker + probe modules and the packed cue data.
Copy-Item -Path "$repo/runtime/*" -Destination "$package/GtaNativeSub/runtime/" -Recurse
Copy-Item -LiteralPath "$repo/tools/native_subtitles_worker.py" -Destination "$package/GtaNativeSub/tools/native_subtitles_worker.py"
Copy-Item -LiteralPath "$repo/tools/update_checker.py" -Destination "$package/GtaNativeSub/tools/update_checker.py"
Copy-Item -LiteralPath "$repo/tools/install_language.py" -Destination "$package/GtaNativeSub/tools/install_language.py"
Copy-Item -LiteralPath "$repo/tools/build_translation_map.py" -Destination "$package/GtaNativeSub/tools/build_translation_map.py"
Copy-Item -LiteralPath "$repo/tools/build_full_pack.py" -Destination "$package/GtaNativeSub/tools/build_full_pack.py"
Copy-Item -Path "$repo/gamesub/*.py" -Destination "$package/GtaNativeSub/gamesub/"
foreach ($name in $bridgeAssets) {
    Copy-Item -LiteralPath "$repo/worker_assets/$name" -Destination "$package/GtaNativeSub/worker_assets/$name"
}
# Restricted mod managers (6Mods / OpenSix) copy data files but skip every .py
# source, which would leave the audio caption bridge without its worker. Ship
# the same worker and probe modules as a zipapp that the bundled python.exe
# runs straight from worker_assets\worker_bundle.txt.
$workerBundle = "$package/GtaNativeSub/worker_assets/worker_bundle.txt"
& "$repo/runtime/python.exe" "$repo/tools/build_worker_bundle.py" --root "$repo" --output $workerBundle
if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $workerBundle -PathType Leaf)) {
    throw 'Worker bundle could not be built.'
}
foreach ($name in @('LICENSE', 'LICENSE-TRANSLATIONS.md', 'NOTICE.txt')) {
    Copy-Item -LiteralPath (Join-Path $repo $name) -Destination "$package/$name"
    Copy-Item -LiteralPath (Join-Path $repo $name) -Destination "$package/source/$name"
}
Copy-Item -LiteralPath "$repo/build.ps1" -Destination "$package/source/build.ps1"
foreach ($dir in @('src', 'tools', 'tests', 'third_party', 'installer', 'gamesub')) {
    if ($dir -eq 'installer') { continue }   # already copied above (without the test fixtures)
    Get-ChildItem -LiteralPath (Join-Path $repo $dir) -Recurse -File |
        Where-Object { $_.FullName -notmatch '\\__pycache__\\' -and $_.Extension -ne '.pyc' } |
        ForEach-Object {
            $relative = $_.FullName.Substring($repo.Length).TrimStart('\')
            $destination = Join-Path "$package/source" $relative
            New-Item -ItemType Directory -Force -Path (Split-Path $destination -Parent) | Out-Null
            Copy-Item -LiteralPath $_.FullName -Destination $destination
        }
}
$checksums = @()
foreach ($relative in @('GtaNativeSub.asi', 'GtaSub.asi', 'GtaNativeSub/config.ini',
                        'GtaNativeSub/data/zh-Hans.nsr',
                        'GtaNativeSub/profiles/game_scarlett_master_6AF783D4.ini',
                        'GtaNativeSub/profiles/scarlett_signature.ini',
                        'GtaNativeSub/runtime/python.exe',
                        'Manager.bat',
                        "$zhManager.bat",
                        'installer/manager.ps1',
                        'installer/languages.json',
                        'installer/manager-i18n/en.json',
                        'GtaNativeSub/tools/native_subtitles_worker.py',
                        'GtaNativeSub/tools/install_language.py',
                        'GtaNativeSub/tools/build_translation_map.py',
                        'GtaNativeSub/tools/build_full_pack.py',
                        'GtaNativeSub/gamesub/probe_speech.py',
                        'GtaNativeSub/worker_assets/worker_bundle.txt',
                        'GtaNativeSub/worker_assets/gtasub_subs.pack.sqlite')) {
    $hash = (Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $package $relative)).Hash.ToLowerInvariant()
    $checksums += "$hash  $relative"
}
[IO.File]::WriteAllLines("$package/SHA256SUMS.txt", $checksums, [Text.UTF8Encoding]::new($false))
Compress-Archive -Path "$package/*" -DestinationPath $zip -CompressionLevel Optimal
Write-Host "RELEASE_OK|$zip|$((Get-Item $zip).Length)"

# Small "updater only" download for people who cannot reach GitHub directly:
# the online updater plus the detection library and its translations.
$updaterName = "GtaNativeSub-Updater-$Version"
$updater = Join-Path "$repo/.temp/release" $updaterName
$updaterZip = Join-Path $dist "$updaterName.zip"
if (Test-Path -LiteralPath $updater) { throw "Updater staging already exists: $updater" }
if (Test-Path -LiteralPath $updaterZip) { throw "Updater ZIP already exists: $updaterZip" }
New-Item -ItemType Directory -Force -Path "$updater/installer" | Out-Null
Copy-Item -LiteralPath "$package/Update.bat", "$package/$zhUpdate.bat" -Destination "$updater/"
foreach ($name in @('update.ps1', 'ui.ps1', 'discover.ps1')) { Copy-Item -LiteralPath "$package/installer/$name" -Destination "$updater/installer/" }
Copy-Item -LiteralPath "$package/installer/i18n" -Destination "$updater/installer/i18n" -Recurse
# README.txt is assembled from two UTF-8 files so this script stays ASCII-only.
$readme = @(Get-Content -LiteralPath "$repo/installer/UPDATER-README.en.txt" -Encoding UTF8 -Raw) + @(
    '', '- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -', '') +
    @(Get-Content -LiteralPath "$repo/installer/UPDATER-README.zh-Hans.txt" -Encoding UTF8 -Raw)
$readmeText = ($readme -join "`r`n").Replace('VERSION', $Version)
[IO.File]::WriteAllText("$updater/README.txt", $readmeText, [Text.UTF8Encoding]::new($true))
Compress-Archive -Path "$updater/*" -DestinationPath $updaterZip -CompressionLevel Optimal
Write-Host "UPDATER_OK|$updaterZip|$((Get-Item $updaterZip).Length)"

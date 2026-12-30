[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$RunnerPath,
    [Parameter(Mandatory = $true)][string]$GamePath,
    [string]$LoaderDirectory = 'plugins',
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$packageRoot = Split-Path -Parent $scriptRoot
$releaseAsi = Join-Path $packageRoot 'GtaNativeSub.asi'
$repoAsi = Join-Path $packageRoot 'dist/GtaNativeSub.asi'
if (Test-Path -LiteralPath $releaseAsi -PathType Leaf) {
    $asi = $releaseAsi
    $payload = Join-Path $packageRoot 'GtaNativeSub'
    $audioProbe = Join-Path $packageRoot 'GtaSub.asi'
} elseif (Test-Path -LiteralPath $repoAsi -PathType Leaf) {
    $asi = $repoAsi
    $payload = $packageRoot
    $audioProbe = Join-Path $packageRoot 'third_party/gtaSub/GtaSub.asi'
} else {
    throw 'GtaNativeSub.asi not found in the release package or dist folder.'
}

$game = (Resolve-Path -LiteralPath $GamePath).Path
$runner = (Resolve-Path -LiteralPath $RunnerPath).Path
$loader = if ([System.IO.Path]::IsPathRooted($LoaderDirectory)) {
    $LoaderDirectory
} else {
    Join-Path $runner $LoaderDirectory
}
if (-not (Test-Path -LiteralPath $loader -PathType Container)) {
    throw "Loader folder missing: $loader"
}
if (-not (Test-Path -LiteralPath $audioProbe -PathType Leaf)) {
    throw "Audio probe ASI is missing: $audioProbe"
}
$isPlugins = (Split-Path -Leaf $loader) -ieq 'plugins'
$gameExe = Join-Path $game 'game/game_scarlett_master.exe'
if ($isPlugins) {
    if (-not (Test-Path -LiteralPath (Join-Path $runner 'xinput1_4.dll') -PathType Leaf)) {
        throw 'VISE/ASI loader xinput1_4.dll was not found in the runner folder.'
    }
    if (-not (Test-Path -LiteralPath (Join-Path $runner 'vise_core.dll') -PathType Leaf)) {
        throw 'vise_core.dll was not found in the runner folder.'
    }
} else {
    $viceHook = @((Join-Path $runner 'ViceHook.dll'), (Join-Path $loader 'ViceHook.dll')) |
        Where-Object { Test-Path -LiteralPath $_ -PathType Leaf }
    if (-not $viceHook) {
        throw "ViceHook.dll was not found in the runner or loader folder for: $loader"
    }
}
if (-not (Test-Path -LiteralPath $gameExe -PathType Leaf)) { throw "Game executable not found: $gameExe" }
$payloadFiles = @(
    'config.ini', 'data/zh-Hans.nsr', 'profiles/game_scarlett_master_6AF783D4.ini',
    'runtime/python.exe', 'tools/native_subtitles_worker.py', 'gamesub/probe_speech.py',
    'worker_assets/gtasub_subs.pack.sqlite', 'worker_assets/catalog.vsc',
    'worker_assets/probe_map.sqlite', 'worker_assets/radio_stations.json'
)
foreach ($relative in $payloadFiles) {
    if (-not (Test-Path -LiteralPath (Join-Path $payload $relative) -PathType Leaf)) {
        throw "Package payload is incomplete: $relative"
    }
}

$stream = [System.IO.File]::OpenRead($gameExe)
$reader = [System.IO.BinaryReader]::new($stream)
try {
    $stream.Position = 0x3C
    $peOffset = $reader.ReadUInt32()
    $stream.Position = $peOffset + 8
    $timestamp = $reader.ReadUInt32()
} finally {
    $reader.Dispose(); $stream.Dispose()
}
$profilePath = Join-Path $payload 'profiles/game_scarlett_master_6AF783D4.ini'
$profileText = Get-Content -LiteralPath $profilePath -Raw
if ($profileText -notmatch 'coff_timestamp=0x([0-9A-Fa-f]+)') { throw 'Profile PE timestamp is missing.' }
$profileTimestamp = [Convert]::ToUInt32($Matches[1], 16)
if ($timestamp -ne $profileTimestamp) {
    throw ('Game build mismatch: exe=0x{0:X8} profile=0x{1:X8}' -f $timestamp, $profileTimestamp)
}

$targetAsi = Join-Path $loader 'GtaNativeSub.asi'
$targetPayload = Join-Path $loader 'GtaNativeSub'
$targetProbe = Join-Path $loader 'GtaSub.asi'
if ((Test-Path -LiteralPath $targetAsi) -or (Test-Path -LiteralPath $targetPayload) -or
    (Test-Path -LiteralPath $targetProbe)) {
    throw 'GtaNativeSub is already installed. Use reinstall.ps1 for a verified backup, cleanup and reinstall.'
}
$processNames = @('game_scarlett_master', 'vodka', 'vodka-launcher', 'vodka-continued', 'vodka-continued-launcher', 'larp', 'AmericasLauncher')
if (-not $DryRun) {
    $running = Get-Process -ErrorAction SilentlyContinue | Where-Object { $processNames -contains $_.ProcessName }
    if ($running) { throw 'Close the game and launcher before installing.' }
}

$copies = [System.Collections.Generic.List[object]]::new()
function Add-Copy([string]$Source, [string]$Relative) {
    if (-not (Test-Path -LiteralPath $Source -PathType Leaf)) { throw "Missing package file: $Source" }
    $copies.Add([pscustomobject]@{ Source = $Source; Relative = $Relative })
}
function Add-Tree([string]$Source, [string]$RelativeBase) {
    if (-not (Test-Path -LiteralPath $Source -PathType Container)) { throw "Missing package folder: $Source" }
    $files = @(Get-ChildItem -LiteralPath $Source -Recurse -File |
        Where-Object { $_.FullName -notmatch '\\__pycache__\\' -and $_.Extension -ne '.pyc' })
    if ($files.Count -eq 0) { throw "Package folder is empty: $Source" }
    foreach ($file in $files) {
        $relative = $file.FullName.Substring($Source.Length).TrimStart('\').Replace('\', '/')
        Add-Copy $file.FullName ($RelativeBase + '/' + $relative)
    }
}
Add-Copy $asi 'GtaNativeSub.asi'
Add-Copy $audioProbe 'GtaSub.asi'
foreach ($relative in @('config.ini', 'data/zh-Hans.nsr', 'NOTICE.txt', 'LICENSE', 'LICENSE-TRANSLATIONS.md')) {
    Add-Copy (Join-Path $payload $relative) ('GtaNativeSub/' + $relative)
}
foreach ($file in Get-ChildItem -LiteralPath (Join-Path $payload 'profiles') -File) {
    Add-Copy $file.FullName ('GtaNativeSub/profiles/' + $file.Name)
}
Add-Tree (Join-Path $payload 'runtime') 'GtaNativeSub/runtime'
Add-Tree (Join-Path $payload 'gamesub') 'GtaNativeSub/gamesub'
Add-Copy (Join-Path $payload 'tools/native_subtitles_worker.py') 'GtaNativeSub/tools/native_subtitles_worker.py'
Add-Tree (Join-Path $payload 'worker_assets') 'GtaNativeSub/worker_assets'
Add-Copy (Join-Path $scriptRoot 'uninstall.ps1') 'GtaNativeSub/uninstall.ps1'

$installed = [System.Collections.Generic.List[string]]::new()
foreach ($item in $copies) {
    $destination = Join-Path $loader $item.Relative
    if ($DryRun) {
        Write-Host "[DryRun] $destination"
        $installed.Add($item.Relative.Replace('/', '\'))
        continue
    }
    New-Item -ItemType Directory -Force -Path (Split-Path $destination -Parent) | Out-Null
    Copy-Item -LiteralPath $item.Source -Destination $destination -ErrorAction Stop
    if ((Get-FileHash -Algorithm SHA256 -LiteralPath $item.Source).Hash -ne
        (Get-FileHash -Algorithm SHA256 -LiteralPath $destination).Hash) {
        throw "Installed hash mismatch: $destination"
    }
    $installed.Add($item.Relative.Replace('/', '\'))
}
$version = '0.4.9'
$notice = Join-Path $payload 'NOTICE.txt'
if (Test-Path -LiteralPath $notice) {
    $first = Get-Content -LiteralPath $notice -TotalCount 1
    if ($first -match '([0-9]+\.[0-9]+\.[0-9]+)') { $version = $Matches[1] }
}
$loaderLabel = if ($isPlugins) { 'VISE plugins' } else { 'ViceHook mods (' + (Split-Path -Leaf $loader) + ')' }
$manifest = [pscustomobject]@{
    name = 'GtaNativeSub'; version = $version; installed_at = (Get-Date).ToString('o')
    game_path = $game; runner_path = $runner; loader = $loaderLabel
    loader_path = $loader; files = @($installed)
}
if ($DryRun) {
    Write-Host 'Preview only; no files were copied.'
} else {
    $manifest | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $targetPayload 'install.json') -Encoding UTF8
    Write-Host "INSTALL_OK|$targetAsi"
}

[CmdletBinding()]
param(
    [string]$RunnerPath,
    [string]$GamePath,
    [string]$LoaderDirectory = 'plugins',
    [string]$SearchRoot,
    [switch]$AllowUnknownLoader,
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'discover.ps1')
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

$payloadFiles = @(
    'config.ini', 'data/zh-Hans.nsr', 'profiles/game_scarlett_master_6AF783D4.ini',
    'profiles/scarlett_signature.ini',
    'runtime/python.exe', 'tools/native_subtitles_worker.py', 'gamesub/probe_speech.py',
    'worker_assets/gtasub_subs.pack.sqlite', 'worker_assets/catalog.vsc',
    'worker_assets/probe_map.sqlite', 'worker_assets/radio_stations.json'
)
foreach ($relative in $payloadFiles) {
    if (-not (Test-Path -LiteralPath (Join-Path $payload $relative) -PathType Leaf)) {
        throw "Package payload is incomplete: $relative"
    }
}
$profileSpec = Get-NsrProfileSpec (Join-Path $payload 'profiles/game_scarlett_master_6AF783D4.ini')
if (-not $profileSpec -or -not $profileSpec.Timestamp -or $profileSpec.Expected.Count -lt 8 -or -not $profileSpec.Rva) {
    throw 'Profile PE timestamp / expected signature / RVA is incomplete.'
}

# Auto-discover the runner and game image when arguments are omitted so the
# same package works with the many launchers tracked on PortWatch VI.
$explicitLoader = $PSBoundParameters.ContainsKey('LoaderDirectory')
$autoSelected = $false
if (-not $RunnerPath -or -not $GamePath) {
    $candidates = Find-NsrRunnerCandidates $SearchRoot
    if ($RunnerPath) {
        $candidates = @($candidates | Where-Object { $_.RunnerPath -ieq (Resolve-Path -LiteralPath $RunnerPath).Path })
    }
    $matched = $null
    foreach ($candidate in $candidates) {
        $foundExe = Find-NsrGameExe $GamePath $candidate.RunnerPath $profileSpec
        if ($foundExe) {
            $matched = [pscustomobject]@{
                RunnerPath = $candidate.RunnerPath
                GameExe = $foundExe
                LoaderPath = $candidate.LoaderPath
                LoaderKind = $candidate.LoaderKind
            }
            break
        }
    }
    if (-not $matched) {
        throw 'Could not auto-detect a compatible runner + game image. Pass -RunnerPath, -GamePath and optionally -LoaderDirectory, or set VODKA_HOME / LARP_HOME / VICTORY_HOME / GTA6_GAME_PATH.'
    }
    $RunnerPath = $matched.RunnerPath
    $GamePath = $matched.GameExe
    if (-not $explicitLoader) {
        $LoaderDirectory = $matched.LoaderPath
        $loaderKind = $matched.LoaderKind
    }
    $autoSelected = $true
    Write-Host "Auto-detected runner: $RunnerPath"
    Write-Host "Auto-detected game:   $($matched.GameExe)"
    Write-Host "Auto-detected loader: $LoaderDirectory ($loaderKind)"
} else {
    $GamePath = (Resolve-Path -LiteralPath $GamePath).Path
}

$runner = (Resolve-Path -LiteralPath $RunnerPath).Path
$loaderChoice = Get-NsrLoaderChoice $runner ($(if ($explicitLoader) { $LoaderDirectory } else { '' }))
$loader = if ($loaderChoice) {
    $loaderChoice.LoaderPath
} elseif ([System.IO.Path]::IsPathRooted($LoaderDirectory)) {
    $LoaderDirectory
} else {
    Join-Path $runner $LoaderDirectory
}
if (-not (Test-Path -LiteralPath $loader -PathType Container)) {
    if ($autoSelected -and -not $explicitLoader -and -not $DryRun) {
        New-Item -ItemType Directory -Force -Path $loader | Out-Null
    } else {
        throw "Loader folder missing: $loader"
    }
}
if (-not (Test-Path -LiteralPath $audioProbe -PathType Leaf)) {
    throw "Audio probe ASI is missing: $audioProbe"
}
$loaderKind = if ($loaderChoice) { $loaderChoice.LoaderKind } else { 'Custom loader' }
$loaderMarkers = @('xinput1_4.dll', 'dinput8.dll', 'winmm.dll', 'dxgi.dll', 'vise_core.dll',
                   'ViceHook.dll', 'AudacityHook.dll', 'ScriptHookVI.dll', 'shvi_core.dll', 'a6modloader.dll')
$hasLoader = @($loaderMarkers | Where-Object {
    (Test-Path -LiteralPath (Join-Path $runner $_) -PathType Leaf) -or
    (Test-Path -LiteralPath (Join-Path $loader $_) -PathType Leaf)
}).Count -gt 0
if (-not $hasLoader -and -not $AllowUnknownLoader) {
    throw "No recognised VISE/ViceHook/ScriptHookVI/proxy ASI loader was found beside $runner. Install a loader first, or pass -AllowUnknownLoader for manual injection."
}
$gameExe = Find-NsrGameExe $GamePath $runner $profileSpec
if (-not $gameExe) {
    throw "No compatible GTA VI game image was found for $GamePath / $runner (timestamp 0x$('{0:X8}' -f $profileSpec.Timestamp) or subtitle_add signature)."
}
$peInfo = Get-NsrPeInfo $gameExe
if ($peInfo.Timestamp -ne $profileSpec.Timestamp) {
    if (-not (Test-NsrImageSignature $peInfo $profileSpec.Expected $profileSpec.Rva)) {
        throw ('Game build mismatch: exe=0x{0:X8} profile=0x{1:X8} (signature did not match either)' -f
               $peInfo.Timestamp, $profileSpec.Timestamp)
    }
    Write-Host "Note: game PE timestamp 0x$('{0:X8}' -f $peInfo.Timestamp) differs from profile; exact subtitle_add signature matched."
}

$targetAsi = Join-Path $loader 'GtaNativeSub.asi'
$targetPayload = Join-Path $loader 'GtaNativeSub'
$targetProbe = Join-Path $loader 'GtaSub.asi'
if ((Test-Path -LiteralPath $targetAsi) -or (Test-Path -LiteralPath $targetPayload) -or
    (Test-Path -LiteralPath $targetProbe)) {
    throw 'GtaNativeSub is already installed. Use reinstall.ps1 for a verified backup, cleanup and reinstall.'
}
if (-not $DryRun -and (Test-NsrGameRunning $runner $gameExe)) {
    throw 'The game is still running from this runner. Close it before installing.'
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
$version = '0.5.0'
$notice = Join-Path $payload 'NOTICE.txt'
if (Test-Path -LiteralPath $notice) {
    $first = Get-Content -LiteralPath $notice -TotalCount 1
    if ($first -match '([0-9]+\.[0-9]+\.[0-9]+)') { $version = $Matches[1] }
}
$loaderLabel = $loaderKind + ' (' + (Split-Path -Leaf $loader) + ')'
$manifest = [pscustomobject]@{
    name = 'GtaNativeSub'; version = $version; installed_at = (Get-Date).ToString('o')
    game_path = (Split-Path -Parent $gameExe); runner_path = $runner; loader = $loaderLabel
    loader_path = $loader; auto_detected = [bool]$autoSelected; files = @($installed)
}
if ($DryRun) {
    Write-Host 'Preview only; no files were copied.'
} else {
    $manifest | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $targetPayload 'install.json') -Encoding UTF8
    Write-Host "INSTALL_OK|$targetAsi"
}

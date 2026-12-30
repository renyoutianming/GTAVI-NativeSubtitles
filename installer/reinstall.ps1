[CmdletBinding()]
param(
    [string]$RunnerPath,
    [string]$GamePath,
    [string]$LoaderDirectory = 'plugins',
    [string]$SearchRoot,
    [string]$BackupDirectory,
    [switch]$Execute
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'discover.ps1')
$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$packageRoot = Split-Path -Parent $scriptRoot
$releaseAsi = Join-Path $packageRoot 'GtaNativeSub.asi'
$repoAsi = Join-Path $packageRoot 'dist/GtaNativeSub.asi'
if (Test-Path -LiteralPath $releaseAsi -PathType Leaf) {
    $payload = Join-Path $packageRoot 'GtaNativeSub'
    $audioProbe = Join-Path $packageRoot 'GtaSub.asi'
} elseif (Test-Path -LiteralPath $repoAsi -PathType Leaf) {
    $payload = $packageRoot
    $audioProbe = Join-Path $packageRoot 'third_party/gtaSub/GtaSub.asi'
} else {
    throw 'Build or release package not found.'
}
$required = @(
    'config.ini', 'data/zh-Hans.nsr', 'profiles/game_scarlett_master_6AF783D4.ini',
    'runtime/python.exe', 'tools/native_subtitles_worker.py', 'gamesub/probe_speech.py',
    'worker_assets/gtasub_subs.pack.sqlite', 'worker_assets/catalog.vsc',
    'worker_assets/probe_map.sqlite', 'worker_assets/radio_stations.json'
)
foreach ($relative in $required) {
    if (-not (Test-Path -LiteralPath (Join-Path $payload $relative) -PathType Leaf)) {
        throw "Refusing to remove the old install because the new package is incomplete: $relative"
    }
}
if (-not (Test-Path -LiteralPath $audioProbe -PathType Leaf)) {
    throw 'Refusing to remove the old install because the new package is incomplete: GtaSub.asi'
}
$profileSpec = Get-NsrProfileSpec (Join-Path $payload 'profiles/game_scarlett_master_6AF783D4.ini')
if (-not $RunnerPath -or -not $GamePath) {
    $candidates = Find-NsrRunnerCandidates $SearchRoot
    if ($RunnerPath) {
        $candidates = @($candidates | Where-Object { $_.RunnerPath -ieq (Resolve-Path -LiteralPath $RunnerPath).Path })
    }
    foreach ($candidate in $candidates) {
        $foundExe = Find-NsrGameExe $GamePath $candidate.RunnerPath $profileSpec
        if ($foundExe) {
            $RunnerPath = $candidate.RunnerPath
            $GamePath = $foundExe
            if (-not $PSBoundParameters.ContainsKey('LoaderDirectory')) {
                $LoaderDirectory = $candidate.LoaderPath
            }
            Write-Host "Auto-detected runner: $RunnerPath"
            Write-Host "Auto-detected game:   $foundExe"
            break
        }
    }
}
if (-not $RunnerPath -or -not $GamePath) {
    throw 'Could not auto-detect runner and game image. Pass -RunnerPath, -GamePath and optionally -LoaderDirectory.'
}
$game = if (Test-Path -LiteralPath $GamePath -PathType Leaf) { (Resolve-Path -LiteralPath $GamePath).Path } else { (Resolve-Path -LiteralPath $GamePath).Path }
$runner = (Resolve-Path -LiteralPath $RunnerPath).Path
$loader = if ([System.IO.Path]::IsPathRooted($LoaderDirectory)) {
    $LoaderDirectory
} else {
    Join-Path $runner $LoaderDirectory
}
if (-not $BackupDirectory) {
    $BackupDirectory = Join-Path $loader ('.disabled/GtaNativeSub-reinstall-backup-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
}
Write-Host "Reinstall target: $loader"
Write-Host "Verified backup: $BackupDirectory"
if (-not $Execute) {
    Write-Host 'Preview only. Re-run with -Execute to clean and reinstall GtaNativeSub.'
    return
}

& (Join-Path $scriptRoot 'uninstall.ps1') -RunnerPath $runner -LoaderDirectory $loader -BackupDirectory $BackupDirectory -IncludeLegacyGtaSub -Execute
& (Join-Path $scriptRoot 'install.ps1') -RunnerPath $runner -GamePath $game -LoaderDirectory $loader
Write-Host "REINSTALL_OK|$BackupDirectory"

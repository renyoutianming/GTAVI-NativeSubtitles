[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$RunnerPath,
    [string]$LoaderDirectory = 'plugins',
    [string]$BackupDirectory,
    [switch]$IncludeLogs,
    [switch]$IncludeLegacyGtaSub,
    [switch]$Execute
)

$ErrorActionPreference = 'Stop'
$runner = (Resolve-Path -LiteralPath $RunnerPath).Path
$plugins = if ([System.IO.Path]::IsPathRooted($LoaderDirectory)) {
    $LoaderDirectory
} else {
    Join-Path $runner $LoaderDirectory
}
if (-not (Test-Path -LiteralPath $plugins -PathType Container)) {
    throw "Loader directory not found: $plugins"
}

$targets = @(
    (Join-Path $plugins 'GtaNativeSub.asi'),
    (Join-Path $plugins 'GtaNativeSub'),
    (Join-Path $plugins 'GtaSub.asi'),
    (Join-Path $plugins 'AudioProbe.aim'),
    (Join-Path $plugins 'AudioProbe.log'),
    (Join-Path $plugins 'AudioProbe.lookups'),
    (Join-Path $plugins 'AudioProbe.speech'),
    (Join-Path $plugins 'AudioProbe.state')
)
if ($IncludeLogs) { $targets += (Join-Path $plugins 'GtaNativeSub.log') }
if ($IncludeLegacyGtaSub) {
    $targets += @(
        (Join-Path $runner 'GtaSub'),
        (Join-Path $plugins 'GtaSub')
    )
}
$existing = @($targets | Where-Object { Test-Path -LiteralPath $_ })
Write-Host 'Uninstall scope (other mods are excluded):'
foreach ($target in $existing) { Write-Host "  $target" }
if ($existing.Count -eq 0) {
    Write-Host 'GtaNativeSub is not installed; nothing to remove.'
    return
}
if (-not $Execute) {
    Write-Host 'Preview only. Re-run with -Execute to back up and move these targets to the Recycle Bin.'
    return
}

$processNames = @('game_scarlett_master', 'vodka', 'vodka-launcher', 'vodka-continued', 'vodka-continued-launcher', 'larp', 'AmericasLauncher')
$running = Get-Process -ErrorAction SilentlyContinue | Where-Object { $processNames -contains $_.ProcessName }
if ($running) { throw 'Close the game and launcher before uninstalling.' }

if (-not $BackupDirectory) {
    $BackupDirectory = Join-Path "$plugins/.disabled" ("GtaNativeSub-backup-" + (Get-Date -Format 'yyyyMMdd-HHmmss'))
}
if (Test-Path -LiteralPath $BackupDirectory) { throw "Backup directory already exists: $BackupDirectory" }
New-Item -ItemType Directory -Force -Path $BackupDirectory | Out-Null

function Copy-VerifiedTree([string]$Source, [string]$Destination) {
    $item = Get-Item -LiteralPath $Source
    if (-not $item.PSIsContainer) {
        Copy-Item -LiteralPath $Source -Destination $Destination -ErrorAction Stop
        if ((Get-FileHash -Algorithm SHA256 -LiteralPath $Source).Hash -ne
            (Get-FileHash -Algorithm SHA256 -LiteralPath $Destination).Hash) {
            throw "Backup hash mismatch: $Source"
        }
        return
    }
    $files = @(Get-ChildItem -LiteralPath $Source -Recurse -File)
    foreach ($file in $files) {
        $relative = $file.FullName.Substring($Source.Length).TrimStart('\')
        $dest = Join-Path $Destination $relative
        New-Item -ItemType Directory -Force -Path (Split-Path $dest -Parent) | Out-Null
        Copy-Item -LiteralPath $file.FullName -Destination $dest -ErrorAction Stop
        if ((Get-FileHash -Algorithm SHA256 -LiteralPath $file.FullName).Hash -ne
            (Get-FileHash -Algorithm SHA256 -LiteralPath $dest).Hash) {
            throw "Backup hash mismatch: $($file.FullName)"
        }
    }
}

Add-Type -AssemblyName Microsoft.VisualBasic
$backedUp = @()
foreach ($target in $existing) {
    $relative = if ($target.StartsWith($runner, [System.StringComparison]::OrdinalIgnoreCase)) {
        $target.Substring($runner.Length).TrimStart('\')
    } else {
        Join-Path (Split-Path -Leaf $plugins) (Split-Path -Leaf $target)
    }
    $destination = Join-Path $BackupDirectory $relative
    New-Item -ItemType Directory -Force -Path (Split-Path $destination -Parent) | Out-Null
    Copy-VerifiedTree $target $destination
    $backedUp += $target
}
foreach ($target in $backedUp) {
    $item = Get-Item -LiteralPath $target
    if ($item.PSIsContainer) {
        [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteDirectory(
            $target, [Microsoft.VisualBasic.FileIO.UIOption]::OnlyErrorDialogs,
            [Microsoft.VisualBasic.FileIO.RecycleOption]::SendToRecycleBin)
    } else {
        [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteFile(
            $target, [Microsoft.VisualBasic.FileIO.UIOption]::OnlyErrorDialogs,
            [Microsoft.VisualBasic.FileIO.RecycleOption]::SendToRecycleBin)
    }
}
Write-Host "UNINSTALL_OK|$BackupDirectory"

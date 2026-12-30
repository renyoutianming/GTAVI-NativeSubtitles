# reinstall.ps1 - command-line entry point: update or repair GtaNativeSub.
# Keeps the player's config.ini (new options are added with defaults), backs up
# the current install, then installs the package. Default is a preview; add
# -Execute to apply. If nothing is installed yet it installs instead.
[CmdletBinding()]
param(
    [string]$RunnerPath,
    [string]$GamePath,
    [string]$LoaderDirectory,
    [string]$SearchRoot,
    [string]$BackupDirectory,
    [int]$KeepBackups = -1,
    [switch]$AllowUnknownGame,
    [switch]$AllowDowngrade,
    [switch]$IncludeLegacyGtaSub,
    [switch]$IncludeLogs,
    [switch]$Execute,
    [switch]$Yes,
    [string]$Language
)

$ErrorActionPreference = 'Stop'
$arguments = @{ Action = 'Update'; NoPause = $true; Language = $Language }
foreach ($name in @('RunnerPath', 'GamePath', 'LoaderDirectory', 'SearchRoot', 'BackupDirectory', 'AllowUnknownGame', 'AllowDowngrade', 'IncludeLegacyGtaSub', 'IncludeLogs')) {
    if ($PSBoundParameters.ContainsKey($name)) { $arguments[$name] = $PSBoundParameters[$name] }
}
if ($PSBoundParameters.ContainsKey('KeepBackups')) { $arguments['KeepBackups'] = $KeepBackups }
if ($Execute -or $Yes) { $arguments['Yes'] = $true } else { $arguments['DryRun'] = $true }
& (Join-Path $PSScriptRoot 'setup.ps1') @arguments
exit $LASTEXITCODE

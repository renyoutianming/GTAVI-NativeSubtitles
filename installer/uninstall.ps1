# uninstall.ps1 - command-line entry point: remove GtaNativeSub.
# Works from the release package (installer\) and from the copy installed in
# the mod folder (GtaNativeSub\uninstall.ps1 next to installer\setup.ps1).
# Default is a preview; -Execute backs up, then moves the files to the Recycle Bin.
[CmdletBinding()]
param(
    [string]$RunnerPath,
    [string]$LoaderDirectory,
    [string]$SearchRoot,
    [string]$BackupDirectory,
    [int]$KeepBackups = -1,
    [switch]$IncludeLogs,
    [switch]$IncludeLegacyGtaSub,
    [switch]$All,
    [switch]$Execute,
    [switch]$Yes,
    [string]$Language
)

$ErrorActionPreference = 'Stop'
$setup = $null
foreach ($candidate in @((Join-Path $PSScriptRoot 'setup.ps1'), (Join-Path $PSScriptRoot 'installer\setup.ps1'))) {
    if (Test-Path -LiteralPath $candidate -PathType Leaf) { $setup = $candidate; break }
}
if (-not $setup) {
    Write-Host 'GtaNativeSub uninstall: setup.ps1 was not found. Run uninstall.bat from the release package instead.'
    exit 2
}
$arguments = @{ Action = 'Uninstall'; NoPause = $true; Language = $Language }
foreach ($name in @('RunnerPath', 'LoaderDirectory', 'SearchRoot', 'BackupDirectory', 'IncludeLogs', 'IncludeLegacyGtaSub', 'All')) {
    if ($PSBoundParameters.ContainsKey($name)) { $arguments[$name] = $PSBoundParameters[$name] }
}
if ($PSBoundParameters.ContainsKey('KeepBackups')) { $arguments['KeepBackups'] = $KeepBackups }
if ($Execute) { $arguments['Yes'] = $true } else { $arguments['DryRun'] = $true }
if ($Yes) { $arguments['Yes'] = $true; $arguments.Remove('DryRun') }
& $setup @arguments
exit $LASTEXITCODE

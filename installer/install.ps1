# install.ps1 - command-line entry point: install GtaNativeSub.
# Without arguments it detects the game and launcher and asks for confirmation
# in the console. Add -DryRun to preview, -Yes to accept the detected defaults.
[CmdletBinding()]
param(
    [string]$RunnerPath,
    [string]$GamePath,
    [string]$LoaderDirectory,
    [string]$SearchRoot,
    [switch]$AllowUnknownLoader,
    [switch]$AllowUnknownGame,
    [switch]$DryRun,
    [switch]$Yes,
    [string]$Language
)

$ErrorActionPreference = 'Stop'
$setup = Join-Path $PSScriptRoot 'setup.ps1'
& $setup -Action Install -NoPause @PSBoundParameters
exit $LASTEXITCODE

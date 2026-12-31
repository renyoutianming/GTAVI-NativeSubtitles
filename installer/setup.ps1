# setup.ps1 - install, update, repair or uninstall GtaNativeSub.
#
#   Double-click Install.bat (or its Chinese alias) for the guided flow: the
#   setup looks for the game folder, the launcher's mod folder and any
#   existing install, shows what it found and asks for confirmation before it
#   writes anything.
#
#   Unattended use:
#     powershell -ExecutionPolicy Bypass -File setup.ps1 -Yes
#     powershell -ExecutionPolicy Bypass -File setup.ps1 -Action Uninstall -Yes
#     powershell -ExecutionPolicy Bypass -File setup.ps1 -Action Update -Yes -RunnerPath "..." -LoaderDirectory mods
#
# All messages come from i18n\<language>.json (see ui.ps1).
[CmdletBinding()]
param(
    [ValidateSet('Auto', 'Install', 'Update', 'Repair', 'Uninstall')][string]$Action = 'Auto',
    [string]$RunnerPath,
    [string]$GamePath,
    [string]$LoaderDirectory,
    [string]$SearchRoot,
    [string]$Language,
    [switch]$Yes,
    [switch]$NonInteractive,
    [switch]$DryRun,
    [switch]$AllowUnknownLoader,
    [switch]$AllowUnknownGame,
    [switch]$AllowDowngrade,
    [string]$BackupDirectory,
    [int]$KeepBackups = -1,
    [switch]$IncludeLogs,
    [switch]$IncludeLegacyGtaSub,
    [switch]$All,
    [switch]$NoPause
)

$ErrorActionPreference = 'Stop'
$scriptRoot = $PSScriptRoot
$libDir = $scriptRoot
foreach ($candidate in @($scriptRoot, (Join-Path $scriptRoot 'installer'))) {
    if ((Test-Path -LiteralPath (Join-Path $candidate 'engine.ps1') -PathType Leaf) -and
        (Test-Path -LiteralPath (Join-Path $candidate 'discover.ps1') -PathType Leaf)) {
        $libDir = $candidate
        break
    }
}
foreach ($name in @('ui.ps1', 'discover.ps1', 'engine.ps1')) {
    $file = Join-Path $libDir $name
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
        Write-Host ('GtaNativeSub setup: missing support file ' + $name + '. Run the uninstall program inside the mod folder or reinstall from the release package.')
        exit 2
    }
    . $file
}

$script:NsrChangeState = 'none'
$script:NsrOptions = $PSBoundParameters
$forcedInteractive = [bool]$env:NSR_FORCE_INTERACTIVE
$script:NsrNonInteractive = [bool](-not $forcedInteractive -and ($Yes -or $NonInteractive -or $env:NSR_NO_INPUT -or [Console]::IsInputRedirected -or -not [Environment]::UserInteractive))

function Get-NsrOption([string]$Name) {
    if ($script:NsrOptions.ContainsKey($Name)) { return $script:NsrOptions[$Name] }
    return $null
}

function Get-NsrKindLabel([string]$Kind, [int]$Count) {
    switch ($Kind) {
        'asi' { return (NsrT 'kind_asi') }
        'shvi' { return (NsrT 'kind_shvi') }
        'game' { return (NsrT 'kind_game') }
        'collection' { return (NsrT 'kind_collection' $Count) }
        'root' { return (NsrT 'kind_root') }
        default { return (NsrT 'kind_manual') }
    }
}

function Get-NsrSourceLabel([string]$Code, [string]$Note) {
    $label = NsrT ('src_' + $Code)
    if ($Note) { $label += ' (' + $Note + ')' }
    return $label
}

function Format-NsrMb([int64]$Bytes) { return [Math]::Round($Bytes / 1MB) }

function Format-NsrVersion($Site) {
    if ($Site -and $Site.Version) { return $Site.Version }
    return (NsrT 'inst_unknown')
}

function Get-NsrSiteForLoader($Sites, [string]$Loader) {
    foreach ($site in @($Sites)) {
        if ($site -and $site.LoaderPath -ieq $Loader) { return $site }
    }
    return $null
}

function New-NsrStamp { return (Get-Date -Format 'yyyyMMdd-HHmmss') }

function New-NsrTargetForSite($Site) {
    return [pscustomobject]@{
        Game = $null; Runner = $Site.RunnerPath; Loader = $Site.LoaderPath
        Kind = 'existing'; Evidence = @(); KindLabel = $Site.LoaderPath; Site = $Site
    }
}

function Show-NsrBanner {
    Write-Nsr (NsrT 'title') 'Title'
    Write-Nsr ('  ' + (NsrT 'subtitle')) 'Dim'
}

# ------------------------------------------------------------- scan summary

function Show-NsrScanSummary($Games, $Runners, $Sites, [double]$Seconds, [bool]$Truncated) {
    Write-Nsr (NsrT 'scan_done' $Seconds) 'Dim'
    Write-Nsr (NsrT 'game_title') 'Head'
    if (@($Games).Count -eq 0) {
        Write-Nsr ('  - ' + (NsrT 'game_none')) 'Warn'
    } else {
        $index = 0
        foreach ($game in $Games) {
            $index++
            if ($index -gt 4) { break }
            $state = if ($game.Verified) { NsrT 'game_build_ok' } else { NsrT 'game_build_bad' }
            $color = if ($game.Verified) { 'Good' } else { 'Warn' }
            $source = Get-NsrSourceLabel $game.Sources[0] ([string]($game.Notes | Select-Object -First 1))
            Write-Nsr ('  * ' + $game.Exe) 'Info'
            Write-Nsr ('      [' + $state + ']  ' + (NsrT 'via' $source)) $color
        }
    }
    Write-Nsr (NsrT 'runner_title') 'Head'
    $shown = 0
    foreach ($runner in @($Runners)) {
        foreach ($target in @($runner.Targets)) {
            $shown++
            if ($shown -gt 6) { break }
            $kind = Get-NsrKindLabel $target.Kind (Get-NsrOtherAsiCount $target.Path)
            $line = '  {0}. {1}   {2}   [{3}]' -f $shown, $kind, $target.Path, (@($target.Evidence) -join ', ')
            $site = Get-NsrSiteForLoader $Sites $target.Path
            if ($site) { $line += '  (' + (NsrT 'inst_found' (Format-NsrVersion $site)) + ')' }
            Write-Nsr $line 'Info'
        }
    }
    if ($shown -eq 0) { Write-Nsr ('  - ' + (NsrT 'runner_none')) 'Warn' }
    Write-Nsr (NsrT 'inst_title') 'Head'
    if (@($Sites).Count -eq 0) {
        Write-Nsr ('  - ' + (NsrT 'inst_none')) 'Info'
    } else {
        foreach ($site in @($Sites)) {
            $line = '  * ' + $site.LoaderPath + '   ' + (NsrT 'inst_found' (Format-NsrVersion $site))
            if (-not $site.Manifest) { $line += ' ' + (NsrT 'inst_norecord') }
            Write-Nsr $line 'Good'
        }
    }
    if ($Truncated) { Write-Nsr '  ...' 'Dim' }
}

# ------------------------------------------------------------------ checks

function Get-NsrChecks([string]$Mode, $Package, $Target, $Site, [string]$SearchRoot) {
    $checks = New-Object 'System.Collections.Generic.List[object]'
    if ($Mode -ne 'Uninstall') {
        $packageOk = [bool]($Package -and @($Package.Missing).Count -eq 0)
        $detail = ''
        if ($Package) { $detail = $Package.Version }
        if ($Package -and @($Package.Missing).Count -gt 0) { $detail = NsrT 'package_broken' (@($Package.Missing) -join ', ') }
        elseif (-not $Package) { $detail = NsrT 'package_missing' }
        $checks.Add([pscustomobject]@{ Label = (NsrT 'check_package'); Ok = $packageOk; Detail = $detail; Kind = 'fatal' })

        $loaderOk = ($Target.Kind -ne 'manual')
        $loaderDetail = [string]$Target.KindLabel
        if ($Target.Kind -eq 'manual') {
            $loaderOk = [bool](Get-NsrOption 'AllowUnknownLoader')
        } elseif (@($Target.Evidence).Count -gt 0) {
            $loaderDetail += '  [' + (@($Target.Evidence) -join ', ') + ']'
        }
        $checks.Add([pscustomobject]@{ Label = (NsrT 'check_loader'); Ok = $loaderOk; Detail = $loaderDetail; Kind = 'warn' })

        $gameOk = [bool]($Target.Game -and $Target.Game.Exe)
        $gameDetail = ''
        $gameKind = 'fatal'
        if ($gameOk) {
            $gameDetail = $Target.Game.Exe
            if ($Target.Game.Verified) { $gameKind = 'ok' } else { $gameKind = 'warn'; $gameDetail += '  ' + (NsrT 'game_build_bad') }
        } else {
            $gameDetail = NsrT 'game_none'
        }
        $checks.Add([pscustomobject]@{
            Label = (NsrT 'check_game'); Detail = $gameDetail; Kind = $gameKind
            Ok = ($gameOk -and ($Target.Game.Verified -or [bool](Get-NsrOption 'AllowUnknownGame')))
        })

        $need = [int64]67108864
        if ($Package) {
            foreach ($item in (Get-NsrInstallCopies $Package)) { $need += (Get-Item -LiteralPath $item.Source).Length }
        }
        if ($Mode -ne 'Install' -and $Site) {
            foreach ($item in (Get-NsrRemovalItems (Get-NsrRemovalSet $Site))) { $need += (Get-NsrPathSize $item) }
        }
        $free = Get-NsrFreeSpace $Target.Loader
        if ($null -eq $free) {
            $spaceOk = $true
            $spaceDetail = NsrT 'plan_space' (Format-NsrMb $need) '?'
        } else {
            $spaceOk = ($free -ge $need)
            $spaceDetail = NsrT 'plan_space' (Format-NsrMb $need) (Format-NsrMb ([int64]$free))
        }
        $checks.Add([pscustomobject]@{ Label = (NsrT 'check_space'); Ok = $spaceOk; Detail = $spaceDetail; Kind = 'fatal' })
        $checks.Add([pscustomobject]@{ Label = (NsrT 'check_write'); Ok = (Test-NsrWritable $Target.Loader); Detail = $Target.Loader; Kind = 'fatal' })
    }
    $loader = if ($Target) { $Target.Loader } else { $Site.LoaderPath }
    $runner = if ($Target) { $Target.Runner } else { $Site.RunnerPath }
    $game = if ($Target -and $Target.Game) { $Target.Game.Exe } else { '' }
    $process = Get-NsrBlockingProcess @($loader, $runner, $game) $SearchRoot
    $closedDetail = ''
    if ($process) { $closedDetail = NsrT 'closed_list' ($process.Name + ' (PID ' + $process.ProcessId + ')') }
    $checks.Add([pscustomobject]@{ Label = (NsrT 'check_closed'); Ok = ($null -eq $process); Detail = $closedDetail; Kind = 'closed' })
    $checks.Add([pscustomobject]@{ Label = (NsrT 'check_windows'); Ok = ($PSVersionTable.PSVersion.Major -ge 5); Detail = ('PowerShell ' + $PSVersionTable.PSVersion); Kind = 'ok' })
    return $checks.ToArray()
}

function Show-NsrChecks($Checks) {
    Write-Nsr (NsrT 'checks_title') 'Head'
    foreach ($check in $Checks) {
        $mark = if ($check.Ok) { '[' + (NsrT 'ok') + ']' } else { '[' + (NsrT 'failed') + ']' }
        $color = if ($check.Ok) { 'Good' } else { 'Bad' }
        $line = '  {0,-20} {1}' -f $check.Label, $mark
        if ($check.Detail) { $line += '  ' + $check.Detail }
        Write-Nsr $line $color
    }
}

# Shows the checks and, in the guided flow, lets the user retry after closing
# the game. Throws when a blocking problem remains.
function Invoke-NsrChecks([string]$Mode, $Package, $Target, $Site, [string]$SearchRoot) {
    while ($true) {
        Reset-NsrProcessCache
        $checks = Get-NsrChecks $Mode $Package $Target $Site $SearchRoot
        Show-NsrChecks $checks
        $blocking = @($checks | Where-Object { -not $_.Ok -and $_.Kind -in @('fatal', 'closed') })
        if ($blocking.Count -eq 0) { break }
        if (@($blocking | Where-Object { $_.Kind -eq 'closed' }).Count -gt 0 -and $script:NsrInteractive) {
            Write-Nsr (NsrT 'closed_hint') 'Warn'
            $pick = Read-NsrChoice '' @(@{ Label = (NsrT 'retry') }, @{ Label = (NsrT 'cancel') }) 0
            if ($pick -eq 0) { continue }
        }
        Write-Nsr (NsrT 'check_fail_hint') 'Warn'
        throw (NsrT 'error_title')
    }
    foreach ($warning in @($checks | Where-Object { -not $_.Ok -and $_.Kind -eq 'warn' })) {
        if (-not (Read-NsrYesNo ($warning.Label + ': ' + $warning.Detail) $false)) { throw (NsrT 'cancel') }
    }
}

function Show-NsrPlan([string]$ActionLabel, $Target, [string]$Backup, [string[]]$Notes) {
    Write-Nsr (NsrT 'plan_title') 'Head'
    Write-NsrPair (NsrT 'plan_action') $ActionLabel
    Write-NsrPair (NsrT 'plan_folder') $Target.Loader
    if ($Target.Game -and $Target.Game.Exe) { Write-NsrPair (NsrT 'plan_game') $Target.Game.Exe }
    $backupLabel = NsrT 'plan_none'
    if ($Backup) { $backupLabel = $Backup }
    Write-NsrPair (NsrT 'plan_backup') $backupLabel
    foreach ($note in @($Notes)) {
        if ($note) { Write-Nsr ('  - ' + $note) 'Dim' }
    }
    if (Test-NsrNonAscii $Target.Loader) { Write-Nsr ('  - ' + (NsrT 'plan_nonascii')) 'Warn' }
}

function Confirm-NsrPlan([bool]$Preview, [string]$Message) {
    if ($Message) { Write-Nsr $Message 'Info' }
    if ($Preview) {
        Write-Nsr ''
        Write-Nsr (NsrT 'preview') 'Warn'
        return
    }
    if (-not (Read-NsrYesNo (NsrT 'confirm') $true)) { throw (NsrT 'cancel') }
}

# -------------------------------------------------------- game and target

function New-NsrGameCandidate([string]$Exe, [object]$ProfileSpec, [string]$Source, [string]$Note) {
    $verified = $false
    if ($ProfileSpec) { $verified = [bool](Test-NsrGameImage $Exe $ProfileSpec) }
    $pe = Get-NsrPeInfo $Exe
    $timestamp = 0
    if ($pe) { $timestamp = $pe.Timestamp }
    $sources = New-Object 'System.Collections.Generic.List[string]'
    $sources.Add($Source)
    $notes = New-Object 'System.Collections.Generic.List[string]'
    if ($Note) { $notes.Add($Note) }
    return [pscustomobject]@{ Exe = $Exe; Verified = $verified; Timestamp = $timestamp; Sources = $sources; Notes = $notes }
}

function Read-NsrGameChoice($Games, [object]$ProfileSpec, [string]$SearchRoot) {
    $game = $null
    $cancelled = $false
    while ($null -eq $game -and -not $cancelled) {
        if (@($Games).Count -eq 1) {
            $game = $Games[0]
        } elseif (@($Games).Count -gt 1) {
            if (-not $script:NsrInteractive) {
                $game = $Games[0]
            } else {
                $labels = @($Games | ForEach-Object {
                    $state = if ($_.Verified) { NsrT 'game_build_ok' } else { NsrT 'game_build_bad' }
                    $note = [string]($_.Notes | Select-Object -First 1)
                    @{ Label = $_.Exe; Detail = ('[' + $state + ']  ' + (NsrT 'via' (Get-NsrSourceLabel $_.Sources[0] $note))) }
                })
                $labels += @{ Label = (NsrT 'game_browse'); Detail = '' }
                $labels += @{ Label = (NsrT 'opt_type'); Detail = '' }
                $pick = Read-NsrChoice (NsrT 'game_pick') $labels 0 (NsrT 'cancel')
                if ($pick -lt 0) { $cancelled = $true }
                elseif ($pick -lt @($Games).Count) { $game = $Games[$pick] }
            }
        } elseif (-not $script:NsrInteractive) {
            throw ((NsrT 'game_none') + ' ' + (NsrT 'need_decision'))
        } else {
            $labels = @(
                @{ Label = (NsrT 'game_browse'); Detail = '' },
                @{ Label = (NsrT 'opt_type'); Detail = '' },
                @{ Label = (NsrT 'opt_deep'); Detail = '' }
            )
            $pick = Read-NsrChoice (NsrT 'game_none') $labels 0 (NsrT 'cancel')
            if ($pick -lt 0) { $cancelled = $true }
            elseif ($pick -eq 2) {
                Write-Nsr (NsrT 'scan_deep' $script:NsrGameExeName) 'Info'
                $Games = @(Find-NsrGameCandidates -ExplicitPath '' -SearchRoot $SearchRoot -ProfileSpec $ProfileSpec -Deep)
            }
        }
        if ($null -eq $game -and -not $cancelled) {
            $path = Read-NsrPath (NsrT 'game_none') (NsrT 'browse_title') (NsrT 'game_browse') (NsrT 'opt_type')
            if (-not $path) {
                $cancelled = $true
            } else {
                $exe = Resolve-NsrGameExe $path $ProfileSpec
                if (-not $exe) {
                    Write-Nsr (NsrT 'game_invalid') 'Warn'
                } else {
                    $game = New-NsrGameCandidate $exe $ProfileSpec 'explicit' ''
                }
            }
        }
    }
    if ($null -eq $game) { throw (NsrT 'cancel') }
    if (-not $game.Verified -and -not (Get-NsrOption 'AllowUnknownGame')) {
        if (-not $script:NsrInteractive) { throw (NsrT 'game_build_blocked' $game.Timestamp) }
        if (-not (Read-NsrYesNo (NsrT 'game_build_bad_hint' $game.Timestamp) $false)) { throw (NsrT 'cancel') }
    }
    return $game
}

function New-NsrRunnerForPath([string]$Path, [string]$GameExe) {
    return [pscustomobject]@{
        Path = $Path; Targets = @(Get-NsrLoaderTargets $Path $GameExe)
        Markers = @($script:NsrLoaderNames | Where-Object { Test-NsrLeaf (Join-Path $Path $_) }); Executables = 0; Score = 0
    }
}

function Get-NsrTargetChoices($Runners, $Sites) {
    $choices = New-Object 'System.Collections.Generic.List[object]'
    foreach ($runner in @($Runners)) {
        foreach ($target in @($runner.Targets)) {
            $exists = $false
            foreach ($choice in $choices) {
                if ($choice.Loader -ieq $target.Path) { $exists = $true; break }
            }
            if ($exists) { continue }
            $count = Get-NsrOtherAsiCount $target.Path
            $choices.Add([pscustomobject]@{
                Runner = $runner.Path; Loader = $target.Path; Kind = $target.Kind; Evidence = @($target.Evidence)
                KindLabel = (Get-NsrKindLabel $target.Kind $count); Score = [int]$target.Score; Site = (Get-NsrSiteForLoader $Sites $target.Path)
            })
        }
    }
    # The active loader decides first; an existing install in another folder
    # (for example a stale plugins\ copy when ViceHook/OpenSix loads mods\)
    # must not override it.
    return @($choices | Sort-Object -Property @{ Expression = { -$_.Score } }, @{ Expression = { -not [bool]$_.Site } })
}

function New-NsrManualTarget([string]$Loader, [string]$RunnerPath, $Sites) {
    $markers = @($script:NsrLoaderNames | Where-Object {
        (Test-NsrLeaf (Join-Path $Loader $_)) -or ($RunnerPath -and (Test-NsrLeaf (Join-Path $RunnerPath $_)))
    })
    $kind = 'manual'
    $label = Get-NsrKindLabel 'manual' 0
    if ($markers.Count -gt 0) {
        $kind = 'custom'
        $label = (NsrT 'kind_manual') + '  [' + ($markers -join ', ') + ']'
    }
    $runner = $RunnerPath
    if (-not $runner) { $runner = Find-NsrRunnerForLoader $Loader }
    return [pscustomobject]@{
        Game = $null; Runner = $runner; Loader = $Loader; Kind = $kind; Evidence = $markers; KindLabel = $label
        Site = (Get-NsrSiteForLoader $Sites $Loader)
    }
}

function Read-NsrTargetChoice($Runners, $Sites, $Game) {
    $runnerPath = [string](Get-NsrOption 'RunnerPath')
    $loaderArg = [string](Get-NsrOption 'LoaderDirectory')
    $hasLoaderArg = $script:NsrOptions.ContainsKey('LoaderDirectory')
    $pool = @($Runners)
    if ($runnerPath) {
        if (-not (Test-NsrDir $runnerPath)) { throw ('RunnerPath was not found: ' + $runnerPath) }
        $runnerPath = (Resolve-Path -LiteralPath $runnerPath).Path.TrimEnd('\')
        $pool = @(New-NsrRunnerForPath $runnerPath $Game.Exe)
    }
    $choices = @(Get-NsrTargetChoices $pool $Sites)
    $choice = $null
    if ($hasLoaderArg) {
        if (-not $runnerPath) {
            foreach ($candidate in $choices) {
                if ($candidate.Loader -ieq $loaderArg -or $candidate.Loader -ieq (Join-Path $candidate.Runner $loaderArg)) {
                    $choice = $candidate
                    $runnerPath = $candidate.Runner
                    break
                }
            }
        }
        if (-not $choice) {
            if (-not $runnerPath) { throw ('LoaderDirectory needs RunnerPath unless it matches a detected folder: ' + $loaderArg) }
            $loader = if ([IO.Path]::IsPathRooted($loaderArg)) { $loaderArg } else { Join-Path $runnerPath $loaderArg }
            $loader = [IO.Path]::GetFullPath($loader).TrimEnd('\')
            $choice = $null
            foreach ($candidate in $choices) {
                if ($candidate.Loader -ieq $loader) { $choice = $candidate; break }
            }
            if (-not $choice) { $choice = New-NsrManualTarget $loader $runnerPath $Sites }
        }
    } elseif ($choices.Count -eq 1 -or -not $script:NsrInteractive) {
        if ($choices.Count -eq 0) { throw (NsrT 'runner_none') }
        $choice = $choices[0]
    } else {
        if ($choices.Count -eq 0) {
            # Only an unsupported layout (for example VISE's plugins\ folder)
            # was found: explain what is supported before offering a manual folder.
            Write-Nsr ('  ' + (NsrT 'runner_none')) 'Warn'
            Write-Nsr ('  ' + (NsrT 'runner_none_hint')) 'Dim'
        }
        $labels = @($choices | ForEach-Object {
            $detail = $_.Loader + '   [' + (@($_.Evidence) -join ', ') + ']'
            if ($_.Site) { $detail += '  (' + (NsrT 'inst_found' (Format-NsrVersion $_.Site)) + ')' }
            @{ Label = $_.KindLabel; Detail = $detail }
        })
        $labels += @{ Label = (NsrT 'runner_browse'); Detail = '' }
        $pick = Read-NsrChoice (NsrT 'runner_pick') $labels 0 (NsrT 'cancel')
        if ($pick -lt 0) { throw (NsrT 'cancel') }
        if ($pick -lt $choices.Count) { $choice = $choices[$pick] }
    }
    if (-not $choice) {
        if (-not $script:NsrInteractive) { throw (NsrT 'runner_none') }
        $path = Read-NsrPath (NsrT 'runner_none') (NsrT 'runner_pick') (NsrT 'runner_browse') (NsrT 'opt_type')
        if (-not $path) { throw (NsrT 'cancel') }
        if (-not (Test-NsrDir $path)) { New-Item -ItemType Directory -Force -Path $path | Out-Null }
        $path = (Resolve-Path -LiteralPath $path).Path.TrimEnd('\')
        $choice = New-NsrManualTarget $path (Find-NsrRunnerForLoader $path) $Sites
    }
    if ($choice.Kind -eq 'manual' -and -not (Get-NsrOption 'AllowUnknownLoader')) {
        if (-not (Read-NsrYesNo (NsrT 'runner_manual_confirm'))) { throw (NsrT 'cancel') }
    }
    return [pscustomobject]@{
        Game = $Game; Runner = $choice.Runner; Loader = $choice.Loader; Kind = $choice.Kind
        Evidence = @($choice.Evidence); KindLabel = $choice.KindLabel; Site = $choice.Site
    }
}

# --------------------------------------------------------------- uninstall

function Get-NsrSitePool($Sites) {
    $pool = @($Sites)
    $runnerPath = [string](Get-NsrOption 'RunnerPath')
    $loaderArg = [string](Get-NsrOption 'LoaderDirectory')
    $hasLoaderArg = $script:NsrOptions.ContainsKey('LoaderDirectory') -and [bool]$loaderArg
    $all = [bool](Get-NsrOption 'All')
    $action = [string](Get-NsrOption 'Action')
    if ($runnerPath) {
        $root = [IO.Path]::GetFullPath($runnerPath).TrimEnd('\')
        $pool = @($pool | Where-Object {
            $_.LoaderPath -ieq $root -or $_.RunnerPath -ieq $root -or $_.LoaderPath.StartsWith($root + '\', [System.StringComparison]::OrdinalIgnoreCase)
        })
        if ($hasLoaderArg) {
            $loader = if ([IO.Path]::IsPathRooted($loaderArg)) { $loaderArg } else { Join-Path $root $loaderArg }
            $loader = [IO.Path]::GetFullPath($loader).TrimEnd('\')
            $pool = @($pool | Where-Object { $_.LoaderPath -ieq $loader })
        } elseif (-not $all) {
            # Without -LoaderDirectory follow the active loader (mods\ for
            # ViceHook/OpenSix/ScriptHook VI). VISE's plugins\ is no longer a
            # default target; pure VISE layouts keep no site for update/auto.
            $preferred = Get-NsrPreferredLoaderPath $root ''
            if ($preferred) {
                # The active loader is known: never fall back to a legacy
                # plugins\ copy for update/auto. -All or an explicit
                # -LoaderDirectory still handles legacy copies.
                $pool = @($pool | Where-Object { $_.LoaderPath -ieq $preferred })
            } elseif ($action -ne 'Uninstall') {
                $pool = @()
            }
            # An uninstall without a supported loader keeps the legacy sites so
            # an old plugins\ copy can still be removed; -All removes every copy.
        }
    } elseif (-not $all -and -not $hasLoaderArg) {
        # Machine-wide default: only keep installs in a runner's active loader
        # folder. Legacy plugins\ copies stay available to uninstall / -All.
        $kept = New-Object 'System.Collections.Generic.List[object]'
        foreach ($site in $pool) {
            $preferred = Get-NsrPreferredLoaderPath ([string]$site.RunnerPath) ''
            if ($preferred -and ($site.LoaderPath -ieq $preferred)) { $kept.Add($site) }
        }
        if ($kept.Count -gt 0 -or $action -ne 'Uninstall') { $pool = $kept.ToArray() }
    }
    return @($pool)
}

function Resolve-NsrUnowned($Set) {
    $approved = @()
    if (@($Set.Unowned).Count -gt 0) {
        if (Get-NsrOption 'IncludeLegacyGtaSub') {
            $approved = @($Set.Unowned)
        } elseif ($script:NsrInteractive) {
            foreach ($item in @($Set.Unowned)) {
                if (Read-NsrYesNo (NsrT 'unowned_question' $item) $false) { $approved += $item }
            }
        } else {
            foreach ($item in @($Set.Unowned)) { Write-Nsr ('  ' + (NsrT 'unowned_kept' $item)) 'Dim' }
        }
    }
    return Approve-NsrUnowned $Set $approved
}

function Invoke-NsrBackupHousekeeping([string[]]$Folders) {
    $keep = -1
    if ($script:NsrOptions.ContainsKey('KeepBackups')) { $keep = [int]$script:NsrOptions['KeepBackups'] }
    $backups = @(Get-NsrBackups $Folders)
    if ($keep -ge 0) { return @(Invoke-NsrKeepBackups $backups $keep) }
    if ($backups.Count -le 3 -or -not $script:NsrInteractive) { return @() }
    $total = [int64]0
    foreach ($backup in $backups) { $total += $backup.Bytes }
    Write-Nsr (NsrT 'backups_found' $backups.Count (Format-NsrMb $total)) 'Info'
    if (Read-NsrYesNo (NsrT 'backups_clean' 2) $false) { return @(Invoke-NsrKeepBackups $backups 2) }
    return @()
}

function Invoke-NsrUninstallOne($Site, [string]$SearchRoot) {
    $loader = $Site.LoaderPath
    $version = Format-NsrVersion $Site
    Write-Nsr (NsrT 'inst_found' $version) 'Head'
    Write-Nsr ('  ' + $loader) 'Info'
    $set = Resolve-NsrUnowned (Get-NsrRemovalSet $Site)
    $items = @(Get-NsrRemovalItems $set -IncludeLogs:([bool](Get-NsrOption 'IncludeLogs')))
    if ($items.Count -eq 0) {
        Write-Nsr (NsrT 'inst_none') 'Warn'
        Remove-NsrInstallRecord $loader
        return $null
    }
    $target = New-NsrTargetForSite $Site
    $backup = [string](Get-NsrOption 'BackupDirectory')
    if (-not $backup) { $backup = Join-Path $loader ('.disabled\GtaNativeSub-' + $version + '-uninstall-backup-' + (New-NsrStamp)) }
    $preview = [bool](Get-NsrOption 'DryRun')
    Invoke-NsrChecks 'Uninstall' $null $target $Site $SearchRoot
    Show-NsrPlan (NsrT 'action_uninstall') $target $backup @((NsrT 'plan_others'), (NsrT 'plan_recycle'))
    Confirm-NsrPlan $preview ''
    if ($preview) { return $null }

    Write-Nsr (NsrT 'step_backup' $backup) 'Info'
    Invoke-NsrBackup $items $backup $Site.RunnerPath | Out-Null
    $script:NsrChangeState = 'partial'
    Write-Nsr (NsrT 'step_remove') 'Info'
    foreach ($item in $items) { Send-NsrToRecycleBin $item }
    Remove-NsrInstallRecord $loader
    Write-Nsr (NsrT 'done_uninstall') 'Good'
    Write-Nsr (NsrT 'backup_kept' $backup) 'Info'
    foreach ($removed in @(Invoke-NsrBackupHousekeeping @($loader, $Site.RunnerPath))) { Write-Nsr ('  ' + $removed) 'Dim' }
    Write-Nsr ('UNINSTALL_OK|' + $backup) 'Good'
    $script:NsrChangeState = 'done'
    return $backup
}

function Invoke-NsrUninstallFlow($Sites, [string]$SearchRoot) {
    $pool = Get-NsrSitePool $Sites
    if ($pool.Count -eq 0) {
        Write-Nsr (NsrT 'inst_none') 'Warn'
        return
    }
    $targets = @()
    if ([bool](Get-NsrOption 'All')) {
        $targets = $pool
    } elseif ($pool.Count -eq 1 -or -not $script:NsrInteractive) {
        $targets = @($pool[0])
    } else {
        $labels = @($pool | ForEach-Object { @{ Label = $_.LoaderPath; Detail = (Format-NsrVersion $_) } })
        $labels += @{ Label = (NsrT 'inst_all'); Detail = '' }
        $pick = Read-NsrChoice (NsrT 'inst_pick_remove') $labels 0 (NsrT 'cancel')
        if ($pick -lt 0) { throw (NsrT 'cancel') }
        if ($pick -eq $labels.Count - 1) { $targets = $pool } else { $targets = @($pool[$pick]) }
    }
    foreach ($site in $targets) { Invoke-NsrUninstallOne $site $SearchRoot | Out-Null }
}

# ----------------------------------------------------------------- install

function Show-NsrNextSteps($Loader) {
    Write-Nsr (NsrT 'next_title') 'Head'
    Write-Nsr ('  1. ' + (NsrT 'next_play')) 'Info'
    Write-Nsr ('  2. ' + (NsrT 'next_panel')) 'Info'
    Write-Nsr ('  3. ' + (NsrT 'next_log' (Join-Path $Loader 'GtaNativeSub.log'))) 'Info'
    Write-Nsr ('  4. ' + (NsrT 'next_manage')) 'Info'
}

function Invoke-NsrInstallOne($Package, $Target, [string]$SearchRoot) {
    $loader = $Target.Loader
    $preview = [bool](Get-NsrOption 'DryRun')
    Invoke-NsrChecks 'Install' $Package $Target $null $SearchRoot
    Show-NsrPlan (NsrT 'action_install' $Package.Version) $Target '' @((NsrT 'plan_others'))
    $plan = @(Get-NsrInstallCopies $Package)
    $bytes = [int64]0
    foreach ($item in $plan) { $bytes += (Get-Item -LiteralPath $item.Source).Length }
    $message = NsrT 'step_copy' $plan.Count (Format-NsrMb $bytes)
    if ($preview) {
        Write-Nsr ('  ' + $message) 'Dim'
        foreach ($key in @('GtaNativeSub.asi', 'GtaSub.asi', 'GtaNativeSub\config.ini', 'GtaNativeSub\install.json')) {
            Write-Nsr ('  [DryRun] ' + (Join-Path $loader $key)) 'Dim'
        }
        Confirm-NsrPlan $true ''
        return
    }
    if (-not (Test-NsrDir $loader)) { New-Item -ItemType Directory -Force -Path $loader | Out-Null }
    Confirm-NsrPlan $false $message
    Write-Nsr $message 'Info'
    $result = Invoke-NsrCopyInstall $Package $loader
    $script:NsrChangeState = 'partial'
    Write-Nsr (NsrT 'step_verify') 'Info'
    Write-NsrManifest $loader $Package $result $Target $script:NsrLang 'install' | Out-Null
    $info = [pscustomobject]@{
        Version = $Package.Version; InstalledAt = (Get-Date).ToString('o'); LoaderPath = $loader; RunnerPath = $Target.Runner
        GameExe = $Target.Game.Exe; GamePath = (Split-Path -Parent $Target.Game.Exe); Language = $script:NsrLang; Kind = $Target.Kind
    }
    Set-NsrInstallRecord $info | Out-Null
    Write-Nsr (NsrT 'done_install' $Package.Version) 'Good'
    Show-NsrNextSteps $loader
    Write-Nsr ('INSTALL_OK|' + (Join-Path $loader 'GtaNativeSub.asi')) 'Good'
    $script:NsrChangeState = 'done'
}

function Invoke-NsrInstallFlow($Package, $Games, $Runners, $Sites, [string]$SearchRoot) {
    $game = Read-NsrGameChoice $Games $Package.ProfileSpec $SearchRoot
    if (@($Runners).Count -eq 0) {
        $Runners = @(Find-NsrRunnerCandidates -SearchRoot $SearchRoot -GameCandidates @($game))
    }
    $target = Read-NsrTargetChoice $Runners $Sites $game
    if ($target.Site) {
        Invoke-NsrSiteMenu $Package $target.Site $Games $Runners $Sites $SearchRoot ''
        return
    }
    Invoke-NsrInstallOne $Package $target $SearchRoot
}

# ------------------------------------------------------------------ update

# Reads [settings] locale= from an old config.ini (default zh-Hans).
function Get-NsrConfigLocale([string]$Text) {
    if (-not $Text) { return 'zh-Hans' }
    $section = ''
    foreach ($line in @($Text -split '\r?\n')) {
        if ($line -match '^\s*\[([^\]]+)\]\s*$') { $section = $Matches[1].Trim().ToLowerInvariant(); continue }
        if ($section -ne 'settings') { continue }
        if ($line -match '^\s*locale\s*=\s*([^\s;#]+)') {
            $locale = $Matches[1].Trim()
            if ($locale -match '^[A-Za-z0-9][A-Za-z0-9._-]{0,31}$') { return $locale }
            return 'zh-Hans'
        }
    }
    return 'zh-Hans'
}

# Copies every file below Source into Destination, keeping the folder layout.
function Copy-NsrTreeFiles([string]$Source, [string]$Destination) {
    if (-not (Test-NsrDir $Source)) { return }
    if (-not (Test-NsrDir $Destination)) { New-Item -ItemType Directory -Force -Path $Destination | Out-Null }
    $base = $Source.TrimEnd('\')
    foreach ($file in @(Get-ChildItem -LiteralPath $Source -Recurse -File -Force -ErrorAction SilentlyContinue)) {
        $relative = $file.FullName.Substring($base.Length).TrimStart('\')
        $target = Join-Path $Destination $relative
        $parent = Split-Path -Parent $target
        if (-not (Test-NsrDir $parent)) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }
        Copy-Item -LiteralPath $file.FullName -Destination $target -Force -ErrorAction Stop
    }
}

# The verified backup lists source -> stored for every removed item. Returns
# the backup copy of the old GtaNativeSub folder, or $null when nsr-backup.json
# cannot point at it.
function Get-NsrBackupDataDir([string]$BackupDir, [string]$DataDir) {
    $record = Join-Path $BackupDir 'nsr-backup.json'
    if (-not (Test-NsrLeaf $record)) { return $null }
    try {
        $info = Get-Content -LiteralPath $record -Raw -Encoding UTF8 | ConvertFrom-Json
        foreach ($entry in @($info.items)) {
            if (-not $entry -or -not $entry.stored) { continue }
            $source = ([string]$entry.source).TrimEnd('\')
            if ($source -and ($source -ieq $DataDir.TrimEnd('\'))) {
                $candidate = Join-Path $BackupDir ([string]$entry.stored)
                if (Test-NsrDir $candidate) { return $candidate }
            }
        }
    } catch {}
    $candidate = Get-ChildItem -LiteralPath $BackupDir -Directory -Recurse -Filter 'GtaNativeSub' -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($candidate) { return $candidate.FullName }
    return $null
}

# Fallback only: copy the language assets into the backup before they are
# removed, when nsr-backup.json cannot be resolved to the old data folder.
function Copy-NsrLanguagePreserve([string]$DataDir, [string]$TargetDir) {
    if (-not (Test-NsrDir $DataDir)) { return }
    $oldData = Join-Path $DataDir 'data'
    if (Test-NsrDir $oldData) {
        foreach ($file in @(Get-ChildItem -LiteralPath $oldData -File -Filter '*.nsr' -ErrorAction SilentlyContinue | Where-Object { $_.Name -ine 'zh-Hans.nsr' })) {
            $target = Join-Path $TargetDir ('data\' + $file.Name)
            $parent = Split-Path -Parent $target
            if (-not (Test-NsrDir $parent)) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }
            Copy-Item -LiteralPath $file.FullName -Destination $target -Force -ErrorAction Stop
        }
    }
    foreach ($name in @('packs', 'cache')) {
        Copy-NsrTreeFiles (Join-Path $DataDir ('worker_assets\' + $name)) (Join-Path $TargetDir ('worker_assets\' + $name))
    }
    $active = Join-Path $DataDir 'worker_assets\gtasub_subs.pack.sqlite'
    if (Test-NsrLeaf $active) {
        $target = Join-Path $TargetDir 'worker_assets\gtasub_subs.pack.sqlite'
        $parent = Split-Path -Parent $target
        if (-not (Test-NsrDir $parent)) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }
        Copy-Item -LiteralPath $active -Destination $target -Force -ErrorAction Stop
    }
}

# Restores the player's language assets after the new package was installed:
# non zh-Hans maps, cached packs, cache files and the active pack of the
# current language. zh-Hans.nsr and the new active pack stay from the package;
# the zh-Hans cache is refreshed from the new package.
function Restore-NsrLanguageAssets([string]$PreserveDir, [string]$DataDir, [string]$OldLocale, [bool]$HadOldActive) {
    if (-not (Test-NsrDir $PreserveDir)) { return }
    $newActive = Join-Path $DataDir 'worker_assets\gtasub_subs.pack.sqlite'
    $packs = Join-Path $DataDir 'worker_assets\packs'
    $preservedData = Join-Path $PreserveDir 'data'
    if (Test-NsrDir $preservedData) {
        foreach ($file in @(Get-ChildItem -LiteralPath $preservedData -File -Filter '*.nsr' -ErrorAction SilentlyContinue | Where-Object { $_.Name -ine 'zh-Hans.nsr' })) {
            $target = Join-Path $DataDir ('data\' + $file.Name)
            $parent = Split-Path -Parent $target
            if (-not (Test-NsrDir $parent)) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }
            Copy-Item -LiteralPath $file.FullName -Destination $target -Force -ErrorAction Stop
        }
    }
    Copy-NsrTreeFiles (Join-Path $PreserveDir 'worker_assets\packs') $packs
    Copy-NsrTreeFiles (Join-Path $PreserveDir 'worker_assets\cache') (Join-Path $DataDir 'worker_assets\cache')
    if (Test-NsrLeaf $newActive) {
        if (-not (Test-NsrDir $packs)) { New-Item -ItemType Directory -Force -Path $packs | Out-Null }
        Copy-Item -LiteralPath $newActive -Destination (Join-Path $packs 'gtasub_subs.zh-Hans.pack.sqlite') -Force -ErrorAction Stop
    }
    $oldActive = Join-Path $PreserveDir 'worker_assets\gtasub_subs.pack.sqlite'
    if ($HadOldActive -and ($OldLocale -ine 'zh-Hans') -and (Test-NsrLeaf $oldActive)) {
        $active = Join-Path $DataDir 'worker_assets\gtasub_subs.pack.sqlite'
        $parent = Split-Path -Parent $active
        if (-not (Test-NsrDir $parent)) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }
        Copy-Item -LiteralPath $oldActive -Destination $active -Force -ErrorAction Stop
        $stored = Join-Path $packs ('gtasub_subs.' + $OldLocale + '.pack.sqlite')
        if (-not (Test-NsrDir $packs)) { New-Item -ItemType Directory -Force -Path $packs | Out-Null }
        Copy-Item -LiteralPath $oldActive -Destination $stored -Force -ErrorAction Stop
    }
}

function Invoke-NsrUpdateOne($Package, $Site, $Game, [string]$SearchRoot, [string]$Mode) {
    $loader = $Site.LoaderPath
    $target = New-NsrTargetForSite $Site
    $target.Game = $Game
    $old = Format-NsrVersion $Site
    if ((Compare-NsrVersion $Site.Version $Package.Version) -gt 0 -and -not (Get-NsrOption 'AllowDowngrade')) {
        if (-not (Read-NsrYesNo (NsrT 'downgrade_hint' $old $Package.Version) $false)) { throw (NsrT 'cancel') }
    }
    Invoke-NsrChecks 'Update' $Package $target $Site $SearchRoot
    $set = Resolve-NsrUnowned (Get-NsrRemovalSet $Site)
    $items = @(Get-NsrRemovalItems $set -IncludeLogs:([bool](Get-NsrOption 'IncludeLogs')))
    $plan = @(Get-NsrInstallCopies $Package)
    $bytes = [int64]0
    foreach ($item in $plan) { $bytes += (Get-Item -LiteralPath $item.Source).Length }
    $copyMessage = NsrT 'step_copy' $plan.Count (Format-NsrMb $bytes)
    $backup = [string](Get-NsrOption 'BackupDirectory')
    if (-not $backup) { $backup = Join-Path $loader ('.disabled\GtaNativeSub-' + $old + '-to-' + $Package.Version + '-backup-' + (New-NsrStamp)) }
    $actionLabel = NsrT 'action_repair' $Package.Version
    if ($Mode -eq 'update') { $actionLabel = NsrT 'action_update' $old $Package.Version }
    Show-NsrPlan $actionLabel $target $backup @((NsrT 'plan_config'), (NsrT 'plan_others'), (NsrT 'plan_recycle'))
    $preview = [bool](Get-NsrOption 'DryRun')
    if ($preview) { Confirm-NsrPlan $true ''; return }

    $oldConfigPath = Join-Path $loader 'GtaNativeSub\config.ini'
    $oldText = Get-NsrConfigText $oldConfigPath
    $oldLocale = Get-NsrConfigLocale $oldText
    $oldDataDir = Split-Path -Parent $oldConfigPath
    $hadOldActive = Test-NsrLeaf (Join-Path $oldDataDir 'worker_assets\gtasub_subs.pack.sqlite')
    $hadBom = $false
    if ($oldText) {
        try {
            $bytes = [IO.File]::ReadAllBytes($oldConfigPath)
            if ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF) { $hadBom = $true }
        } catch {}
    }
    Confirm-NsrPlan $false ''
    Write-Nsr (NsrT 'step_backup' $backup) 'Info'
    Invoke-NsrBackup $items $backup $Site.RunnerPath | Out-Null
    # The language assets live inside the removed data folder; read them from
    # the verified backup (or preserve them explicitly if it cannot be located).
    $preserveDir = Get-NsrBackupDataDir $backup $oldDataDir
    if (-not $preserveDir) {
        $preserveDir = Join-Path $backup 'language-preserve'
        Copy-NsrLanguagePreserve $oldDataDir $preserveDir
    }
    $script:NsrChangeState = 'partial'
    Write-Nsr (NsrT 'step_remove') 'Info'
    foreach ($item in $items) { Send-NsrToRecycleBin $item }
    try {
        Write-Nsr $copyMessage 'Info'
        $result = Invoke-NsrCopyInstall $Package $loader
    } catch {
        Write-Nsr ($_.Exception.Message) 'Bad'
        try {
            if (Restore-NsrBackup $backup) { $script:NsrChangeState = 'restored' }
        } catch {}
        throw
    }
    if ($oldText) {
        Write-Nsr (NsrT 'step_config') 'Info'
        $merged = Merge-NsrConfigText $oldText (Get-NsrConfigText $oldConfigPath)
        $encoding = New-Object System.Text.UTF8Encoding($hadBom)
        [IO.File]::WriteAllText($oldConfigPath, $merged, $encoding)
    }
    Restore-NsrLanguageAssets $preserveDir $oldDataDir $oldLocale $hadOldActive
    Write-Nsr (NsrT 'step_verify') 'Info'
    Write-NsrManifest $loader $Package $result $target $script:NsrLang $Mode | Out-Null
    $info = [pscustomobject]@{
        Version = $Package.Version; InstalledAt = (Get-Date).ToString('o'); LoaderPath = $loader; RunnerPath = $target.Runner
        GameExe = $Game.Exe; GamePath = (Split-Path -Parent $Game.Exe); Language = $script:NsrLang; Kind = 'existing'
    }
    Set-NsrInstallRecord $info | Out-Null
    if ($Mode -eq 'update') { Write-Nsr (NsrT 'done_update' $old $Package.Version) 'Good' }
    else { Write-Nsr (NsrT 'done_repair' $Package.Version) 'Good' }
    Write-Nsr (NsrT 'backup_kept' $backup) 'Info'
    foreach ($removed in @(Invoke-NsrBackupHousekeeping @($loader, $Site.RunnerPath))) { Write-Nsr ('  ' + $removed) 'Dim' }
    Show-NsrNextSteps $loader
    Write-Nsr ('REINSTALL_OK|' + $backup) 'Good'
    $script:NsrChangeState = 'done'
}

function Invoke-NsrMoveFlow($Package, $Site, $Games, $Runners, $Sites, [string]$SearchRoot) {
    if (-not $script:NsrInteractive) { throw (NsrT 'need_decision') }
    $game = $null
    if ($Site.GameExe -and (Test-NsrLeaf $Site.GameExe)) { $game = New-NsrGameCandidate $Site.GameExe $Package.ProfileSpec 'record' '' }
    else { $game = Read-NsrGameChoice $Games $Package.ProfileSpec $SearchRoot }
    $others = @($Sites | Where-Object { $_.LoaderPath -ine $Site.LoaderPath })
    $target = Read-NsrTargetChoice $Runners $others $game
    if ($target.Loader -ieq $Site.LoaderPath) { throw (NsrT 'cancel') }
    Invoke-NsrInstallOne $Package $target $SearchRoot
    $set = Resolve-NsrUnowned (Get-NsrRemovalSet $Site)
    $items = @(Get-NsrRemovalItems $set -IncludeLogs:([bool](Get-NsrOption 'IncludeLogs')))
    $backup = Join-Path $Site.LoaderPath ('.disabled\GtaNativeSub-' + (Format-NsrVersion $Site) + '-moved-backup-' + (New-NsrStamp))
    Write-Nsr (NsrT 'step_backup' $backup) 'Info'
    Invoke-NsrBackup $items $backup $Site.RunnerPath | Out-Null
    foreach ($item in $items) { Send-NsrToRecycleBin $item }
    Remove-NsrInstallRecord $Site.LoaderPath
    Write-Nsr ('REINSTALL_OK|' + $backup) 'Good'
}

function Invoke-NsrSiteMenu($Package, $Site, $Games, $Runners, $Sites, [string]$SearchRoot, [string]$Requested) {
    $game = $null
    if ($Site.GameExe -and (Test-NsrLeaf $Site.GameExe)) {
        $game = New-NsrGameCandidate $Site.GameExe $Package.ProfileSpec 'record' ''
    } else {
        $game = Read-NsrGameChoice $Games $Package.ProfileSpec $SearchRoot
    }
    $wanted = $Requested
    if (-not $wanted) {
        if (-not $script:NsrInteractive) {
            $wanted = 'Update'
            if ((Compare-NsrVersion $Site.Version $Package.Version) -eq 0) { $wanted = 'Repair' }
        } else {
            $options = @()
            if ((Compare-NsrVersion $Site.Version $Package.Version) -ne 0) { $options += @{ Id = 'Update'; Label = (NsrT 'action_update' (Format-NsrVersion $Site) $Package.Version) } }
            $options += @{ Id = 'Repair'; Label = (NsrT 'action_repair' $Package.Version) }
            $options += @{ Id = 'Move'; Label = (NsrT 'action_move') }
            $options += @{ Id = 'Uninstall'; Label = (NsrT 'action_uninstall') }
            $pick = Read-NsrChoice (NsrT 'action_title') $options 0 (NsrT 'cancel')
            if ($pick -lt 0) { throw (NsrT 'cancel') }
            $wanted = $options[$pick].Id
        }
    }
    switch ($wanted) {
        'Update' { Invoke-NsrUpdateOne $Package $Site $game $SearchRoot 'update' }
        'Repair' { Invoke-NsrUpdateOne $Package $Site $game $SearchRoot 'repair' }
        'Move' { Invoke-NsrMoveFlow $Package $Site $Games $Runners $Sites $SearchRoot }
        'Uninstall' { Invoke-NsrUninstallOne $Site $SearchRoot | Out-Null }
        default { throw (NsrT 'cancel') }
    }
}

function Read-NsrSiteChoice($Pool, [string]$Prompt) {
    if ($Pool.Count -eq 1 -or -not $script:NsrInteractive) { return $Pool[0] }
    $labels = @($Pool | ForEach-Object { @{ Label = $_.LoaderPath; Detail = (Format-NsrVersion $_) } })
    $pick = Read-NsrChoice $Prompt $labels 0 (NsrT 'cancel')
    if ($pick -lt 0) { throw (NsrT 'cancel') }
    return $Pool[$pick]
}

# -------------------------------------------------------------------- main

$exitCode = 0
try {
    Initialize-NsrUi -Language $Language -NonInteractive:$script:NsrNonInteractive
    Show-NsrBanner
    if ($script:NsrInteractive -and -not $Language) {
        Write-Nsr ''
        Write-Nsr ('  ' + (NsrT 'language_line' (Get-NsrLanguageName $script:NsrLang))) 'Prompt'
        Write-Nsr ('  ' + (NsrT 'language_change')) 'Dim'
        $answer = (Read-Host).Trim()
        if ($answer -match '^(?i)l') {
            $languages = @(Get-NsrLanguages)
            $current = 0
            for ($i = 0; $i -lt $languages.Count; $i++) { if ($languages[$i].Code -ieq $script:NsrLang) { $current = $i } }
            $pick = Read-NsrChoice (NsrT 'language_pick') @($languages | ForEach-Object { $_.Name }) $current
            if ($pick -ge 0) { Import-NsrLanguage $languages[$pick].Code }
            Show-NsrBanner
        }
    }
    Start-NsrLog (Join-Path $env:LOCALAPPDATA 'GtaNativeSub\logs')

    $package = $null
    if ($Action -ne 'Uninstall') {
        $package = Get-NsrPackage $scriptRoot
        if (-not $package) { throw (NsrT 'package_missing') }
    }
    $profileSpec = $null
    if ($package) { $profileSpec = $package.ProfileSpec }

    Write-Nsr (NsrT 'scanning') 'Info'
    $watch = [System.Diagnostics.Stopwatch]::StartNew()
    $games = @()
    $runners = @()
    if ($Action -ne 'Uninstall') {
        $games = @(Find-NsrGameCandidates -ExplicitPath $GamePath -SearchRoot $SearchRoot -ProfileSpec $profileSpec)
        # A game folder given on the command line wins over anything the scan found.
        if ($GamePath) { $games = @($games | Where-Object { @($_.Sources) -contains 'explicit' }) }
        $runners = @(Find-NsrRunnerCandidates -SearchRoot $SearchRoot -GameCandidates $games)
    } elseif ($RunnerPath) {
        # Uninstalling from a folder named on the command line: look there first
        # instead of relying on the registry and the disk-wide search.
        if (-not (Test-NsrDir $RunnerPath)) { throw ('RunnerPath was not found: ' + $RunnerPath) }
        $runners = @(New-NsrRunnerForPath ([IO.Path]::GetFullPath($RunnerPath).TrimEnd('\')) '')
        if ($LoaderDirectory -and [IO.Path]::IsPathRooted($LoaderDirectory)) {
            $manual = [IO.Path]::GetFullPath($LoaderDirectory).TrimEnd('\')
            $runners += [pscustomobject]@{ Path = (Split-Path -Parent $manual); Targets = @([pscustomobject]@{ Path = $manual; Kind = 'manual'; Score = 0; Evidence = @() }); Markers = @(); Executables = 0; Score = 0 }
        }
    }
    $exclude = @(Get-NsrSelfExclude $scriptRoot)
    if ($package) { $exclude += @($package.Root, (Join-Path $package.Root 'dist'), (Join-Path $package.Root '.temp')) }
    $exclude = @($exclude | Where-Object { $_ } | Select-Object -Unique)
    $found = Find-NsrInstallSites -RunnerCandidates $runners -SearchRoot $SearchRoot -ExcludeDirs $exclude
    $sites = @($found.Sites)
    if ($sites.Count -eq 0 -and $Action -ne 'Install' -and -not (Get-NsrOption 'SearchRoot') -and -not $env:NSR_DISCOVERY_ROOTS) {
        $found = Find-NsrInstallSites -RunnerCandidates $runners -SearchRoot $SearchRoot -ExcludeDirs $exclude -Deep
        $sites = @($found.Sites)
    }
    Show-NsrScanSummary $games $runners $sites $watch.Elapsed.TotalSeconds $found.Truncated

    switch ($Action) {
        'Uninstall' {
            Invoke-NsrUninstallFlow $sites $SearchRoot
        }
        'Install' {
            Invoke-NsrInstallFlow $package $games $runners $sites $SearchRoot
        }
        default {
            $pool = Get-NsrSitePool $sites
            if ($pool.Count -eq 0) {
                if ($Action -eq 'Update' -and -not $script:NsrInteractive) { throw (NsrT 'update_none') }
                if ($Action -eq 'Update' -and -not (Read-NsrYesNo (NsrT 'update_none'))) { throw (NsrT 'cancel') }
                Invoke-NsrInstallFlow $package $games $runners $sites $SearchRoot
            } else {
                $site = Read-NsrSiteChoice $pool (NsrT 'inst_pick')
                $requested = ''
                if ($Action -eq 'Repair') { $requested = 'Repair' }
                Invoke-NsrSiteMenu $package $site $games $runners $sites $SearchRoot $requested
            }
        }
    }
} catch {
    $exitCode = 1
    Write-Nsr ''
    Write-Nsr (NsrT 'error_title') 'Bad'
    Write-Nsr ([string]$_.Exception.Message) 'Bad'
    if ($script:NsrChangeState -eq 'none') { Write-Nsr (NsrT 'error_nochange') 'Warn' }
    elseif ($script:NsrChangeState -eq 'restored') { Write-Nsr (NsrT 'error_restored') 'Warn' }
    if ($script:NsrLogPath) { Write-Nsr (NsrT 'error_log' $script:NsrLogPath) 'Dim' }
} finally {
    Stop-NsrLog
    if ($script:NsrInteractive -and -not $NoPause) {
        Write-Nsr ''
        Read-Host (NsrT 'press_enter') | Out-Null
    }
}
exit $exitCode

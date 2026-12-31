# engine.ps1 - install / update / uninstall primitives for GtaNativeSub.
# ASCII only. Dot-source together with ui.ps1 and discover.ps1.
#
# Install records written by this version (install.json, schema 2):
#   files: [{ path, sha256, bytes }] plus game / runner / loader paths.
# Older records (schema 1: plain path strings, no schema field) and installs
# without any record are still recognised: Read-NsrManifest normalises both
# and Get-NsrRemovalSet falls back to the known file names.

$script:NsrEngineRoot = $PSScriptRoot
$script:NsrDataDirName = 'GtaNativeSub'
$script:NsrLibraryFiles = @('setup.ps1', 'engine.ps1', 'discover.ps1', 'ui.ps1', 'manager.ps1', 'uninstall.ps1', 'uninstall-in-folder.bat', 'update.ps1', 'update-in-folder.bat')
$script:NsrVersion = '0.5.3'

# Folders that must never be treated as an installed copy: the release package
# the setup runs from (or the repository checkout). The uninstaller shipped
# inside an install folder lives in <loader>\GtaNativeSub, which is a real site,
# so only its own folder is excluded there.
function Get-NsrSelfExclude([string]$ScriptRoot) {
    $list = New-Object 'System.Collections.Generic.List[string]'
    $list.Add($ScriptRoot)
    if (Test-NsrLeaf (Join-Path $ScriptRoot 'install.json')) { return $list.ToArray() }
    $parent = Split-Path -Parent $ScriptRoot
    if ($parent -and ((Test-NsrLeaf (Join-Path $parent 'GtaNativeSub.asi')) -or (Test-NsrLeaf (Join-Path $parent 'GtaNativeSub\NOTICE.txt')))) {
        $list.Add($parent)
        $list.Add((Join-Path $parent 'dist'))
        $list.Add((Join-Path $parent '.temp'))
    } elseif ($parent -and (Test-NsrLeaf (Join-Path $parent 'dist\GtaNativeSub.asi'))) {
        # Repository checkout: the build output is not an installed copy either.
        $list.Add((Join-Path $parent 'dist'))
        $list.Add((Join-Path $parent '.temp'))
    }
    return $list.ToArray()
}

function Get-NsrPackage([string]$ScriptRoot) {
    $packageRoot = Split-Path -Parent $ScriptRoot
    $root = $null
    $asi = $null
    $payload = $null
    $probe = $null
    $releaseAsi = Join-Path $packageRoot 'GtaNativeSub.asi'
    $repoAsi = Join-Path $packageRoot 'dist\GtaNativeSub.asi'
    if ((Test-NsrLeaf $releaseAsi) -and (Test-NsrDir (Join-Path $packageRoot $script:NsrDataDirName))) {
        $root = $packageRoot
        $asi = $releaseAsi
        $payload = Join-Path $packageRoot $script:NsrDataDirName
        $probe = Join-Path $packageRoot 'GtaSub.asi'
    } elseif ((Test-NsrLeaf $repoAsi) -and (Test-NsrDir (Join-Path $packageRoot 'data'))) {
        $root = $packageRoot
        $asi = $repoAsi
        $payload = $packageRoot
        $probe = Join-Path $packageRoot 'third_party\gtaSub\GtaSub.asi'
    } else {
        return $null
    }
    $required = @(
        'config.ini', 'data\zh-Hans.nsr', 'profiles\game_scarlett_master_6AF783D4.ini', 'profiles\scarlett_signature.ini',
        'runtime\python.exe', 'tools\native_subtitles_worker.py', 'tools\update_checker.py',
        'tools\install_language.py', 'tools\build_translation_map.py', 'tools\build_full_pack.py', 'gamesub\probe_speech.py',
        'worker_assets\gtasub_subs.pack.sqlite', 'worker_assets\catalog.vsc', 'worker_assets\probe_map.sqlite',
        'worker_assets\radio_stations.json', 'worker_assets\worker_bundle.txt', 'NOTICE.txt', 'LICENSE',
        'LICENSE-TRANSLATIONS.md'
    )
    $missing = @()
    foreach ($relative in $required) {
        if (-not (Test-NsrLeaf (Join-Path $payload $relative))) { $missing += $relative }
    }
    if (-not (Test-NsrLeaf $probe)) { $missing += 'GtaSub.asi' }
    if (-not (Test-NsrLeaf $asi)) { $missing += 'GtaNativeSub.asi' }
    $libraryDir = Join-Path $ScriptRoot 'i18n'
    foreach ($name in $script:NsrLibraryFiles) {
        $candidate = Join-Path $ScriptRoot $name
        if ($name -like 'uninstall*') { $candidate = Join-Path $root ('installer\' + $name) }
        if (-not (Test-NsrLeaf $candidate)) { $missing += ('installer\' + $name) }
    }
    if (-not (Test-NsrLeaf (Join-Path $libraryDir 'en.json'))) { $missing += 'installer\i18n\en.json' }
    if (-not (Test-NsrLeaf (Join-Path $ScriptRoot 'languages.json'))) { $missing += 'installer\languages.json' }
    if (-not (Test-NsrLeaf (Join-Path $ScriptRoot 'manager-i18n\en.json'))) { $missing += 'installer\manager-i18n\en.json' }
    $version = $script:NsrVersion
    $notice = Join-Path $payload 'NOTICE.txt'
    if (Test-NsrLeaf $notice) {
        try {
            $first = Get-Content -LiteralPath $notice -TotalCount 1
            if ($first -match '([0-9]+\.[0-9]+\.[0-9]+)') { $version = $Matches[1] }
        } catch {}
    }
    $profileSpec = Get-NsrProfileSpec (Join-Path $payload 'profiles\game_scarlett_master_6AF783D4.ini')
    return [pscustomobject]@{
        Root = $root; ScriptRoot = $ScriptRoot; Asi = $asi; Payload = $payload; Probe = $probe
        Version = $version; Missing = @($missing); ProfileSpec = $profileSpec
    }
}

# Ordered copy plan. The plugin ASI is written last so that a copy which fails
# half-way never leaves a loadable ASI next to an incomplete data folder.
function Get-NsrInstallCopies($Package) {
    $copies = New-Object 'System.Collections.Generic.List[object]'
    $data = $script:NsrDataDirName
    function Add-Copy([string]$Source, [string]$Relative) {
        if (-not (Test-NsrLeaf $Source)) { throw ("Missing package file: " + $Source) }
        $copies.Add([pscustomobject]@{ Source = $Source; Relative = $Relative })
    }
    function Add-Tree([string]$Source, [string]$RelativeBase) {
        if (-not (Test-NsrDir $Source)) { throw ("Missing package folder: " + $Source) }
        $files = @(Get-ChildItem -LiteralPath $Source -Recurse -File | Where-Object { $_.FullName -notmatch '\\__pycache__\\' -and $_.Extension -ne '.pyc' })
        if ($files.Count -eq 0) { throw ("Package folder is empty: " + $Source) }
        foreach ($file in $files) {
            $relative = $file.FullName.Substring($Source.Length).TrimStart('\').Replace('\', '/')
            Add-Copy $file.FullName ($RelativeBase + '/' + $relative)
        }
    }
    $payload = $Package.Payload
    foreach ($relative in @('config.ini', 'data\zh-Hans.nsr', 'NOTICE.txt', 'LICENSE', 'LICENSE-TRANSLATIONS.md')) {
        Add-Copy (Join-Path $payload $relative) ($data + '/' + $relative.Replace('\', '/'))
    }
    foreach ($file in (Get-ChildItem -LiteralPath (Join-Path $payload 'profiles') -File)) { Add-Copy $file.FullName ($data + '/profiles/' + $file.Name) }
    Add-Tree (Join-Path $payload 'runtime') ($data + '/runtime')
    Add-Tree (Join-Path $payload 'gamesub') ($data + '/gamesub')
    foreach ($tool in @('native_subtitles_worker.py', 'update_checker.py', 'install_language.py', 'build_translation_map.py', 'build_full_pack.py')) { Add-Copy (Join-Path $payload ('tools\' + $tool)) ($data + '/tools/' + $tool) }
    Add-Tree (Join-Path $payload 'worker_assets') ($data + '/worker_assets')
    # Self-contained uninstaller / updater and setup library inside the data folder.
    foreach ($name in @('setup.ps1', 'engine.ps1', 'discover.ps1', 'ui.ps1', 'update.ps1', 'manager.ps1')) { Add-Copy (Join-Path $Package.ScriptRoot $name) ($data + '/installer/' + $name) }
    Add-Copy (Join-Path $Package.ScriptRoot 'languages.json') ($data + '/installer/languages.json')
    Add-Tree (Join-Path $Package.ScriptRoot 'manager-i18n') ($data + '/installer/manager-i18n')
    foreach ($name in @('uninstall.ps1', 'uninstall-in-folder.bat', 'update-in-folder.bat')) {
        $targetName = $name -replace '-in-folder', ''
        Add-Copy (Join-Path $Package.Root ('installer\' + $name)) ($data + '/' + $targetName)
    }
    Add-Tree (Join-Path $Package.ScriptRoot 'i18n') ($data + '/installer/i18n')
    Add-Copy (Join-Path $Package.Root 'installer\Manager.bat') ($data + '/manager.bat')
    Add-Copy $Package.Probe 'GtaSub.asi'
    Add-Copy $Package.Asi 'GtaNativeSub.asi'
    return $copies.ToArray()
}

function Get-NsrPathSize([string]$Path) {
    if (-not $Path) { return [int64]0 }
    if (Test-NsrLeaf $Path) { return (Get-Item -LiteralPath $Path).Length }
    if (-not (Test-NsrDir $Path)) { return [int64]0 }
    $total = [int64]0
    foreach ($file in (Get-ChildItem -LiteralPath $Path -Recurse -File -Force -ErrorAction SilentlyContinue)) { $total += $file.Length }
    return $total
}

function Get-NsrFreeSpace([string]$Path) {
    try {
        $root = [IO.Path]::GetPathRoot($Path)
        $drive = New-Object System.IO.DriveInfo($root)
        if ($drive.IsReady) { return [int64]$drive.AvailableFreeSpace }
    } catch {}
    return $null
}

function Test-NsrWritable([string]$Folder) {
    $probe = $Folder
    while ($probe -and -not (Test-NsrDir $probe)) { $parent = Split-Path -Parent $probe; if ($parent -eq $probe) { break }; $probe = $parent }
    if (-not (Test-NsrDir $probe)) { return $false }
    $file = Join-Path $probe ('.nsr-write-test-' + [guid]::NewGuid().ToString('N'))
    try {
        [IO.File]::WriteAllText($file, 'ok')
        Remove-Item -LiteralPath $file -Force
        return $true
    } catch {
        try { if (Test-NsrLeaf $file) { Remove-Item -LiteralPath $file -Force } } catch {}
        return $false
    }
}

function Test-NsrNonAscii([string]$Text) {
    foreach ($ch in $Text.ToCharArray()) { if ([int]$ch -gt 127) { return $true } }
    return $false
}

function Compare-NsrVersion([string]$A, [string]$B) {
    # negative when A < B, 0 when equal, positive when A > B; unknown sorts lowest.
    if (-not $A -and -not $B) { return 0 }
    if (-not $A) { return -1 }
    if (-not $B) { return 1 }
    $left = @(($A -split '[.]') | ForEach-Object { [int]$_ })
    $right = @(($B -split '[.]') | ForEach-Object { [int]$_ })
    for ($i = 0; $i -lt 3; $i++) {
        $l = if ($i -lt $left.Count) { $left[$i] } else { 0 }
        $r = if ($i -lt $right.Count) { $right[$i] } else { 0 }
        if ($l -ne $r) { return $l - $r }
    }
    return 0
}

function Get-NsrSha256([string]$Path) {
    return (Get-FileHash -Algorithm SHA256 -LiteralPath $Path).Hash.ToLowerInvariant()
}

function New-ItemDirectory([string]$Path) {
    if (-not (Test-NsrDir $Path)) { New-Item -ItemType Directory -Force -Path $Path | Out-Null }
}

# Copies the package into the mod folder. Returns @{ Files; Count; Bytes } where
# Files are @{ path; sha256; bytes } relative to the mod folder. On failure the
# files written so far are removed again before the error is rethrown.
function Invoke-NsrCopyInstall($Package, [string]$Loader) {
    $plan = @(Get-NsrInstallCopies $Package)
    New-ItemDirectory $Loader
    $written = New-Object 'System.Collections.Generic.List[string]'
    $records = New-Object 'System.Collections.Generic.List[object]'
    $bytes = [int64]0
    try {
        foreach ($item in $plan) {
            $destination = Join-Path $Loader $item.Relative.Replace('/', '\')
            New-ItemDirectory (Split-Path -Parent $destination)
            $sourceHash = Get-NsrSha256 $item.Source
            Copy-Item -LiteralPath $item.Source -Destination $destination -Force -ErrorAction Stop
            $written.Add($destination)
            if ((Get-NsrSha256 $destination) -ne $sourceHash) { throw ("Installed file does not match the package: " + $destination) }
            $length = (Get-Item -LiteralPath $destination).Length
            $bytes += $length
            $records.Add([pscustomobject]@{ path = $item.Relative; sha256 = $sourceHash; bytes = $length })
        }
    } catch {
        foreach ($path in $written) {
            try { if (Test-NsrLeaf $path) { Remove-Item -LiteralPath $path -Force } } catch {}
        }
        throw
    }
    return [pscustomobject]@{ Files = $records.ToArray(); Count = $records.Count; Bytes = $bytes }
}

function Write-NsrManifest([string]$Loader, $Package, $Result, $Target, [string]$Language, [string]$Action) {
    $gameExe = ''
    if ($Target.Game -is [string]) { $gameExe = $Target.Game } elseif ($Target.Game) { $gameExe = [string]$Target.Game.Exe }
    $manifest = [pscustomobject]@{
        schema = 2
        name = 'GtaNativeSub'
        version = $Package.Version
        installed_at = (Get-Date).ToString('o')
        action = $Action
        language = $Language
        game_path = (Split-Path -Parent $gameExe)
        game_exe = $gameExe
        runner_path = $Target.Runner
        loader = $Target.KindLabel
        loader_kind = $Target.Kind
        loader_path = $Loader
        files = @($Result.Files)
        total_bytes = $Result.Bytes
    }
    $path = Join-Path $Loader (Join-Path $script:NsrDataDirName 'install.json')
    $json = $manifest | ConvertTo-Json -Depth 5
    [IO.File]::WriteAllText($path, $json, (New-Object System.Text.UTF8Encoding($false)))
    return $manifest
}

function Get-NsrConfigText([string]$Path) {
    if (-not (Test-NsrLeaf $Path)) { return $null }
    return [IO.File]::ReadAllText($Path)
}

# Keeps every line of the player's config.ini and appends options that exist
# only in the new default file (with the comment lines that introduce them).
function Merge-NsrConfigText([string]$Old, [string]$Default) {
    if ($null -eq $Old -or $Old -eq '') { return $Default }
    if ($null -eq $Default -or $Default -eq '') { return $Old }
    $newLine = if ($Old.Contains("`r`n")) { "`r`n" } else { "`n" }
    $oldLines = @($Old -split '\r?\n')
    $defaultLines = @($Default -split '\r?\n')
    $sections = New-Object 'System.Collections.Specialized.OrderedDictionary'
    $current = ''
    $sections[''] = @{ Header = ''; Entries = (New-Object 'System.Collections.Generic.List[object]') }
    $pending = New-Object 'System.Collections.Generic.List[string]'
    foreach ($line in $defaultLines) {
        if ($line -match '^\s*\[\s*([^\]]+?)\s*\]\s*$') {
            $current = $Matches[1].Trim().ToLowerInvariant()
            if (-not $sections.Contains($current)) { $sections[$current] = @{ Header = $line; Entries = (New-Object 'System.Collections.Generic.List[object]') } }
            $pending.Clear()
            continue
        }
        if ($line -match '^\s*[;#]') { $pending.Add($line); continue }
        if ($line -match '^\s*([^;#\s][^=]*?)\s*=') {
            $sections[$current].Entries.Add([pscustomobject]@{ Key = $Matches[1].Trim().ToLowerInvariant(); Lines = @($pending.ToArray()) + @($line) })
            $pending.Clear()
            continue
        }
        $pending.Clear()
    }
    $output = New-Object 'System.Collections.Generic.List[string]'
    $present = @{}
    $seenSections = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)
    $addMissing = {
        param([string]$Section)
        if (-not $sections.Contains($Section)) { return }
        foreach ($entry in $sections[$Section].Entries) {
            $key = $Section + '|' + $entry.Key
            if (-not $present.ContainsKey($key)) {
                foreach ($line in $entry.Lines) { $output.Add($line) }
                $present[$key] = $true
            }
        }
    }
    $current = ''
    foreach ($line in $oldLines) {
        if ($line -match '^\s*\[\s*([^\]]+?)\s*\]\s*$') {
            & $addMissing $current
            $current = $Matches[1].Trim().ToLowerInvariant()
            [void]$seenSections.Add($current)
            $output.Add($line)
            continue
        }
        if ($line -match '^\s*([^;#\s][^=]*?)\s*=') { $present[$current + '|' + $Matches[1].Trim().ToLowerInvariant()] = $true }
        $output.Add($line)
    }
    $trailing = 0
    while ($output.Count -gt 0 -and $output[$output.Count - 1].Trim() -eq '') { $output.RemoveAt($output.Count - 1); $trailing++ }
    & $addMissing $current
    foreach ($name in $sections.Keys) {
        if ($name -eq '' -or $seenSections.Contains($name)) { continue }
        if ($output.Count -gt 0) { $output.Add('') }
        $output.Add($sections[$name].Header)
        [void]$seenSections.Add($name)
        & $addMissing $name
    }
    if ($trailing -gt 0) { $output.Add('') }
    return ($output -join $newLine)
}

# ------------------------------------------------------------------- removal

# Everything this mod owns in and around a mod folder. Unowned items belong to
# something else (for example a separately installed GtaSub) and need consent.
function Get-NsrRemovalSet($Site) {
    $loader = $Site.LoaderPath
    $owned = New-Object 'System.Collections.Generic.List[string]'
    $unowned = New-Object 'System.Collections.Generic.List[string]'
    $dirs = New-Object 'System.Collections.Generic.List[string]'
    $logs = New-Object 'System.Collections.Generic.List[string]'
    function Add-Owned([string]$Path) {
        if ($Path -and (Test-Path -LiteralPath $Path) -and -not $owned.Contains($Path) -and -not $dirs.Contains($Path)) { $owned.Add($Path) }
    }
    $dataDir = Join-Path $loader $script:NsrDataDirName
    if (Test-NsrDir $dataDir) {
        $markers = @('install.json', 'NOTICE.txt', 'config.ini', 'data', 'profiles') | Where-Object { Test-Path -LiteralPath (Join-Path $dataDir $_) }
        if (@($markers).Count -gt 0 -or $Site.HasAsi) { $dirs.Add($dataDir) } else { $unowned.Add($dataDir) }
    }
    foreach ($name in @('GtaNativeSub.asi', 'AudioProbe.aim', 'AudioProbe.log', 'AudioProbe.lookups', 'AudioProbe.speech', 'AudioProbe.state')) {
        Add-Owned (Join-Path $loader $name)
    }
    $log = Join-Path $loader 'GtaNativeSub.log'
    if (Test-NsrLeaf $log) { $logs.Add($log) }
    $manifest = $Site.Manifest
    $listed = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)
    if ($manifest) {
        foreach ($entry in $manifest.Files) {
            if ($entry) { [void]$listed.Add((($entry -replace '/', '\').TrimStart('\'))) }
        }
    }
    $probe = Join-Path $loader 'GtaSub.asi'
    if (Test-NsrLeaf $probe) {
        # With an install record the probe belongs to this mod; without one the
        # player may have installed the standalone GtaSub mod, so it is only
        # removed after confirmation.
        if (-not $manifest -and -not $Site.HasAsi) { $unowned.Add($probe) } else { Add-Owned $probe }
    }
    $legacyDirs = @((Join-Path $loader 'GtaSub'), (Join-Path $loader 'GameSub'))
    if ($Site.RunnerPath -and ($Site.RunnerPath -ine $loader)) { $legacyDirs += (Join-Path $Site.RunnerPath 'GtaSub') }
    foreach ($legacy in $legacyDirs) {
        if (-not (Test-Path -LiteralPath $legacy)) { continue }
        $isListed = $false
        foreach ($entry in $listed) {
            if ((Join-Path $loader $entry) -ieq $legacy) { $isListed = $true }
        }
        # Older releases of this mod shipped the GtaSub data folder, so it is
        # ours whenever an install record is present.
        if ($manifest -or $isListed) { $dirs.Add($legacy) } else { $unowned.Add($legacy) }
    }
    if ($manifest) {
        foreach ($entry in $listed) {
            if ($entry -match '(^\\|\.\.|^[A-Za-z]:)' -or $entry -like 'GtaNativeSub\*' -or $entry -ieq 'GtaNativeSub') { continue }
            $path = Join-Path $loader $entry
            if (Test-NsrLeaf $path) { Add-Owned $path }
        }
    }
    return [pscustomobject]@{ Owned = @($owned); Unowned = @($unowned); Directories = @($dirs); Logs = @($logs) }
}

function Approve-NsrUnowned($Set, [string[]]$Approved) {
    $approved = @($Approved | Where-Object { $_ })
    $owned = New-Object 'System.Collections.Generic.List[string]'
    $dirs = New-Object 'System.Collections.Generic.List[string]'
    foreach ($path in $Set.Owned) { $owned.Add($path) }
    foreach ($path in $Set.Directories) { $dirs.Add($path) }
    $remaining = @()
    foreach ($path in $Set.Unowned) {
        if ($approved -contains $path) { if (Test-NsrDir $path) { $dirs.Add($path) } else { $owned.Add($path) } }
        else { $remaining += $path }
    }
    return [pscustomobject]@{ Owned = @($owned); Unowned = @($remaining); Directories = @($dirs); Logs = @($Set.Logs) }
}

function Get-NsrRemovalItems($Set, [switch]$IncludeLogs) {
    $items = @($Set.Owned) + @($Set.Directories)
    if ($IncludeLogs) { $items += @($Set.Logs) }
    return @($items | Where-Object { $_ -and (Test-Path -LiteralPath $_) })
}

# Verified backup: every file is copied and hashed before anything is removed.
# nsr-backup.json inside the backup lists source -> stored for restores.
function Invoke-NsrBackup([string[]]$Items, [string]$BackupDir, [string]$RunnerPath) {
    if (Test-Path -LiteralPath $BackupDir) { throw ("Backup folder already exists: " + $BackupDir) }
    New-ItemDirectory $BackupDir
    $entries = New-Object 'System.Collections.Generic.List[object]'
    $runner = if ($RunnerPath) { $RunnerPath.TrimEnd('\') + '\' } else { '' }
    foreach ($item in $Items) {
        if (-not (Test-Path -LiteralPath $item)) { continue }
        $full = (Resolve-Path -LiteralPath $item).Path
        if ($runner -and $full.StartsWith($runner, [System.StringComparison]::OrdinalIgnoreCase)) {
            $relative = $full.Substring($runner.Length)
        } else {
            $parent = Split-Path -Parent $full
            $relative = Join-Path (Split-Path -Leaf $parent) (Split-Path -Leaf $full)
        }
        $destination = Join-Path $BackupDir $relative
        if (Test-NsrDir $full) {
            New-ItemDirectory $destination
            foreach ($file in (Get-ChildItem -LiteralPath $full -Recurse -File -Force)) {
                $target = Join-Path $destination $file.FullName.Substring($full.Length).TrimStart('\')
                New-ItemDirectory (Split-Path -Parent $target)
                Copy-Item -LiteralPath $file.FullName -Destination $target -Force -ErrorAction Stop
                if ((Get-NsrSha256 $file.FullName) -ne (Get-NsrSha256 $target)) { throw ("Backup verification failed: " + $file.FullName) }
            }
        } else {
            New-ItemDirectory (Split-Path -Parent $destination)
            Copy-Item -LiteralPath $full -Destination $destination -Force -ErrorAction Stop
            if ((Get-NsrSha256 $full) -ne (Get-NsrSha256 $destination)) { throw ("Backup verification failed: " + $full) }
        }
        $entries.Add([pscustomobject]@{ source = $full; stored = $relative; directory = [bool](Test-NsrDir $full) })
    }
    $json = [pscustomobject]@{ created_at = (Get-Date).ToString('o'); runner = $RunnerPath; items = $entries.ToArray() } | ConvertTo-Json -Depth 4
    [IO.File]::WriteAllText((Join-Path $BackupDir 'nsr-backup.json'), $json, (New-Object System.Text.UTF8Encoding($false)))
    return [pscustomobject]@{ Path = $BackupDir; Items = $entries.ToArray() }
}

function Restore-NsrBackup([string]$BackupDir) {
    $record = Join-Path $BackupDir 'nsr-backup.json'
    if (-not (Test-NsrLeaf $record)) { return $false }
    $info = Get-Content -LiteralPath $record -Raw -Encoding UTF8 | ConvertFrom-Json
    foreach ($entry in $info.items) {
        $stored = Join-Path $BackupDir $entry.stored
        if (-not (Test-Path -LiteralPath $stored)) { continue }
        New-ItemDirectory (Split-Path -Parent $entry.source)
        Copy-Item -LiteralPath $stored -Destination $entry.source -Recurse -Force -ErrorAction Stop
    }
    return $true
}

function Send-NsrToRecycleBin([string]$Path) {
    if (-not (Test-Path -LiteralPath $Path)) { return }
    Add-Type -AssemblyName Microsoft.VisualBasic
    try {
        if (Test-NsrDir $Path) {
            [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteDirectory($Path, [Microsoft.VisualBasic.FileIO.UIOption]::OnlyErrorDialogs, [Microsoft.VisualBasic.FileIO.RecycleOption]::SendToRecycleBin)
        } else {
            [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteFile($Path, [Microsoft.VisualBasic.FileIO.UIOption]::OnlyErrorDialogs, [Microsoft.VisualBasic.FileIO.RecycleOption]::SendToRecycleBin)
        }
        return
    } catch {}
    # Recycle Bin unavailable (for example on a network share): the caller has
    # a verified backup at this point, so a direct delete is the fallback.
    if (Test-NsrDir $Path) { Remove-Item -LiteralPath $Path -Recurse -Force } else { Remove-Item -LiteralPath $Path -Force }
}

function Get-NsrBackups([string[]]$Folders) {
    $backups = @()
    foreach ($folder in $Folders) {
        $disabled = Join-Path $folder '.disabled'
        if (-not (Test-NsrDir $disabled)) { continue }
        foreach ($dir in (Get-ChildItem -LiteralPath $disabled -Directory -Force -ErrorAction SilentlyContinue | Where-Object { $_.Name -like 'GtaNativeSub*backup*' })) {
            $backups += [pscustomobject]@{ Path = $dir.FullName; Name = $dir.Name; Created = $dir.LastWriteTime; Bytes = (Get-NsrPathSize $dir.FullName) }
        }
    }
    return @($backups | Sort-Object -Property Created -Descending)
}

function Invoke-NsrKeepBackups($Backups, [int]$Keep) {
    $removed = @()
    if ($Keep -lt 0) { return $removed }
    $ordered = @($Backups | Sort-Object -Property Created -Descending)
    for ($i = $Keep; $i -lt $ordered.Count; $i++) {
        Send-NsrToRecycleBin $ordered[$i].Path
        $removed += $ordered[$i].Path
    }
    return $removed
}

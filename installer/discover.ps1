# discover.ps1 - finds the GTA VI game image, launchers, usable mod folders and
# existing GtaNativeSub installs. ASCII only. Dot-source from the setup scripts.
#
# Scan isolation: when NSR_DISCOVERY_ROOTS ("a;b;c") or -SearchRoot is given,
# only those folders are searched and the machine-wide hints (registry, running
# programs, shortcuts, launcher settings, drive roots) are skipped. The tests
# use this to stay deterministic; users get it with -SearchRoot.

$script:NsrGameExeName = 'game_scarlett_master.exe'
$script:NsrProxyNames = @('xinput1_4.dll', 'dinput8.dll', 'winmm.dll', 'dxgi.dll', 'version.dll')
# vise_core.dll is kept only so a legacy VISE runner is still recognised for
# diagnostics and legacy uninstall; it is never an installation target.
$script:NsrHookNames = @('vise_core.dll', 'ViceHook.dll', 'AudacityHook.dll', 'ScriptHookVI.dll', 'shvi_core.dll', 'a6modloader.dll')
$script:NsrLoaderNames = @($script:NsrProxyNames + $script:NsrHookNames)
$script:NsrLauncherPattern = 'gta|vodka|larp|victory|revictory|vice|scarlett|americas|leolia|aura|minixs|dilih|jaxe|sousa|vesper|darner|foxhound|suspect|tequila|justcity|gimzzy|ignition|vilauncher|vicelauncher|portwatch'
$script:NsrSkipDirs = @('$Recycle.Bin', 'Windows', 'WinSxS', 'node_modules', '.git', '.temp', 'Temp', 'Packages',
    'System Volume Information', 'Installer', 'DriverStore', 'servicing', '.disabled', 'Cache', 'Caches', 'Code Cache',
    'GPUCache', 'CachedData', 'cache2', 'SiteCache', 'Crashpad', 'ShaderCache', 'DawnCache', 'blob_storage')
$script:NsrSourceOrder = @{ explicit = 0; env = 1; running = 2; record = 3; registry = 4; config = 5; shortcut = 6; store = 7; common = 8; deep = 9 }
$script:NsrProcs = $null

function Test-NsrLeaf([string]$Path) { return [bool]($Path -and (Test-Path -LiteralPath $Path -PathType Leaf)) }
function Test-NsrDir([string]$Path) { return [bool]($Path -and (Test-Path -LiteralPath $Path -PathType Container)) }

function Get-NsrScanRoots([string]$SearchRoot) {
    if ($env:NSR_DISCOVERY_ROOTS) {
        return @($env:NSR_DISCOVERY_ROOTS -split ';' | Where-Object { $_.Trim() } | ForEach-Object { $_.Trim() })
    }
    if ($SearchRoot) { return @($SearchRoot) }
    return @()
}

function Test-NsrLimitedScan([string]$SearchRoot) {
    return [bool]((Get-NsrScanRoots $SearchRoot).Count -gt 0)
}

function Test-NsrUnderAny([string]$Path, [string[]]$Roots) {
    if (-not $Path) { return $false }
    $full = $Path.TrimEnd('\') + '\'
    foreach ($root in $Roots) {
        if ($root -and $full.StartsWith($root.TrimEnd('\') + '\', [System.StringComparison]::OrdinalIgnoreCase)) { return $true }
    }
    return $false
}

# Windows and Program Files hold the real xinput1_4.dll / version.dll / winmm.dll,
# which must never be mistaken for a proxy ASI loader.
function Test-NsrSystemDir([string]$Path) {
    if (-not $Path) { return $false }
    $system = @($env:SystemRoot, $env:ProgramFiles, ${env:ProgramFiles(x86)}, $env:ProgramData, $env:CommonProgramFiles, ${env:CommonProgramFiles(x86)})
    if ($env:LOCALAPPDATA) { $system += (Join-Path $env:LOCALAPPDATA 'Microsoft') }
    if ($env:USERPROFILE) { $system += (Join-Path $env:USERPROFILE 'AppData\Local\Microsoft') }
    return (Test-NsrUnderAny $Path @($system | Where-Object { $_ }))
}

# ---------------------------------------------------------------- PE / profile

function Get-NsrPeInfo([string]$Path) {
    if (-not (Test-NsrLeaf $Path)) { return $null }
    $stream = $null
    $reader = $null
    try {
        $stream = [IO.File]::OpenRead($Path)
        $reader = [IO.BinaryReader]::new($stream)
        if ($stream.Length -lt 0x1000) { return $null }
        $stream.Position = 0x3C
        $pe = $reader.ReadUInt32()
        if ($pe -ge $stream.Length -or $pe + 24 -gt $stream.Length) { return $null }
        $stream.Position = $pe
        if ($reader.ReadUInt32() -ne 0x00004550) { return $null }
        $machine = $reader.ReadUInt16()
        $sections = $reader.ReadUInt16()
        $timestamp = $reader.ReadUInt32()
        $stream.Position = $pe + 20
        $optionalSize = $reader.ReadUInt16()
        $null = $reader.ReadUInt16()
        $magic = $reader.ReadUInt16()
        if ($magic -ne 0x020B -or $machine -ne 0x8664) { return $null }
        $stream.Position = $pe + 24 + 56
        $imageSize = $reader.ReadUInt32()
        $stream.Position = $pe + 24 + $optionalSize
        $table = @()
        for ($i = 0; $i -lt $sections; $i++) {
            $nameBytes = $reader.ReadBytes(8)
            $virtualSize = $reader.ReadUInt32()
            $virtualAddress = $reader.ReadUInt32()
            $rawSize = $reader.ReadUInt32()
            $rawPointer = $reader.ReadUInt32()
            $stream.Position += 16
            $table += [pscustomobject]@{
                Name = [Text.Encoding]::ASCII.GetString($nameBytes).TrimEnd([char]0)
                VirtualSize = $virtualSize; VirtualAddress = $virtualAddress
                RawSize = $rawSize; RawPointer = $rawPointer
            }
        }
        return [pscustomobject]@{ Path = $Path; Timestamp = $timestamp; ImageSize = $imageSize; Sections = $table }
    } catch {
        return $null
    } finally {
        if ($reader) { $reader.Dispose() }
        if ($stream) { $stream.Dispose() }
    }
}

function Get-NsrProfileSpec([string]$ProfilePath) {
    if (-not (Test-NsrLeaf $ProfilePath)) { return $null }
    $text = Get-Content -LiteralPath $ProfilePath -Raw
    $timestamp = 0
    if ($text -match '(?m)^coff_timestamp=0x([0-9A-Fa-f]+)\s*$') { $timestamp = [Convert]::ToUInt32($Matches[1], 16) }
    $rva = 0
    if ($text -match '(?m)^rva=0x([0-9A-Fa-f]+)\s*$') { $rva = [Convert]::ToUInt32($Matches[1], 16) }
    $expected = [byte[]]@()
    if ($text -match '(?m)^expected=([0-9A-Fa-f ]+)\s*$') {
        $expected = @($Matches[1] -split '\s+' | Where-Object { $_ } | ForEach-Object { [Convert]::ToByte($_, 16) })
    }
    return [pscustomobject]@{ Timestamp = $timestamp; Rva = $rva; Expected = $expected }
}

function Test-NsrImageSignature([object]$PeInfo, [byte[]]$Expected, [uint32]$Rva) {
    if (-not $PeInfo -or -not $Expected -or $Expected.Count -lt 8 -or -not $Rva) { return $false }
    $section = $PeInfo.Sections | Where-Object {
        $Rva -ge $_.VirtualAddress -and ($Rva + $Expected.Count) -le ($_.VirtualAddress + [Math]::Max($_.VirtualSize, $_.RawSize))
    } | Select-Object -First 1
    if (-not $section) { return $false }
    $offset = [int64]$section.RawPointer + ($Rva - $section.VirtualAddress)
    if ($offset + $Expected.Count -gt (Get-Item -LiteralPath $PeInfo.Path).Length) { return $false }
    $stream = $null
    try {
        $stream = [IO.File]::OpenRead($PeInfo.Path)
        $stream.Position = $offset
        $actual = New-Object byte[] $Expected.Count
        $read = $stream.Read($actual, 0, $actual.Length)
        if ($read -ne $actual.Length) { return $false }
        for ($i = 0; $i -lt $Expected.Count; $i++) { if ($actual[$i] -ne $Expected[$i]) { return $false } }
        return $true
    } catch {
        return $false
    } finally {
        if ($stream) { $stream.Dispose() }
    }
}

function Test-NsrGameImage([string]$Path, [object]$ProfileSpec) {
    $pe = Get-NsrPeInfo $Path
    if (-not $pe) { return $false }
    if ($ProfileSpec.Timestamp -and $pe.Timestamp -eq $ProfileSpec.Timestamp) { return $true }
    return (Test-NsrImageSignature $pe $ProfileSpec.Expected $ProfileSpec.Rva)
}

# ------------------------------------------------------------ machine helpers

function Get-NsrProcessList {
    if ($null -eq $script:NsrProcs) {
        $script:NsrProcs = @(Get-CimInstance Win32_Process -ErrorAction SilentlyContinue | Select-Object ProcessId, Name, ExecutablePath)
    }
    return $script:NsrProcs
}

function Reset-NsrProcessCache { $script:NsrProcs = $null }

# Returns the first process that still uses the game or one of the given
# folders, or $null. Launcher processes (names containing "launcher") never count.
function Get-NsrBlockingProcess([string[]]$Paths, [string]$SearchRoot) {
    $roots = @($Paths | Where-Object { $_ } | ForEach-Object { $_.TrimEnd('\') + '\' })
    $limited = Test-NsrLimitedScan $SearchRoot
    foreach ($process in (Get-NsrProcessList)) {
        if ($process.Name -match '^(?i)game_scarlett_master.*\.exe$') {
            if (-not $limited -or (Test-NsrUnderAny $process.ExecutablePath $roots)) { return $process }
        }
        if ($process.Name -match '(?i)launcher') { continue }
        $path = $process.ExecutablePath
        if ($path) {
            foreach ($root in $roots) {
                if ($path.StartsWith($root, [System.StringComparison]::OrdinalIgnoreCase)) { return $process }
            }
        }
    }
    return $null
}

function Test-NsrGameRunning([string]$RunnerPath, [string]$GameExe) {
    return [bool](Get-NsrBlockingProcess @($RunnerPath, $GameExe) '')
}

function Get-NsrFixedDrives {
    $list = @()
    try {
        foreach ($drive in [IO.DriveInfo]::GetDrives()) {
            if ($drive.DriveType -eq [IO.DriveType]::Fixed -and $drive.IsReady) { $list += $drive.RootDirectory.FullName }
        }
    } catch {}
    return $list
}

# Breadth-limited, time-boxed search for file names. Returns @{ Files; Truncated; Seconds }.
function Find-NsrFilesFast([string[]]$Roots, [string[]]$Names, [int]$MaxDepth, [int]$BudgetSeconds, [string[]]$SkipNames) {
    $found = New-Object 'System.Collections.Generic.List[string]'
    $skip = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)
    foreach ($name in $SkipNames) { [void]$skip.Add($name) }
    $watch = [System.Diagnostics.Stopwatch]::StartNew()
    $stack = New-Object System.Collections.Stack
    foreach ($root in $Roots) {
        if (Test-NsrDir $root) { $stack.Push(@{ Path = (Resolve-Path -LiteralPath $root).Path.TrimEnd('\'); Depth = 0 }) }
    }
    $truncated = $false
    while ($stack.Count -gt 0) {
        if ($watch.Elapsed.TotalSeconds -gt $BudgetSeconds) { $truncated = $true; break }
        $entry = $stack.Pop()
        try {
            foreach ($name in $Names) {
                foreach ($file in ([IO.Directory]::EnumerateFiles($entry.Path, $name))) { $found.Add($file) }
            }
        } catch {}
        if ($entry.Depth -ge $MaxDepth) { continue }
        try {
            $info = New-Object System.IO.DirectoryInfo($entry.Path)
            foreach ($sub in $info.EnumerateDirectories()) {
                if (($sub.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0) { continue }
                if ($sub.Name.StartsWith('$') -or $skip.Contains($sub.Name)) { continue }
                $stack.Push(@{ Path = $sub.FullName; Depth = $entry.Depth + 1 })
            }
        } catch {}
    }
    $unique = @($found | Select-Object -Unique)
    return [pscustomobject]@{ Files = $unique; Truncated = $truncated; Seconds = $watch.Elapsed.TotalSeconds }
}

# Returns exe paths from the Windows lists of programs that were run on this machine.
function Get-NsrRecentPrograms {
    $names = @()
    foreach ($key in @('HKCU:\Software\Classes\Local Settings\Software\Microsoft\Windows\Shell\MuiCache',
                       'HKCU:\Software\Microsoft\Windows NT\CurrentVersion\AppCompatFlags\Compatibility Assistant\Store',
                       'HKCU:\Software\Microsoft\Windows NT\CurrentVersion\AppCompatFlags\Layers')) {
        try {
            $item = Get-Item -LiteralPath $key -ErrorAction Stop
            $names += @($item.GetValueNames())
        } catch {}
    }
    $exes = @()
    foreach ($name in $names) {
        if ($name -match '^(?i)([A-Z]:[\\/].+?\.exe)') { $exes += $Matches[1] }
    }
    return @($exes | Select-Object -Unique)
}

function Find-NsrShortcuts {
    $list = @()
    $shell = $null
    $folders = @([Environment]::GetFolderPath('Desktop'), [Environment]::GetFolderPath('CommonDesktopDirectory'),
                 [Environment]::GetFolderPath('StartMenu'), [Environment]::GetFolderPath('CommonStartMenu'),
                 (Join-Path $env:APPDATA 'Microsoft\Internet Explorer\Quick Launch\User Pinned\TaskBar'))
    try { $shell = New-Object -ComObject WScript.Shell } catch { return $list }
    foreach ($folder in $folders) {
        if (-not (Test-NsrDir $folder)) { continue }
        foreach ($link in (Get-ChildItem -LiteralPath $folder -Recurse -File -Filter '*.lnk' -ErrorAction SilentlyContinue)) {
            try {
                $shortcut = $shell.CreateShortcut($link.FullName)
                $list += [pscustomobject]@{ Name = $link.BaseName; Target = $shortcut.TargetPath; Folder = $shortcut.WorkingDirectory; Args = $shortcut.Arguments }
            } catch {}
        }
    }
    return $list
}

# Reads small text settings of launchers and returns absolute paths that name
# the game program or sit under a game / install style key. Works for any
# launcher that stores its game folder in a JSON, INI, TOML or YAML file.
function Find-NsrConfiguredPaths([string[]]$Bases, [string]$Needle) {
    $results = New-Object 'System.Collections.Generic.List[object]'
    $extensions = @('.json', '.ini', '.cfg', '.conf', '.config', '.txt', '.yaml', '.yml', '.toml', '.xml', '.log')
    $keyPattern = '(?i)(game|gta|install|path|dir|folder|rom|exe|source|build|location)'
    $skipPattern = '^(?i)(temp|packages|microsoft|google|mozilla|pip|npm|nuget|jetbrains|dotnet|package cache|adobe|apple|cache.*|connecteddataplatform|crashpad)$'
    $seen = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)
    $scanned = 0
    $add = {
        param($file)
        if ($file.Length -le 0 -or $file.Length -gt 1MB) { return }
        if ($extensions -notcontains $file.Extension.ToLowerInvariant()) { return }
        if (-not $seen.Add($file.FullName)) { return }
        $text = $null
        try { $text = [IO.File]::ReadAllText($file.FullName) } catch { return }
        if (-not $text) { return }
        if ($text.IndexOf($Needle, [System.StringComparison]::OrdinalIgnoreCase) -lt 0 -and
            $text -notmatch '(?i)grand theft auto|gta ?vi\b|gta6|gta 6|scarlett') { return }
        $owner = Split-Path -Leaf (Split-Path -Parent $file.FullName)
        $detail = $owner + '\' + $file.Name
        $values = New-Object 'System.Collections.Generic.List[string]'
        foreach ($m in [regex]::Matches($text, '(?i)[A-Z]:[\\/][^\r\n"<>|*?]*?game_scarlett_master\.exe')) { $values.Add($m.Value.Replace('\\', '\')) }
        foreach ($m in [regex]::Matches($text, '"([^"\r\n]{1,60})"\s*:\s*"([A-Za-z]:[\\/][^"\r\n]*)"')) {
            if ($m.Groups[1].Value -match $keyPattern) { $values.Add($m.Groups[2].Value.Replace('\\', '\')) }
        }
        foreach ($m in [regex]::Matches($text, '(?im)^\s*([^=\r\n:]{1,60})\s*[=:]\s*["'']?([A-Za-z]:[\\/][^"''\r\n]+)')) {
            if ($m.Groups[1].Value -match $keyPattern) { $values.Add($m.Groups[2].Value.Trim()) }
        }
        foreach ($value in $values) { $results.Add([pscustomobject]@{ Path = $value; Detail = $detail }) }
    }
    foreach ($base in $Bases) {
        if (-not (Test-NsrDir $base)) { continue }
        foreach ($top in (Get-ChildItem -LiteralPath $base -Force -ErrorAction SilentlyContinue)) {
            if ($scanned -gt 3000) { break }
            if ($top.PSIsContainer) {
                if ($top.Name -match $skipPattern) { continue }
                foreach ($file in (Get-ChildItem -LiteralPath $top.FullName -File -Force -ErrorAction SilentlyContinue)) { $scanned++; & $add $file }
                foreach ($sub in (Get-ChildItem -LiteralPath $top.FullName -Directory -Force -ErrorAction SilentlyContinue)) {
                    if ($sub.Name -match $skipPattern) { continue }
                    foreach ($file in (Get-ChildItem -LiteralPath $sub.FullName -File -Force -ErrorAction SilentlyContinue)) { $scanned++; & $add $file }
                }
            } else {
                $scanned++
                & $add $top
            }
        }
    }
    return $results.ToArray()
}

function Find-NsrStorePaths {
    $paths = @()
    $steamRoots = @()
    try {
        $value = (Get-ItemProperty -LiteralPath 'HKCU:\Software\Valve\Steam' -ErrorAction Stop).SteamPath
        if ($value) { $steamRoots += $value }
    } catch {}
    foreach ($folder in @(${env:ProgramFiles(x86)}, $env:ProgramFiles)) {
        if ($folder) { $candidate = Join-Path $folder 'Steam'; if (Test-NsrDir $candidate) { $steamRoots += $candidate } }
    }
    foreach ($root in $steamRoots) {
        $vdf = Join-Path $root 'steamapps\libraryfolders.vdf'
        if (-not (Test-NsrLeaf $vdf)) { continue }
        try { $text = Get-Content -LiteralPath $vdf -Raw } catch { continue }
        foreach ($m in [regex]::Matches($text, '"path"\s+"([^"]+)"')) {
            $common = Join-Path ($m.Groups[1].Value.Replace('\\', '\')) 'steamapps\common'
            if (-not (Test-NsrDir $common)) { continue }
            foreach ($gameDir in (Get-ChildItem -LiteralPath $common -Directory -ErrorAction SilentlyContinue)) { $paths += $gameDir.FullName }
        }
    }
    $manifests = Join-Path $env:ProgramData 'Epic\EpicGamesLauncher\Data\Manifests'
    if (Test-NsrDir $manifests) {
        foreach ($item in (Get-ChildItem -LiteralPath $manifests -File -Filter '*.item' -ErrorAction SilentlyContinue)) {
            try {
                $json = Get-Content -LiteralPath $item.FullName -Raw -Encoding UTF8 | ConvertFrom-Json
                if ($json.InstallLocation) { $paths += [string]$json.InstallLocation }
            } catch {}
        }
    }
    foreach ($key in @('HKLM:\SOFTWARE\WOW6432Node\Rockstar Games\Grand Theft Auto VI', 'HKLM:\SOFTWARE\Rockstar Games\Grand Theft Auto VI')) {
        try {
            $value = (Get-ItemProperty -LiteralPath $key -ErrorAction Stop).InstallFolder
            if ($value) { $paths += $value }
        } catch {}
    }
    return @($paths | Select-Object -Unique)
}

# --------------------------------------------------------------- game search

function Resolve-NsrGameExe([string]$Path, [object]$ProfileSpec) {
    if (-not $Path) { return $null }
    $p = $Path.Trim().Trim('"')
    if ($p -eq '') { return $null }
    if (Test-NsrLeaf $p) {
        # Only the game program itself counts as a file; any other program (a
        # launcher exe from a config file, say) only tells us its folder.
        if ((Split-Path -Leaf $p) -match '^(?i)(game_scarlett_master.*\.exe|larp\.exe)$' -and (Get-NsrPeInfo $p)) { return (Resolve-Path -LiteralPath $p).Path }
        $p = Split-Path -Parent $p
    }
    if (-not (Test-NsrDir $p)) { return $null }
    $dir = (Resolve-Path -LiteralPath $p).Path
    foreach ($relative in @('game\game_scarlett_master.exe', 'game_scarlett_master.exe', 'Game\game_scarlett_master.exe')) {
        $candidate = Join-Path $dir $relative
        if (Test-NsrLeaf $candidate) { return (Resolve-Path -LiteralPath $candidate).Path }
    }
    if ($ProfileSpec) {
        foreach ($sub in @('game', 'Game', 'data', 'bin')) {
            $folder = Join-Path $dir $sub
            if (-not (Test-NsrDir $folder)) { continue }
            foreach ($exe in (Get-ChildItem -LiteralPath $folder -File -Filter '*.exe' -ErrorAction SilentlyContinue)) {
                if (Test-NsrGameImage $exe.FullName $ProfileSpec) { return $exe.FullName }
            }
        }
    }
    return $null
}

function Sort-NsrGameCandidates($Found) {
    return @($Found | Sort-Object -Property @{ Expression = { -not $_.Verified } },
        @{ Expression = { ($_.Sources | ForEach-Object { $script:NsrSourceOrder[$_] } | Measure-Object -Minimum).Minimum } },
        @{ Expression = { $_.Exe } })
}

function Find-NsrGameCandidates([string]$ExplicitPath, [string]$SearchRoot, [object]$ProfileSpec, [string[]]$ExtraPaths, [switch]$Deep) {
    $found = New-Object 'System.Collections.Generic.List[object]'
    function Add-Game([string]$Candidate, [string]$Source, [string]$Note) {
        if (-not $Candidate) { return }
        $exe = Resolve-NsrGameExe $Candidate $ProfileSpec
        if (-not $exe) { return }
        foreach ($item in $found) {
            if ($item.Exe -ieq $exe) {
                if ($item.Sources -notcontains $Source) { $item.Sources.Add($Source) }
                if ($Note -and $item.Notes -notcontains $Note) { $item.Notes.Add($Note) }
                return
            }
        }
        $verified = $false
        $timestamp = 0
        if ($ProfileSpec) { $verified = [bool](Test-NsrGameImage $exe $ProfileSpec) }
        $pe = Get-NsrPeInfo $exe
        if ($pe) { $timestamp = $pe.Timestamp }
        $entry = [pscustomobject]@{
            Exe = $exe; Verified = $verified; Timestamp = $timestamp
            Sources = (New-Object 'System.Collections.Generic.List[string]')
            Notes = (New-Object 'System.Collections.Generic.List[string]')
        }
        $entry.Sources.Add($Source)
        if ($Note) { $entry.Notes.Add($Note) }
        $found.Add($entry)
    }
    Add-Game $ExplicitPath 'explicit' ''
    Add-Game $env:GTA6_GAME_PATH 'env' ''
    Add-Game $env:GTAVI_GAME_PATH 'env' ''
    foreach ($extra in @($ExtraPaths)) { Add-Game $extra 'explicit' '' }

    $limited = Test-NsrLimitedScan $SearchRoot
    if ($limited) {
        $roots = Get-NsrScanRoots $SearchRoot
        $depth = 4
        $budget = 20
        if ($Deep) { $depth = 8; $budget = 60 }
        $search = Find-NsrFilesFast -Roots $roots -Names @($script:NsrGameExeName) -MaxDepth $depth -BudgetSeconds $budget -SkipNames @('.disabled')
        foreach ($file in $search.Files) { Add-Game (Split-Path -Parent $file) 'common' '' }
        return (Sort-NsrGameCandidates $found)
    }

    foreach ($process in (Get-NsrProcessList)) {
        if ($process.ExecutablePath -and $process.Name -match '^(?i)game_scarlett_master.*\.exe$|^larp\.exe$') {
            Add-Game (Split-Path -Parent $process.ExecutablePath) 'running' $process.Name
        }
    }
    foreach ($exe in (Get-NsrRecentPrograms)) {
        $leaf = Split-Path -Leaf $exe
        if ($leaf -notmatch ('^(?i)(' + $script:NsrLauncherPattern + ')|game_scarlett|larp')) { continue }
        $dir = Split-Path -Parent $exe
        for ($i = 0; $i -lt 3 -and $dir; $i++) { Add-Game $dir 'registry' $leaf; $dir = Split-Path -Parent $dir }
    }
    foreach ($hit in (Find-NsrConfiguredPaths @($env:APPDATA, $env:LOCALAPPDATA, $env:ProgramData, (Join-Path $env:USERPROFILE '.config')) $script:NsrGameExeName)) {
        Add-Game $hit.Path 'config' $hit.Detail
    }
    foreach ($shortcut in (Find-NsrShortcuts)) {
        $text = $shortcut.Target + ' ' + $shortcut.Args + ' ' + $shortcut.Folder
        if ($text -notmatch ('(?i)(' + $script:NsrLauncherPattern + ')|game_scarlett')) { continue }
        foreach ($m in [regex]::Matches($shortcut.Args, '(?i)[A-Z]:[\\/][^"]+?game_scarlett_master\.exe')) { Add-Game (Split-Path -Parent $m.Value) 'shortcut' $shortcut.Name }
        if ($shortcut.Folder) { Add-Game $shortcut.Folder 'shortcut' $shortcut.Name }
        if ($shortcut.Target) { Add-Game (Split-Path -Parent $shortcut.Target) 'shortcut' $shortcut.Name }
    }
    foreach ($path in (Find-NsrStorePaths)) { Add-Game $path 'store' '' }
    $leaves = @('Grand Theft Auto VI', 'GTA VI', 'GTA6', 'GTA 6', 'GTAVI', 'Grand Theft Auto 6')
    $tops = @('', 'Games', 'GTA', 'Rockstar Games', 'Epic Games', 'SteamLibrary\steamapps\common', 'Program Files', 'Program Files (x86)',
        'Games\Rockstar Games', 'Program Files\Rockstar Games', 'Program Files (x86)\Rockstar Games', 'Program Files\Epic Games',
        ([string][char]0x6E38 + [char]0x620F), ([string][char]0x0418 + [char]0x0433 + [char]0x0440 + [char]0x044B), 'Jogos', 'Spiele', 'Jeux', 'Giochi', 'Gry')
    foreach ($drive in (Get-NsrFixedDrives)) {
        foreach ($top in $tops) {
            foreach ($leaf in $leaves) {
                $dir = if ($top) { Join-Path (Join-Path $drive $top) $leaf } else { Join-Path $drive $leaf }
                if (Test-NsrDir $dir) { Add-Game $dir 'common' '' }
            }
        }
    }
    if ($Deep) {
        $search = Find-NsrFilesFast -Roots (Get-NsrFixedDrives) -Names @($script:NsrGameExeName) -MaxDepth 6 -BudgetSeconds 60 -SkipNames $script:NsrSkipDirs
        foreach ($file in $search.Files) { Add-Game (Split-Path -Parent $file) 'deep' '' }
    }
    return (Sort-NsrGameCandidates $found)
}

# ------------------------------------------------- launchers and mod folders

function Get-NsrOtherAsiCount([string]$Folder) {
    if (-not (Test-NsrDir $Folder)) { return 0 }
    return @(Get-ChildItem -LiteralPath $Folder -File -Filter '*.asi' -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -notin @('GtaNativeSub.asi', 'GtaSub.asi') }).Count
}

# Loader proxies carry their identity in the PE version resource. OpenSix (the
# ASI loader used by 6Mods) and ViceHook's xinput1_4 loader both read mods\.
# VISE's plugins\ folder is no longer an installation target: a machine that
# only has vise_core.dll + plugins\ must be reported as having no supported
# loader instead of receiving files that are never loaded.
function Get-NsrLoaderIdentity([string]$Path) {
    if (-not (Test-NsrLeaf $Path)) { return '' }
    try {
        $info = (Get-Item -LiteralPath $Path).VersionInfo
        return (@($info.ProductName, $info.FileDescription, $info.CompanyName) | Where-Object { $_ }) -join ' '
    } catch {
        return ''
    }
}

function Test-NsrOpenSixLoader([string]$Path) {
    return [bool]((Get-NsrLoaderIdentity $Path) -match '(?i)opensix')
}

function Test-NsrViceHookLoader([string]$Path) {
    return [bool]((Get-NsrLoaderIdentity $Path) -match '(?i)vicehook')
}

# ViceHook 3.x ships as mods\ViceHook.dll and loads the .asi files beside it.
# The ViceHook.dll in the runner root is only VISE's compatibility library and
# is not by itself a mod loader signal.
function Test-NsrModsViceHook([string]$RunnerPath) {
    if (-not $RunnerPath) { return $false }
    return [bool](Test-NsrLeaf (Join-Path $RunnerPath 'mods\ViceHook.dll'))
}

function Get-NsrLoaderTargets([string]$RunnerPath, [string]$GameExe) {
    $targets = New-Object 'System.Collections.Generic.List[object]'
    function Add-Target([string]$Path, [string]$Kind, [string[]]$Evidence, [int]$Score, [switch]$MayBeMissing) {
        if (-not $Path) { return }
        if (-not (Test-NsrDir $Path) -and -not $MayBeMissing) { return }
        $full = if (Test-NsrDir $Path) { (Resolve-Path -LiteralPath $Path).Path.TrimEnd('\') } else { $Path.TrimEnd('\') }
        foreach ($target in $targets) { if ($target.Path -ieq $full) { return } }
        $targets.Add([pscustomobject]@{ Path = $full; Kind = $Kind; Evidence = @($Evidence); Score = $Score })
    }
    $rootMarkers = @($script:NsrLoaderNames | Where-Object { Test-NsrLeaf (Join-Path $RunnerPath $_) })
    $rootProxy = @($rootMarkers | Where-Object { $script:NsrProxyNames -contains $_ })
    $openSix = @($rootProxy | Where-Object { Test-NsrOpenSixLoader (Join-Path $RunnerPath $_) })
    $viceHookProxy = @($rootProxy | Where-Object { Test-NsrViceHookLoader (Join-Path $RunnerPath $_) })
    $modsViceHook = Test-NsrModsViceHook $RunnerPath
    $modsActive = ($openSix.Count -gt 0) -or ($viceHookProxy.Count -gt 0) -or $modsViceHook
    # vise_core.dll only identifies a legacy VISE runner for discovery; it is
    # never evidence that plugins\ is a usable installation target.
    $hostMarkers = @($rootMarkers | Where-Object { $_ -ne 'vise_core.dll' })
    $plugins = Join-Path $RunnerPath 'plugins'
    $mods = Join-Path $RunnerPath 'mods'
    if (Test-NsrDir $mods) {
        $count = Get-NsrOtherAsiCount $mods
        if ((Test-NsrDir (Join-Path $mods 'ScriptHookVI')) -or (Test-NsrLeaf (Join-Path $mods 'ScriptHookVI.dll'))) {
            Add-Target (Join-Path $mods 'GtaNativeSub') 'shvi' @('mods\ScriptHookVI', "$count asi") 130 -MayBeMissing
        } else {
            $evidence = @('mods') + $hostMarkers
            $score = 0
            if ($modsActive) {
                $evidence += 'active loader'
                if ($openSix.Count -gt 0) { $evidence += 'OpenSix' }
                if ($viceHookProxy.Count -gt 0) { $evidence += 'ViceHook loader' }
                if ($modsViceHook) { $evidence += 'ViceHook' }
                $score = 170 + $count
            } elseif ((Test-NsrLeaf (Join-Path $mods 'GtaNativeSub.log')) -or
                      (Test-NsrLeaf (Join-Path $mods 'GtaNativeSub.asi')) -or
                      (Test-NsrDir (Join-Path $mods 'GtaNativeSub'))) {
                # Keep an existing mods\ install updatable/uninstallable even
                # when the loader cannot be identified (for example a stale
                # 6Mods copy after ViceHook was removed).
                $evidence += 'existing install'
                $score = 100 + $count
            } elseif ($count -gt 0) {
                # Other ASI mods live in mods\: a mod loader is clearly using
                # this folder even when its DLL/proxy has another name.
                $evidence += 'mods files'
                $score = 100 + $count
            }
            if ($score -gt 0) { Add-Target $mods 'asi' ($evidence + @("$count asi")) $score }
        }
    }
    if ($GameExe) {
        $gameFolder = Split-Path -Parent $GameExe
        $gameProxy = @($script:NsrProxyNames | Where-Object { Test-NsrLeaf (Join-Path $gameFolder $_) })
        if ($gameProxy.Count -gt 0) { Add-Target $gameFolder 'game' $gameProxy 90 }
    }
    if ($rootProxy.Count -gt 0 -and -not (Test-NsrDir $plugins) -and -not (Test-NsrDir $mods)) {
        Add-Target $RunnerPath 'root' $rootProxy 60
    }
    if (Test-NsrDir $RunnerPath) {
        foreach ($dir in (Get-ChildItem -LiteralPath $RunnerPath -Directory -Depth 2 -Force -ErrorAction SilentlyContinue)) {
            if ($dir.Name -match '^\.' -or $dir.Name -match '^(?i)plugins|mods|source|runtime|python|GtaNativeSub$') { continue }
            $count = Get-NsrOtherAsiCount $dir.FullName
            if ($count -gt 0) { Add-Target $dir.FullName 'collection' @("$count asi") (40 + $count) }
        }
    }
    return @($targets | Sort-Object -Property Score -Descending)
}

# The folder the setup would choose on its own for this runner: the
# highest-scoring loader target. Used by update/uninstall when -RunnerPath is
# given without -LoaderDirectory, so the active loader is operated on instead
# of the historical hard-coded plugins\ folder (which is no longer a target).
function Get-NsrPreferredLoaderPath([string]$RunnerPath, [string]$GameExe) {
    if (-not $RunnerPath) { return '' }
    $targets = @(Get-NsrLoaderTargets $RunnerPath $GameExe)
    if ($targets.Count -eq 0) { return '' }
    return [string]$targets[0].Path
}

function Find-NsrRunnerCandidates([string]$SearchRoot, [object[]]$GameCandidates, [string[]]$ExtraDirs) {
    $roots = New-Object 'System.Collections.Generic.List[string]'
    function Add-Root([string]$Path) {
        if (-not $Path) { return }
        $Path = $Path.Trim().Trim('"')
        if (-not $Path -or (Test-NsrSystemDir $Path)) { return }
        if (-not (Test-NsrDir $Path)) { return }
        $resolved = (Resolve-Path -LiteralPath $Path).Path.TrimEnd('\')
        if (-not $roots.Contains($resolved)) { $roots.Add($resolved) }
    }
    foreach ($root in (Get-NsrScanRoots $SearchRoot)) { Add-Root $root }
    foreach ($name in @('VODKA_HOME', 'LARP_HOME', 'VICTORY_HOME', 'DARNER_HOME', 'GTA6_RUNNER_PATH', 'GTANATIVESUB_RUNNER')) {
        Add-Root (Get-Item -Path ("env:" + $name) -ErrorAction SilentlyContinue).Value
    }
    foreach ($extra in @($ExtraDirs)) { Add-Root $extra }
    $limited = Test-NsrLimitedScan $SearchRoot
    if (-not $limited) {
        foreach ($process in (Get-NsrProcessList)) {
            if ($process.ExecutablePath -and $process.Name -match ('^(?i)(' + $script:NsrLauncherPattern + ')')) { Add-Root (Split-Path -Parent $process.ExecutablePath) }
        }
        foreach ($exe in (Get-NsrRecentPrograms)) {
            if ((Split-Path -Leaf $exe) -match ('^(?i)(' + $script:NsrLauncherPattern + ')')) { Add-Root (Split-Path -Parent $exe) }
        }
        foreach ($shortcut in (Find-NsrShortcuts)) {
            if (($shortcut.Target + ' ' + $shortcut.Name) -match ('(?i)(' + $script:NsrLauncherPattern + ')')) {
                Add-Root $shortcut.Folder
                if ($shortcut.Target) { Add-Root (Split-Path -Parent $shortcut.Target) }
            }
        }
        foreach ($base in @($env:LOCALAPPDATA, $env:APPDATA)) {
            if (-not (Test-NsrDir $base)) { continue }
            foreach ($dir in (Get-ChildItem -LiteralPath $base -Directory -Force -ErrorAction SilentlyContinue)) {
                if ($dir.Name -match ('(?i)(' + $script:NsrLauncherPattern + ')|skuza')) { Add-Root $dir.FullName }
            }
        }
        foreach ($base in @((Join-Path $env:USERPROFILE 'Downloads'), (Join-Path $env:USERPROFILE 'Desktop'), (Join-Path $env:USERPROFILE 'Documents'))) {
            if (-not (Test-NsrDir $base)) { continue }
            foreach ($dir in (Get-ChildItem -LiteralPath $base -Directory -Depth 1 -Force -ErrorAction SilentlyContinue)) { Add-Root $dir.FullName }
        }
        foreach ($drive in (Get-NsrFixedDrives)) {
            foreach ($dir in (Get-ChildItem -LiteralPath $drive -Directory -Force -ErrorAction SilentlyContinue)) {
                if ($dir.Name -match '^\$|^(?i)windows|program files|programdata|users|recovery|system volume') { continue }
                Add-Root $dir.FullName
            }
        }
    }
    foreach ($game in @($GameCandidates)) {
        if (-not $game) { continue }
        Add-Root (Split-Path -Parent $game.Exe)
        Add-Root (Split-Path -Parent (Split-Path -Parent $game.Exe))
    }
    $candidates = @()
    $gameExe = if ($GameCandidates -and $GameCandidates.Count -gt 0) { $GameCandidates[0].Exe } else { '' }
    foreach ($root in $roots) {
        $dirs = @($root)
        foreach ($sub in @('bin', 'engine', 'runtime', 'runner', 'app')) {
            $child = Join-Path $root $sub
            if (Test-NsrDir $child) { $dirs += $child }
        }
        foreach ($dir in $dirs) {
            if (Test-NsrSystemDir $dir) { continue }
            $markers = @($script:NsrLoaderNames | Where-Object { Test-NsrLeaf (Join-Path $dir $_) })
            if ($markers.Count -eq 0) { continue }
            $exeCount = @(Get-ChildItem -LiteralPath $dir -File -Filter '*.exe' -ErrorAction SilentlyContinue).Count
            $targets = @(Get-NsrLoaderTargets $dir $gameExe)
            if ($targets.Count -eq 0 -and $exeCount -eq 0) { continue }
            $score = $markers.Count * 10 + $exeCount + (@($targets | Measure-Object -Property Score -Maximum).Maximum) / 1000
            if (@($targets | Where-Object { Test-NsrLeaf (Join-Path $_.Path 'GtaNativeSub.asi') }).Count -gt 0) { $score += 5 }
            $candidates += [pscustomobject]@{ Path = $dir; Markers = $markers; Executables = $exeCount; Targets = $targets; Score = $score }
        }
    }
    return @($candidates | Sort-Object -Property Score -Descending)
}

function Find-NsrRunnerForLoader([string]$LoaderPath) {
    # A mods\ (or plugins\) folder can itself contain a loader marker such as
    # ViceHook.dll. It is still a loader folder, not the runner root: prefer
    # the parent when the parent carries loader markers so target/record paths
    # stay relative to the runner (mods\ + parent runner = mods target).
    $leaf = Split-Path -Leaf $LoaderPath
    $parent = Split-Path -Parent $LoaderPath
    if ($leaf -match '^(?i)mods|plugins$' -and $parent -and (Test-NsrDir $parent) -and
        @($script:NsrLoaderNames | Where-Object { Test-NsrLeaf (Join-Path $parent $_) }).Count -gt 0) {
        return $parent
    }
    $dir = $LoaderPath
    for ($i = 0; $i -lt 4 -and $dir; $i++) {
        if (@($script:NsrLoaderNames | Where-Object { Test-NsrLeaf (Join-Path $dir $_) }).Count -gt 0) { return $dir }
        $parent = Split-Path -Parent $dir
        if ($parent -eq $dir) { break }
        $dir = $parent
    }
    return (Split-Path -Parent $LoaderPath)
}

# ------------------------------------------------------------ install records

function Read-NsrManifest([string]$Path) {
    if (-not (Test-NsrLeaf $Path)) { return $null }
    try { $raw = Get-Content -LiteralPath $Path -Raw -Encoding UTF8 | ConvertFrom-Json } catch { return $null }
    $files = New-Object 'System.Collections.Generic.List[string]'
    foreach ($entry in @($raw.files)) {
        if ($entry -is [string]) { $files.Add($entry) }
        elseif ($entry -and $entry.PSObject.Properties['path']) { $files.Add([string]$entry.path) }
    }
    $schema = 1
    if ($raw.PSObject.Properties['schema']) { $schema = [int]$raw.schema }
    return [pscustomobject]@{
        Schema = $schema; Version = [string]$raw.version; InstalledAt = [string]$raw.installed_at
        LoaderPath = [string]$raw.loader_path; RunnerPath = [string]$raw.runner_path
        GamePath = [string]$raw.game_path; GameExe = [string]$raw.game_exe; Language = [string]$raw.language
        Files = $files
    }
}

function Get-NsrInstalledVersion([string]$LoaderPath) {
    $notice = Join-Path $LoaderPath 'GtaNativeSub\NOTICE.txt'
    if (Test-NsrLeaf $notice) {
        try {
            $first = Get-Content -LiteralPath $notice -TotalCount 1
            if ($first -match '([0-9]+\.[0-9]+\.[0-9]+)') { return $Matches[1] }
        } catch {}
    }
    return ''
}

function Get-NsrInstallSite([string]$LoaderPath) {
    if (-not (Test-NsrDir $LoaderPath)) { return $null }
    $loader = (Resolve-Path -LiteralPath $LoaderPath).Path.TrimEnd('\')
    $asi = Join-Path $loader 'GtaNativeSub.asi'
    $manifestPath = Join-Path $loader 'GtaNativeSub\install.json'
    if (-not (Test-NsrLeaf $asi) -and -not (Test-NsrLeaf $manifestPath)) { return $null }
    $manifest = Read-NsrManifest $manifestPath
    $version = Get-NsrInstalledVersion $loader
    if (-not $version -and $manifest) { $version = $manifest.Version }
    $gameExe = ''
    if ($manifest) {
        if ($manifest.GameExe -and (Test-NsrLeaf $manifest.GameExe)) { $gameExe = $manifest.GameExe }
        elseif ($manifest.GamePath) { $gameExe = Resolve-NsrGameExe $manifest.GamePath $null }
    }
    return [pscustomobject]@{
        LoaderPath = $loader; Version = $version; HasAsi = (Test-NsrLeaf $asi)
        InstalledAt = $manifest.InstalledAt; Manifest = $manifest
        RunnerPath = (Find-NsrRunnerForLoader $loader); GameExe = $gameExe
    }
}

function Get-NsrRegistryBase {
    if ($env:NSR_DISCOVERY_ROOTS) { return 'HKCU:\Software\GtaNativeSubTest\Installs' }
    return 'HKCU:\Software\GtaNativeSub\Installs'
}

function Get-NsrInstallId([string]$LoaderPath) {
    $sha = [System.Security.Cryptography.SHA1]::Create()
    try { $hash = $sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($LoaderPath.ToLowerInvariant())) } finally { $sha.Dispose() }
    return (([BitConverter]::ToString($hash)) -replace '-', '').Substring(0, 16)
}

function Set-NsrInstallRecord($Info) {
    try {
        $key = Join-Path (Get-NsrRegistryBase) (Get-NsrInstallId $Info.LoaderPath)
        New-Item -Path $key -Force | Out-Null
        foreach ($name in @('Version', 'InstalledAt', 'LoaderPath', 'RunnerPath', 'GameExe', 'GamePath', 'Language', 'Kind')) {
            if ($Info.$name) { Set-ItemProperty -LiteralPath $key -Name $name -Value ([string]$Info.$name) }
        }
        return $true
    } catch {
        return $false
    }
}

function Remove-NsrInstallRecord([string]$LoaderPath) {
    try {
        $base = Get-NsrRegistryBase
        $key = Join-Path $base (Get-NsrInstallId $LoaderPath)
        if (Test-Path -LiteralPath $key) { Remove-Item -LiteralPath $key -Recurse -Force }
        # Leave no empty keys behind once the last install record is gone.
        if (Test-Path -LiteralPath $base) {
            $baseKey = Get-Item -LiteralPath $base
            if (@($baseKey.GetSubKeyNames()).Count -eq 0 -and @($baseKey.GetValueNames()).Count -eq 0) {
                $parent = Split-Path -Parent $base
                Remove-Item -LiteralPath $base -Force
                if (Test-Path -LiteralPath $parent) {
                    $parentKey = Get-Item -LiteralPath $parent
                    if (@($parentKey.GetSubKeyNames()).Count -eq 0 -and @($parentKey.GetValueNames()).Count -eq 0) { Remove-Item -LiteralPath $parent -Force }
                }
            }
        }
    } catch {}
}

function Get-NsrInstallRecords {
    try {
        $base = Get-NsrRegistryBase
        if (-not (Test-Path -LiteralPath $base)) { return @() }
        $list = @()
        foreach ($key in (Get-ChildItem -LiteralPath $base -ErrorAction SilentlyContinue)) {
            $p = Get-ItemProperty -LiteralPath $key.PSPath -ErrorAction SilentlyContinue
            if ($p -and $p.LoaderPath) {
                $list += [pscustomobject]@{ LoaderPath = [string]$p.LoaderPath; Version = [string]$p.Version; GameExe = [string]$p.GameExe; RunnerPath = [string]$p.RunnerPath }
            }
        }
        return $list
    } catch {
        return @()
    }
}

function Find-NsrInstallSites([object[]]$RunnerCandidates, [string]$SearchRoot, [string[]]$ExcludeDirs, [switch]$Deep, [int]$BudgetSeconds = 20) {
    $sites = New-Object 'System.Collections.Generic.List[object]'
    $seen = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)
    function Add-Site([string]$LoaderPath) {
        if (-not (Test-NsrDir $LoaderPath)) { return }
        $loader = (Resolve-Path -LiteralPath $LoaderPath).Path.TrimEnd('\')
        if (-not $seen.Add($loader)) { return }
        if (Test-NsrUnderAny $loader $ExcludeDirs) { return }
        $site = Get-NsrInstallSite $loader
        if ($site) { $sites.Add($site) }
    }
    foreach ($candidate in @($RunnerCandidates)) {
        foreach ($target in @($candidate.Targets)) { Add-Site $target.Path }
    }
    foreach ($record in (Get-NsrInstallRecords)) { Add-Site $record.LoaderPath }
    $roots = Get-NsrScanRoots $SearchRoot
    if ($roots.Count -eq 0) { $roots = Get-NsrFixedDrives }
    $depth = 8
    $budget = $BudgetSeconds
    if ($Deep) { $budget = [Math]::Max($BudgetSeconds, 60) }
    $search = Find-NsrFilesFast -Roots $roots -Names @('GtaNativeSub.asi') -MaxDepth $depth -BudgetSeconds $budget -SkipNames $script:NsrSkipDirs
    foreach ($file in $search.Files) { Add-Site (Split-Path -Parent $file) }
    return [pscustomobject]@{ Sites = $sites.ToArray(); Truncated = $search.Truncated; Seconds = $search.Seconds }
}

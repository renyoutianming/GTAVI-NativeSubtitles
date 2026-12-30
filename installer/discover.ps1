# Shared launcher / game-image discovery for GtaNativeSub installers.
# Dot-source from install.ps1, reinstall.ps1 or uninstall.ps1.

function Get-NsrPeInfo([string]$Path) {
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { return $null }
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
        $null = $reader.ReadUInt16()   # Characteristics
        $magic = $reader.ReadUInt16()
        if ($magic -ne 0x020B -or $machine -ne 0x8664) { return $null }
        $stream.Position = $pe + 24 + 56
        $imageSize = $reader.ReadUInt32()
        $stream.Position = $pe + 24 + $optionalSize
        $sectionTable = @()
        for ($i = 0; $i -lt $sections; $i++) {
            $nameBytes = $reader.ReadBytes(8)
            $virtualSize = $reader.ReadUInt32()
            $virtualAddress = $reader.ReadUInt32()
            $rawSize = $reader.ReadUInt32()
            $rawPointer = $reader.ReadUInt32()
            $stream.Position += 16
            $sectionTable += [pscustomobject]@{
                Name = [Text.Encoding]::ASCII.GetString($nameBytes).TrimEnd([char]0)
                VirtualSize = $virtualSize
                VirtualAddress = $virtualAddress
                RawSize = $rawSize
                RawPointer = $rawPointer
            }
        }
        return [pscustomobject]@{
            Path = $Path
            Timestamp = $timestamp
            ImageSize = $imageSize
            Sections = $sectionTable
        }
    } catch {
        return $null
    } finally {
        if ($reader) { $reader.Dispose() }
        if ($stream) { $stream.Dispose() }
    }
}

function Get-NsrProfileSpec([string]$ProfilePath) {
    if (-not (Test-Path -LiteralPath $ProfilePath -PathType Leaf)) { return $null }
    $text = Get-Content -LiteralPath $ProfilePath -Raw
    $timestamp = 0
    if ($text -match '(?m)^coff_timestamp=0x([0-9A-Fa-f]+)\s*$') {
        $timestamp = [Convert]::ToUInt32($Matches[1], 16)
    }
    $rva = 0
    if ($text -match '(?m)^rva=0x([0-9A-Fa-f]+)\s*$') {
        $rva = [Convert]::ToUInt32($Matches[1], 16)
    }
    $expected = [byte[]]@()
    if ($text -match '(?m)^expected=([0-9A-Fa-f ]+)\s*$') {
        $expected = @($Matches[1] -split '\s+' | Where-Object { $_ } | ForEach-Object {
            [Convert]::ToByte($_, 16)
        })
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
        for ($i = 0; $i -lt $Expected.Count; $i++) {
            if ($actual[$i] -ne $Expected[$i]) { return $false }
        }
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

function Find-NsrGameExe([string]$GamePath, [string]$RunnerPath, [object]$ProfileSpec) {
    $candidates = [System.Collections.Generic.List[string]]::new()
    function Add-Candidate([string]$Path) {
        if ($Path -and (Test-Path -LiteralPath $Path -PathType Leaf) -and -not $candidates.Contains($Path)) {
            $candidates.Add((Resolve-Path -LiteralPath $Path).Path)
        }
    }
    if ($GamePath) {
        if ((Test-Path -LiteralPath $GamePath -PathType Leaf)) { Add-Candidate $GamePath }
        elseif (Test-Path -LiteralPath $GamePath -PathType Container) {
            Add-Candidate (Join-Path $GamePath 'game/game_scarlett_master.exe')
            Add-Candidate (Join-Path $GamePath 'game_scarlett_master.exe')
        }
    }
    $envGame = $env:GTA6_GAME_PATH
    if ($envGame) {
        Add-Candidate (Join-Path $envGame 'game/game_scarlett_master.exe')
        Add-Candidate (Join-Path $envGame 'game_scarlett_master.exe')
    }
    # A previous install records the game directory in install.json.
    foreach ($loader in @('plugins', 'mods')) {
        $manifestPath = Join-Path $RunnerPath "$loader/GtaNativeSub/install.json"
        if (Test-Path -LiteralPath $manifestPath -PathType Leaf) {
            try {
                $manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
                if ($manifest.game_path) {
                    Add-Candidate (Join-Path $manifest.game_path 'game/game_scarlett_master.exe')
                    Add-Candidate (Join-Path $manifest.game_path 'game_scarlett_master.exe')
                }
            } catch {}
        }
    }
    # Many launchers keep the game data in a separate folder on another drive.
    $drives = @(Get-PSDrive -PSProvider FileSystem -ErrorAction SilentlyContinue |
        Where-Object { $_.Root -match '^[A-Z]:\\$' } | ForEach-Object { $_.Root })
    $commonFolders = @('Games/Grand Theft Auto VI', 'Grand Theft Auto VI', 'GTA VI', 'GTA6',
                       'Games/GTA VI', 'Games/GTA6')
    foreach ($drive in $drives) {
        foreach ($folder in $commonFolders) {
            Add-Candidate (Join-Path $drive "$folder/game/game_scarlett_master.exe")
        }
    }
    foreach ($base in @($RunnerPath, (Split-Path -Parent $RunnerPath), (Split-Path -Parent (Split-Path -Parent $RunnerPath)))) {
        if (-not $base -or -not (Test-Path -LiteralPath $base -PathType Container)) { continue }
        foreach ($relative in @('game/game_scarlett_master.exe', 'game_scarlett_master.exe',
                                'game/game.exe', 'game/larp.exe', 'game/vodka.exe')) {
            Add-Candidate (Join-Path $base $relative)
        }
    }
    foreach ($base in @($RunnerPath, (Split-Path -Parent $RunnerPath))) {
        if (-not $base -or -not (Test-Path -LiteralPath $base -PathType Container)) { continue }
        foreach ($exe in (Get-ChildItem -LiteralPath $base -Recurse -File -Filter 'game_scarlett_master.exe' -Depth 3 -ErrorAction SilentlyContinue)) {
            Add-Candidate $exe.FullName
        }
    }
    foreach ($candidate in $candidates) {
        if (Test-NsrGameImage $candidate $ProfileSpec) { return $candidate }
    }
    return $null
}

function Get-NsrLoaderChoice([string]$RunnerPath, [string]$PreferredDirectory) {
    $viseCore = (Test-Path -LiteralPath (Join-Path $RunnerPath 'vise_core.dll') -PathType Leaf) -or
                (Test-Path -LiteralPath (Join-Path $RunnerPath 'xinput1_4.dll') -PathType Leaf)
    $hookNames = @('ViceHook.dll', 'AudacityHook.dll', 'ScriptHookVI.dll', 'shvi_core.dll', 'a6modloader.dll')
    $hookPresent = @($hookNames | Where-Object {
        (Test-Path -LiteralPath (Join-Path $RunnerPath $_) -PathType Leaf) -or
        (Test-Path -LiteralPath (Join-Path $RunnerPath "mods/$_") -PathType Leaf)
    })
    $preferred = $PreferredDirectory
    if ($preferred -and -not [IO.Path]::IsPathRooted($preferred)) {
        $preferred = Join-Path $RunnerPath $preferred
    }
    if ($preferred -and (Test-Path -LiteralPath $preferred -PathType Container)) {
        $kind = if ((Split-Path -Leaf $preferred) -ieq 'plugins' -or $viseCore) {
            'VISE plugins'
        } elseif ($hookPresent -contains 'ScriptHookVI.dll' -or $hookPresent -contains 'shvi_core.dll') {
            'ScriptHook VI mods'
        } else {
            'ViceHook mods'
        }
        return [pscustomobject]@{ LoaderPath = $preferred; LoaderKind = $kind }
    }
    if ($viseCore -and (Test-Path -LiteralPath (Join-Path $RunnerPath 'plugins') -PathType Container)) {
        return [pscustomobject]@{ LoaderPath = (Join-Path $RunnerPath 'plugins'); LoaderKind = 'VISE plugins' }
    }
    if (Test-Path -LiteralPath (Join-Path $RunnerPath 'mods/ScriptHookVI') -PathType Container) {
        $folder = Join-Path $RunnerPath 'mods/GtaNativeSub'
        return [pscustomobject]@{ LoaderPath = $folder; LoaderKind = 'ScriptHook VI mods' }
    }
    if (Test-Path -LiteralPath (Join-Path $RunnerPath 'mods') -PathType Container -and $hookPresent.Count -gt 0) {
        return [pscustomobject]@{ LoaderPath = (Join-Path $RunnerPath 'mods'); LoaderKind = 'ViceHook mods' }
    }
    return $null
}

function Test-NsrGameRunning([string]$RunnerPath, [string]$GameExe) {
    $root = if ($RunnerPath) { $RunnerPath.TrimEnd('\') + '\' } else { '' }
    $exe = if ($GameExe) { $GameExe } else { '' }
    $procs = @(Get-CimInstance Win32_Process -ErrorAction SilentlyContinue |
        Where-Object {
            $path = $_.ExecutablePath
            $name = $_.Name
            if ($name -ieq 'game_scarlett_master.exe') { return $true }
            if ($name -match 'launcher') { return $false }
            if ($exe -and $path -and $path -ieq $exe) { return $true }
            if ($root -and $path -and $path.StartsWith($root, [StringComparison]::OrdinalIgnoreCase)) { return $true }
            return $false
        })
    return @($procs).Count -gt 0
}

function Find-NsrRunnerCandidates([string]$SearchRoot) {
    $roots = [System.Collections.Generic.List[string]]::new()
    function Add-Root([string]$Path) {
        if ($Path -and (Test-Path -LiteralPath $Path -PathType Container) -and -not $roots.Contains($Path)) {
            $roots.Add((Resolve-Path -LiteralPath $Path).Path)
        }
    }
    Add-Root $SearchRoot
    foreach ($name in @('VODKA_HOME', 'LARP_HOME', 'VICTORY_HOME', 'DARNER_HOME',
                        'GTA6_RUNNER_PATH', 'GTANATIVESUB_RUNNER')) {
        Add-Root (Get-Item -Path "env:$name" -ErrorAction SilentlyContinue).Value
    }
    $local = $env:LOCALAPPDATA
    if ($local) {
        $patterns = @(
            "$local/AmericasLauncher/sources/*",
            "$local/VODKA", "$local/vodka", "$local/larp", "$local/LarpCity",
            "$local/victory", "$local/darner", "$local/ScarlettLauncher",
            "$local/ViceLauncher", "$local/VILauncher", "$local/Ignition"
        )
        foreach ($pattern in $patterns) {
            foreach ($item in (Get-Item -Path $pattern -ErrorAction SilentlyContinue)) {
                if ($item.PSIsContainer) { Add-Root $item.FullName }
                elseif ($item.Extension -eq '.exe') { Add-Root $item.DirectoryName }
            }
        }
    }
    $candidates = @()
    foreach ($root in $roots) {
        $dirs = @($root)
        foreach ($sub in @('bin', 'engine', 'runtime', 'runner')) {
            $child = Join-Path $root $sub
            if (Test-Path -LiteralPath $child -PathType Container) { $dirs += $child }
        }
        foreach ($dir in $dirs) {
            $executables = @(Get-ChildItem -LiteralPath $dir -File -Filter '*.exe' -ErrorAction SilentlyContinue)
            $loaders = @(Get-ChildItem -LiteralPath $dir -File -ErrorAction SilentlyContinue |
                Where-Object { $_.Name -in @('xinput1_4.dll', 'dinput8.dll', 'winmm.dll', 'dxgi.dll',
                                             'vise_core.dll', 'ViceHook.dll', 'AudacityHook.dll',
                                             'ScriptHookVI.dll', 'shvi_core.dll', 'a6modloader.dll') })
            if ($loaders.Count -gt 0 -and ($executables.Count -gt 0 -or
                                          (Test-Path -LiteralPath (Join-Path $dir 'mods')) -or
                                          (Test-Path -LiteralPath (Join-Path $dir 'plugins')))) {
                $choice = Get-NsrLoaderChoice $dir ''
                if ($choice) {
                    $candidates += [pscustomobject]@{
                        RunnerPath = $dir
                        LoaderPath = $choice.LoaderPath
                        LoaderKind = $choice.LoaderKind
                        Score = ($loaders.Count * 10) + $executables.Count
                    }
                }
            }
        }
    }
    return @($candidates | Sort-Object -Property Score -Descending)
}

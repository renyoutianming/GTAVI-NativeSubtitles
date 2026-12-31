$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$fixture = Join-Path (Join-Path $repo '.temp') ('installer-fixture-' + [guid]::NewGuid().ToString('N'))
$package = "$fixture/package"
$game = "$fixture/game"
$runner = "$fixture/runner"
$modsRunner = "$fixture/mods-runner"
$interactiveRunner = "$fixture/interactive-runner"
$badGame = "$fixture/bad-game"
$version = '0.5.3'
$first = Get-Content "$repo/NOTICE.txt" -TotalCount 1
if ($first -match '([0-9]+\.[0-9]+\.[0-9]+)') { $version = $Matches[1] }

# Discovery only looks inside the fixture; registry records go to a test key.
$env:NSR_DISCOVERY_ROOTS = $fixture
$env:NSR_NO_INPUT = '1'
Remove-Item -LiteralPath 'HKCU:\Software\GtaNativeSubTest' -Recurse -Force -ErrorAction SilentlyContinue
# The setup switches the console to UTF-8; decode child output the same way.
[Console]::OutputEncoding = New-Object System.Text.UTF8Encoding($false)

function Invoke-Setup([string]$Script, [hashtable]$Parameters) {
    if (-not $Parameters.ContainsKey('Language')) { $Parameters['Language'] = 'en' }
    $text = (& $Script @Parameters *>&1 | Out-String)
    return [pscustomobject]@{ Output = $text; Code = $LASTEXITCODE }
}
function Assert([bool]$Condition, [string]$Message) {
    if (-not $Condition) { throw "ASSERT: $Message" }
}

try {
    New-Item -ItemType Directory -Force -Path "$package/installer", "$package/installer/manager-i18n", "$package/GtaNativeSub/data",
        "$package/GtaNativeSub/profiles", "$package/GtaNativeSub/runtime", "$package/GtaNativeSub/tools",
        "$package/GtaNativeSub/gamesub", "$package/GtaNativeSub/worker_assets",
        "$runner/plugins/.disabled", "$runner/mods", "$modsRunner/mods", "$interactiveRunner/mods", "$game/game" | Out-Null
    Copy-Item "$repo/installer/*.ps1" "$package/installer/"
    Copy-Item "$repo/installer/*.bat" "$package/installer/"
    Copy-Item "$repo/installer/i18n" "$package/installer/i18n" -Recurse
    Copy-Item "$repo/installer/languages.json" "$package/installer/languages.json"
    Copy-Item "$repo/installer/manager-i18n/*.json" "$package/installer/manager-i18n/"
    Copy-Item "$repo/dist/GtaNativeSub.asi" "$package/GtaNativeSub.asi"
    Copy-Item "$repo/dist/GtaNativeSub.asi" "$game/game/game_scarlett_master.exe"
    Set-Content -LiteralPath "$package/GtaSub.asi" -Value 'new-probe' -Encoding UTF8
    foreach ($file in @("$package/GtaNativeSub/runtime/python.exe", "$package/GtaNativeSub/tools/native_subtitles_worker.py",
                        "$package/GtaNativeSub/tools/update_checker.py", "$package/GtaNativeSub/gamesub/probe_speech.py")) {
        Set-Content -LiteralPath $file -Value ('new-' + (Split-Path -Leaf $file)) -Encoding UTF8
    }
    foreach ($file in @('install_language.py', 'build_translation_map.py', 'build_full_pack.py')) {
        Copy-Item "$repo/tools/$file" "$package/GtaNativeSub/tools/$file"
    }
    foreach ($name in @('gtasub_subs.pack.sqlite', 'catalog.vsc', 'probe_map.sqlite', 'radio_stations.json', 'worker_bundle.txt')) {
        Set-Content -LiteralPath "$package/GtaNativeSub/worker_assets/$name" -Value "new-$name" -Encoding UTF8
    }
    foreach ($name in @('NOTICE.txt', 'LICENSE', 'LICENSE-TRANSLATIONS.md')) { Copy-Item "$repo/$name" "$package/GtaNativeSub/$name" }
    Copy-Item "$repo/config.ini" "$package/GtaNativeSub/config.ini"
    Set-Content -LiteralPath "$package/GtaNativeSub/data/zh-Hans.nsr" -Value 'new-map' -Encoding UTF8
    Set-Content -LiteralPath "$runner/xinput1_4.dll" -Value 'fixture-loader' -Encoding Ascii
    Set-Content -LiteralPath "$runner/vise_core.dll" -Value 'fixture-vise' -Encoding Ascii
    Set-Content -LiteralPath "$modsRunner/ViceHook.dll" -Value 'fixture-vicehook' -Encoding Ascii
    Set-Content -LiteralPath "$modsRunner/mods/ViceHook.dll" -Value 'fixture-vicehook-3' -Encoding Ascii
    Set-Content -LiteralPath "$interactiveRunner/ViceHook.dll" -Value 'fixture-vicehook' -Encoding Ascii
    Set-Content -LiteralPath "$interactiveRunner/mods/ViceHook.dll" -Value 'fixture-vicehook-3' -Encoding Ascii

    # The fixture game program is the plugin itself; the exact profile is rewritten so that
    # its timestamp and the first 16 bytes of the first section identify the "game build".
    $stream = [IO.File]::OpenRead("$game/game/game_scarlett_master.exe")
    $reader = [IO.BinaryReader]::new($stream)
    $stream.Position = 0x3C; $pe = $reader.ReadUInt32()
    $stream.Position = $pe + 8; $timestamp = $reader.ReadUInt32()
    $stream.Position = $pe + 20; $optSize = $reader.ReadUInt16()
    $stream.Position = $pe + 24 + $optSize + 8
    $null = $reader.ReadUInt32()
    $sectionVa = $reader.ReadUInt32()
    $rawSize = $reader.ReadUInt32()
    $rawPtr = $reader.ReadUInt32()
    $stream.Position = $rawPtr
    $sigBytes = ($reader.ReadBytes(16) | ForEach-Object { $_.ToString('x2') }) -join ' '
    $reader.Dispose(); $stream.Dispose()
    $profile = Get-Content "$repo/profiles/game_scarlett_master_6AF783D4.ini" -Raw
    $profile = $profile -replace '(?m)^coff_timestamp=0x[0-9A-Fa-f]+', ('coff_timestamp=0x{0:X8}' -f $timestamp)
    $profile = $profile -replace '(?m)^rva=0x[0-9A-Fa-f]+', ('rva=0x{0:X8}' -f $sectionVa)
    $profile = $profile -replace '(?m)^expected=[0-9A-Fa-f ]+', ("expected=$sigBytes")
    Set-Content -LiteralPath "$package/GtaNativeSub/profiles/game_scarlett_master_6AF783D4.ini" -Value $profile -Encoding UTF8
    Copy-Item "$repo/profiles/scarlett_signature.ini" "$package/GtaNativeSub/profiles/"

    # --- Translations and script hygiene -------------------------------------------
    $languages = @(Get-ChildItem "$repo/installer/i18n" -File -Filter '*.json')
    Assert ($languages.Count -eq 12) "expected 12 installer languages, found $($languages.Count)"
    $reference = Get-Content "$repo/installer/i18n/en.json" -Raw | ConvertFrom-Json
    $referenceKeys = @($reference.PSObject.Properties.Name | Sort-Object)
    foreach ($file in $languages) {
        $json = Get-Content $file.FullName -Raw -Encoding UTF8 | ConvertFrom-Json
        $keys = @($json.PSObject.Properties.Name | Sort-Object)
        Assert (($keys -join ',') -eq ($referenceKeys -join ',')) "$($file.Name) has different keys than en.json"
        foreach ($key in $referenceKeys) {
            $a = @([regex]::Matches([string]$reference.$key, '\{\d[^}]*\}') | ForEach-Object { $_.Value } | Sort-Object) -join ','
            $b = @([regex]::Matches([string]$json.$key, '\{\d[^}]*\}') | ForEach-Object { $_.Value } | Sort-Object) -join ','
            Assert ($a -eq $b) "$($file.Name): placeholder mismatch in $key"
            Assert (-not [string]::IsNullOrWhiteSpace([string]$json.$key)) "$($file.Name): empty text for $key"
        }
    }
    foreach ($file in (Get-ChildItem "$repo/installer" -File | Where-Object { $_.Extension -in '.ps1', '.bat' })) {
        $bytes = [IO.File]::ReadAllBytes($file.FullName)
        Assert (@($bytes | Where-Object { $_ -gt 127 }).Count -eq 0) "$($file.Name) must stay ASCII-only"
        if ($file.Extension -eq '.bat') {
            $text = [Text.Encoding]::ASCII.GetString($bytes)
            Assert ($text.Contains("`r`n") -and -not ($text.Replace("`r`n", '').Contains("`n"))) "$($file.Name) must use CRLF"
        }
    }

    # --- 1. Update a 0.4.x style install (schema 1 record, legacy files) -----------
    # A plugins\ copy is legacy only; -LoaderDirectory plugins is the explicit
    # maintenance override for it, never an auto-detected target.
    $loader = "$runner/plugins"
    New-Item -ItemType Directory -Force -Path "$loader/GtaNativeSub", "$runner/GtaSub" | Out-Null
    Set-Content -LiteralPath "$loader/GtaNativeSub.asi" -Value 'old-asi' -Encoding UTF8
    Set-Content -LiteralPath "$loader/GtaSub.asi" -Value 'legacy-asi' -Encoding UTF8
    $oldConfig = "; old settings`r`n[settings]`r`nenabled=0`r`nlocale=zh-Hant`r`n"
    [IO.File]::WriteAllText("$loader/GtaNativeSub/config.ini", $oldConfig)
    Set-Content -LiteralPath "$loader/GtaNativeSub/NOTICE.txt" -Value 'GtaNativeSub 0.4.8' -Encoding UTF8
    Set-Content -LiteralPath "$runner/GtaSub/legacy.txt" -Value 'legacy-subtitle' -Encoding UTF8
    foreach ($name in @('AudioProbe.log', 'AudioProbe.lookups', 'AudioProbe.speech', 'AudioProbe.state')) {
        Set-Content -LiteralPath "$loader/$name" -Value 'legacy-probe' -Encoding UTF8
    }
    $legacyRecord = [pscustomobject]@{
        name = 'GtaNativeSub'; version = '0.4.8'; installed_at = '2026-12-29T23:32:06+08:00'
        game_path = $game; runner_path = $runner; loader = 'ViceHook mods (mods)'; loader_path = $loader
        files = @('GtaNativeSub.asi', 'GtaSub.asi', 'GtaNativeSub\config.ini', 'GtaNativeSub\NOTICE.txt')
    }
    [IO.File]::WriteAllText("$loader/GtaNativeSub/install.json", ($legacyRecord | ConvertTo-Json -Depth 3))

    $preview = Invoke-Setup "$package/installer/reinstall.ps1" @{ RunnerPath = $runner; GamePath = $game; LoaderDirectory = 'plugins' }
    Assert ($preview.Code -eq 0) "reinstall preview failed: $($preview.Output)"
    Assert ($preview.Output.Contains('REINSTALL_OK') -eq $false) 'preview must not report success'
    Assert ((Get-Content "$loader/GtaNativeSub.asi" -Raw).Trim() -eq 'old-asi') 'preview changed the install'

    $update = Invoke-Setup "$package/installer/reinstall.ps1" @{ RunnerPath = $runner; GamePath = $game; LoaderDirectory = 'plugins'; Execute = $true }
    Assert ($update.Code -eq 0 -and $update.Output.Contains('REINSTALL_OK|')) "update failed: $($update.Output)"
    Assert ((Get-FileHash "$loader/GtaNativeSub.asi").Hash -eq (Get-FileHash "$package/GtaNativeSub.asi").Hash) 'update did not install the new ASI'
    Assert ((Get-Content "$loader/GtaSub.asi" -Raw).Trim() -eq 'new-probe') 'update did not install the audio probe'
    $config = Get-Content "$loader/GtaNativeSub/config.ini" -Raw
    Assert ($config.Contains("enabled=0`r`n") -and $config.Contains("locale=zh-Hant")) 'update lost the player settings'
    $defaults = Get-Content "$package/GtaNativeSub/config.ini" -Raw
    Assert ($config.Contains('fuzzy=1') -and $config.Contains('bridge=1') -and $config.Contains('caption_render=overlay')) 'update did not add new default options'
    foreach ($name in @('runtime\python.exe', 'tools\update_checker.py', 'installer\setup.ps1', 'installer\i18n\en.json',
                        'uninstall.bat', 'uninstall.ps1', 'worker_assets\gtasub_subs.pack.sqlite',
                        'worker_assets\worker_bundle.txt', 'tools\install_language.py', 'tools\build_translation_map.py',
                        'tools\build_full_pack.py', 'installer\manager.ps1', 'installer\manager-i18n\en.json',
                        'installer\languages.json', 'manager.bat')) {
        Assert (Test-Path -LiteralPath "$loader/GtaNativeSub/$name") "update did not install GtaNativeSub/$name"
    }
    foreach ($legacy in @("$runner/GtaSub", "$loader/AudioProbe.log", "$loader/AudioProbe.state")) {
        Assert (-not (Test-Path -LiteralPath $legacy)) "legacy file was not removed: $legacy"
    }
    $backup = Get-ChildItem "$loader/.disabled" -Directory -Filter 'GtaNativeSub-0.4.8-to-*-backup-*' | Select-Object -First 1
    Assert ($null -ne $backup) 'update backup missing'
    Assert ((Get-Content (Join-Path $backup.FullName 'plugins\GtaNativeSub\config.ini') -Raw) -eq $oldConfig) 'backup did not keep the old config'
    Assert ((Get-Content (Join-Path $backup.FullName 'GtaSub\legacy.txt') -Raw).Trim() -eq 'legacy-subtitle') 'backup did not keep legacy GtaSub'
    Assert (Test-Path (Join-Path $backup.FullName 'nsr-backup.json')) 'backup record missing'
    $record = Get-Content "$loader/GtaNativeSub/install.json" -Raw -Encoding UTF8 | ConvertFrom-Json
    Assert ($record.schema -eq 2 -and $record.version -eq $version -and @($record.files).Count -gt 20) "install record is wrong: schema=$($record.schema) version=$($record.version)"
    Assert ($record.files[0].sha256 -match '^[0-9a-f]{64}$') 'install record must store SHA256 per file'
    $testKey = Get-ChildItem 'HKCU:\Software\GtaNativeSubTest\Installs' -ErrorAction SilentlyContinue | Select-Object -First 1
    Assert ($testKey -and (Get-ItemProperty $testKey.PSPath).Version -eq $version) 'registry install record missing'
    Assert ($update.Output.Contains('Updated from 0.4.8')) "update message missing: $($update.Output)"

    # --- 2. Repair keeps settings; preview through install.ps1 changes nothing ------
    # Legacy plugins\ copy, addressed explicitly for maintenance.
    $repair = Invoke-Setup "$package/installer/setup.ps1" @{ Action = 'Repair'; Yes = $true; Language = 'en'; RunnerPath = $runner; LoaderDirectory = 'plugins'; NoPause = $true }
    Assert ($repair.Code -eq 0 -and $repair.Output.Contains('REINSTALL_OK|')) "repair failed: $($repair.Output)"
    Assert ((Get-Content "$loader/GtaNativeSub/config.ini" -Raw).Contains('enabled=0')) 'repair lost the player settings'
    $dry = Invoke-Setup "$package/installer/install.ps1" @{ RunnerPath = $runner; GamePath = $game; LoaderDirectory = 'plugins'; DryRun = $true }
    Assert ($dry.Code -eq 0 -and $dry.Output.Contains('Preview only')) "dry run failed: $($dry.Output)"
    Assert ((Get-Content "$loader/GtaNativeSub/config.ini" -Raw).Contains('enabled=0')) 'dry run changed the install'

    # --- 3. Uninstaller shipped inside the mod folder ------------------------------
    $inFolder = Invoke-Setup "$loader/GtaNativeSub/uninstall.ps1" @{ Execute = $true }
    Assert ($inFolder.Code -eq 0 -and $inFolder.Output.Contains('UNINSTALL_OK|')) "in-folder uninstall failed: $($inFolder.Output)"
    foreach ($target in @("$loader/GtaNativeSub.asi", "$loader/GtaNativeSub", "$loader/GtaSub.asi")) {
        Assert (-not (Test-Path -LiteralPath $target)) "in-folder uninstall left behind: $target"
    }
    Assert (-not (Test-Path 'HKCU:\Software\GtaNativeSubTest\Installs')) 'registry record was not removed'

    # --- 4. ViceHook (mods folder) install, then guided Auto = repair, then remove --
    $mods = Invoke-Setup "$package/installer/install.ps1" @{ RunnerPath = $modsRunner; GamePath = $game; LoaderDirectory = 'mods'; Yes = $true }
    Assert ($mods.Code -eq 0 -and $mods.Output.Contains('INSTALL_OK|')) "mods install failed: $($mods.Output)"
    Assert (-not (Test-Path "$modsRunner/plugins/GtaNativeSub.asi")) 'Mods install leaked into plugins'
    $modsRecord = Get-Content "$modsRunner/mods/GtaNativeSub/install.json" -Raw -Encoding UTF8 | ConvertFrom-Json
    Assert ($modsRecord.loader_kind -eq 'asi' -and $modsRecord.version -eq $version) "mods install record is wrong: $($modsRecord.loader_kind) / $($modsRecord.version)"
    Assert ($modsRecord.game_exe -like '*game\game\game_scarlett_master.exe') "install record must store the game exe path: $($modsRecord.game_exe)"
    $env:NSR_DISCOVERY_ROOTS = $modsRunner
    $auto = Invoke-Setup "$package/installer/setup.ps1" @{ Yes = $true; Language = 'zh-Hans'; NoPause = $true }
    Assert ($auto.Code -eq 0 -and $auto.Output.Contains('REINSTALL_OK|')) "guided Auto did not repair: $($auto.Output)"
    Assert ($auto.Output.Contains([string][char]0x5B89 + [char]0x88C5 + [char]0x5411 + [char]0x5BFC)) 'Chinese output expected for zh-Hans'
    $env:NSR_DISCOVERY_ROOTS = $fixture
    $remove = Invoke-Setup "$package/installer/uninstall.ps1" @{ RunnerPath = $modsRunner; LoaderDirectory = 'mods'; Execute = $true }
    Assert ($remove.Code -eq 0 -and $remove.Output.Contains('UNINSTALL_OK|')) "mods uninstall failed: $($remove.Output)"
    Assert (-not (Test-Path "$modsRunner/mods/GtaNativeSub.asi")) 'mods uninstall left the ASI'

    # --- 5. Signature-only game build is accepted; unknown build needs consent -----
    $sigGame = "$fixture/sig-game"
    New-Item -ItemType Directory -Force -Path "$sigGame/game" | Out-Null
    Copy-Item "$game/game/game_scarlett_master.exe" "$sigGame/game/game_scarlett_master.exe"
    $bytes = [IO.File]::ReadAllBytes("$sigGame/game/game_scarlett_master.exe")
    $bytes[$pe + 8] = $bytes[$pe + 8] -bxor 0x01
    [IO.File]::WriteAllBytes("$sigGame/game/game_scarlett_master.exe", $bytes)
    $sig = Invoke-Setup "$package/installer/install.ps1" @{ RunnerPath = $modsRunner; GamePath = $sigGame; LoaderDirectory = 'mods'; DryRun = $true }
    Assert ($sig.Code -eq 0 -and $sig.Output.Contains('Preview only')) "signature-only build was rejected: $($sig.Output)"

    New-Item -ItemType Directory -Force -Path "$badGame/game" | Out-Null
    $bytes[$rawPtr] = $bytes[$rawPtr] -bxor 0xFF
    [IO.File]::WriteAllBytes("$badGame/game/game_scarlett_master.exe", $bytes)
    $unknown = Invoke-Setup "$package/installer/install.ps1" @{ RunnerPath = $modsRunner; GamePath = $badGame; LoaderDirectory = 'mods'; Yes = $true }
    Assert ($unknown.Code -eq 1 -and -not (Test-Path "$modsRunner/mods/GtaNativeSub.asi")) 'unknown game build must not install unattended'
    Assert ($unknown.Output.Contains('-AllowUnknownGame')) "unknown build must be reported: $($unknown.Output)"
    $forced = Invoke-Setup "$package/installer/install.ps1" @{ RunnerPath = $modsRunner; GamePath = $badGame; LoaderDirectory = 'mods'; Yes = $true; AllowUnknownGame = $true }
    Assert ($forced.Code -eq 0 -and (Test-Path "$modsRunner/mods/GtaNativeSub.asi")) '-AllowUnknownGame did not install'

    # --- 6. Install without any record: our files go, a separate GtaSub folder stays --
    Remove-Item -LiteralPath "$modsRunner/mods/GtaNativeSub" -Recurse -Force
    Remove-Item -LiteralPath "$modsRunner/mods/GtaNativeSub/install.json" -Force -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force -Path "$modsRunner/mods/GtaNativeSub", "$modsRunner/GtaSub" | Out-Null
    Set-Content -LiteralPath "$modsRunner/mods/GtaNativeSub/config.ini" -Value 'loose-config' -Encoding UTF8
    Set-Content -LiteralPath "$modsRunner/GtaSub/legacy.txt" -Value 'standalone-gtasub' -Encoding UTF8
    $unowned = Invoke-Setup "$package/installer/uninstall.ps1" @{ RunnerPath = $modsRunner; LoaderDirectory = 'mods'; Execute = $true }
    Assert ($unowned.Code -eq 0) "uninstall without record failed: $($unowned.Output)"
    Assert (-not (Test-Path "$modsRunner/mods/GtaNativeSub.asi") -and -not (Test-Path "$modsRunner/mods/GtaNativeSub")) 'record-less install was not removed'
    Assert ((Get-Content "$modsRunner/GtaSub/legacy.txt" -Raw).Trim() -eq 'standalone-gtasub') 'a GtaSub folder without install record must be kept'
    Assert ($unowned.Output.Contains('Kept')) "the kept file must be reported: $($unowned.Output)"

    # --- 7. Several installs at once: -All removes every copy -----------------------
    # Creates a legacy plugins\ copy through the explicit override alongside a
    # mods\ install, then checks that -All removes both.
    foreach ($target in @(@{ Runner = $runner; Folder = 'plugins' }, @{ Runner = $modsRunner; Folder = 'mods' })) {
        $install = Invoke-Setup "$package/installer/install.ps1" @{ RunnerPath = $target.Runner; GamePath = $game; LoaderDirectory = $target.Folder; Yes = $true }
        Assert ($install.Code -eq 0) "install failed: $($install.Output)"
    }
    $all = Invoke-Setup "$package/installer/uninstall.ps1" @{ All = $true; Execute = $true }
    Assert ($all.Code -eq 0 -and ([regex]::Matches($all.Output, 'UNINSTALL_OK\|')).Count -eq 2) "-All must remove both installs: $($all.Output)"
    Assert (-not (Test-Path "$runner/plugins/GtaNativeSub.asi") -and -not (Test-Path "$modsRunner/mods/GtaNativeSub.asi")) 'installs left behind'

    # --- 8. Guided flow with a user at the console (answers piped in) ----------------
    $env:NSR_FORCE_INTERACTIVE = '1'
    $env:NSR_NO_INPUT = $null
    $shell = Join-Path $PSHOME 'powershell.exe'
    if (-not (Test-Path $shell)) { $shell = Join-Path $PSHOME 'pwsh.exe' }
    $promptAnswers = "`r`n`r`n`r`n`r`n"
    $guided = $promptAnswers | & $shell -NoProfile -ExecutionPolicy Bypass -File "$package/installer/setup.ps1" -Action Install -RunnerPath $interactiveRunner -GamePath $game -Language en 2>&1 | Out-String
    $env:NSR_FORCE_INTERACTIVE = $null
    $env:NSR_NO_INPUT = '1'
    Assert ($LASTEXITCODE -eq 0 -and $guided.Contains('INSTALL_OK|')) "guided install failed: $guided"
    Assert ($guided.Contains('Proceed?')) "guided install must ask for confirmation: $guided"

    # --- 9. Online updater against a fake GitHub on localhost ------------------------
    $env:NSR_UPDATE_DIR = Join-Path $fixture 'downloads'
    $probe = New-Object System.Net.Sockets.TcpListener ([Net.IPAddress]::Loopback), 0
    $probe.Start(); $port = $probe.LocalEndpoint.Port; $probe.Stop()
    $listener = New-Object System.Net.HttpListener
    $listener.Prefixes.Add("http://localhost:$port/")
    $listener.Start()
    $stubPackage = Join-Path $fixture 'stub-package'
    New-Item -ItemType Directory -Force -Path "$stubPackage/installer" | Out-Null
    Set-Content -LiteralPath "$stubPackage/installer/setup.ps1" -Encoding ASCII -Value @(
        'param([string]$Action, [string]$RunnerPath, [string]$LoaderDirectory, [string]$Language, [switch]$Yes, [switch]$NoPause)',
        'Write-Output "SETUP_STUB action=$Action runner=$RunnerPath loader=$LoaderDirectory lang=$Language yes=$([int][bool]$Yes)"')
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $stubZip = Join-Path $fixture 'GtaNativeSub-9.9.9-scarlett-6AF783D4.zip'
    [IO.Compression.ZipFile]::CreateFromDirectory($stubPackage, $stubZip)
    $zipBytes = [IO.File]::ReadAllBytes($stubZip)
    $zipHash = (Get-FileHash -LiteralPath $stubZip -Algorithm SHA256).Hash.ToLowerInvariant()
    $serve = @{
        Requests = 0
        Json = (@{ tag_name = 'v9.9.9'; published_at = '2026-12-30T08:00:00Z'; html_url = "http://localhost:$port/releases/tag/v9.9.9"
                   assets = @(@{ name = 'GtaNativeSub-9.9.9-scarlett-6AF783D4.zip'; size = $zipBytes.Length; digest = "sha256:$zipHash"
                                 browser_download_url = "http://localhost:$port/releases/download/v9.9.9/GtaNativeSub-9.9.9-scarlett-6AF783D4.zip" }) } | ConvertTo-Json -Depth 5)
        Zip = $zipBytes
    }
    $server = [PowerShell]::Create()
    $null = $server.AddScript({
        param($Listener, $State)
        while ($Listener.IsListening) {
            try { $context = $Listener.GetContext() } catch { break }
            $bytes = $null
            if ($context.Request.Url.AbsolutePath -like '*/releases/latest') {
                $bytes = [Text.Encoding]::UTF8.GetBytes($State.Json)
                $context.Response.ContentType = 'application/json'
            } elseif ($context.Request.Url.AbsolutePath -like '*.zip') {
                $bytes = $State.Zip
                $context.Response.ContentType = 'application/octet-stream'
            }
            if ($bytes) {
                $context.Response.ContentLength64 = $bytes.Length
                $context.Response.OutputStream.Write($bytes, 0, $bytes.Length)
            } else { $context.Response.StatusCode = 404 }
            $context.Response.Close()
            $State.Requests++
        }
    }).AddArgument($listener).AddArgument($serve)
    $serverHandle = $server.BeginInvoke()
    $updater = "$package/installer/update.ps1"
    $api = "http://localhost:$port"
    # The fake GitHub is on loopback: do not let a proxy set in this shell's environment interfere.
    $savedProxyVars = @{}
    foreach ($name in @('HTTPS_PROXY', 'https_proxy', 'HTTP_PROXY', 'http_proxy', 'ALL_PROXY', 'all_proxy')) {
        $savedProxyVars[$name] = [Environment]::GetEnvironmentVariable($name)
        [Environment]::SetEnvironmentVariable($name, $null)
    }
    function Invoke-Updater([hashtable]$Parameters) {
        $arguments = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $updater, '-NoPause', '-Language', 'en', '-ApiBase', $api)
        foreach ($key in $Parameters.Keys) {
            if ($Parameters[$key] -is [switch]) { if ($Parameters[$key]) { $arguments += "-$key" } }
            else { $arguments += @("-$key", [string]$Parameters[$key]) }
        }
        # Windows PowerShell 5.1 turns any stderr line of the child into a terminating error under Stop.
        $savedPreference = $ErrorActionPreference
        $ErrorActionPreference = 'Continue'
        try { $text = (& $shell @arguments 2>&1 | Out-String) } finally { $ErrorActionPreference = $savedPreference }
        return [pscustomobject]@{ Code = $LASTEXITCODE; Output = $text }
    }
    try {
        $check = Invoke-Updater @{ Check = [switch]$true }
        Assert ($check.Code -eq 0 -and $check.Output.Contains('Latest release: 9.9.9')) "-Check failed: $($check.Output)"
        Assert (-not (Test-Path "$env:NSR_UPDATE_DIR/GtaNativeSub-9.9.9-scarlett-6AF783D4.zip")) '-Check must not download anything'

        $download = Invoke-Updater @{ DownloadOnly = [switch]$true }
        $downloaded = "$env:NSR_UPDATE_DIR/GtaNativeSub-9.9.9-scarlett-6AF783D4.zip"
        Assert ($download.Code -eq 0 -and $download.Output.Contains('Downloaded and verified')) "download failed: $($download.Output)"
        Assert ((Get-FileHash -LiteralPath $downloaded -Algorithm SHA256).Hash.ToLowerInvariant() -eq $zipHash) 'downloaded package hash differs'
        Assert ($download.Output.Contains('Update.bat -Apply')) "-DownloadOnly must explain how to apply: $($download.Output)"

        # A corrupted copy must be rejected: the digest is re-checked before -Apply reuses it.
        $before = $serve.Requests
        [IO.File]::WriteAllBytes($downloaded, [byte[]](1, 2, 3))
        $apply = Invoke-Updater @{ Apply = [switch]$true; Yes = [switch]$true }
        Assert ($apply.Code -eq 0 -and $apply.Output.Contains('SETUP_STUB action=Update')) "apply failed: $($apply.Output)"
        Assert ($apply.Output -match 'SETUP_STUB action=Update runner=.*interactive-runner\\mods loader= lang=en yes=1') "setup arguments are wrong: $($apply.Output)"
        Assert ($serve.Requests -gt $before) 'a damaged download must be fetched again'

        # An interrupted download (.part) must not break the next run: the fake server
        # ignores Range, so the updater has to fall back to a complete download.
        Remove-Item -LiteralPath $downloaded -Force
        [IO.File]::WriteAllBytes("$downloaded.part", $zipBytes[0..([int]($zipBytes.Length / 2))])
        $resumed = Invoke-Updater @{ DownloadOnly = [switch]$true }
        Assert ($resumed.Code -eq 0 -and $resumed.Output.Contains('Downloaded and verified')) "resume failed: $($resumed.Output)"
        Assert ((Get-FileHash -LiteralPath $downloaded -Algorithm SHA256).Hash.ToLowerInvariant() -eq $zipHash) 'resumed download hash differs'
        Assert (-not (Test-Path "$downloaded.part")) 'partial file must be gone after a successful download'

        # Unreachable endpoint (nothing listens on port 1): the proxy hint must be shown.
        $savedApi = $api
        $api = 'https://127.0.0.1:1'
        $offline = Invoke-Updater @{ Check = [switch]$true }
        $api = $savedApi
        Assert ($offline.Code -eq 1 -and $offline.Output.Contains('Cannot reach GitHub') -and $offline.Output.Contains('-Proxy')) "offline hint missing: $($offline.Output)"
        $badProxy = Invoke-Updater @{ Proxy = 'socks5://127.0.0.1:1080' }
        Assert ($badProxy.Code -eq 1 -and $badProxy.Output.Contains('Unsupported proxy address')) "bad proxy must be rejected: $($badProxy.Output)"

        $serve.Json = (@{ tag_name = 'v0.0.1'; published_at = '2026-01-01T00:00:00Z'; assets = @() } | ConvertTo-Json -Depth 3)
        $current = Invoke-Updater @{ Check = [switch]$true }
        Assert ($current.Code -eq 0 -and $current.Output.Contains('already the latest version')) "up-to-date message missing: $($current.Output)"
    } finally {
        $listener.Stop()
        $null = $server.EndInvoke($serverHandle)
        $server.Dispose()
        $env:NSR_UPDATE_DIR = $null
        foreach ($name in $savedProxyVars.Keys) { [Environment]::SetEnvironmentVariable($name, $savedProxyVars[$name]) }
    }
    foreach ($name in @('installer\update.ps1', 'update.bat')) {
        Assert (Test-Path -LiteralPath "$interactiveRunner/mods/GtaNativeSub/$name") "install did not ship the in-folder updater: $name"
    }

    # --- 10. Loader targets: only mods\ (ViceHook/OpenSix/ScriptHook VI) is offered -----
    # Pure VISE layout: vise_core.dll + plugins\ with an old GtaNativeSub copy and
    # no supported loader. Auto install/update must refuse to write plugins and
    # must leave the legacy copy and other mods untouched.
    $viseLoader = "$runner/plugins"
    New-Item -ItemType Directory -Force -Path "$viseLoader/GtaNativeSub" | Out-Null
    Set-Content -LiteralPath "$viseLoader/GtaNativeSub.asi" -Value 'old-vise-asi' -Encoding UTF8
    Set-Content -LiteralPath "$viseLoader/GtaNativeSub/NOTICE.txt" -Value 'GtaNativeSub 0.4.8' -Encoding UTF8
    Set-Content -LiteralPath "$viseLoader/GtaNativeSub/config.ini" -Value '; old VISE config' -Encoding UTF8
    Set-Content -LiteralPath "$viseLoader/OtherMod.asi" -Value 'vise-other-mod' -Encoding UTF8
    $viseAuto = Invoke-Setup "$package/installer/install.ps1" @{ RunnerPath = $runner; GamePath = $game; Yes = $true }
    Assert ($viseAuto.Code -eq 1) "pure VISE auto install must fail (no supported loader): $($viseAuto.Output)"
    Assert ($viseAuto.Output -match 'ViceHook|OpenSix|ScriptHook') "pure VISE error must name the supported loaders: $($viseAuto.Output)"
    Assert ((Get-Content -LiteralPath "$viseLoader/GtaNativeSub.asi" -Raw).Trim() -eq 'old-vise-asi') 'pure VISE auto install modified the legacy plugins copy'
    Assert ((Get-Content -LiteralPath "$viseLoader/OtherMod.asi" -Raw).Trim() -eq 'vise-other-mod') 'pure VISE auto install touched another mod in plugins'
    Assert (-not (Test-Path -LiteralPath "$runner/mods/GtaNativeSub.asi")) 'pure VISE auto install wrote to mods'
    $viseUpdate = Invoke-Setup "$package/installer/reinstall.ps1" @{ RunnerPath = $runner; GamePath = $game; Execute = $true; Yes = $true }
    Assert ($viseUpdate.Code -eq 1) "pure VISE auto update must not target plugins: $($viseUpdate.Output)"
    Assert ((Get-Content -LiteralPath "$viseLoader/GtaNativeSub.asi" -Raw).Trim() -eq 'old-vise-asi') 'pure VISE auto update modified the legacy plugins copy'
    # A legacy plugins copy can still be removed: with no supported loader,
    # uninstall keeps it as a cleanup candidate; -All removes every copy.
    $viseRemove = Invoke-Setup "$package/installer/uninstall.ps1" @{ RunnerPath = $runner; Execute = $true; Yes = $true }
    Assert ($viseRemove.Code -eq 0 -and $viseRemove.Output.Contains('UNINSTALL_OK|')) "legacy plugins uninstall failed: $($viseRemove.Output)"
    Assert ($viseRemove.Output.Contains('plugins')) "legacy uninstall must report the plugins folder: $($viseRemove.Output)"
    Assert (-not (Test-Path -LiteralPath "$viseLoader/GtaNativeSub.asi")) 'legacy plugins copy was not removed'
    Assert ((Get-Content -LiteralPath "$viseLoader/OtherMod.asi" -Raw).Trim() -eq 'vise-other-mod') 'legacy plugins uninstall touched another mod'

    $dualRunner = "$fixture/dual-runner"
    New-Item -ItemType Directory -Force -Path "$dualRunner/plugins/GtaNativeSub", "$dualRunner/mods/GtaNativeSub" | Out-Null
    Set-Content -LiteralPath "$dualRunner/xinput1_4.dll" -Value 'fixture-vise-or-opensix-proxy' -Encoding Ascii
    Set-Content -LiteralPath "$dualRunner/vise_core.dll" -Value 'fixture-vise' -Encoding Ascii
    Set-Content -LiteralPath "$dualRunner/ViceHook.dll" -Value 'fixture-vise-compat' -Encoding Ascii
    Set-Content -LiteralPath "$dualRunner/mods/ViceHook.dll" -Value 'fixture-vicehook-3' -Encoding Ascii
    Set-Content -LiteralPath "$dualRunner/plugins/GtaNativeSub.asi" -Value 'old-plugin-asi' -Encoding UTF8
    Set-Content -LiteralPath "$dualRunner/plugins/GtaSub.asi" -Value 'old-plugin-probe' -Encoding UTF8
    Set-Content -LiteralPath "$dualRunner/plugins/GtaNativeSub/NOTICE.txt" -Value 'GtaNativeSub 0.4.8' -Encoding UTF8
    Set-Content -LiteralPath "$dualRunner/plugins/GtaNativeSub/config.ini" -Value '; old plugin config' -Encoding UTF8
    Set-Content -LiteralPath "$dualRunner/plugins/OtherMod.asi" -Value 'other-plugin-mod' -Encoding UTF8
    Set-Content -LiteralPath "$dualRunner/mods/OtherMod.asi" -Value 'other-mods-mod' -Encoding UTF8

    # The active loader is mods\: an update must not fall back to the stale
    # plugins\ copy when nothing is installed in mods\ yet.
    $dualLegacyUpdate = Invoke-Setup "$package/installer/reinstall.ps1" @{ RunnerPath = $dualRunner; GamePath = $game; Execute = $true; Yes = $true }
    Assert ($dualLegacyUpdate.Code -eq 1) "update with an active mods loader must not target plugins: $($dualLegacyUpdate.Output)"
    Assert ((Get-Content -LiteralPath "$dualRunner/plugins/GtaNativeSub.asi" -Raw).Trim() -eq 'old-plugin-asi') 'update fell back to the legacy plugins copy'

    $dual = Invoke-Setup "$package/installer/install.ps1" @{ RunnerPath = $dualRunner; GamePath = $game; Yes = $true }
    Assert ($dual.Code -eq 0 -and $dual.Output.Contains('INSTALL_OK|')) "dual-folder auto install failed: $($dual.Output)"
    Assert (Test-Path -LiteralPath "$dualRunner/mods/GtaNativeSub.asi") 'ViceHook mods runner must install into mods'
    Assert (Test-Path -LiteralPath "$dualRunner/mods/GtaNativeSub/install.json") 'mods install record missing'
    Assert ((Get-FileHash -LiteralPath "$dualRunner/mods/GtaNativeSub.asi").Hash -eq (Get-FileHash -LiteralPath "$package/GtaNativeSub.asi").Hash) 'mods install did not copy the new ASI'
    Assert ((Get-Content -LiteralPath "$dualRunner/plugins/GtaNativeSub.asi" -Raw).Trim() -eq 'old-plugin-asi') 'dual-folder install overwrote the stale plugins copy'
    Assert ((Get-Content -LiteralPath "$dualRunner/plugins/OtherMod.asi" -Raw).Trim() -eq 'other-plugin-mod') 'dual-folder install touched another mod in plugins'
    Assert ((Get-Content -LiteralPath "$dualRunner/mods/OtherMod.asi" -Raw).Trim() -eq 'other-mods-mod') 'dual-folder install touched another mod in mods'
    $dualRecord = Get-Content -LiteralPath "$dualRunner/mods/GtaNativeSub/install.json" -Raw -Encoding UTF8 | ConvertFrom-Json
    Assert ($dualRecord.loader_path -ieq [IO.Path]::GetFullPath("$dualRunner/mods") -and $dualRecord.loader_kind -eq 'asi') "mods install record is wrong: $($dualRecord.loader_path) / $($dualRecord.loader_kind)"

    # 6Mods installs without install.json and only copies some extensions. Simulate
    # that stale copy in mods\ and update it by runner path (no -LoaderDirectory).
    Remove-Item -LiteralPath "$dualRunner/mods/GtaNativeSub/install.json" -Force
    Remove-Item -LiteralPath 'HKCU:\Software\GtaNativeSubTest' -Recurse -Force -ErrorAction SilentlyContinue
    Set-Content -LiteralPath "$dualRunner/mods/GtaNativeSub.asi" -Value 'old-mods-asi' -Encoding UTF8
    Set-Content -LiteralPath "$dualRunner/mods/GtaNativeSub/NOTICE.txt" -Value 'GtaNativeSub 0.4.8' -Encoding UTF8
    Set-Content -LiteralPath "$dualRunner/mods/GtaNativeSub/config.ini" -Value '; mods config' -Encoding UTF8
    $dualUpdate = Invoke-Setup "$package/installer/reinstall.ps1" @{ RunnerPath = $dualRunner; GamePath = $game; Execute = $true; Yes = $true }
    Assert ($dualUpdate.Code -eq 0 -and $dualUpdate.Output.Contains('REINSTALL_OK|')) "dual-folder update failed: $($dualUpdate.Output)"
    Assert ((Get-FileHash -LiteralPath "$dualRunner/mods/GtaNativeSub.asi").Hash -eq (Get-FileHash -LiteralPath "$package/GtaNativeSub.asi").Hash) 'runner update did not update the active mods copy'
    Assert (Test-Path -LiteralPath "$dualRunner/mods/GtaNativeSub/install.json") 'runner update did not write the mods install record'
    Assert ((Get-Content -LiteralPath "$dualRunner/plugins/GtaNativeSub.asi" -Raw).Trim() -eq 'old-plugin-asi') 'runner update touched the stale plugins copy'
    $dualRecord = Get-Content -LiteralPath "$dualRunner/mods/GtaNativeSub/install.json" -Raw -Encoding UTF8 | ConvertFrom-Json
    Assert ($dualRecord.version -eq $version -and $dualRecord.loader_path -ieq [IO.Path]::GetFullPath("$dualRunner/mods")) 'runner update wrote the wrong record'

    # Explicit -LoaderDirectory mods still targets the active mods folder.
    Set-Content -LiteralPath "$dualRunner/mods/GtaNativeSub.asi" -Value 'old-mods-before-explicit' -Encoding UTF8
    $explicitMods = Invoke-Setup "$package/installer/install.ps1" @{ RunnerPath = $dualRunner; GamePath = $game; LoaderDirectory = 'mods'; Yes = $true }
    Assert ($explicitMods.Code -eq 0) "explicit mods install failed: $($explicitMods.Output)"
    Assert ((Get-FileHash -LiteralPath "$dualRunner/mods/GtaNativeSub.asi").Hash -eq (Get-FileHash -LiteralPath "$package/GtaNativeSub.asi").Hash) 'explicit -LoaderDirectory mods did not update mods'
    Assert ((Get-Content -LiteralPath "$dualRunner/plugins/GtaNativeSub.asi" -Raw).Trim() -eq 'old-plugin-asi') 'explicit mods install touched the stale plugins copy'
    Assert ((Get-Content -LiteralPath "$dualRunner/plugins/OtherMod.asi" -Raw).Trim() -eq 'other-plugin-mod') 'explicit mods install touched another mod in plugins'

    # Default uninstall follows the active mods folder and leaves the legacy
    # plugins copy for -All / explicit cleanup.
    $dualRemove = Invoke-Setup "$package/installer/uninstall.ps1" @{ RunnerPath = $dualRunner; Execute = $true; Yes = $true }
    Assert ($dualRemove.Code -eq 0 -and $dualRemove.Output.Contains('UNINSTALL_OK|')) "default dual uninstall failed: $($dualRemove.Output)"
    Assert (-not (Test-Path -LiteralPath "$dualRunner/mods/GtaNativeSub.asi")) 'default uninstall did not remove the active mods copy'
    Assert ((Get-Content -LiteralPath "$dualRunner/plugins/GtaNativeSub.asi" -Raw).Trim() -eq 'old-plugin-asi') 'default uninstall touched the legacy plugins copy'
    Assert ((Get-Content -LiteralPath "$dualRunner/plugins/OtherMod.asi" -Raw).Trim() -eq 'other-plugin-mod') 'default uninstall touched another mod in plugins'
    Assert ((Get-Content -LiteralPath "$dualRunner/mods/OtherMod.asi" -Raw).Trim() -eq 'other-mods-mod') 'default uninstall touched another mod in mods'
    # Backup folder names have one-second resolution; keep the next uninstall of
    # the same folder out of the previous backup's second.
    Start-Sleep -Milliseconds 1100
    $reinstallMods = Invoke-Setup "$package/installer/install.ps1" @{ RunnerPath = $dualRunner; GamePath = $game; LoaderDirectory = 'mods'; Yes = $true }
    Assert ($reinstallMods.Code -eq 0 -and $reinstallMods.Output.Contains('INSTALL_OK|')) "mods reinstall failed: $($reinstallMods.Output)"
    $allDual = Invoke-Setup "$package/installer/uninstall.ps1" @{ RunnerPath = $dualRunner; All = $true; Execute = $true; Yes = $true }
    Assert ($allDual.Code -eq 0 -and ([regex]::Matches($allDual.Output, 'UNINSTALL_OK\|')).Count -eq 2) "-All must remove the active mods copy and the legacy plugins copy: $($allDual.Output)"
    Assert (-not (Test-Path -LiteralPath "$dualRunner/mods/GtaNativeSub.asi")) '-All left the mods copy behind'
    Assert (-not (Test-Path -LiteralPath "$dualRunner/plugins/GtaNativeSub.asi")) '-All left the legacy plugins copy behind'
    Assert ((Get-Content -LiteralPath "$dualRunner/plugins/OtherMod.asi" -Raw).Trim() -eq 'other-plugin-mod') '-All touched another mod in plugins'
    Assert ((Get-Content -LiteralPath "$dualRunner/mods/OtherMod.asi" -Raw).Trim() -eq 'other-mods-mod') '-All touched another mod in mods'

    # OpenSix-only layout: xinput1_4.dll is the OpenSix ASI loader and there is no
    # mods\ViceHook.dll. The PE version resource is the only hint. Build a proxy
    # fixture from the stock Windows version.dll with a patched CompanyName.
    $openSixRunner = "$fixture/opensi-runner"
    New-Item -ItemType Directory -Force -Path "$openSixRunner/plugins", "$openSixRunner/mods" | Out-Null
    Set-Content -LiteralPath "$openSixRunner/vise_core.dll" -Value 'fixture-vise' -Encoding Ascii
    Set-Content -LiteralPath "$openSixRunner/plugins/OtherMod.asi" -Value 'other-plugin-mod' -Encoding UTF8
    Set-Content -LiteralPath "$openSixRunner/mods/OtherMod.asi" -Value 'other-mods-mod' -Encoding UTF8
    $proxy = Join-Path $env:SystemRoot 'System32\version.dll'
    $openSixProxy = $false
    if (Test-Path -LiteralPath $proxy) {
        Copy-Item -LiteralPath $proxy -Destination "$openSixRunner/xinput1_4.dll" -Force
        $proxyBytes = [IO.File]::ReadAllBytes("$openSixRunner/xinput1_4.dll")
        $findBytes = [Text.Encoding]::Unicode.GetBytes('Microsoft Corporation')
        $replaceBytes = [Text.Encoding]::Unicode.GetBytes('OpenSix Corporation  ')
        $matchedAt = -1
        for ($i = 0; $i -le $proxyBytes.Length - $findBytes.Length; $i++) {
            $same = $true
            for ($j = 0; $j -lt $findBytes.Length; $j++) {
                if ($proxyBytes[$i + $j] -ne $findBytes[$j]) { $same = $false; break }
            }
            if ($same) { $matchedAt = $i; break }
        }
        if ($matchedAt -ge 0) {
            for ($j = 0; $j -lt $replaceBytes.Length; $j++) { $proxyBytes[$matchedAt + $j] = $replaceBytes[$j] }
            [IO.File]::WriteAllBytes("$openSixRunner/xinput1_4.dll", $proxyBytes)
            $openSixProxy = $true
        }
    }
    if (-not $openSixProxy) { Set-Content -LiteralPath "$openSixRunner/xinput1_4.dll" -Value 'fixture-opensix' -Encoding Ascii }
    if ($openSixProxy) {
        $openSix = Invoke-Setup "$package/installer/install.ps1" @{ RunnerPath = $openSixRunner; GamePath = $game; Yes = $true }
        Assert ($openSix.Code -eq 0 -and $openSix.Output.Contains('INSTALL_OK|')) "OpenSix auto install failed: $($openSix.Output)"
        Assert (Test-Path -LiteralPath "$openSixRunner/mods/GtaNativeSub.asi") 'OpenSix proxy must install into mods'
        Assert (-not (Test-Path -LiteralPath "$openSixRunner/plugins/GtaNativeSub.asi")) 'OpenSix proxy must not install into the inactive plugins folder'
        Assert ($openSix.Output.Contains('OpenSix')) "OpenSix detection must be reported: $($openSix.Output)"
        Assert ((Get-Content -LiteralPath "$openSixRunner/plugins/OtherMod.asi" -Raw).Trim() -eq 'other-plugin-mod') 'OpenSix install touched another mod in plugins'
    } else {
        Write-Host 'NOTE: OpenSix version-resource scenario skipped (stock version.dll CompanyName not patchable).'
    }

    # --- 11. Repair keeps installed language assets --------------------------------
    # A 0.5.3 install using Korean subtitles has data\ko.nsr, a cached ko pack,
    # a zh-Hans cache, cache files and config locale=ko. Repairing keeps all of
    # them, keeps the ko active pack, refreshes the zh-Hans cache from the new
    # package and installs the new zh-Hans.nsr.
    $langRunner = "$fixture/lang-runner"
    New-Item -ItemType Directory -Force -Path "$langRunner/mods" | Out-Null
    Set-Content -LiteralPath "$langRunner/ViceHook.dll" -Value 'fixture-vicehook' -Encoding Ascii
    Set-Content -LiteralPath "$langRunner/mods/ViceHook.dll" -Value 'fixture-vicehook-3' -Encoding Ascii
    $newActiveText = (Get-Content -LiteralPath "$package/GtaNativeSub/worker_assets/gtasub_subs.pack.sqlite" -Raw).Trim()
    $newZhMapText = (Get-Content -LiteralPath "$package/GtaNativeSub/data/zh-Hans.nsr" -Raw).Trim()
    $langInstall = Invoke-Setup "$package/installer/install.ps1" @{ RunnerPath = $langRunner; GamePath = $game; LoaderDirectory = 'mods'; Yes = $true }
    Assert ($langInstall.Code -eq 0 -and $langInstall.Output.Contains('INSTALL_OK|')) "language fixture install failed: $($langInstall.Output)"
    $langDir = "$langRunner/mods/GtaNativeSub"
    $langConfigPath = "$langDir/config.ini"
    $koConfig = [IO.File]::ReadAllText($langConfigPath)
    $koConfig = $koConfig -replace '(?m)^locale=[^\r\n]*', 'locale=ko' -replace '(?m)^database=[^\r\n]*', 'database=data\ko.nsr' -replace '(?m)^enabled=[^\r\n]*', 'enabled=0'
    [IO.File]::WriteAllText($langConfigPath, $koConfig)
    New-Item -ItemType Directory -Force -Path "$langDir/data", "$langDir/worker_assets/packs", "$langDir/worker_assets/cache/audio" | Out-Null
    Set-Content -LiteralPath "$langDir/data/ko.nsr" -Value 'old-ko-map' -Encoding UTF8
    Set-Content -LiteralPath "$langDir/worker_assets/packs/gtasub_subs.ko.pack.sqlite" -Value 'old-ko-pack' -Encoding UTF8
    Set-Content -LiteralPath "$langDir/worker_assets/packs/gtasub_subs.zh-Hans.pack.sqlite" -Value 'old-zh-cache' -Encoding UTF8
    Set-Content -LiteralPath "$langDir/worker_assets/cache/audio/entry.bin" -Value 'old-cache' -Encoding UTF8
    Set-Content -LiteralPath "$langDir/worker_assets/gtasub_subs.pack.sqlite" -Value 'old-ko-active' -Encoding UTF8

    $langUpdate = Invoke-Setup "$package/installer/reinstall.ps1" @{ RunnerPath = $langRunner; GamePath = $game; LoaderDirectory = 'mods'; Execute = $true; Yes = $true }
    Assert ($langUpdate.Code -eq 0 -and $langUpdate.Output.Contains('REINSTALL_OK|')) "language-preserving repair failed: $($langUpdate.Output)"
    Assert ((Get-Content -LiteralPath "$langDir/data/ko.nsr" -Raw).Trim() -eq 'old-ko-map') 'repair lost data\ko.nsr'
    Assert ((Get-Content -LiteralPath "$langDir/worker_assets/packs/gtasub_subs.ko.pack.sqlite" -Raw).Trim() -eq 'old-ko-active') 'repair did not sync the cached ko pack with the active pack'
    Assert ((Get-Content -LiteralPath "$langDir/worker_assets/cache/audio/entry.bin" -Raw).Trim() -eq 'old-cache') 'repair lost worker_assets\cache'
    Assert ((Get-Content -LiteralPath "$langDir/worker_assets/gtasub_subs.pack.sqlite" -Raw).Trim() -eq 'old-ko-active') 'repair switched the active pack away from ko'
    Assert ((Get-Content -LiteralPath "$langDir/worker_assets/packs/gtasub_subs.zh-Hans.pack.sqlite" -Raw).Trim() -eq $newActiveText) 'repair did not refresh the zh-Hans cache from the new package'
    Assert ((Get-Content -LiteralPath "$langDir/data/zh-Hans.nsr" -Raw).Trim() -eq $newZhMapText) 'repair did not install the new zh-Hans map'
    $langConfigAfter = Get-Content -LiteralPath $langConfigPath -Raw
    Assert ($langConfigAfter.Contains('locale=ko') -and $langConfigAfter.Contains('database=data\ko.nsr')) 'repair lost the active language in config.ini'
    Assert ($langConfigAfter.Contains('enabled=0')) 'repair lost player settings'
    $langBackup = Get-ChildItem "$langRunner/mods/.disabled" -Directory -Filter 'GtaNativeSub-*-to-*-backup-*' | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    Assert ($null -ne $langBackup -and (Test-Path -LiteralPath (Join-Path $langBackup.FullName 'nsr-backup.json'))) 'repair backup record missing'
    Assert (Test-Path -LiteralPath (Join-Path $langBackup.FullName 'mods\GtaNativeSub\worker_assets\gtasub_subs.pack.sqlite')) 'backup did not keep the old active pack'
    Assert ((Get-Content -LiteralPath (Join-Path $langBackup.FullName 'mods\GtaNativeSub\data\ko.nsr') -Raw).Trim() -eq 'old-ko-map') 'backup did not keep data\ko.nsr'
    Assert ((Get-Content -LiteralPath (Join-Path $langBackup.FullName 'mods\GtaNativeSub\worker_assets\packs\gtasub_subs.ko.pack.sqlite') -Raw).Trim() -eq 'old-ko-pack') 'backup did not keep the stale cached ko pack'
    Assert (-not (Test-Path -LiteralPath (Join-Path $langBackup.FullName 'language-preserve'))) 'language assets should be restored from the verified backup, not a second copy'

    # Active language zh-Hans: the new package active pack wins and the stale
    # zh-Hans cache is refreshed, while the ko assets stay available.
    Start-Sleep -Milliseconds 1100
    $zhConfig = [IO.File]::ReadAllText($langConfigPath)
    $zhConfig = $zhConfig -replace '(?m)^locale=[^\r\n]*', 'locale=zh-Hans' -replace '(?m)^database=[^\r\n]*', 'database=data\zh-Hans.nsr'
    [IO.File]::WriteAllText($langConfigPath, $zhConfig)
    Set-Content -LiteralPath "$langDir/worker_assets/gtasub_subs.pack.sqlite" -Value 'old-zh-active' -Encoding UTF8
    Set-Content -LiteralPath "$langDir/worker_assets/packs/gtasub_subs.zh-Hans.pack.sqlite" -Value 'old-zh-cache-2' -Encoding UTF8
    Set-Content -LiteralPath "$langDir/worker_assets/cache/audio/entry2.bin" -Value 'old-cache-2' -Encoding UTF8
    $zhRepair = Invoke-Setup "$package/installer/setup.ps1" @{ Action = 'Repair'; Yes = $true; Language = 'en'; RunnerPath = $langRunner; LoaderDirectory = 'mods'; NoPause = $true }
    Assert ($zhRepair.Code -eq 0 -and $zhRepair.Output.Contains('REINSTALL_OK|')) "zh-Hans repair failed: $($zhRepair.Output)"
    Assert ((Get-Content -LiteralPath "$langDir/worker_assets/gtasub_subs.pack.sqlite" -Raw).Trim() -eq $newActiveText) 'zh-Hans repair did not activate the new package pack'
    Assert ((Get-Content -LiteralPath "$langDir/worker_assets/packs/gtasub_subs.zh-Hans.pack.sqlite" -Raw).Trim() -eq $newActiveText) 'zh-Hans repair did not refresh the zh-Hans cache'
    Assert ((Get-Content -LiteralPath "$langDir/data/zh-Hans.nsr" -Raw).Trim() -eq $newZhMapText) 'zh-Hans repair did not install the new map'
    Assert ((Get-Content -LiteralPath "$langDir/data/ko.nsr" -Raw).Trim() -eq 'old-ko-map') 'zh-Hans repair lost data\ko.nsr'
    Assert ((Get-Content -LiteralPath "$langDir/worker_assets/packs/gtasub_subs.ko.pack.sqlite" -Raw).Trim() -eq 'old-ko-active') 'zh-Hans repair lost the cached ko pack'
    Assert ((Get-Content -LiteralPath "$langDir/worker_assets/cache/audio/entry.bin" -Raw).Trim() -eq 'old-cache') 'zh-Hans repair lost earlier cache files'
    Assert ((Get-Content -LiteralPath "$langDir/worker_assets/cache/audio/entry2.bin" -Raw).Trim() -eq 'old-cache-2') 'zh-Hans repair lost current cache files'
    $zhConfigAfter = Get-Content -LiteralPath $langConfigPath -Raw
    Assert ($zhConfigAfter.Contains('locale=zh-Hans') -and $zhConfigAfter.Contains('database=data\zh-Hans.nsr')) 'zh-Hans repair lost the active language in config.ini'

    # Locale ko without an old active pack: keep the new zh-Hans active pack,
    # refresh the zh-Hans cache and still restore the other ko assets.
    Start-Sleep -Milliseconds 1100
    $missingConfig = [IO.File]::ReadAllText($langConfigPath)
    $missingConfig = $missingConfig -replace '(?m)^locale=[^\r\n]*', 'locale=ko' -replace '(?m)^database=[^\r\n]*', 'database=data\ko.nsr'
    [IO.File]::WriteAllText($langConfigPath, $missingConfig)
    Remove-Item -LiteralPath "$langDir/worker_assets/gtasub_subs.pack.sqlite" -Force
    Set-Content -LiteralPath "$langDir/worker_assets/packs/gtasub_subs.zh-Hans.pack.sqlite" -Value 'old-zh-cache-3' -Encoding UTF8
    $missing = Invoke-Setup "$package/installer/setup.ps1" @{ Action = 'Repair'; Yes = $true; Language = 'en'; RunnerPath = $langRunner; LoaderDirectory = 'mods'; NoPause = $true }
    Assert ($missing.Code -eq 0 -and $missing.Output.Contains('REINSTALL_OK|')) "repair without an active pack failed: $($missing.Output)"
    Assert ((Get-Content -LiteralPath "$langDir/worker_assets/gtasub_subs.pack.sqlite" -Raw).Trim() -eq $newActiveText) 'repair without an old active pack must keep the new zh-Hans active pack'
    Assert ((Get-Content -LiteralPath "$langDir/worker_assets/packs/gtasub_subs.zh-Hans.pack.sqlite" -Raw).Trim() -eq $newActiveText) 'repair without an old active pack did not refresh the zh-Hans cache'
    Assert ((Get-Content -LiteralPath "$langDir/data/ko.nsr" -Raw).Trim() -eq 'old-ko-map') 'repair without an old active pack lost data\ko.nsr'
    Assert ((Get-Content -LiteralPath "$langDir/worker_assets/packs/gtasub_subs.ko.pack.sqlite" -Raw).Trim() -eq 'old-ko-active') 'repair without an old active pack lost the cached ko pack'

    Write-Host 'INSTALLER_FIXTURE_TEST_OK'
} finally {
    $env:NSR_FORCE_INTERACTIVE = $null
    Remove-Item -LiteralPath 'HKCU:\Software\GtaNativeSubTest' -Recurse -Force -ErrorAction SilentlyContinue
    if (Test-Path -LiteralPath $fixture) { Remove-Item -LiteralPath $fixture -Recurse -Force -ErrorAction SilentlyContinue }
}

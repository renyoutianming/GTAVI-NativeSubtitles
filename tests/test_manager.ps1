# test_manager.ps1 - offline checks for the multilingual subtitle manager.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tests\test_manager.ps1
#
# The GUI smoke runs can be skipped on a headless machine with
#   set NSR_MANAGER_SKIP_GUI=1
# Everything else only touches .temp\manager fixture ... and the Windows temp folder.

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = New-Object System.Text.UTF8Encoding($false)

$repo = Split-Path -Parent $PSScriptRoot
$managerPath = Join-Path $repo 'installer\manager.ps1'
$uiDir = Join-Path $repo 'installer\manager-i18n'
$catalogPath = Join-Path $repo 'installer\languages.json'
$launcherEn = Join-Path $repo 'installer\Manager.bat'
$launcherZh = Join-Path $repo ('installer\' + [string][char]0x7BA1 + [string][char]0x7406 + '.bat')
$fixtureRoot = Join-Path (Join-Path $repo '.temp') ('manager fixture ' + [guid]::NewGuid().ToString('N'))
$uiCodes = @('zh-Hans', 'zh-Hant', 'en', 'ja', 'ko', 'ru', 'es', 'pt-BR', 'fr', 'de', 'it', 'pl')
$script:assertCount = 0

function Assert([bool]$Condition, [string]$Message) {
    $script:assertCount++
    if (-not $Condition) { throw "ASSERT: $Message" }
}

function Get-FullPath([string]$Path) {
    if (-not $Path) { return '' }
    try { return [IO.Path]::GetFullPath($Path).TrimEnd('\') } catch { return [string]$Path }
}

function Assert-SamePath([string]$Actual, [string]$Expected, [string]$Message) {
    Assert ((Get-FullPath $Actual) -ieq (Get-FullPath $Expected)) ("$Message (expected '$Expected', got '$Actual')")
}

function Format-ManagerArgument([string]$Value) {
    if ($null -eq $Value) { return '""' }
    $text = [string]$Value
    if ($text.Length -eq 0) { return '""' }
    if ($text -notmatch '[\s"]') { return $text }
    return '"' + ($text -replace '"', '\"') + '"'
}

function Invoke-Manager([string[]]$ManagerArgs, [switch]$Sta, [switch]$ShowWindow, [int]$TimeoutSeconds = 120, [string]$ScriptPath = $managerPath) {
    $suffix = [guid]::NewGuid().ToString('N')
    $out = Join-Path $env:TEMP ('nsr-manager-test-' + $suffix + '.out')
    $err = Join-Path $env:TEMP ('nsr-manager-test-' + $suffix + '.err')
    $parts = @('-NoProfile', '-ExecutionPolicy', 'Bypass')
    if ($Sta) { $parts += '-STA' }
    $parts += @('-File', (Format-ManagerArgument $ScriptPath))
    foreach ($arg in $ManagerArgs) { $parts += (Format-ManagerArgument ([string]$arg)) }
    $process = $null
    $timedOut = $false
    $code = -1
    try {
        $startParams = @{
            FilePath = 'powershell.exe'
            ArgumentList = ($parts -join ' ')
            RedirectStandardOutput = $out
            RedirectStandardError = $err
            PassThru = $true
            ErrorAction = 'Stop'
        }
        if (-not $ShowWindow) { $startParams['WindowStyle'] = 'Hidden' }
        $process = Start-Process @startParams
        if (-not $process.WaitForExit($TimeoutSeconds * 1000)) {
            $timedOut = $true
            try { $process.Kill() } catch {}
            try { [void]$process.WaitForExit(5000) } catch {}
        } else {
            try { $code = [int]$process.ExitCode } catch { $code = -2 }
        }
    } finally {
        $stdout = ''
        $stderr = ''
        $utf8 = New-Object System.Text.UTF8Encoding($false)
        try { if (Test-Path -LiteralPath $out) { $stdout = [IO.File]::ReadAllText($out, $utf8) } } catch {}
        try { if (Test-Path -LiteralPath $err) { $stderr = [IO.File]::ReadAllText($err, $utf8) } } catch {}
        foreach ($file in @($out, $err)) {
            if (Test-Path -LiteralPath $file) { Remove-Item -LiteralPath $file -Force -ErrorAction SilentlyContinue }
        }
    }
    return [pscustomobject]@{ Output = $stdout.Trim(); Error = $stderr.Trim(); Code = $code; TimedOut = $timedOut }
}

$exitCode = 0
try {
    # ---------------------------------------------------------------- 1. files
    Write-Host '[1/8] Script, launcher and translation hygiene'
    Assert (Test-Path -LiteralPath $managerPath -PathType Leaf) 'installer\manager.ps1 is missing'
    Assert (Test-Path -LiteralPath $catalogPath -PathType Leaf) 'installer\languages.json is missing'
    $managerBytes = [IO.File]::ReadAllBytes($managerPath)
    Assert (@($managerBytes | Where-Object { $_ -gt 127 }).Count -eq 0) 'manager.ps1 must stay ASCII-only'
    $tokens = $null
    $parseErrors = $null
    [void][System.Management.Automation.Language.Parser]::ParseFile($managerPath, [ref]$tokens, [ref]$parseErrors)
    Assert (@($parseErrors).Count -eq 0) ('manager.ps1 has syntax errors: ' + (($parseErrors | ForEach-Object { $_.Extent.StartLineNumber.ToString() + ': ' + $_.Message }) -join '; '))

    foreach ($bat in @($launcherEn, $launcherZh)) {
        $batName = Split-Path -Leaf $bat
        Assert (Test-Path -LiteralPath $bat -PathType Leaf) ("launcher is missing: " + $batName)
        $bytes = [IO.File]::ReadAllBytes($bat)
        Assert (@($bytes | Where-Object { $_ -gt 127 }).Count -eq 0) ($batName + ' must stay ASCII-only')
        $text = [Text.Encoding]::ASCII.GetString($bytes)
        Assert ($text.Contains("`r`n") -and -not ($text.Replace("`r`n", '').Contains("`n"))) ($batName + ' must use CRLF')
        Assert ($text.Contains('%~dp0manager.ps1') -and $text.Contains('%~dp0installer\manager.ps1')) ($batName + ' must find the manager in installer\ or at the package root')
        Assert ($text.Contains('-STA')) ($batName + ' must launch PowerShell in STA mode for WinForms')
    }

    $uiFiles = @(Get-ChildItem -LiteralPath $uiDir -File -Filter '*.json' -ErrorAction SilentlyContinue)
    Assert ($uiFiles.Count -eq 12) ('expected 12 manager UI languages, found ' + $uiFiles.Count)
    foreach ($code in $uiCodes) {
        Assert (Test-Path -LiteralPath (Join-Path $uiDir ($code + '.json')) -PathType Leaf) ('missing manager UI language: ' + $code)
    }

    $utf8Strict = New-Object System.Text.UTF8Encoding($false, $true)
    $tables = @{}
    foreach ($code in $uiCodes) {
        $path = Join-Path $uiDir ($code + '.json')
        $bytes = [IO.File]::ReadAllBytes($path)
        Assert (-not ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF)) ($code + '.json must not have a UTF-8 BOM')
        try { $text = $utf8Strict.GetString($bytes) } catch { throw ('ASSERT: ' + $code + '.json is not valid UTF-8') }
        try { $tables[$code] = $text | ConvertFrom-Json } catch { throw ('ASSERT: ' + $code + '.json is not valid JSON: ' + $_.Exception.Message) }
    }
    $reference = $tables['en']
    $referenceKeys = @($reference.PSObject.Properties.Name | Sort-Object)
    Assert ($referenceKeys -contains '_name') 'en.json must define _name'
    Assert ($referenceKeys.Count -ge 60) ('en.json has too few keys: ' + $referenceKeys.Count)
    $uiNames = @{}
    foreach ($code in $uiCodes) {
        $table = $tables[$code]
        $keys = @($table.PSObject.Properties.Name | Sort-Object)
        Assert (($keys -join ',') -eq ($referenceKeys -join ',')) ($code + '.json has a different key set than en.json')
        Assert (-not [string]::IsNullOrWhiteSpace([string]$table._name)) ($code + '.json needs a non-empty _name')
        Assert (-not $uiNames.ContainsKey([string]$table._name)) ($code + '.json reuses the UI name ' + [string]$table._name)
        $uiNames[[string]$table._name] = $code
        foreach ($key in $referenceKeys) {
            $value = [string]$table.$key
            Assert (-not [string]::IsNullOrWhiteSpace($value)) ($code + '.json has empty text for ' + $key)
            $thumbprint = @([regex]::Matches([string]$reference.$key, '\{(\d+)[^}]*\}') | ForEach-Object { $_.Groups[1].Value } | Sort-Object) -join ','
            $other = @([regex]::Matches($value, '\{(\d+)[^}]*\}') | ForEach-Object { $_.Groups[1].Value } | Sort-Object) -join ','
            Assert ($thumbprint -eq $other) ($code + '.json placeholder mismatch in ' + $key + ' (expected [' + $thumbprint + '], got [' + $other + '])')
        }
    }

    # Every literal key used by the script must exist in en.json (the fallback table).
    $managerText = [IO.File]::ReadAllText($managerPath, (New-Object System.Text.UTF8Encoding($false)))
    $referenced = New-Object 'System.Collections.Generic.HashSet[string]'
    foreach ($pattern in @(
        "\bT\s+'([a-z0-9_]+)'",
        "Label\s*=\s*'([a-z0-9_]+)'",
        "Show-ManagerLanguageError\s+'([a-z0-9_]+)'",
        "Open-ManagerPath\s+[^\r\n]+?\s+'([a-z0-9_]+)'"
    )) {
        foreach ($match in [regex]::Matches($managerText, $pattern)) { [void]$referenced.Add($match.Groups[1].Value) }
    }
    Assert ($referenced.Count -ge 50) ('key extraction found too few keys: ' + $referenced.Count)
    foreach ($key in $referenced) {
        Assert ($referenceKeys -contains $key) ('manager.ps1 references a missing i18n key: ' + $key)
    }

    # ---------------------------------------------------------------- 2. fixture
    Write-Host '[2/8] Building an installed-mod fixture'
    $runnerDir = Join-Path $fixtureRoot 'runner'
    $loaderDir = Join-Path $runnerDir 'mods'
    $modRoot = Join-Path $loaderDir 'GtaNativeSub'
    $gameExe = Join-Path $fixtureRoot 'game\game_scarlett_master.exe'
    New-Item -ItemType Directory -Force -Path (Join-Path $modRoot 'data'), (Join-Path $modRoot 'worker_assets\packs'), (Split-Path -Parent $gameExe) | Out-Null

    $noticeFirst = Get-Content -LiteralPath (Join-Path $repo 'NOTICE.txt') -TotalCount 1 -Encoding UTF8
    $version = ''
    if ($noticeFirst -match '([0-9]+\.[0-9]+\.[0-9]+)') { $version = $Matches[1] }
    Assert ($version -match '^[0-9]+\.[0-9]+\.[0-9]+$') ('NOTICE.txt does not start with a version: ' + $noticeFirst)

    $utf8 = New-Object System.Text.UTF8Encoding($false)
    $config = @(
        '; manager test fixture',
        '[settings]',
        'enabled=1',
        'locale=ko',
        'database=data\ko.nsr',
        '[update]',
        'proxy=http://127.0.0.1:7890'
    ) -join "`r`n"
    [IO.File]::WriteAllText((Join-Path $modRoot 'config.ini'), $config + "`r`n", $utf8)
    [IO.File]::WriteAllText((Join-Path $modRoot 'NOTICE.txt'), ('GtaNativeSub ' + $version + "`r`n"), $utf8)
    foreach ($name in @('zh-Hans.nsr', 'ko.nsr', 'ru.nsr')) {
        [IO.File]::WriteAllText((Join-Path $modRoot ('data\' + $name)), 'fixture-nsr', $utf8)
    }
    [IO.File]::WriteAllText((Join-Path $modRoot 'worker_assets\gtasub_subs.pack.sqlite'), 'fixture-active-pack', $utf8)
    $manifest = [pscustomobject]@{
        name = 'GtaNativeSub'
        version = $version
        game_exe = $gameExe
        runner_path = $runnerDir
        loader_path = $loaderDir
    }
    [IO.File]::WriteAllText((Join-Path $modRoot 'install.json'), ($manifest | ConvertTo-Json), $utf8)

    $catalogRaw = [IO.File]::ReadAllText($catalogPath, $utf8)
    $catalog = $catalogRaw | ConvertFrom-Json
    Assert (@($catalog.locales).Count -eq 5) ('installer\languages.json must list 5 locales, found ' + @($catalog.locales).Count)
    Assert (@($catalog.open_locales).Count -eq 7) ('installer\languages.json must list 7 open locales, found ' + @($catalog.open_locales).Count)

    # ---------------------------------------------------------------- 3. list-only
    Write-Host '[3/8] -ListOnly state and catalog detection'
    $list = Invoke-Manager @('-ListOnly', '-Root', $modRoot)
    Assert (-not $list.TimedOut) '-ListOnly timed out'
    Assert ($list.Code -eq 0) ('-ListOnly failed: exit=' + $list.Code + ' out=' + $list.Output + ' err=' + $list.Error)
    $json = $list.Output | ConvertFrom-Json

    Assert (@('source', 'package', 'installed') -contains [string]$json.layout) ('unexpected layout: ' + [string]$json.layout)
    Assert-SamePath ([string]$json.mod_root) $modRoot '-ListOnly mod_root'
    Assert ([bool]$json.installed) '-ListOnly must detect the fixture as installed'
    Assert ([string]$json.installed_version -eq $version) ('installed_version mismatch: ' + [string]$json.installed_version)
    Assert ([string]$json.package_version -eq $version) ('package_version mismatch: ' + [string]$json.package_version)
    Assert ([string]$json.active_locale -eq 'ko') ('active_locale must come from config.ini: ' + [string]$json.active_locale)
    Assert-SamePath ([string]$json.runner_path) $runnerDir '-ListOnly runner_path (install.json)'
    Assert-SamePath ([string]$json.loader_path) $loaderDir '-ListOnly loader_path (install.json)'
    Assert-SamePath ([string]$json.game_exe) $gameExe '-ListOnly game_exe (install.json)'
    Assert ([string]$json.proxy -eq 'http://127.0.0.1:7890') ('proxy must come from config.ini: ' + [string]$json.proxy)
    $expectedInstalledLocales = @('ko', 'ru', 'zh-Hans')
    Assert ((@($json.installed_locales) -join '|') -eq ($expectedInstalledLocales -join '|')) ('installed_locales mismatch: ' + (@($json.installed_locales) -join ','))
    $expectedTool = (Test-Path -LiteralPath (Join-Path $repo 'runtime\python.exe') -PathType Leaf) -and (Test-Path -LiteralPath (Join-Path $repo 'tools\install_language.py') -PathType Leaf)
    Assert ([bool]$json.language_tool -eq $expectedTool) ('language_tool flag does not match the files on disk: ' + [string]$json.language_tool)
    Assert ($null -ne $json.PSObject.Properties['package_available']) '-ListOnly must report package_available'
    Assert ($json.package_available -is [bool]) 'package_available must be a boolean'
    Assert ($null -ne $json.PSObject.Properties['primary_action']) '-ListOnly must report primary_action'
    $expectedAction = 'update'
    if ([bool]$json.package_available) { $expectedAction = 'repair' }
    Assert ([string]$json.primary_action -eq $expectedAction) ('primary_action for an up-to-date install should be ' + $expectedAction + ', got ' + [string]$json.primary_action)

    # An installed copy older than the package must offer Update (and an installed
    # copy without a package falls back to update.ps1, also Update).
    [IO.File]::WriteAllText((Join-Path $modRoot 'NOTICE.txt'), ("GtaNativeSub 0.0.1`r`n"), $utf8)
    $listOld = Invoke-Manager @('-ListOnly', '-Root', $modRoot)
    Assert (-not $listOld.TimedOut) '-ListOnly (older install) timed out'
    Assert ($listOld.Code -eq 0) ('-ListOnly (older install) failed: exit=' + $listOld.Code + ' out=' + $listOld.Output + ' err=' + $listOld.Error)
    $jsonOld = $listOld.Output | ConvertFrom-Json
    Assert ([string]$jsonOld.installed_version -eq '0.0.1') ('installed_version must follow NOTICE.txt: ' + [string]$jsonOld.installed_version)
    Assert ([string]$jsonOld.primary_action -eq 'update') ('an installed version older than the package must offer Update, got ' + [string]$jsonOld.primary_action)
    [IO.File]::WriteAllText((Join-Path $modRoot 'NOTICE.txt'), ('GtaNativeSub ' + $version + "`r`n"), $utf8)

    Assert ([string]$json.catalog.upstream_release -eq [string]$catalog.upstream_release) 'catalog upstream_release mismatch'
    Assert ([string]$json.catalog.generated_at -eq [string]$catalog.generated_at) 'catalog generated_at mismatch'
    Assert ([int64]$json.catalog.reference_total -eq [int64]$catalog.reference_total) 'catalog reference_total mismatch'
    Assert ([int64]$json.catalog.reference_total -gt 1000000) 'catalog reference_total looks wrong'
    $openExpected = @($catalog.open_locales | ForEach-Object { [string]$_.locale }) -join '|'
    Assert ((@($json.catalog.open_locales) -join '|') -eq $openExpected) ('open_locales mismatch: ' + (@($json.catalog.open_locales) -join ','))

    $listed = @($json.catalog.locales)
    Assert ($listed.Count -eq 5) ('-ListOnly must list 5 locales, found ' + $listed.Count)
    $installedMap = @{ 'zh-Hans' = $true; 'zh-Hant' = $false; 'ru' = $true; 'ko' = $true; 'pt-BR' = $false }
    $activeMap = @{ 'zh-Hans' = $false; 'zh-Hant' = $false; 'ru' = $false; 'ko' = $true; 'pt-BR' = $false }
    $audioMap = @{ 'zh-Hans' = $false; 'zh-Hant' = $false; 'ru' = $false; 'ko' = $true; 'pt-BR' = $false }
    foreach ($entry in $listed) {
        $code = [string]$entry.locale
        $source = $null
        foreach ($candidate in @($catalog.locales)) { if ([string]$candidate.locale -eq $code) { $source = $candidate; break } }
        Assert ($null -ne $source) ('unknown locale in -ListOnly output: ' + $code)
        Assert ($installedMap.ContainsKey($code)) ('unexpected locale in -ListOnly output: ' + $code)
        Assert ([string]$entry.native_name -eq [string]$source.native_name) ($code + ': native_name mismatch')
        Assert ([string]$entry.english_name -eq [string]$source.english_name) ($code + ': english_name mismatch')
        Assert ([math]::Abs([double]$entry.completion - [double]$source.completion) -lt 0.0001) ($code + ': completion mismatch')
        Assert ([int64]$entry.approved -eq [int64]$source.approved) ($code + ': approved mismatch')
        Assert ([int64]$entry.total -eq [int64]$source.total) ($code + ': total mismatch')
        Assert ([bool]$entry.music_available -eq [bool]$source.music_available) ($code + ': music_available mismatch')
        Assert ([bool]$entry.installed -eq [bool]$installedMap[$code]) ($code + ': installed flag mismatch')
        Assert ([bool]$entry.active -eq [bool]$activeMap[$code]) ($code + ': active flag mismatch')
        Assert ([bool]$entry.audio_pack -eq [bool]$audioMap[$code]) ($code + ': audio_pack flag mismatch')
    }

    # The offline catalog data users rely on: 5 published locales and their completeness.
    $completion = @{}
    $music = @{}
    $native = @{}
    foreach ($entry in $listed) {
        $completion[[string]$entry.locale] = [double]$entry.completion
        $music[[string]$entry.locale] = [bool]$entry.music_available
        $native[[string]$entry.locale] = [string]$entry.native_name
    }
    Assert ($completion['zh-Hans'] -eq 100) 'zh-Hans must be 100%'
    Assert ($completion['zh-Hant'] -eq 100) 'zh-Hant must be 100%'
    Assert ($completion['ru'] -ge 99.9 -and $completion['ru'] -lt 100) ('ru completion out of range: ' + $completion['ru'])
    Assert ($completion['ko'] -ge 97 -and $completion['ko'] -lt 98) ('ko completion out of range: ' + $completion['ko'])
    Assert ($completion['pt-BR'] -ge 97 -and $completion['pt-BR'] -lt 98) ('pt-BR completion out of range: ' + $completion['pt-BR'])
    Assert ($music['zh-Hans'] -and $music['zh-Hant'] -and $music['ru']) 'zh-Hans, zh-Hant and ru must include song lyrics'
    Assert (-not $music['ko'] -and -not $music['pt-BR']) 'ko and pt-BR do not include the music category upstream'
    Assert ($native['zh-Hans'] -and $native['zh-Hant'] -and $native['ru'] -and $native['ko'] -and $native['pt-BR']) 'native names must be populated'

    # Active pack fallback: no per-locale pack exists yet, but ko is the active locale.
    # A per-locale pack for ru is then added and must flip only ru's audio_pack flag.
    Write-Host '[4/8] Audio pack detection (active fallback and per-locale packs)'
    [IO.File]::WriteAllText((Join-Path $modRoot 'worker_assets\packs\gtasub_subs.ru.pack.sqlite'), 'fixture-ru-pack', $utf8)
    $list2 = Invoke-Manager @('-ListOnly', '-Root', $modRoot)
    Assert (-not $list2.TimedOut) 'second -ListOnly timed out'
    Assert ($list2.Code -eq 0) ('second -ListOnly failed: exit=' + $list2.Code + ' out=' + $list2.Output + ' err=' + $list2.Error)
    $json2 = $list2.Output | ConvertFrom-Json
    $audio2 = @{}
    foreach ($entry in @($json2.catalog.locales)) { $audio2[[string]$entry.locale] = [bool]$entry.audio_pack }
    $expectedAudio2 = @{ 'zh-Hans' = $false; 'zh-Hant' = $false; 'ru' = $true; 'ko' = $true; 'pt-BR' = $false }
    foreach ($code in @('zh-Hans', 'zh-Hant', 'ru', 'ko', 'pt-BR')) {
        Assert ($audio2[$code] -eq [bool]$expectedAudio2[$code]) ($code + ': audio_pack mismatch after adding packs\gtasub_subs.ru.pack.sqlite (got ' + $audio2[$code] + ')')
    }

    # ---------------------------------------------------------------- 5. self test
    Write-Host '[5/8] -SelfTest (installed fixture and empty folder)'
    $self = Invoke-Manager @('-SelfTest', '-Root', $modRoot, '-Language', 'en')
    Assert (-not $self.TimedOut) '-SelfTest timed out'
    Assert ($self.Code -eq 0) ('-SelfTest failed: exit=' + $self.Code + ' out=' + $self.Output + ' err=' + $self.Error)
    Assert ($self.Output -match 'MANAGER_SELFTEST_OK\|layout=(source|package|installed)\|i18n=12\|locales=5\|installed=1\|active=ko\|tool=[01]') ('unexpected -SelfTest output: ' + $self.Output)

    $emptyDir = Join-Path $fixtureRoot 'empty'
    New-Item -ItemType Directory -Force -Path $emptyDir | Out-Null
    $selfEmpty = Invoke-Manager @('-SelfTest', '-Root', $emptyDir, '-Language', 'en')
    Assert (-not $selfEmpty.TimedOut) '-SelfTest on an empty folder timed out'
    Assert ($selfEmpty.Code -eq 0) ('-SelfTest on an empty folder failed: exit=' + $selfEmpty.Code + ' out=' + $selfEmpty.Output + ' err=' + $selfEmpty.Error)
    Assert ($selfEmpty.Output -match 'MANAGER_SELFTEST_OK\|layout=(source|package|installed)\|i18n=12\|locales=5\|installed=0\|active=\|tool=[01]') ('unexpected -SelfTest output for an empty folder: ' + $selfEmpty.Output)

    $listEmpty = Invoke-Manager @('-ListOnly', '-Root', $emptyDir)
    Assert (-not $listEmpty.TimedOut) '-ListOnly on an empty folder timed out'
    Assert ($listEmpty.Code -eq 0) ('-ListOnly on an empty folder failed: exit=' + $listEmpty.Code + ' out=' + $listEmpty.Output + ' err=' + $listEmpty.Error)
    $jsonEmpty = $listEmpty.Output | ConvertFrom-Json
    Assert (-not [bool]$jsonEmpty.installed) '-ListOnly must report an empty folder as not installed'
    Assert ([string]$jsonEmpty.active_locale -eq '') 'an uninstalled folder must not report an active locale'
    Assert (@($jsonEmpty.installed_locales).Count -eq 0) 'an uninstalled folder must not report installed languages'
    Assert ([string]$jsonEmpty.primary_action -eq 'install') ('an uninstalled folder must offer Install, got ' + [string]$jsonEmpty.primary_action)
    foreach ($entry in @($jsonEmpty.catalog.locales)) {
        Assert (-not [bool]$entry.installed) ('uninstalled folder reports installed locale ' + [string]$entry.locale)
        Assert (-not [bool]$entry.active) ('uninstalled folder reports active locale ' + [string]$entry.locale)
        Assert (-not [bool]$entry.audio_pack) ('uninstalled folder reports audio pack ' + [string]$entry.locale)
    }

    # ---------------------------------------------------------------- 6. installed copy
    Write-Host '[6/8] Installed-copy layout (no release package)'
    $instRunner = Join-Path $fixtureRoot 'installed-runner'
    $instMods = Join-Path $instRunner 'mods'
    $instMod = Join-Path $instMods 'GtaNativeSub'
    $instInstaller = Join-Path $instMod 'installer'
    $instGameExe = Join-Path $fixtureRoot 'installed-game\game_scarlett_master.exe'
    New-Item -ItemType Directory -Force -Path $instInstaller, (Join-Path $instInstaller 'manager-i18n'), (Join-Path $instMod 'data'),
        (Join-Path $instMod 'worker_assets\packs'), (Join-Path $instMod 'runtime'), (Join-Path $instMod 'tools'), (Split-Path -Parent $instGameExe) | Out-Null
    Copy-Item -LiteralPath $managerPath -Destination (Join-Path $instInstaller 'manager.ps1')
    Copy-Item -Path (Join-Path $uiDir '*.json') -Destination (Join-Path $instInstaller 'manager-i18n')
    Copy-Item -LiteralPath $catalogPath -Destination (Join-Path $instMod 'installer\languages.json')
    foreach ($name in @('discover.ps1', 'engine.ps1', 'setup.ps1', 'update.ps1', 'uninstall.ps1', 'ui.ps1')) {
        Copy-Item -LiteralPath (Join-Path $repo ('installer\' + $name)) -Destination (Join-Path $instInstaller $name)
    }
    Copy-Item -LiteralPath (Join-Path $repo 'tools\install_language.py') -Destination (Join-Path $instMod 'tools\install_language.py')
    [IO.File]::WriteAllText((Join-Path $instMod 'runtime\python.exe'), 'fixture-runtime', $utf8)
    $instConfig = @(
        '; installed-copy fixture',
        '[settings]',
        'enabled=1',
        'locale=zh-Hant',
        'database=data\zh-Hant.nsr',
        '[update]',
        'proxy='
    ) -join "`r`n"
    [IO.File]::WriteAllText((Join-Path $instMod 'config.ini'), $instConfig + "`r`n", $utf8)
    [IO.File]::WriteAllText((Join-Path $instMod 'NOTICE.txt'), ('GtaNativeSub ' + $version + "`r`n"), $utf8)
    foreach ($name in @('zh-Hans.nsr', 'zh-Hant.nsr')) {
        [IO.File]::WriteAllText((Join-Path $instMod ('data\' + $name)), 'fixture-nsr', $utf8)
    }
    foreach ($locale in @('zh-Hans', 'zh-Hant')) {
        [IO.File]::WriteAllText((Join-Path $instMod ('worker_assets\packs\gtasub_subs.' + $locale + '.pack.sqlite')), 'fixture-pack', $utf8)
    }
    [IO.File]::WriteAllText((Join-Path $instMod 'worker_assets\gtasub_subs.pack.sqlite'), 'fixture-active-pack', $utf8)
    $instManifest = [pscustomobject]@{
        name = 'GtaNativeSub'
        version = $version
        game_exe = $instGameExe
        runner_path = $instRunner
        loader_path = $instMods
    }
    [IO.File]::WriteAllText((Join-Path $instMod 'install.json'), ($instManifest | ConvertTo-Json), $utf8)
    $instManager = Join-Path $instInstaller 'manager.ps1'

    $instList = Invoke-Manager @('-ListOnly') -ScriptPath $instManager
    Assert (-not $instList.TimedOut) 'installed-copy -ListOnly timed out'
    Assert ($instList.Code -eq 0) ('installed-copy -ListOnly failed: exit=' + $instList.Code + ' out=' + $instList.Output + ' err=' + $instList.Error)
    $instJson = $instList.Output | ConvertFrom-Json
    Assert ([string]$instJson.layout -eq 'installed') ('installed copy must report layout=installed: ' + [string]$instJson.layout)
    Assert-SamePath ([string]$instJson.mod_root) $instMod 'installed-copy mod_root'
    Assert ([bool]$instJson.installed) 'installed copy must see itself as installed'
    Assert ([string]$instJson.installed_version -eq $version) ('installed-copy installed_version mismatch: ' + [string]$instJson.installed_version)
    Assert ([string]$instJson.active_locale -eq 'zh-Hant') ('installed-copy active_locale mismatch: ' + [string]$instJson.active_locale)
    Assert ((@($instJson.installed_locales) -join '|') -eq 'zh-Hans|zh-Hant') ('installed-copy installed_locales mismatch: ' + (@($instJson.installed_locales) -join ','))
    Assert-SamePath ([string]$instJson.runner_path) $instRunner 'installed-copy runner_path'
    Assert-SamePath ([string]$instJson.loader_path) $instMods 'installed-copy loader_path'
    Assert-SamePath ([string]$instJson.game_exe) $instGameExe 'installed-copy game_exe'
    Assert ([bool]$instJson.language_tool) 'installed copy must find tools\install_language.py'
    Assert ($null -ne $instJson.PSObject.Properties['package_available']) 'installed-copy -ListOnly must report package_available'
    Assert (-not [bool]$instJson.package_available) 'installed copy has no release package and must say so (update.ps1 fallback)'
    Assert ([string]$instJson.primary_action -eq 'update') ('installed copy without a package must offer Update, got ' + [string]$instJson.primary_action)
    foreach ($entry in @($instJson.catalog.locales)) {
        $code = [string]$entry.locale
        $shouldBeInstalled = ($code -eq 'zh-Hans' -or $code -eq 'zh-Hant')
        Assert ([bool]$entry.installed -eq $shouldBeInstalled) ('installed-copy ' + $code + ': installed flag mismatch')
        Assert ([bool]$entry.active -eq ($code -eq 'zh-Hant')) ('installed-copy ' + $code + ': active flag mismatch')
        Assert ([bool]$entry.audio_pack -eq $shouldBeInstalled) ('installed-copy ' + $code + ': audio_pack flag mismatch')
    }

    $instSelf = Invoke-Manager @('-SelfTest', '-Language', 'en') -ScriptPath $instManager
    Assert (-not $instSelf.TimedOut) 'installed-copy -SelfTest timed out'
    Assert ($instSelf.Code -eq 0) ('installed-copy -SelfTest failed: exit=' + $instSelf.Code + ' out=' + $instSelf.Output + ' err=' + $instSelf.Error)
    Assert ($instSelf.Output -match 'MANAGER_SELFTEST_OK\|layout=installed\|i18n=12\|locales=5\|installed=1\|active=zh-Hant\|tool=1') ('unexpected installed-copy -SelfTest output: ' + $instSelf.Output)

    # ---------------------------------------------------------------- 7. GUI smoke
    Write-Host '[7/8] WinForms smoke runs (auto-close)'
    if ($env:NSR_MANAGER_SKIP_GUI -eq '1') {
        Write-Host 'NOTE: NSR_MANAGER_SKIP_GUI=1, skipping GUI smoke runs.'
    } else {
        $gui = Invoke-Manager @('-Root', $modRoot, '-Language', 'en', '-AutoCloseMs', '1200') -Sta -ShowWindow -TimeoutSeconds 60
        Assert (-not $gui.TimedOut) ('GUI smoke (en) did not close within 60 s; a dialog may be blocking: ' + $gui.Output + ' ' + $gui.Error)
        Assert ($gui.Code -eq 0) ('GUI smoke (en) failed: exit=' + $gui.Code + ' out=' + $gui.Output + ' err=' + $gui.Error)

        $guiZh = Invoke-Manager @('-Root', $modRoot, '-Language', 'zh-Hans', '-AutoCloseMs', '900') -Sta -ShowWindow -TimeoutSeconds 60
        Assert (-not $guiZh.TimedOut) ('GUI smoke (zh-Hans) did not close within 60 s; a dialog may be blocking: ' + $guiZh.Output + ' ' + $guiZh.Error)
        Assert ($guiZh.Code -eq 0) ('GUI smoke (zh-Hans) failed: exit=' + $guiZh.Code + ' out=' + $guiZh.Output + ' err=' + $guiZh.Error)

        $guiInst = Invoke-Manager @('-Language', 'en', '-AutoCloseMs', '900') -ScriptPath $instManager -Sta -ShowWindow -TimeoutSeconds 60
        Assert (-not $guiInst.TimedOut) ('GUI smoke (installed copy) did not close within 60 s; a dialog may be blocking: ' + $guiInst.Output + ' ' + $guiInst.Error)
        Assert ($guiInst.Code -eq 0) ('GUI smoke (installed copy) failed: exit=' + $guiInst.Code + ' out=' + $guiInst.Output + ' err=' + $guiInst.Error)
    }

    Write-Host ('[8/8] Assertions passed: ' + $script:assertCount)
} catch {
    $exitCode = 1
    Write-Host ('MANAGER_TEST_FAIL: ' + $_.Exception.Message)
    try { Write-Host $_.ScriptStackTrace } catch {}
} finally {
    if (Test-Path -LiteralPath $fixtureRoot) {
        Remove-Item -LiteralPath $fixtureRoot -Recurse -Force -ErrorAction SilentlyContinue
    }
}

if ($exitCode -eq 0) {
    Write-Host 'MANAGER_TEST_OK'
} else {
    Write-Host 'MANAGER_TEST_FAILED'
}
exit $exitCode

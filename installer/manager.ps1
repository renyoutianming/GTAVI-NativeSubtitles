# manager.ps1 - multilingual WinForms subtitle manager for GtaNativeSub.
# ASCII only: every user-facing string lives in manager-i18n\<language>.json.
#
# GUI:   powershell -STA -NoProfile -ExecutionPolicy Bypass -File manager.ps1
# Tests: powershell -NoProfile -ExecutionPolicy Bypass -File manager.ps1 -SelfTest
#        powershell -NoProfile -ExecutionPolicy Bypass -File manager.ps1 -ListOnly
[CmdletBinding()]
param(
    [string]$Language,
    [switch]$SelfTest,
    [switch]$ListOnly,
    [int]$AutoCloseMs = 0,
    [string]$Root,
    [string]$RunnerPath,
    [string]$GamePath,
    [string]$SearchRoot = ''
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
try { Add-Type -AssemblyName System.Drawing -ErrorAction SilentlyContinue } catch {}

$script:InstallerDir = $PSScriptRoot
$script:ParentDir = Split-Path -Parent $PSScriptRoot
$script:CatalogPath = Join-Path $script:InstallerDir 'languages.json'
$script:UiDir = Join-Path $script:InstallerDir 'manager-i18n'
$script:UiOrder = @('zh-Hans', 'zh-Hant', 'en', 'ja', 'ko', 'ru', 'es', 'pt-BR', 'fr', 'de', 'it', 'pl')
$script:RootOverride = $Root
$script:RunnerOverride = $RunnerPath
$script:GameOverride = $GamePath
$script:SearchRoot = $SearchRoot
$script:AutoCloseMs = $AutoCloseMs
$script:Strings = @{}
$script:UiLanguage = 'en'
$script:State = $null
$script:Catalog = $null
$script:Job = $null
$script:JobTimer = $null
$script:Form = $null
$script:Busy = $false
$script:Populating = $false
$script:SelectedLocale = ''
$script:ReloadUi = $false
$script:NextUiLanguage = ''
$script:ForceClose = $false
$script:ActionButtons = @()
$script:UiLabels = @{}
$script:LogBox = $null
$script:LanguageList = $null
$script:LanguageDetails = $null
$script:ProgressLabel = $null
$script:StatusLabel = $null
$script:PrimaryButton = $null
$script:UninstallButton = $null
$script:InstallLanguageButton = $null
$script:ActivateLanguageButton = $null
$script:ImportPackButton = $null
$script:UiCombo = $null
$script:UiFont = $null
$script:UiFontBold = $null
$script:LogFont = $null
$script:PowerShellExe = 'powershell.exe'

$script:ColorBg = [System.Drawing.Color]::FromArgb(18, 18, 22)
$script:ColorPanel = [System.Drawing.Color]::FromArgb(28, 28, 34)
$script:ColorHeader = [System.Drawing.Color]::FromArgb(24, 24, 30)
$script:ColorButton = [System.Drawing.Color]::FromArgb(45, 45, 56)
$script:ColorButtonHover = [System.Drawing.Color]::FromArgb(62, 62, 78)
$script:ColorBorder = [System.Drawing.Color]::FromArgb(72, 72, 90)
$script:ColorText = [System.Drawing.Color]::FromArgb(234, 234, 240)
$script:ColorMuted = [System.Drawing.Color]::FromArgb(168, 168, 180)
$script:ColorAccent = [System.Drawing.Color]::FromArgb(124, 92, 255)
$script:ColorAccentHover = [System.Drawing.Color]::FromArgb(146, 118, 255)

# Resolve the layout. The manager runs either from a release package
# (<pkg>\installer\manager.ps1, runtime/tools under <pkg>\GtaNativeSub\) or
# from an installed mod (<mods>\GtaNativeSub\installer\manager.ps1).
$script:Layout = 'unknown'
$script:ToolDataRoot = $script:ParentDir
$packageData = Join-Path $script:ParentDir 'GtaNativeSub'
if (Test-Path -LiteralPath (Join-Path $packageData 'runtime\python.exe')) {
    $script:Layout = 'package'
    $script:ToolDataRoot = $packageData
} elseif (Test-Path -LiteralPath (Join-Path $script:ParentDir 'runtime\python.exe')) {
    $script:ToolDataRoot = $script:ParentDir
    if ((Split-Path -Leaf $script:ParentDir) -ieq 'GtaNativeSub') { $script:Layout = 'installed' }
    else { $script:Layout = 'source' }
} elseif (Test-Path -LiteralPath (Join-Path $script:ParentDir 'data\zh-Hans.nsr')) {
    $script:ToolDataRoot = $script:ParentDir
    $script:Layout = 'installed'
}
$script:PythonExe = Join-Path $script:ToolDataRoot 'runtime\python.exe'
$script:LanguageTool = Join-Path $script:ToolDataRoot 'tools\install_language.py'
$script:SetupScript = Join-Path $script:InstallerDir 'setup.ps1'
$script:UpdateScript = Join-Path $script:InstallerDir 'update.ps1'
$script:PackageInfo = $null
$script:PackageChecked = $false
$script:UninstallScript = $null
foreach ($candidate in @((Join-Path $script:InstallerDir 'uninstall.ps1'), (Join-Path $script:ParentDir 'uninstall.ps1'))) {
    if (Test-Path -LiteralPath $candidate -PathType Leaf) { $script:UninstallScript = $candidate; break }
}
$script:NoticePath = ''
foreach ($candidate in @((Join-Path $script:ToolDataRoot 'NOTICE.txt'), (Join-Path $script:ParentDir 'NOTICE.txt'), (Join-Path $packageData 'NOTICE.txt'))) {
    if (Test-Path -LiteralPath $candidate -PathType Leaf) { $script:NoticePath = $candidate; break }
}
foreach ($candidate in @((Join-Path $PSHOME 'powershell.exe'), (Join-Path $PSHOME 'pwsh.exe'))) {
    if (Test-Path -LiteralPath $candidate -PathType Leaf) { $script:PowerShellExe = $candidate; break }
}

# Installer helpers (detection only; copying/backup stays in setup/engine).
foreach ($name in @('discover.ps1', 'engine.ps1')) {
    $candidate = Join-Path $script:InstallerDir $name
    if (Test-Path -LiteralPath $candidate -PathType Leaf) { . $candidate }
}

function Format-ManagerNumber($Value) {
    return [string]::Format([System.Globalization.CultureInfo]::InvariantCulture, '{0:N0}', [double]$Value)
}

function Format-ManagerCompletion([double]$Value) {
    return [string]::Format([System.Globalization.CultureInfo]::InvariantCulture, '{0:0.##}', $Value) + '%'
}

function Format-ManagerPercentValue([double]$Value) {
    return [string]::Format([System.Globalization.CultureInfo]::InvariantCulture, '{0:0.##}', $Value)
}

function Get-ManagerCatalog {
    if (-not (Test-Path -LiteralPath $script:CatalogPath -PathType Leaf)) {
        throw ('Language catalog not found: ' + $script:CatalogPath)
    }
    $raw = [System.IO.File]::ReadAllText($script:CatalogPath, [System.Text.Encoding]::UTF8)
    return ($raw | ConvertFrom-Json)
}

function Get-ManagerUiLanguages {
    $list = New-Object 'System.Collections.Generic.List[object]'
    if (Test-Path -LiteralPath $script:UiDir -PathType Container) {
        foreach ($file in (Get-ChildItem -LiteralPath $script:UiDir -File -Filter '*.json' -ErrorAction SilentlyContinue | Sort-Object Name)) {
            $name = $file.BaseName
            try {
                $json = Get-Content -LiteralPath $file.FullName -Raw -Encoding UTF8 | ConvertFrom-Json
                if ($json.PSObject.Properties['_name']) { $name = [string]$json._name }
            } catch {}
            $list.Add([pscustomobject]@{ Code = $file.BaseName; Name = $name })
        }
    }
    $ordered = New-Object 'System.Collections.Generic.List[object]'
    foreach ($code in $script:UiOrder) {
        foreach ($item in $list) {
            if ($item.Code -ieq $code) { $ordered.Add($item) }
        }
    }
    foreach ($item in $list) {
        $seen = $false
        foreach ($existing in $ordered) { if ($existing.Code -ieq $item.Code) { $seen = $true; break } }
        if (-not $seen) { $ordered.Add($item) }
    }
    return $ordered.ToArray()
}

function Resolve-ManagerLanguage([string]$Requested) {
    $languages = @(Get-ManagerUiLanguages)
    if ($languages.Count -eq 0) { return 'en' }
    if (-not $Requested) {
        try {
            $culture = Get-UICulture
            $two = $culture.TwoLetterISOLanguageName.ToLowerInvariant()
            if ($two -eq 'zh') {
                $Requested = if ($culture.Name -match 'Hant|TW|HK|MO') { 'zh-Hant' } else { 'zh-Hans' }
            } elseif ($two -eq 'pt') {
                $Requested = 'pt-BR'
            } else {
                $Requested = $two
            }
        } catch { $Requested = 'en' }
    }
    $wanted = $Requested.Trim().ToLowerInvariant()
    $alias = @{
        'cn' = 'zh-Hans'; 'zh' = 'zh-Hans'; 'zh-cn' = 'zh-Hans'; 'zh-sg' = 'zh-Hans'; 'zh-hans-cn' = 'zh-Hans'
        'chinese' = 'zh-Hans'; 'sc' = 'zh-Hans'; 'hans' = 'zh-Hans'
        'tw' = 'zh-Hant'; 'zh-tw' = 'zh-Hant'; 'zh-hk' = 'zh-Hant'; 'hant' = 'zh-Hant'
        'br' = 'pt-BR'; 'pt' = 'pt-BR'; 'pt-br' = 'pt-BR'; 'portuguese' = 'pt-BR'
        'english' = 'en'; 'us' = 'en'; 'gb' = 'en'
        'japanese' = 'ja'; 'jp' = 'ja'; 'korean' = 'ko'; 'kr' = 'ko'; 'russian' = 'ru'
        'spanish' = 'es'; 'french' = 'fr'; 'german' = 'de'; 'italian' = 'it'; 'polish' = 'pl'
    }
    if ($alias.ContainsKey($wanted)) { $wanted = $alias[$wanted] }
    foreach ($language in $languages) { if ($language.Code -ieq $wanted) { return $language.Code } }
    foreach ($language in $languages) { if ($language.Code -ieq ($wanted -split '-')[0]) { return $language.Code } }
    return 'en'
}

function Import-ManagerStrings([string]$Code) {
    $table = @{}
    foreach ($candidate in @('en', $Code)) {
        if (-not $candidate) { continue }
        $path = Join-Path $script:UiDir ($candidate + '.json')
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { continue }
        try {
            $json = Get-Content -LiteralPath $path -Raw -Encoding UTF8 | ConvertFrom-Json
            foreach ($property in $json.PSObject.Properties) { $table[$property.Name] = [string]$property.Value }
        } catch {}
    }
    $script:Strings = $table
    $script:UiLanguage = $Code
}

function T([string]$Key) {
    $text = $null
    if ($script:Strings -and $script:Strings.ContainsKey($Key)) { $text = $script:Strings[$Key] }
    if ($null -eq $text) { $text = $Key }
    if ($args.Count -gt 0) {
        try { return [string]($text -f $args) } catch { return [string]$text }
    }
    return [string]$text
}

function Get-ManagerIniValue([string]$Path, [string]$Section, [string]$Key) {
    if (-not $Path -or -not (Test-Path -LiteralPath $Path -PathType Leaf)) { return '' }
    $current = ''
    foreach ($line in (Get-Content -LiteralPath $Path -Encoding UTF8 -ErrorAction SilentlyContinue)) {
        if ($line -match '^\s*\[\s*([^\]]+?)\s*\]\s*$') { $current = $Matches[1]; continue }
        if ($current -ieq $Section -and $line -match '^\s*([^;#\s][^=]*?)\s*=\s*(.*)$') {
            if ($Matches[1].Trim() -ieq $Key) { return $Matches[2].Trim().Trim('"') }
        }
    }
    return ''
}

function Get-ManagerPackageVersion {
    if (-not $script:NoticePath) { return '' }
    try {
        $first = Get-Content -LiteralPath $script:NoticePath -TotalCount 1 -Encoding UTF8
        if ($first -match '([0-9]+\.[0-9]+\.[0-9]+)') { return $Matches[1] }
    } catch {}
    return ''
}

function Compare-ManagerVersion([string]$A, [string]$B) {
    if (Get-Command Compare-NsrVersion -ErrorAction SilentlyContinue) { return (Compare-NsrVersion $A $B) }
    if (-not $A -and -not $B) { return 0 }
    if (-not $A) { return -1 }
    if (-not $B) { return 1 }
    $left = @($A -split '\.' | ForEach-Object { [int]$_ })
    $right = @($B -split '\.' | ForEach-Object { [int]$_ })
    for ($i = 0; $i -lt 3; $i++) {
        $l = if ($i -lt $left.Count) { $left[$i] } else { 0 }
        $r = if ($i -lt $right.Count) { $right[$i] } else { 0 }
        if ($l -ne $r) { return $l - $r }
    }
    return 0
}

function Get-ManagerDetectedEnvironment {
    $gameExe = ''
    $runnerPath = ''
    $loaderPath = ''
    $modRoot = ''
    if ($script:RootOverride) {
        $resolved = $script:RootOverride
        if (Test-Path -LiteralPath $resolved) { try { $resolved = (Resolve-Path -LiteralPath $resolved).Path } catch {} }
        $modRoot = $resolved.TrimEnd('\')
        $loaderPath = Split-Path -Parent $modRoot
        $runnerPath = Split-Path -Parent $loaderPath
        if ($script:GameOverride) { $gameExe = $script:GameOverride }
        if ($script:RunnerOverride) { $runnerPath = $script:RunnerOverride }
        $manifest = Join-Path $modRoot 'install.json'
        if (-not $gameExe -and (Test-Path -LiteralPath $manifest -PathType Leaf)) {
            try {
                $json = Get-Content -LiteralPath $manifest -Raw -Encoding UTF8 | ConvertFrom-Json
                if ($json.PSObject.Properties['game_exe'] -and $json.game_exe) { $gameExe = [string]$json.game_exe }
                if (-not $script:RunnerOverride -and $json.PSObject.Properties['runner_path'] -and $json.runner_path) { $runnerPath = [string]$json.runner_path }
                if ($json.PSObject.Properties['loader_path'] -and $json.loader_path) { $loaderPath = [string]$json.loader_path }
            } catch {}
        }
        return [pscustomobject]@{ GameExe = $gameExe; RunnerPath = $runnerPath; LoaderPath = $loaderPath; ModRoot = $modRoot }
    }
    if ($script:Layout -eq 'installed') {
        $modRoot = $script:ToolDataRoot.TrimEnd('\')
        $loaderPath = Split-Path -Parent $modRoot
        $runnerPath = Split-Path -Parent $loaderPath
        if ($script:GameOverride) { $gameExe = $script:GameOverride }
        if ($script:RunnerOverride) { $runnerPath = $script:RunnerOverride }
        $manifest = Join-Path $modRoot 'install.json'
        if (Test-Path -LiteralPath $manifest -PathType Leaf) {
            try {
                $json = Get-Content -LiteralPath $manifest -Raw -Encoding UTF8 | ConvertFrom-Json
                if (-not $script:GameOverride -and $json.PSObject.Properties['game_exe'] -and $json.game_exe) { $gameExe = [string]$json.game_exe }
                if (-not $script:RunnerOverride -and $json.PSObject.Properties['runner_path'] -and $json.runner_path) { $runnerPath = [string]$json.runner_path }
                if ($json.PSObject.Properties['loader_path'] -and $json.loader_path) { $loaderPath = [string]$json.loader_path }
            } catch {}
        }
        return [pscustomobject]@{ GameExe = $gameExe; RunnerPath = $runnerPath; LoaderPath = $loaderPath; ModRoot = $modRoot }
    }

    $games = @()
    if ($script:GameOverride) {
        $gameExe = $script:GameOverride
        $games = @([pscustomobject]@{ Exe = $gameExe; Verified = $false })
    } elseif (Get-Command Find-NsrGameCandidates -ErrorAction SilentlyContinue) {
        $spec = $null
        foreach ($profile in @((Join-Path $script:ToolDataRoot 'profiles\game_scarlett_master_6AF783D4.ini'), (Join-Path $script:ParentDir 'profiles\game_scarlett_master_6AF783D4.ini'))) {
            if (Test-Path -LiteralPath $profile -PathType Leaf) {
                try { $spec = Get-NsrProfileSpec $profile } catch {}
                break
            }
        }
        try { $games = @(Find-NsrGameCandidates -ExplicitPath '' -SearchRoot $script:SearchRoot -ProfileSpec $spec) } catch { $games = @() }
        if ($games.Count -gt 0) { $gameExe = [string]$games[0].Exe }
    }

    $runners = @()
    if ($script:RunnerOverride) {
        $targets = @()
        if (Get-Command Get-NsrLoaderTargets -ErrorAction SilentlyContinue) {
            try { $targets = @(Get-NsrLoaderTargets $script:RunnerOverride $gameExe) } catch { $targets = @() }
        }
        $runners = @([pscustomobject]@{ Path = $script:RunnerOverride; Targets = $targets })
    } elseif (Get-Command Find-NsrRunnerCandidates -ErrorAction SilentlyContinue) {
        try { $runners = @(Find-NsrRunnerCandidates -SearchRoot $script:SearchRoot -GameCandidates $games) } catch { $runners = @() }
    }

    $chosen = $null
    foreach ($runner in $runners) {
        $preferred = ''
        if (Get-Command Get-NsrPreferredLoaderPath -ErrorAction SilentlyContinue) {
            try { $preferred = [string](Get-NsrPreferredLoaderPath $runner.Path $gameExe) } catch { $preferred = '' }
        }
        if (-not $preferred) {
            $modsDir = Join-Path $runner.Path 'mods'
            if (Test-Path -LiteralPath $modsDir -PathType Container) { $preferred = $modsDir }
        }
        if (-not $preferred) { continue }
        $candidate = if ((Split-Path -Leaf $preferred) -ieq 'GtaNativeSub') { $preferred } else { Join-Path $preferred 'GtaNativeSub' }
        $entry = [pscustomobject]@{ Runner = [string]$runner.Path; Loader = $preferred; ModRoot = $candidate }
        if (-not $chosen) { $chosen = $entry }
        if ((Test-Path -LiteralPath (Join-Path $candidate 'config.ini') -PathType Leaf) -or
            (Test-Path -LiteralPath (Join-Path (Split-Path -Parent $candidate) 'GtaNativeSub.asi') -PathType Leaf)) {
            $chosen = $entry
            break
        }
    }
    if (-not $chosen -and $runners.Count -gt 0) {
        $fallbackRunner = [string]$runners[0].Path
        $fallbackLoader = Join-Path $fallbackRunner 'mods'
        $chosen = [pscustomobject]@{ Runner = $fallbackRunner; Loader = $fallbackLoader; ModRoot = (Join-Path $fallbackLoader 'GtaNativeSub') }
    }
    if ($chosen) {
        $runnerPath = $chosen.Runner
        $loaderPath = $chosen.Loader
        $modRoot = $chosen.ModRoot
        if (-not $gameExe) {
            $manifest = Join-Path $modRoot 'install.json'
            if (Test-Path -LiteralPath $manifest -PathType Leaf) {
                try {
                    $json = Get-Content -LiteralPath $manifest -Raw -Encoding UTF8 | ConvertFrom-Json
                    if ($json.PSObject.Properties['game_exe'] -and $json.game_exe) { $gameExe = [string]$json.game_exe }
                } catch {}
            }
        }
    }
    return [pscustomobject]@{ GameExe = $gameExe; RunnerPath = $runnerPath; LoaderPath = $loaderPath; ModRoot = $modRoot }
}

function Get-ManagerState {
    $envInfo = Get-ManagerDetectedEnvironment
    $modRoot = [string]$envInfo.ModRoot
    $configPath = if ($modRoot) { Join-Path $modRoot 'config.ini' } else { '' }
    $installed = [bool]($modRoot -and (Test-Path -LiteralPath $configPath -PathType Leaf))
    $installedVersion = ''
    if ($installed) {
        $notice = Join-Path $modRoot 'NOTICE.txt'
        if (Test-Path -LiteralPath $notice -PathType Leaf) {
            try {
                $first = Get-Content -LiteralPath $notice -TotalCount 1 -Encoding UTF8
                if ($first -match '([0-9]+\.[0-9]+\.[0-9]+)') { $installedVersion = $Matches[1] }
            } catch {}
        }
    }
    $installedLocales = @()
    $audioPacks = @()
    $activeLocale = ''
    $proxy = ''
    if ($installed) {
        $activeLocale = Get-ManagerIniValue $configPath 'settings' 'locale'
        $proxy = Get-ManagerIniValue $configPath 'update' 'proxy'
        $dataDir = Join-Path $modRoot 'data'
        if (Test-Path -LiteralPath $dataDir -PathType Container) {
            $installedLocales = @(Get-ChildItem -LiteralPath $dataDir -File -Filter '*.nsr' -ErrorAction SilentlyContinue | ForEach-Object { $_.BaseName } | Sort-Object -Unique)
        }
        $packDir = Join-Path $modRoot 'worker_assets\packs'
        if (Test-Path -LiteralPath $packDir -PathType Container) {
            foreach ($file in (Get-ChildItem -LiteralPath $packDir -File -Filter 'gtasub_subs.*.pack.sqlite' -ErrorAction SilentlyContinue)) {
                if ($file.Name -match '^gtasub_subs\.(.+)\.pack\.sqlite$') { $audioPacks += $Matches[1] }
            }
            $audioPacks = @($audioPacks | Sort-Object -Unique)
        }
    }
    $activeAudioPack = [bool]($modRoot -and (Test-Path -LiteralPath (Join-Path $modRoot 'worker_assets\gtasub_subs.pack.sqlite') -PathType Leaf))
    $logPath = ''
    $workerLogPath = ''
    if ($modRoot) {
        $logPath = Join-Path (Split-Path -Parent $modRoot) 'GtaNativeSub.log'
        $workerLogPath = Join-Path $modRoot 'bridge_worker.log'
    }
    return [pscustomobject]@{
        Layout = $script:Layout
        GameExe = [string]$envInfo.GameExe
        RunnerPath = [string]$envInfo.RunnerPath
        LoaderPath = [string]$envInfo.LoaderPath
        ModRoot = $modRoot
        Installed = $installed
        InstalledVersion = $installedVersion
        PackageVersion = (Get-ManagerPackageVersion)
        ActiveLocale = $activeLocale
        InstalledLocales = @($installedLocales)
        AudioPacks = @($audioPacks)
        HasActiveAudioPack = $activeAudioPack
        Proxy = $proxy
        ConfigPath = $configPath
        LogPath = $logPath
        WorkerLogPath = $workerLogPath
    }
}

# The package layout carries a ready-to-install payload; an installed copy
# (<mods>\GtaNativeSub\installer\manager.ps1) does not, and updates itself
# through update.ps1 instead of setup.ps1.
function Get-ManagerPackageInfo {
    if (-not $script:PackageChecked) {
        $script:PackageChecked = $true
        $script:PackageInfo = $null
        if (Get-Command Get-NsrPackage -ErrorAction SilentlyContinue) {
            try { $script:PackageInfo = Get-NsrPackage $script:InstallerDir } catch { $script:PackageInfo = $null }
        }
    }
    return $script:PackageInfo
}

# Primary Mod button: install -> update -> repair, depending on the state.
function Get-ManagerPrimaryAction($State) {
    if (-not ($State -and $State.Installed)) { return 'install' }
    if (-not (Get-ManagerPackageInfo)) { return 'update' }
    $compare = 0
    if ($State.InstalledVersion -and $State.PackageVersion) { $compare = Compare-ManagerVersion $State.InstalledVersion $State.PackageVersion }
    # compare < 0: the package is newer than the installed copy.
    if ($compare -lt 0) { return 'update' }
    return 'repair'
}

# ------------------------------------------------------------------ UI helpers

function New-ManagerFont([double]$Size, [bool]$Bold = $false) {
    $style = if ($Bold) { [System.Drawing.FontStyle]::Bold } else { [System.Drawing.FontStyle]::Regular }
    return New-Object System.Drawing.Font('Segoe UI', [float]$Size, $style)
}

function New-ManagerLabel([string]$Text, [double]$Size = 9.5, [bool]$Bold = $false, [System.Drawing.Color]$Color = $script:ColorText) {
    $label = New-Object System.Windows.Forms.Label
    $label.Text = $Text
    $label.AutoSize = $true
    $label.ForeColor = $Color
    $label.BackColor = [System.Drawing.Color]::Transparent
    $label.Font = if ($Bold) { $script:UiFontBold } else { $script:UiFont }
    if ($Size -ne 9.5) { $label.Font = New-ManagerFont $Size $Bold }
    return $label
}

function New-ManagerValueLabel {
    $label = New-Object System.Windows.Forms.Label
    $label.AutoSize = $false
    $label.Width = 710
    $label.Height = 22
    $label.AutoEllipsis = $true
    $label.ForeColor = $script:ColorText
    $label.BackColor = [System.Drawing.Color]::Transparent
    $label.Font = $script:UiFont
    return $label
}

function New-ManagerButton([string]$Text, [bool]$Primary = $false) {
    $button = New-Object System.Windows.Forms.Button
    $button.Text = $Text
    $button.AutoSize = $true
    $button.AutoSizeMode = [System.Windows.Forms.AutoSizeMode]::GrowAndShrink
    $button.Height = 30
    $button.FlatStyle = [System.Windows.Forms.FlatStyle]::Flat
    $button.BackColor = if ($Primary) { $script:ColorAccent } else { $script:ColorButton }
    $button.ForeColor = [System.Drawing.Color]::White
    $button.FlatAppearance.BorderColor = if ($Primary) { $script:ColorAccent } else { $script:ColorBorder }
    $button.FlatAppearance.MouseOverBackColor = if ($Primary) { $script:ColorAccentHover } else { $script:ColorButtonHover }
    $button.Padding = New-Object System.Windows.Forms.Padding(8, 2, 8, 2)
    $button.Margin = New-Object System.Windows.Forms.Padding(0, 0, 8, 0)
    $button.Font = $script:UiFont
    $button.UseVisualStyleBackColor = $false
    return $button
}

function New-ManagerTabPage([string]$Text) {
    $page = New-Object System.Windows.Forms.TabPage
    $page.Text = $Text
    $page.BackColor = $script:ColorBg
    $page.ForeColor = $script:ColorText
    return $page
}

function Add-ManagerLog([string]$Text) {
    if (-not $Text) { return }
    if ($script:LogBox -and -not $script:LogBox.IsDisposed) {
        try {
            $script:LogBox.AppendText($Text.TrimEnd() + [Environment]::NewLine)
            $script:LogBox.SelectionStart = $script:LogBox.TextLength
            $script:LogBox.ScrollToCaret()
        } catch {}
    }
}

function Show-ManagerMessage([string]$Message, [bool]$Error = $false) {
    $icon = if ($Error) { [System.Windows.Forms.MessageBoxIcon]::Error } else { [System.Windows.Forms.MessageBoxIcon]::Information }
    $title = T 'error_title'
    if ($script:Form -and -not $script:Form.IsDisposed) {
        [void][System.Windows.Forms.MessageBox]::Show($script:Form, $Message, $title, [System.Windows.Forms.MessageBoxButtons]::OK, $icon)
    } else {
        Write-Host $Message
    }
}

function Confirm-Manager([string]$Message) {
    $title = T 'error_title'
    if ($script:Form -and -not $script:Form.IsDisposed) {
        $result = [System.Windows.Forms.MessageBox]::Show($script:Form, $Message, $title, [System.Windows.Forms.MessageBoxButtons]::YesNo, [System.Windows.Forms.MessageBoxIcon]::Question)
        return ($result -eq [System.Windows.Forms.DialogResult]::Yes)
    }
    return $false
}

function Show-ManagerLanguageError([string]$Key, [string]$Value) {
    $message = T $Key $Value
    Add-ManagerLog $message
    Show-ManagerMessage $message $true
}

# ------------------------------------------------------------------ state render

function Get-ManagerLanguageAudioState($State, [string]$Locale) {
    if (-not $State -or -not $State.Installed -or -not $State.ModRoot) { return $false }
    if (@($State.AudioPacks) -contains $Locale) { return $true }
    if ($State.HasActiveAudioPack -and $State.ActiveLocale -ieq $Locale) { return $true }
    return $false
}

function Get-ManagerLanguageStatus($State, $Locale) {
    if (-not $State -or -not $State.Installed) { return (T 'status_available') }
    $installed = @($State.InstalledLocales) -contains [string]$Locale.locale
    $active = ($State.ActiveLocale -ieq [string]$Locale.locale)
    if ($active) { return (T 'status_active') }
    if ($installed) {
        if (Get-ManagerLanguageAudioState $State ([string]$Locale.locale)) { return (T 'status_installed') }
        return (T 'status_installed_no_audio')
    }
    return (T 'status_available')
}

function Update-ManagerLanguageDetails {
    if (-not $script:LanguageDetails -or $script:LanguageDetails.IsDisposed) { return }
    $catalog = $script:Catalog
    $state = $script:State
    if (-not $catalog -or -not $state) { return }
    $locale = $null
    foreach ($item in @($catalog.locales)) { if ($item.locale -ieq $script:SelectedLocale) { $locale = $item; break } }
    if (-not $locale) {
        $script:LanguageDetails.Text = T 'details_hint'
        return
    }
    $r = $locale.resources
    $radio = $r.radio; $music = $r.music; $npc = $r.npc; $police = $r.police_unified
    $lines = New-Object 'System.Collections.Generic.List[string]'
    $lines.Add((T 'details_summary' ([string]$locale.native_name) ([string]$locale.locale) (Format-ManagerNumber $locale.approved) (Format-ManagerNumber $locale.total) (Format-ManagerPercentValue ([double]$locale.completion))))
    $lines.Add((T 'details_resources' (Format-ManagerNumber $radio.approved) (Format-ManagerNumber $radio.total) (Format-ManagerNumber $music.approved) (Format-ManagerNumber $music.total) (Format-ManagerNumber $npc.approved) (Format-ManagerNumber $npc.total) (Format-ManagerNumber $police.approved) (Format-ManagerNumber $police.total)))
    $missingRadio = [double]$radio.total - [double]$radio.approved
    $missingMusic = [double]$music.total - [double]$music.approved
    $missingNpc = [double]$npc.total - [double]$npc.approved
    $missingPolice = [double]$police.total - [double]$police.approved
    if (($missingRadio + $missingMusic + $missingNpc + $missingPolice) -gt 0) {
        $lines.Add((T 'details_missing' (Format-ManagerNumber $missingRadio) (Format-ManagerNumber $missingMusic) (Format-ManagerNumber $missingNpc) (Format-ManagerNumber $missingPolice)))
    } else {
        $lines.Add((T 'details_complete'))
    }
    $lines.Add($(if ($locale.music_available) { T 'details_music_yes' } else { T 'details_music_no' }))
    if ($state.Installed) {
        $installed = @($state.InstalledLocales) -contains [string]$locale.locale
        $active = ($state.ActiveLocale -ieq [string]$locale.locale)
        if ($active) { $lines.Add((T 'details_active')) }
        elseif ($installed) { $lines.Add((T 'details_installed')) }
        else { $lines.Add((T 'details_not_installed')) }
        if ($installed -and -not (Get-ManagerLanguageAudioState $state ([string]$locale.locale))) {
            $lines.Add((T 'details_no_audio_pack'))
        }
    } else {
        $lines.Add((T 'details_not_installed'))
    }
    if ($catalog.PSObject.Properties['open_locales'] -and @($catalog.open_locales).Count -gt 0) {
        $names = @($catalog.open_locales | ForEach-Object { [string]$_.native_name })
        $lines.Add((T 'details_open_locales' ($names -join ', ')))
    }
    $script:LanguageDetails.Text = ($lines -join [Environment]::NewLine)
}

function Update-ManagerLanguageButtons {
    $state = $script:State
    $hasLocale = [bool]($script:SelectedLocale)
    $installed = [bool]($state -and $state.Installed)
    $busy = [bool]$script:Busy -or [bool]$script:Job
    if ($script:InstallLanguageButton) { $script:InstallLanguageButton.Enabled = (-not $busy) -and $installed -and $hasLocale }
    if ($script:ImportPackButton) { $script:ImportPackButton.Enabled = (-not $busy) -and $installed -and $hasLocale }
    if ($script:ActivateLanguageButton) {
        $isInstalledLocale = $false
        if ($installed -and $hasLocale) { $isInstalledLocale = @($state.InstalledLocales) -contains $script:SelectedLocale }
        $script:ActivateLanguageButton.Enabled = (-not $busy) -and $installed -and $hasLocale -and $isInstalledLocale
    }
}

function Update-ManagerLanguageList {
    if (-not $script:LanguageList -or $script:LanguageList.IsDisposed) { return }
    $catalog = $script:Catalog
    if (-not $catalog) { return }
    $state = $script:State
    $script:Populating = $true
    $script:LanguageList.BeginUpdate()
    try {
        $script:LanguageList.Items.Clear()
        $selectIndex = -1
        $index = 0
        foreach ($locale in @($catalog.locales)) {
            $content = if ($locale.music_available) { T 'content_full' } else { T 'content_no_music' }
            $status = Get-ManagerLanguageStatus $state $locale
            $item = New-Object System.Windows.Forms.ListViewItem([string]$locale.native_name)
            [void]$item.SubItems.Add((Format-ManagerCompletion ([double]$locale.completion)))
            [void]$item.SubItems.Add($content)
            [void]$item.SubItems.Add($status)
            $item.Tag = $locale
            $item.ToolTipText = [string]$locale.locale
            [void]$script:LanguageList.Items.Add($item)
            if ($script:SelectedLocale -and ([string]$locale.locale -ieq $script:SelectedLocale)) { $selectIndex = $index }
            $index++
        }
        if ($selectIndex -lt 0 -and $script:LanguageList.Items.Count -gt 0) {
            $selectIndex = 0
            $script:SelectedLocale = [string]$script:LanguageList.Items[0].Tag.locale
        }
        if ($selectIndex -ge 0 -and $selectIndex -lt $script:LanguageList.Items.Count) {
            $script:LanguageList.Items[$selectIndex].Selected = $true
            $script:LanguageList.Items[$selectIndex].Focused = $true
        }
    } finally {
        $script:LanguageList.EndUpdate()
        $script:Populating = $false
    }
    Update-ManagerLanguageDetails
    Update-ManagerLanguageButtons
}

function Update-ManagerButtons {
    $state = $script:State
    $installed = [bool]($state -and $state.Installed)
    $busy = [bool]$script:Busy -or [bool]$script:Job
    foreach ($button in @($script:ActionButtons)) {
        if ($button -and -not $button.IsDisposed) { $button.Enabled = -not $busy }
    }
    if ($script:UiCombo -and -not $script:UiCombo.IsDisposed) { $script:UiCombo.Enabled = -not $busy }
    if ($script:PrimaryButton -and -not $script:PrimaryButton.IsDisposed) {
        $script:PrimaryButton.Enabled = -not $busy
        $action = Get-ManagerPrimaryAction $state
        if ($action -eq 'install') { $script:PrimaryButton.Text = T 'btn_install' }
        elseif ($action -eq 'update') { $script:PrimaryButton.Text = T 'btn_update' }
        else { $script:PrimaryButton.Text = T 'btn_repair' }
    }
    if ($script:UninstallButton -and -not $script:UninstallButton.IsDisposed) { $script:UninstallButton.Enabled = (-not $busy) -and $installed }
    Update-ManagerLanguageButtons
}

function Update-ManagerStatus {
    $state = $script:State
    if ($script:StatusLabel -and -not $script:StatusLabel.IsDisposed) {
        if ($script:Job) {
            $script:StatusLabel.Text = T 'status_working'
        } elseif ($state -and $state.Installed) {
            $current = if ($state.ActiveLocale) { $state.ActiveLocale } else { T 'none_value' }
            $version = if ($state.InstalledVersion) { $state.InstalledVersion } else { T 'none_value' }
            $script:StatusLabel.Text = T 'status_summary' $version $current
        } else {
            $script:StatusLabel.Text = T 'status_not_installed'
        }
    }
    if ($script:ProgressLabel -and -not $script:ProgressLabel.IsDisposed) {
        $script:ProgressLabel.Text = if ($script:Job) { T 'status_working' } else { T 'status_ready' }
    }
}

function Update-ManagerUi {
    if (-not $script:Form -or $script:Form.IsDisposed) { return }
    $state = $script:State
    if (-not $state) { return }
    if ($script:UiLabels['game']) { $script:UiLabels['game'].Text = if ($state.GameExe) { $state.GameExe } else { T 'not_detected' } }
    if ($script:UiLabels['runner']) { $script:UiLabels['runner'].Text = if ($state.RunnerPath) { $state.RunnerPath } else { T 'not_detected' } }
    if ($script:UiLabels['folder']) { $script:UiLabels['folder'].Text = if ($state.ModRoot) { $state.ModRoot } else { T 'not_detected' } }
    if ($script:UiLabels['installed']) { $script:UiLabels['installed'].Text = if ($state.Installed -and $state.InstalledVersion) { $state.InstalledVersion } elseif ($state.Installed) { T 'none_value' } else { T 'status_not_installed' } }
    if ($script:UiLabels['package']) { $script:UiLabels['package'].Text = if ($state.PackageVersion) { $state.PackageVersion } else { T 'not_detected' } }
    if ($script:UiLabels['current']) { $script:UiLabels['current'].Text = if ($state.Installed -and $state.ActiveLocale) { $state.ActiveLocale } else { T 'none_value' } }
    if ($script:UiLabels['installed_locales']) {
        if ($state.Installed -and @($state.InstalledLocales).Count -gt 0) { $script:UiLabels['installed_locales'].Text = (@($state.InstalledLocales) -join ', ') }
        else { $script:UiLabels['installed_locales'].Text = T 'none_value' }
    }
    if ($script:UiLabels['about_version']) { $script:UiLabels['about_version'].Text = T 'about_version' $(if ($state.PackageVersion) { $state.PackageVersion } else { T 'none_value' }) }
    if ($script:UiLabels['about_manager']) { $script:UiLabels['about_manager'].Text = T 'about_manager' $(if ($state.PackageVersion) { $state.PackageVersion } else { T 'none_value' }) }
    if ($script:UiLabels['about_upstream'] -and $script:Catalog) {
        $script:UiLabels['about_upstream'].Text = T 'about_upstream' ([string]$script:Catalog.upstream_release) ([string]$script:Catalog.generated_at)
    }
    if ($script:UiLabels['proxy']) {
        $proxyText = if ($state.Proxy) { $state.Proxy } else { T 'proxy_value_empty' }
        $script:UiLabels['proxy'].Text = T 'proxy_label' $proxyText
    }
    Update-ManagerStatus
    Update-ManagerLanguageList
    Update-ManagerButtons
}

# ------------------------------------------------------------------ job handling

function Set-ManagerBusy([bool]$Busy) {
    $script:Busy = $Busy
    Update-ManagerStatus
    Update-ManagerButtons
}

function Quote-ManagerArg([string]$Value) {
    if ($null -eq $Value) { return '""' }
    $text = [string]$Value
    return '"' + ($text -replace '"', '\"') + '"'
}

function Start-ManagerJob([string]$Kind, [string]$FilePath, [string]$Arguments, [string]$Label, [string]$Locale = '') {
    if ($script:Job) {
        Show-ManagerMessage (T 'busy') $false
        return
    }
    if (-not (Test-Path -LiteralPath $FilePath -PathType Leaf)) {
        Show-ManagerLanguageError 'language_tool_missing' $FilePath
        return
    }
    $id = [guid]::NewGuid().ToString('N')
    $outFile = Join-Path $env:TEMP ('nsr-manager-' + $id + '.out.txt')
    $errFile = Join-Path $env:TEMP ('nsr-manager-' + $id + '.err.txt')
    try {
        $process = Start-Process -FilePath $FilePath -ArgumentList $Arguments -RedirectStandardOutput $outFile -RedirectStandardError $errFile -WindowStyle Hidden -PassThru -ErrorAction Stop
    } catch {
        Show-ManagerMessage ([string]$_.Exception.Message) $true
        return
    }
    $script:Job = [pscustomobject]@{ Process = $process; Out = $outFile; Err = $errFile; Kind = $Kind; Label = $Label; Locale = $Locale }
    Set-ManagerBusy $true
    Add-ManagerLog ('== ' + $Label + ' ==')
    if ($script:JobTimer -and -not $script:JobTimer.Enabled) { $script:JobTimer.Start() }
}

function Complete-ManagerJob {
    if (-not $script:Job) { return }
    $job = $script:Job
    $process = $job.Process
    $exited = $true
    try { $exited = $process.HasExited } catch { $exited = $true }
    if (-not $exited) { return }
    if ($script:JobTimer) { $script:JobTimer.Stop() }
    $outText = ''
    $errText = ''
    try { if (Test-Path -LiteralPath $job.Out) { $outText = [System.IO.File]::ReadAllText($job.Out, [System.Text.Encoding]::UTF8) } } catch {}
    try { if (Test-Path -LiteralPath $job.Err) { $errText = [System.IO.File]::ReadAllText($job.Err, [System.Text.Encoding]::UTF8) } } catch {}
    $text = $outText.TrimEnd()
    if ($errText.Trim()) { $text = if ($text) { $text + [Environment]::NewLine + $errText.TrimEnd() } else { $errText.TrimEnd() } }
    if ($text) { Add-ManagerLog $text }
    $exitCode = 0
    try { $exitCode = [int]$process.ExitCode } catch { $exitCode = 1 }
    $script:Job = $null
    foreach ($file in @($job.Out, $job.Err)) { try { Remove-Item -LiteralPath $file -Force -ErrorAction SilentlyContinue } catch {} }
    $script:State = Get-ManagerState
    if ($exitCode -eq 0) {
        if ($job.Kind -eq 'language' -and $job.Locale) {
            $script:SelectedLocale = $job.Locale
            Add-ManagerLog (T 'language_done' $job.Locale)
        } else {
            Add-ManagerLog (T 'done_ok')
        }
    } else {
        $message = T 'done_failed' $exitCode
        Add-ManagerLog $message
    }
    Set-ManagerBusy $false
    Update-ManagerUi
    if ($exitCode -ne 0) { Show-ManagerMessage (T 'done_failed' $exitCode) $true }
}

function Update-ManagerJob {
    if (-not $script:Job) { return }
    Complete-ManagerJob
}

function Invoke-ManagerModInstall {
    if ($script:Job) { Show-ManagerMessage (T 'busy') $false; return }
    if (-not (Confirm-Manager (T 'confirm_install'))) { return }
    $package = Get-ManagerPackageInfo
    if ($package -and (Test-Path -LiteralPath $script:SetupScript -PathType Leaf)) {
        $parts = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (Quote-ManagerArg $script:SetupScript), '-Action', 'Auto', '-Yes', '-NoPause', '-Language', (Quote-ManagerArg $script:UiLanguage))
        if ($script:State.RunnerPath) { $parts += @('-RunnerPath', (Quote-ManagerArg $script:State.RunnerPath)) }
        if ($script:State.GameExe) { $parts += @('-GamePath', (Quote-ManagerArg $script:State.GameExe)) }
        Start-ManagerJob 'mod' $script:PowerShellExe ($parts -join ' ') (T 'operation_mod_install')
        return
    }
    if ($script:State.Installed -and (Test-Path -LiteralPath $script:UpdateScript -PathType Leaf)) {
        # Installed copy: no local release payload, so update.ps1 downloads and
        # applies the latest release through the package's own setup wizard.
        $parts = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (Quote-ManagerArg $script:UpdateScript), '-Yes', '-NoPause', '-Language', (Quote-ManagerArg $script:UiLanguage))
        if ($script:State.RunnerPath) { $parts += @('-RunnerPath', (Quote-ManagerArg $script:State.RunnerPath)) }
        if ($script:State.Proxy) { $parts += @('-Proxy', (Quote-ManagerArg $script:State.Proxy)) }
        Start-ManagerJob 'mod' $script:PowerShellExe ($parts -join ' ') (T 'operation_mod_install')
        return
    }
    Show-ManagerMessage ('setup.ps1 not found: ' + $script:SetupScript) $true
}

function Invoke-ManagerModUninstall {
    if ($script:Job) { Show-ManagerMessage (T 'busy') $false; return }
    if (-not ($script:State -and $script:State.Installed)) { Show-ManagerMessage (T 'status_not_installed') $false; return }
    if (-not (Confirm-Manager (T 'confirm_uninstall'))) { return }
    $parts = @()
    $file = $script:UninstallScript
    if ($file) {
        $parts = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (Quote-ManagerArg $file), '-Execute', '-Yes', '-Language', (Quote-ManagerArg $script:UiLanguage))
        if ($script:State.RunnerPath) { $parts += @('-RunnerPath', (Quote-ManagerArg $script:State.RunnerPath)) }
    } else {
        $file = $script:SetupScript
        $parts = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (Quote-ManagerArg $file), '-Action', 'Uninstall', '-Yes', '-NoPause', '-Language', (Quote-ManagerArg $script:UiLanguage))
        if ($script:State.RunnerPath) { $parts += @('-RunnerPath', (Quote-ManagerArg $script:State.RunnerPath)) }
    }
    Start-ManagerJob 'mod' $script:PowerShellExe ($parts -join ' ') (T 'operation_mod_uninstall')
}

function Get-ManagerSelectedLocale {
    if ($script:LanguageList -and -not $script:LanguageList.IsDisposed -and $script:LanguageList.SelectedItems.Count -gt 0) {
        $item = $script:LanguageList.SelectedItems[0]
        if ($item.Tag -and $item.Tag.PSObject.Properties['locale']) { return [string]$item.Tag.locale }
    }
    return $script:SelectedLocale
}

function Get-ManagerLanguageToolProblem {
    if (-not (Test-Path -LiteralPath $script:PythonExe -PathType Leaf)) { return $script:PythonExe }
    if (-not (Test-Path -LiteralPath $script:LanguageTool -PathType Leaf)) { return $script:LanguageTool }
    return ''
}

function Invoke-ManagerLanguageOperation([bool]$LocalPack) {
    if ($script:Job) { Show-ManagerMessage (T 'busy') $false; return }
    if (-not ($script:State -and $script:State.Installed)) { Show-ManagerMessage (T 'need_mod_installed') $false; return }
    $locale = Get-ManagerSelectedLocale
    if (-not $locale) { Show-ManagerMessage (T 'select_language') $false; return }
    $problem = Get-ManagerLanguageToolProblem
    if ($problem) { Show-ManagerLanguageError 'language_tool_missing' $problem; return }
    $packPath = ''
    if ($LocalPack) {
        $dialog = New-Object System.Windows.Forms.OpenFileDialog
        $dialog.Title = T 'pack_pick_title'
        $dialog.Filter = 'Language pack (*.zip)|*.zip|All files (*.*)|*.*'
        $dialog.CheckFileExists = $true
        if ($dialog.ShowDialog($script:Form) -ne [System.Windows.Forms.DialogResult]::OK) { return }
        $packPath = $dialog.FileName
        if (-not (Confirm-Manager (T 'confirm_import_pack' $locale))) { return }
    } else {
        if (-not (Confirm-Manager (T 'confirm_install_language' $locale))) { return }
    }
    $parts = @('-X', 'utf8', (Quote-ManagerArg $script:LanguageTool), '--root', (Quote-ManagerArg $script:State.ModRoot), '--locale', (Quote-ManagerArg $locale), '--catalog', (Quote-ManagerArg $script:CatalogPath), '--json')
    if ($LocalPack) {
        $parts += @('--pack', (Quote-ManagerArg $packPath))
    } else {
        # --download makes "Install / update language" rebuild an already installed locale too.
        # The tool verifies the SHA256 and reuses its cached pack when available.
        $parts += '--download'
    }
    if ($script:State.Proxy) { $parts += @('--proxy', (Quote-ManagerArg $script:State.Proxy)) }
    $parts += '--activate'
    Add-ManagerLog (T 'install_language_hint' $locale)
    Start-ManagerJob 'language' $script:PythonExe ($parts -join ' ') (T 'operation_language_install' $locale) $locale
}

function Invoke-ManagerLanguageActivate {
    if ($script:Job) { Show-ManagerMessage (T 'busy') $false; return }
    if (-not ($script:State -and $script:State.Installed)) { Show-ManagerMessage (T 'need_mod_installed') $false; return }
    $locale = Get-ManagerSelectedLocale
    if (-not $locale) { Show-ManagerMessage (T 'select_language') $false; return }
    if (-not (@($script:State.InstalledLocales) -contains $locale)) { Show-ManagerMessage (T 'details_not_installed') $false; return }
    $problem = Get-ManagerLanguageToolProblem
    if ($problem) { Show-ManagerLanguageError 'language_tool_missing' $problem; return }
    $parts = @('-X', 'utf8', (Quote-ManagerArg $script:LanguageTool), '--root', (Quote-ManagerArg $script:State.ModRoot), '--locale', (Quote-ManagerArg $locale), '--catalog', (Quote-ManagerArg $script:CatalogPath), '--activate-only', '--json')
    Add-ManagerLog (T 'operation_language_activate' $locale)
    Start-ManagerJob 'language' $script:PythonExe ($parts -join ' ') (T 'operation_language_activate' $locale) $locale
}

function Invoke-ManagerRefresh {
    if ($script:Job) { Show-ManagerMessage (T 'busy') $false; return }
    $script:State = Get-ManagerState
    Update-ManagerUi
}

function Open-ManagerPath([string]$Path, [string]$MissingKey) {
    if (-not $Path -or -not (Test-Path -LiteralPath $Path)) {
        Show-ManagerMessage (T $MissingKey $Path) $true
        return
    }
    try { Start-Process -FilePath $Path | Out-Null } catch { Show-ManagerMessage ([string]$_.Exception.Message) $true }
}

function Invoke-ManagerBrowseGame {
    if ($script:Job) { return }
    $dialog = New-Object System.Windows.Forms.OpenFileDialog
    $dialog.Title = T 'browse_game_title'
    $dialog.Filter = 'game_scarlett_master.exe|game_scarlett_master.exe|All files (*.*)|*.*'
    $dialog.CheckFileExists = $true
    if ($dialog.ShowDialog($script:Form) -eq [System.Windows.Forms.DialogResult]::OK) {
        $script:GameOverride = $dialog.FileName
        $script:State = Get-ManagerState
        Update-ManagerUi
    }
}

function Invoke-ManagerBrowseRunner {
    if ($script:Job) { return }
    $dialog = New-Object System.Windows.Forms.FolderBrowserDialog
    $dialog.Description = T 'browse_runner_title'
    if ($dialog.ShowDialog($script:Form) -eq [System.Windows.Forms.DialogResult]::OK) {
        $script:RunnerOverride = $dialog.SelectedPath
        $script:State = Get-ManagerState
        Update-ManagerUi
    }
}

function Invoke-ManagerOpenModFolder {
    if ($script:State -and $script:State.ModRoot -and (Test-Path -LiteralPath $script:State.ModRoot)) {
        Open-ManagerPath $script:State.ModRoot 'open_folder_missing'
    } else {
        Show-ManagerMessage (T 'open_folder_missing' ([string]$script:State.ModRoot)) $true
    }
}

function Invoke-ManagerOpenLog {
    if ($script:State -and $script:State.LogPath -and (Test-Path -LiteralPath $script:State.LogPath)) {
        Open-ManagerPath $script:State.LogPath 'log_missing'
    } elseif ($script:State -and $script:State.WorkerLogPath -and (Test-Path -LiteralPath $script:State.WorkerLogPath)) {
        Open-ManagerPath $script:State.WorkerLogPath 'log_missing'
    } else {
        Show-ManagerMessage (T 'log_missing' ([string]$script:State.LogPath)) $true
    }
}

function Invoke-ManagerOpenConfig {
    if ($script:State -and $script:State.ConfigPath -and (Test-Path -LiteralPath $script:State.ConfigPath)) {
        try { Start-Process -FilePath 'notepad.exe' -ArgumentList (Quote-ManagerArg $script:State.ConfigPath) | Out-Null }
        catch { Show-ManagerMessage ([string]$_.Exception.Message) $true }
    } else {
        Show-ManagerMessage (T 'open_folder_missing' ([string]$script:State.ConfigPath)) $true
    }
}

# ------------------------------------------------------------------ form build

function Build-ManagerForm {
    try { Add-Type -AssemblyName System.Windows.Forms -ErrorAction SilentlyContinue } catch {}
    [System.Windows.Forms.Application]::EnableVisualStyles()
    $script:UiFont = New-ManagerFont 9.5 $false
    $script:UiFontBold = New-ManagerFont 9.5 $true
    $script:LogFont = New-Object System.Drawing.Font('Consolas', 9)
    $script:ActionButtons = @()
    $script:UiLabels = @{}
    $script:LogBox = $null
    $script:LanguageList = $null
    $script:LanguageDetails = $null

    $form = New-Object System.Windows.Forms.Form
    $form.Text = T 'window_title'
    $form.ClientSize = New-Object System.Drawing.Size(1000, 720)
    $form.StartPosition = [System.Windows.Forms.FormStartPosition]::CenterScreen
    $form.BackColor = $script:ColorBg
    $form.ForeColor = $script:ColorText
    $form.Font = $script:UiFont
    $form.FormBorderStyle = [System.Windows.Forms.FormBorderStyle]::FixedSingle
    $form.MaximizeBox = $false
    $script:Form = $form

    $header = New-Object System.Windows.Forms.Panel
    $header.Dock = [System.Windows.Forms.DockStyle]::Top
    $header.Height = 82
    $header.BackColor = $script:ColorHeader
    $title = New-ManagerLabel (T 'window_title') 16 $true
    $title.Location = New-Object System.Drawing.Point(18, 12)
    $header.Controls.Add($title)
    $subtitle = New-ManagerLabel (T 'header_subtitle') 9.5 $false $script:ColorMuted
    $subtitle.Location = New-Object System.Drawing.Point(20, 46)
    $header.Controls.Add($subtitle)
    $script:StatusLabel = New-ManagerLabel '' 9.5 $true $script:ColorText
    $script:StatusLabel.AutoSize = $false
    $script:StatusLabel.Width = 390
    $script:StatusLabel.Height = 24
    $script:StatusLabel.AutoEllipsis = $true
    $script:StatusLabel.Location = New-Object System.Drawing.Point(320, 18)
    $header.Controls.Add($script:StatusLabel)
    $uiLabel = New-ManagerLabel (T 'language_label') 9 $false $script:ColorMuted
    $uiLabel.Location = New-Object System.Drawing.Point(735, 18)
    $header.Controls.Add($uiLabel)
    $combo = New-Object System.Windows.Forms.ComboBox
    $combo.DropDownStyle = [System.Windows.Forms.ComboBoxStyle]::DropDownList
    $combo.FlatStyle = [System.Windows.Forms.FlatStyle]::Flat
    $combo.BackColor = $script:ColorPanel
    $combo.ForeColor = $script:ColorText
    $combo.Font = $script:UiFont
    $combo.Location = New-Object System.Drawing.Point(845, 14)
    $combo.Width = 135
    $uiLanguages = @(Get-ManagerUiLanguages)
    $script:UiComboItems = $uiLanguages
    $selectedIndex = 0
    for ($i = 0; $i -lt $uiLanguages.Count; $i++) {
        [void]$combo.Items.Add($uiLanguages[$i].Name)
        if ($uiLanguages[$i].Code -ieq $script:UiLanguage) { $selectedIndex = $i }
    }
    $combo.SelectedIndex = $selectedIndex
    $combo.Add_SelectedIndexChanged({
        if ($script:Populating) { return }
        $idx = $script:UiCombo.SelectedIndex
        if ($idx -lt 0 -or $idx -ge $script:UiComboItems.Count) { return }
        $code = $script:UiComboItems[$idx].Code
        if ($code -ieq $script:UiLanguage) { return }
        $script:NextUiLanguage = $code
        $script:ReloadUi = $true
        $script:Form.Close()
    })
    $script:UiCombo = $combo
    $header.Controls.Add($combo)

    $tabs = New-Object System.Windows.Forms.TabControl
    $tabs.Dock = [System.Windows.Forms.DockStyle]::Fill
    $tabs.Font = $script:UiFont
    $tabs.BackColor = $script:ColorBg
    $tabs.ForeColor = $script:ColorText

    # ---- Mod tab
    $modPage = New-ManagerTabPage (T 'tab_mods')
    $rows = @(
        @{ Key = 'game'; Label = 'game_label' },
        @{ Key = 'runner'; Label = 'runner_label' },
        @{ Key = 'folder'; Label = 'mod_folder_label' },
        @{ Key = 'installed'; Label = 'installed_version_label' },
        @{ Key = 'package'; Label = 'package_version_label' },
        @{ Key = 'current'; Label = 'current_language_label' },
        @{ Key = 'installed_locales'; Label = 'installed_languages_label' }
    )
    $y = 16
    foreach ($row in $rows) {
        $label = New-ManagerLabel (T $row.Label) 9.5 $true $script:ColorMuted
        $label.Location = New-Object System.Drawing.Point(18, $y)
        $modPage.Controls.Add($label)
        $value = New-ManagerValueLabel
        $valueY = $y - 2
        $value.Location = New-Object System.Drawing.Point(220, $valueY)
        $modPage.Controls.Add($value)
        $script:UiLabels[$row.Key] = $value
        $y += 27
    }
    $modButtons = New-Object System.Windows.Forms.FlowLayoutPanel
    $modButtons.Location = New-Object System.Drawing.Point(16, 214)
    $modButtons.Size = New-Object System.Drawing.Size(950, 68)
    $modButtons.WrapContents = $true
    $modButtons.FlowDirection = [System.Windows.Forms.FlowDirection]::LeftToRight
    $modButtons.BackColor = $script:ColorBg
    $modPage.Controls.Add($modButtons)
    $script:PrimaryButton = New-ManagerButton (T 'btn_install') $true
    $script:PrimaryButton.Add_Click({ Invoke-ManagerModInstall })
    $modButtons.Controls.Add($script:PrimaryButton)
    $script:ActionButtons += $script:PrimaryButton
    $script:UninstallButton = New-ManagerButton (T 'btn_uninstall')
    $script:UninstallButton.Add_Click({ Invoke-ManagerModUninstall })
    $modButtons.Controls.Add($script:UninstallButton)
    $script:ActionButtons += $script:UninstallButton
    $refreshButton = New-ManagerButton (T 'btn_refresh')
    $refreshButton.Add_Click({ Invoke-ManagerRefresh })
    $modButtons.Controls.Add($refreshButton)
    $script:ActionButtons += $refreshButton
    $browseGameButton = New-ManagerButton (T 'btn_browse_game')
    $browseGameButton.Add_Click({ Invoke-ManagerBrowseGame })
    $modButtons.Controls.Add($browseGameButton)
    $script:ActionButtons += $browseGameButton
    $browseRunnerButton = New-ManagerButton (T 'btn_browse_runner')
    $browseRunnerButton.Add_Click({ Invoke-ManagerBrowseRunner })
    $modButtons.Controls.Add($browseRunnerButton)
    $script:ActionButtons += $browseRunnerButton
    $openFolderButton = New-ManagerButton (T 'btn_open_mod_folder')
    $openFolderButton.Add_Click({ Invoke-ManagerOpenModFolder })
    $modButtons.Controls.Add($openFolderButton)
    $script:ActionButtons += $openFolderButton
    $openLogButton = New-ManagerButton (T 'btn_open_log')
    $openLogButton.Add_Click({ Invoke-ManagerOpenLog })
    $modButtons.Controls.Add($openLogButton)
    $script:ActionButtons += $openLogButton
    $logLabel = New-ManagerLabel (T 'log_title') 9.5 $true $script:ColorMuted
    $logLabel.Location = New-Object System.Drawing.Point(18, 292)
    $modPage.Controls.Add($logLabel)
    $logBox = New-Object System.Windows.Forms.TextBox
    $logBox.Multiline = $true
    $logBox.ReadOnly = $true
    $logBox.ScrollBars = [System.Windows.Forms.ScrollBars]::Vertical
    $logBox.BackColor = $script:ColorPanel
    $logBox.ForeColor = $script:ColorText
    $logBox.BorderStyle = [System.Windows.Forms.BorderStyle]::FixedSingle
    $logBox.Font = $script:LogFont
    $logBox.Location = New-Object System.Drawing.Point(18, 314)
    $logBox.Size = New-Object System.Drawing.Size(946, 280)
    $logBox.Anchor = [System.Windows.Forms.AnchorStyles]::Top -bor [System.Windows.Forms.AnchorStyles]::Bottom -bor [System.Windows.Forms.AnchorStyles]::Left -bor [System.Windows.Forms.AnchorStyles]::Right
    $modPage.Controls.Add($logBox)
    $script:LogBox = $logBox
    $tabs.TabPages.Add($modPage)

    # ---- Languages tab
    $langPage = New-ManagerTabPage (T 'tab_languages')
    $hint = New-ManagerLabel (T 'languages_hint' (Format-ManagerNumber ([double]$script:Catalog.reference_total)) ([string]$script:Catalog.upstream_release)) 9 $false $script:ColorMuted
    $hint.AutoSize = $false
    $hint.Location = New-Object System.Drawing.Point(18, 14)
    $hint.Size = New-Object System.Drawing.Size(946, 40)
    $langPage.Controls.Add($hint)
    $list = New-Object System.Windows.Forms.ListView
    $list.View = [System.Windows.Forms.View]::Details
    $list.FullRowSelect = $true
    $list.HideSelection = $false
    $list.MultiSelect = $false
    $list.GridLines = $true
    $list.ShowItemToolTips = $true
    $list.BackColor = $script:ColorPanel
    $list.ForeColor = $script:ColorText
    $list.BorderStyle = [System.Windows.Forms.BorderStyle]::FixedSingle
    $list.Font = $script:UiFont
    $list.Location = New-Object System.Drawing.Point(18, 60)
    $list.Size = New-Object System.Drawing.Size(946, 246)
    $list.Anchor = [System.Windows.Forms.AnchorStyles]::Top -bor [System.Windows.Forms.AnchorStyles]::Left -bor [System.Windows.Forms.AnchorStyles]::Right
    [void]$list.Columns.Add((T 'col_language'), 190)
    [void]$list.Columns.Add((T 'col_completion'), 90)
    [void]$list.Columns.Add((T 'col_content'), 365)
    [void]$list.Columns.Add((T 'col_status'), 280)
    $list.Add_SelectedIndexChanged({
        if ($script:Populating) { return }
        $selected = Get-ManagerSelectedLocale
        if ($selected) {
            $script:SelectedLocale = $selected
            Update-ManagerLanguageDetails
            Update-ManagerLanguageButtons
        }
    })
    $langPage.Controls.Add($list)
    $script:LanguageList = $list
    $details = New-Object System.Windows.Forms.TextBox
    $details.Multiline = $true
    $details.ReadOnly = $true
    $details.ScrollBars = [System.Windows.Forms.ScrollBars]::Vertical
    $details.BackColor = $script:ColorPanel
    $details.ForeColor = $script:ColorText
    $details.BorderStyle = [System.Windows.Forms.BorderStyle]::FixedSingle
    $details.Font = $script:UiFont
    $details.Location = New-Object System.Drawing.Point(18, 318)
    $details.Size = New-Object System.Drawing.Size(946, 132)
    $details.Anchor = [System.Windows.Forms.AnchorStyles]::Top -bor [System.Windows.Forms.AnchorStyles]::Bottom -bor [System.Windows.Forms.AnchorStyles]::Left -bor [System.Windows.Forms.AnchorStyles]::Right
    $langPage.Controls.Add($details)
    $script:LanguageDetails = $details
    $langButtons = New-Object System.Windows.Forms.FlowLayoutPanel
    $langButtons.Location = New-Object System.Drawing.Point(16, 462)
    $langButtons.Size = New-Object System.Drawing.Size(950, 42)
    $langButtons.WrapContents = $true
    $langButtons.BackColor = $script:ColorBg
    $langPage.Controls.Add($langButtons)
    $script:InstallLanguageButton = New-ManagerButton (T 'btn_install_language') $true
    $script:InstallLanguageButton.Add_Click({ Invoke-ManagerLanguageOperation $false })
    $langButtons.Controls.Add($script:InstallLanguageButton)
    $script:ActionButtons += $script:InstallLanguageButton
    $script:ActivateLanguageButton = New-ManagerButton (T 'btn_activate_language')
    $script:ActivateLanguageButton.Add_Click({ Invoke-ManagerLanguageActivate })
    $langButtons.Controls.Add($script:ActivateLanguageButton)
    $script:ActionButtons += $script:ActivateLanguageButton
    $script:ImportPackButton = New-ManagerButton (T 'btn_import_pack')
    $script:ImportPackButton.Add_Click({ Invoke-ManagerLanguageOperation $true })
    $langButtons.Controls.Add($script:ImportPackButton)
    $script:ActionButtons += $script:ImportPackButton
    $langRefresh = New-ManagerButton (T 'btn_refresh')
    $langRefresh.Add_Click({ Invoke-ManagerRefresh })
    $langButtons.Controls.Add($langRefresh)
    $script:ActionButtons += $langRefresh
    $script:ProgressLabel = New-ManagerLabel (T 'status_ready') 9 $false $script:ColorMuted
    $script:ProgressLabel.AutoSize = $false
    $script:ProgressLabel.AutoEllipsis = $true
    $script:ProgressLabel.Location = New-Object System.Drawing.Point(18, 512)
    $script:ProgressLabel.Size = New-Object System.Drawing.Size(946, 24)
    $langPage.Controls.Add($script:ProgressLabel)
    $tabs.TabPages.Add($langPage)

    # ---- Settings tab
    $settingsPage = New-ManagerTabPage (T 'tab_settings')
    $sy = 18
    $heading = New-ManagerLabel (T 'settings_title') 12 $true
    $heading.Location = New-Object System.Drawing.Point(18, $sy)
    $settingsPage.Controls.Add($heading)
    $sy += 38
    $aboutVersion = New-ManagerLabel '' 10.5 $true
    $aboutVersion.Location = New-Object System.Drawing.Point(18, $sy)
    $settingsPage.Controls.Add($aboutVersion)
    $script:UiLabels['about_version'] = $aboutVersion
    $sy += 28
    $aboutManager = New-ManagerLabel '' 9.5 $false $script:ColorMuted
    $aboutManager.Location = New-Object System.Drawing.Point(18, $sy)
    $settingsPage.Controls.Add($aboutManager)
    $script:UiLabels['about_manager'] = $aboutManager
    $sy += 30
    $aboutUpstream = New-ManagerLabel '' 9.5 $false
    $aboutUpstream.Location = New-Object System.Drawing.Point(18, $sy)
    $settingsPage.Controls.Add($aboutUpstream)
    $script:UiLabels['about_upstream'] = $aboutUpstream
    $sy += 28
    $aboutTranslations = New-ManagerLabel (T 'about_translations') 9.5 $false
    $aboutTranslations.AutoSize = $false
    $aboutTranslations.Location = New-Object System.Drawing.Point(18, $sy)
    $aboutTranslations.Size = New-Object System.Drawing.Size(946, 36)
    $settingsPage.Controls.Add($aboutTranslations)
    $sy += 42
    $aboutLicense = New-ManagerLabel (T 'about_license') 9.5 $false
    $aboutLicense.AutoSize = $false
    $aboutLicense.Location = New-Object System.Drawing.Point(18, $sy)
    $aboutLicense.Size = New-Object System.Drawing.Size(946, 36)
    $settingsPage.Controls.Add($aboutLicense)
    $sy += 46
    $proxyLabel = New-ManagerLabel '' 9.5 $true
    $proxyLabel.Location = New-Object System.Drawing.Point(18, $sy)
    $settingsPage.Controls.Add($proxyLabel)
    $script:UiLabels['proxy'] = $proxyLabel
    $sy += 26
    $proxyHint = New-ManagerLabel (T 'proxy_hint') 9 $false $script:ColorMuted
    $proxyHint.AutoSize = $false
    $proxyHint.Location = New-Object System.Drawing.Point(18, $sy)
    $proxyHint.Size = New-Object System.Drawing.Size(946, 42)
    $settingsPage.Controls.Add($proxyHint)
    $sy += 54
    $linkProject = New-Object System.Windows.Forms.LinkLabel
    $linkProject.Text = 'GitHub: github.com/renyoutianming/GTAVI-NativeSubtitles'
    $linkProject.LinkColor = $script:ColorAccent
    $linkProject.ActiveLinkColor = $script:ColorAccentHover
    $linkProject.VisitedLinkColor = $script:ColorAccent
    $linkProject.Font = $script:UiFont
    $linkProject.AutoSize = $true
    $linkProject.Location = New-Object System.Drawing.Point(18, $sy)
    $linkProject.Tag = 'https://github.com/renyoutianming/GTAVI-NativeSubtitles'
    $linkProject.Add_LinkClicked({ param($sender, $e) try { Start-Process -FilePath $sender.Tag | Out-Null } catch {} })
    $settingsPage.Controls.Add($linkProject)
    $sy += 24
    $linkTranslations = New-Object System.Windows.Forms.LinkLabel
    $linkTranslations.Text = 'LocalizationPlus: github.com/liusihang/GTAVI-LocalizationPlus-Translations'
    $linkTranslations.LinkColor = $script:ColorAccent
    $linkTranslations.ActiveLinkColor = $script:ColorAccentHover
    $linkTranslations.VisitedLinkColor = $script:ColorAccent
    $linkTranslations.Font = $script:UiFont
    $linkTranslations.AutoSize = $true
    $linkTranslations.Location = New-Object System.Drawing.Point(18, $sy)
    $linkTranslations.Tag = 'https://github.com/liusihang/GTAVI-LocalizationPlus-Translations'
    $linkTranslations.Add_LinkClicked({ param($sender, $e) try { Start-Process -FilePath $sender.Tag | Out-Null } catch {} })
    $settingsPage.Controls.Add($linkTranslations)
    $sy += 36
    $settingsButtons = New-Object System.Windows.Forms.FlowLayoutPanel
    $settingsButtons.Location = New-Object System.Drawing.Point(16, $sy)
    $settingsButtons.Size = New-Object System.Drawing.Size(950, 42)
    $settingsButtons.WrapContents = $true
    $settingsButtons.BackColor = $script:ColorBg
    $settingsPage.Controls.Add($settingsButtons)
    $openConfigButton = New-ManagerButton (T 'btn_open_config')
    $openConfigButton.Add_Click({ Invoke-ManagerOpenConfig })
    $settingsButtons.Controls.Add($openConfigButton)
    $script:ActionButtons += $openConfigButton
    $settingsFolderButton = New-ManagerButton (T 'btn_open_mod_folder')
    $settingsFolderButton.Add_Click({ Invoke-ManagerOpenModFolder })
    $settingsButtons.Controls.Add($settingsFolderButton)
    $script:ActionButtons += $settingsFolderButton
    $settingsLogButton = New-ManagerButton (T 'btn_open_log')
    $settingsLogButton.Add_Click({ Invoke-ManagerOpenLog })
    $settingsButtons.Controls.Add($settingsLogButton)
    $script:ActionButtons += $settingsLogButton
    $tabs.TabPages.Add($settingsPage)

    $form.Controls.Add($tabs)
    $form.Controls.Add($header)

    $timer = New-Object System.Windows.Forms.Timer
    $timer.Interval = 250
    $timer.Add_Tick({ Update-ManagerJob })
    $script:JobTimer = $timer
    if ($script:AutoCloseMs -gt 0) {
        $script:AutoTimer = New-Object System.Windows.Forms.Timer
        $script:AutoTimer.Interval = [Math]::Max(200, $script:AutoCloseMs)
        $script:AutoTimer.Add_Tick({
            $script:AutoTimer.Stop()
            $script:ForceClose = $true
            if ($script:Form -and -not $script:Form.IsDisposed) { $script:Form.Close() }
        })
        $form.Add_Shown({ $script:AutoTimer.Start() })
    }
    $form.Add_FormClosing({
        param($sender, $e)
        if ($script:Job -and -not $script:ForceClose) {
            $e.Cancel = $true
            Show-ManagerMessage (T 'busy') $false
        }
    })
    $form.Add_FormClosed({
        if ($script:JobTimer) { $script:JobTimer.Stop() }
    })
    return $form
}

function Start-ManagerUi {
    if (-not $script:Catalog) { $script:Catalog = Get-ManagerCatalog }
    $script:UiLanguage = Resolve-ManagerLanguage $Language
    $script:State = Get-ManagerState
    if ($script:State.RunnerPath) { $script:RunnerOverride = $script:State.RunnerPath }
    if ($script:State.GameExe) { $script:GameOverride = $script:State.GameExe }
    if ($script:State.Installed -and $script:State.ActiveLocale) { $script:SelectedLocale = $script:State.ActiveLocale }
    while ($true) {
        $script:ReloadUi = $false
        Import-ManagerStrings $script:UiLanguage
        $form = Build-ManagerForm
        Update-ManagerUi
        [void]$form.ShowDialog()
        try { $form.Dispose() } catch {}
        if (-not $script:ReloadUi) { break }
        if ($script:NextUiLanguage) { $script:UiLanguage = $script:NextUiLanguage; $script:NextUiLanguage = '' }
    }
}

# ------------------------------------------------------------------ self test / list

function Test-ManagerI18nParity {
    $errors = New-Object 'System.Collections.Generic.List[string]'
    $files = @(Get-ChildItem -LiteralPath $script:UiDir -File -Filter '*.json' -ErrorAction SilentlyContinue)
    $expected = @('zh-Hans', 'zh-Hant', 'en', 'ja', 'ko', 'ru', 'es', 'pt-BR', 'fr', 'de', 'it', 'pl')
    $tables = @{}
    foreach ($code in $expected) {
        $path = Join-Path $script:UiDir ($code + '.json')
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { $errors.Add('missing i18n: ' + $code); continue }
        try { $tables[$code] = Get-Content -LiteralPath $path -Raw -Encoding UTF8 | ConvertFrom-Json }
        catch { $errors.Add('invalid i18n json: ' + $code); continue }
    }
    if ($tables.ContainsKey('en')) {
        $baseKeys = @($tables['en'].PSObject.Properties.Name | Sort-Object)
        $basePh = @{}
        foreach ($key in $baseKeys) {
            $basePh[$key] = @([regex]::Matches([string]$tables['en'].$key, '\{(\d+)[^}]*\}') | ForEach-Object { $_.Groups[1].Value } | Sort-Object) -join ','
        }
        foreach ($code in $expected) {
            if (-not $tables.ContainsKey($code)) { continue }
            $keys = @($tables[$code].PSObject.Properties.Name | Sort-Object)
            if (($keys -join ',') -ne ($baseKeys -join ',')) { $errors.Add('i18n key mismatch: ' + $code); continue }
            foreach ($key in $baseKeys) {
                $ph = @([regex]::Matches([string]$tables[$code].$key, '\{(\d+)[^}]*\}') | ForEach-Object { $_.Groups[1].Value } | Sort-Object) -join ','
                if ($ph -ne $basePh[$key]) { $errors.Add('i18n placeholder mismatch: ' + $code + '/' + $key) }
            }
        }
    } else {
        $errors.Add('en i18n missing')
    }
    return [pscustomobject]@{ Ok = ($errors.Count -eq 0); Errors = @($errors); Count = $files.Count }
}

function Invoke-ManagerSelfTest {
    $errors = New-Object 'System.Collections.Generic.List[string]'
    $parity = Test-ManagerI18nParity
    if (-not $parity.Ok) { foreach ($e in $parity.Errors) { $errors.Add($e) } }
    if ($parity.Count -ne 12) { $errors.Add('expected 12 i18n files, found ' + $parity.Count) }
    try { $script:Catalog = Get-ManagerCatalog } catch { $errors.Add('catalog: ' + $_.Exception.Message) }
    if ($script:Catalog) {
        if ($script:Catalog.schema -ne 1) { $errors.Add('catalog schema is not 1') }
        $locales = @($script:Catalog.locales)
        if ($locales.Count -ne 5) { $errors.Add('expected 5 available locales, found ' + $locales.Count) }
        foreach ($entry in $locales) {
            if (-not $entry.locale -or -not $entry.native_name) { $errors.Add('catalog locale is missing fields') }
            if ([double]$entry.completion -lt 0 -or [double]$entry.completion -gt 100) { $errors.Add('bad completion for ' + $entry.locale) }
        }
        foreach ($want in @('zh-Hans', 'zh-Hant', 'ru', 'ko', 'pt-BR')) {
            if (-not ($locales | Where-Object { $_.locale -ieq $want })) { $errors.Add('missing locale ' + $want) }
        }
        if (@($script:Catalog.open_locales).Count -ne 7) { $errors.Add('expected 7 open locales, found ' + @($script:Catalog.open_locales).Count) }
    }
    $script:State = Get-ManagerState
    if ($script:State.Installed) {
        if (-not $script:State.ConfigPath -or -not (Test-Path -LiteralPath $script:State.ConfigPath)) { $errors.Add('installed state has no config.ini') }
    }
    $toolOk = ((Test-Path -LiteralPath $script:PythonExe -PathType Leaf) -and (Test-Path -LiteralPath $script:LanguageTool -PathType Leaf))
    if ($errors.Count -gt 0) {
        foreach ($e in $errors) { [Console]::Out.WriteLine('SELFTEST_FAIL|' + $e) }
        return 1
    }
    [Console]::Out.WriteLine('MANAGER_SELFTEST_OK|layout=' + $script:State.Layout + '|i18n=' + $parity.Count + '|locales=' + @($script:Catalog.locales).Count + '|installed=' + $(if ($script:State.Installed) { '1' } else { '0' }) + '|active=' + [string]$script:State.ActiveLocale + '|tool=' + $(if ($toolOk) { '1' } else { '0' }))
    return 0
}

function Invoke-ManagerListOnly {
    if (-not $script:Catalog) { $script:Catalog = Get-ManagerCatalog }
    $script:State = Get-ManagerState
    $locales = @()
    foreach ($entry in @($script:Catalog.locales)) {
        $locales += [pscustomobject]@{
            locale = [string]$entry.locale
            native_name = [string]$entry.native_name
            english_name = [string]$entry.english_name
            completion = [double]$entry.completion
            approved = [int64]$entry.approved
            total = [int64]$entry.total
            music_available = [bool]$entry.music_available
            installed = (@($script:State.InstalledLocales) -contains [string]$entry.locale)
            active = ($script:State.ActiveLocale -ieq [string]$entry.locale)
            audio_pack = (Get-ManagerLanguageAudioState $script:State ([string]$entry.locale))
        }
    }
    $result = [pscustomobject]@{
        layout = [string]$script:State.Layout
        mod_root = [string]$script:State.ModRoot
        installed = [bool]$script:State.Installed
        installed_version = [string]$script:State.InstalledVersion
        package_version = [string]$script:State.PackageVersion
        active_locale = [string]$script:State.ActiveLocale
        installed_locales = @($script:State.InstalledLocales)
        game_exe = [string]$script:State.GameExe
        runner_path = [string]$script:State.RunnerPath
        loader_path = [string]$script:State.LoaderPath
        proxy = [string]$script:State.Proxy
        language_tool = [bool]((Test-Path -LiteralPath $script:PythonExe -PathType Leaf) -and (Test-Path -LiteralPath $script:LanguageTool -PathType Leaf))
        package_available = [bool](Get-ManagerPackageInfo)
        primary_action = [string](Get-ManagerPrimaryAction $script:State)
        catalog = [pscustomobject]@{
            upstream_release = [string]$script:Catalog.upstream_release
            generated_at = [string]$script:Catalog.generated_at
            reference_total = [int64]$script:Catalog.reference_total
            locales = $locales
            open_locales = @($script:Catalog.open_locales | ForEach-Object { [string]$_.locale })
        }
    }
    [Console]::Out.WriteLine(($result | ConvertTo-Json -Depth 8))
    return 0
}

# ------------------------------------------------------------------ entry point

if ($SelfTest -or $ListOnly) {
    try { [Console]::OutputEncoding = New-Object System.Text.UTF8Encoding($false) } catch {}
}

if ($SelfTest) {
    $code = Invoke-ManagerSelfTest
    exit $code
}
if ($ListOnly) {
    try { $code = Invoke-ManagerListOnly } catch { [Console]::Out.WriteLine('LIST_FAIL|' + $_.Exception.Message); exit 1 }
    exit $code
}

try {
    $script:Catalog = Get-ManagerCatalog
    Start-ManagerUi
    exit 0
} catch {
    try { Write-Host ([string]$_.Exception.Message) } catch {}
    try { Write-Host ([string]$_.ScriptStackTrace) } catch {}
    exit 1
}

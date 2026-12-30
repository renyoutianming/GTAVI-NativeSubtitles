# ui.ps1 - localised console helpers for the GtaNativeSub installer.
# ASCII only: every user-facing string lives in i18n\<language>.json and is
# read as UTF-8, so the scripts behave identically under Windows PowerShell
# 5.1 (which parses BOM-less files as the ANSI code page) and PowerShell 7.

$script:NsrUiRoot = $PSScriptRoot
$script:NsrStrings = @{}
$script:NsrLang = 'en'
$script:NsrInteractive = $true
$script:NsrLogPath = $null
$script:NsrLogWriter = $null

function Get-NsrLanguages {
    $dir = Join-Path $script:NsrUiRoot 'i18n'
    $list = @()
    if (-not (Test-Path -LiteralPath $dir -PathType Container)) { return $list }
    foreach ($file in (Get-ChildItem -LiteralPath $dir -File -Filter '*.json' -ErrorAction SilentlyContinue | Sort-Object Name)) {
        $name = $file.BaseName
        try {
            $json = Get-Content -LiteralPath $file.FullName -Raw -Encoding UTF8 | ConvertFrom-Json
            if ($json.PSObject.Properties['_name']) { $name = [string]$json._name }
        } catch {}
        $list += [pscustomobject]@{ Code = $file.BaseName; Name = $name }
    }
    return @($list)
}

function Import-NsrLanguage([string]$Code) {
    $dir = Join-Path $script:NsrUiRoot 'i18n'
    $table = @{}
    $loaded = 'en'
    foreach ($candidate in @('en', $Code)) {
        if (-not $candidate) { continue }
        $path = Join-Path $dir ($candidate + '.json')
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { continue }
        try {
            $json = Get-Content -LiteralPath $path -Raw -Encoding UTF8 | ConvertFrom-Json
            foreach ($property in $json.PSObject.Properties) { $table[$property.Name] = [string]$property.Value }
            $loaded = $candidate
        } catch {}
    }
    $script:NsrStrings = $table
    $script:NsrLang = $loaded
}

function Resolve-NsrLanguage([string]$Requested) {
    $languages = Get-NsrLanguages
    if (-not $languages) { return 'en' }
    if (-not $Requested) {
        $culture = Get-UICulture
        $two = $culture.TwoLetterISOLanguageName.ToLowerInvariant()
        if ($two -eq 'zh') {
            $Requested = if ($culture.Name -match 'Hant|TW|HK|MO') { 'zh-Hant' } else { 'zh-Hans' }
        } elseif ($two -eq 'pt') {
            $Requested = 'pt-BR'
        } else {
            $Requested = $two
        }
    }
    $wanted = $Requested.Trim().ToLowerInvariant()
    $alias = @{
        'cn' = 'zh-Hans'; 'zh' = 'zh-Hans'; 'zh-cn' = 'zh-Hans'; 'zh-sg' = 'zh-Hans'; 'zh-hans-cn' = 'zh-Hans'
        'chinese' = 'zh-Hans'; 'sc' = 'zh-Hans'; 'hans' = 'zh-Hans'
        'tw' = 'zh-Hant'; 'zh-tw' = 'zh-Hant'; 'hk' = 'zh-Hant'; 'zh-hk' = 'zh-Hant'; 'hant' = 'zh-Hant'
        'br' = 'pt-BR'; 'pt' = 'pt-BR'; 'pt-br' = 'pt-BR'; 'portuguese' = 'pt-BR'
        'english' = 'en'; 'us' = 'en'; 'gb' = 'en'
        'japanese' = 'ja'; 'jp' = 'ja'; 'korean' = 'ko'; 'kr' = 'ko'; 'russian' = 'ru'
        'spanish' = 'es'; 'french' = 'fr'; 'german' = 'de'; 'italian' = 'it'; 'polish' = 'pl'
    }
    if ($alias.ContainsKey($wanted)) { $wanted = $alias[$wanted] }
    foreach ($language in $languages) {
        if ($language.Code -ieq $wanted) { return $language.Code }
    }
    foreach ($language in $languages) {
        if ($language.Code -ieq ($wanted -split '-')[0]) { return $language.Code }
    }
    return 'en'
}

function Get-NsrLanguageName([string]$Code) {
    foreach ($language in (Get-NsrLanguages)) {
        if ($language.Code -ieq $Code) { return $language.Name }
    }
    return $Code
}

function Set-NsrConsoleEncoding {
    try {
        $utf8 = New-Object System.Text.UTF8Encoding($false)
        if ([Console]::OutputEncoding.CodePage -ne 65001) { [Console]::OutputEncoding = $utf8 }
        if (-not [Console]::IsInputRedirected -and [Console]::InputEncoding.CodePage -ne 65001) { [Console]::InputEncoding = $utf8 }
    } catch {}
}

function Initialize-NsrUi([string]$Language, [switch]$NonInteractive) {
    $script:NsrInteractive = -not $NonInteractive
    Import-NsrLanguage (Resolve-NsrLanguage $Language)
    Set-NsrConsoleEncoding
}

# Translate and format: NsrT 'key' arg1 arg2
function NsrT([string]$Key) {
    $format = $null
    if ($script:NsrStrings.ContainsKey($Key)) { $format = $script:NsrStrings[$Key] }
    if ($null -eq $format) { $format = $Key }
    if ($args.Count -eq 0) { return $format }
    return ($format -f $args)
}

function Start-NsrLog([string]$Directory) {
    try {
        if (-not (Test-Path -LiteralPath $Directory -PathType Container)) {
            New-Item -ItemType Directory -Force -Path $Directory | Out-Null
        }
        $script:NsrLogPath = Join-Path $Directory ('setup-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + $PID + '.log')
        $script:NsrLogWriter = New-Object System.IO.StreamWriter($script:NsrLogPath, $false, (New-Object System.Text.UTF8Encoding($false)))
        $script:NsrLogWriter.AutoFlush = $true
        $script:NsrLogWriter.WriteLine(('GtaNativeSub setup {0} language={1} powershell={2} interactive={3}' -f
            (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'), $script:NsrLang, $PSVersionTable.PSVersion, $script:NsrInteractive))
    } catch {
        $script:NsrLogWriter = $null
        $script:NsrLogPath = $null
    }
}

function Stop-NsrLog {
    if ($script:NsrLogWriter) {
        try { $script:NsrLogWriter.Dispose() } catch {}
    }
    $script:NsrLogWriter = $null
}

function Write-Nsr([string]$Text = '', [string]$Kind = 'Info', [switch]$NoLog) {
    $color = 'Gray'
    switch ($Kind) {
        'Title' { $color = 'White' }
        'Head' { $color = 'Cyan' }
        'Good' { $color = 'Green' }
        'Warn' { $color = 'Yellow' }
        'Bad' { $color = 'Red' }
        'Dim' { $color = 'DarkGray' }
        'Prompt' { $color = 'Cyan' }
        default { $color = 'Gray' }
    }
    if ($Kind -eq 'Title') { Write-Host ''; Write-Host ('  ' + $Text) -ForegroundColor $color }
    elseif ($Kind -eq 'Head') { Write-Host ''; Write-Host ('== ' + $Text + ' ' + ('=' * [Math]::Max(0, 62 - $Text.Length))) -ForegroundColor $color }
    else { Write-Host $Text -ForegroundColor $color }
    if (-not $NoLog -and $script:NsrLogWriter) {
        try { $script:NsrLogWriter.WriteLine($Text) } catch {}
    }
}

function Write-NsrPair([string]$Label, [string]$Value, [string]$Kind = 'Info') {
    $pad = [Math]::Max(1, 18 - $Label.Length)
    Write-Nsr ('  ' + $Label + (' ' * $pad) + $Value) $Kind
}

# Prints numbered options and returns the chosen index, $DefaultIndex when the
# user presses Enter, or -1 when the cancel option (0) is picked.
function Read-NsrChoice([string]$Prompt, [object[]]$Options, [int]$DefaultIndex = 0, [string]$CancelLabel = '', [switch]$SkipLog) {
    if (-not $Options -or $Options.Count -eq 0) { return -1 }
    if ($DefaultIndex -lt 0 -or $DefaultIndex -ge $Options.Count) { $DefaultIndex = 0 }
    Write-Nsr '' -NoLog
    if ($Prompt) { Write-Nsr $Prompt 'Head' -NoLog:$SkipLog }
    for ($i = 0; $i -lt $Options.Count; $i++) {
        $label = if ($Options[$i] -is [string]) { [string]$Options[$i] } else { [string]$Options[$i].Label }
        $detail = ''
        if ($Options[$i] -isnot [string]) { $detail = [string]$Options[$i].Detail }
        $mark = if ($i -eq $DefaultIndex) { '*' } else { ' ' }
        $line = '  {0} {1}. {2}' -f $mark, ($i + 1), $label
        if ($detail) { $line += '   ' + $detail }
        Write-Nsr $line -NoLog:$SkipLog
    }
    if ($CancelLabel) { Write-Nsr ('    0. ' + $CancelLabel) 'Dim' -NoLog:$SkipLog }
    if (-not $script:NsrInteractive) { throw (NsrT 'need_decision') }
    $hint = NsrT 'choose' ($DefaultIndex + 1)
    while ($true) {
        $raw = (Read-Host $hint).Trim()
        if ($raw -eq '') { return $DefaultIndex }
        if ($raw -eq '0' -and $CancelLabel) { return -1 }
        $number = 0
        if ([int]::TryParse($raw, [ref]$number) -and $number -ge 1 -and $number -le $Options.Count) { return $number - 1 }
    }
}

function Read-NsrYesNo([string]$Prompt, [bool]$Default = $true) {
    Write-Nsr '' -NoLog
    $hint = [string](NsrT 'confirm')
    $line = $Prompt
    if (-not $Prompt.EndsWith($hint)) { $line += '  ' + $hint }
    Write-Nsr $line 'Prompt' -NoLog
    if (-not $script:NsrInteractive) { return $Default }
    $yes = @((NsrT 'answer_yes').ToLowerInvariant() -split '\s+' | Where-Object { $_ })
    $no = @((NsrT 'answer_no').ToLowerInvariant() -split '\s+' | Where-Object { $_ })
    while ($true) {
        $raw = (Read-Host).Trim().ToLowerInvariant()
        if ($raw -eq '') { return $Default }
        if ($yes -contains $raw) { return $true }
        if ($no -contains $raw) { return $false }
    }
}

function Show-NsrFolderDialog([string]$Description) {
    try {
        Add-Type -AssemblyName System.Windows.Forms
        $dialog = New-Object System.Windows.Forms.FolderBrowserDialog
        $dialog.Description = $Description
        $dialog.ShowNewFolderButton = $false
        $owner = New-Object System.Windows.Forms.Form
        $owner.TopMost = $true
        $result = $dialog.ShowDialog($owner)
        $owner.Dispose()
        if ($result -eq [System.Windows.Forms.DialogResult]::OK) { return $dialog.SelectedPath }
    } catch {
        Write-Nsr (NsrT 'browse_failed') 'Warn'
    }
    return $null
}

# Asks for a folder either by typing, by pasting a path or through the
# system folder dialog. Returns $null when cancelled.
function Read-NsrPath([string]$Prompt, [string]$DialogTitle, [string]$BrowseLabel, [string]$TypeLabel) {
    if (-not $script:NsrInteractive) { throw (NsrT 'need_decision') }
    Write-Nsr '' -NoLog
    Write-Nsr $Prompt 'Head' -NoLog
    Write-Nsr ('  B = ' + $BrowseLabel) 'Dim' -NoLog
    Write-Nsr ('  T = ' + $TypeLabel) 'Dim' -NoLog
    $raw = (Read-Host).Trim()
    if ($raw -match '^(?i)b$') { return (Show-NsrFolderDialog $DialogTitle) }
    if ($raw -match '^(?i)t$') { $raw = (Read-Host (NsrT 'path_prompt')).Trim() }
    $raw = $raw.Trim('"').Trim()
    if ($raw -eq '') { return $null }
    return $raw
}

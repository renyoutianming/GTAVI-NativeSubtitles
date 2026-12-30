# update.ps1 - standalone updater for GtaNativeSub.
#
# Works from three places:
#   - the release package root (Update.bat -> installer\update.ps1)
#   - inside an installed mod folder (<loader>\GtaNativeSub\update.bat)
#   - on its own, next to a copy of ui.ps1 / discover.ps1 and i18n\ (the small
#     "updater only" download from the release page)
#
# It asks GitHub for the latest release, compares it with the installed
# version, downloads the release ZIP (about 240 MB) with progress display,
# verifies its SHA-256 against the digest GitHub publishes, and then starts
# the package's own setup wizard, which does the verified backup, keeps
# config.ini and writes the new files.
#
# GitHub is hard to reach from some networks. A proxy can be given with
#   Update.bat -Proxy http://127.0.0.1:7890
# or through the HTTPS_PROXY / HTTP_PROXY / ALL_PROXY environment variables.
# Without any of these the Windows system proxy is used.
#
#   -Check         only show the latest version and whether an update exists
#   -DownloadOnly  download and verify now, install later with -Apply
#   -Apply         install a package that was downloaded earlier
#   -All           update every installed copy (default: one, chosen by you)
#
# All user-facing text comes from i18n\<language>.json (keys upd_*); when that
# folder is missing a built-in English table is used. This file is ASCII only
# so Windows PowerShell 5.1 parses it identically to PowerShell 7.
[CmdletBinding()]
param(
    [string]$Proxy,
    [string]$ApiBase = 'https://api.github.com',
    [string]$RunnerPath,
    [string]$LoaderDirectory,
    [string]$Language,
    [switch]$Check,
    [switch]$DownloadOnly,
    [switch]$Apply,
    [switch]$All,
    [switch]$Yes,
    [switch]$NoPause
)

$ErrorActionPreference = 'Stop'
$script:UpdRepo = 'renyoutianming/GTAVI-NativeSubtitles'
$script:UpdHosts = @('github.com', 'objects.githubusercontent.com', 'release-assets.githubusercontent.com')
$script:UpdDownloadDir = Join-Path $env:LOCALAPPDATA 'GtaNativeSub\updates'
if ($env:NSR_UPDATE_DIR) { $script:UpdDownloadDir = $env:NSR_UPDATE_DIR }

# Built-in English fallback, used only when i18n\en.json is not next to this file.
$script:UpdFallback = @{
    upd_title = 'GtaNativeSub updater'
    upd_checking = 'Checking the latest release on GitHub...'
    upd_latest = 'Latest release: {0} (published {1})'
    upd_installed = 'Installed: {0} in {1}'
    upd_no_install = 'No GtaNativeSub installation was found. The latest release will be downloaded and the setup wizard will start.'
    upd_up_to_date = '{0} is already the latest version. Nothing to download.'
    upd_available = 'Update available: {0} -> {1}'
    upd_proxy = 'Using proxy: {0}'
    upd_proxy_system = 'Proxy: none specified (the Windows system proxy and HTTPS_PROXY are used when set)'
    upd_download = 'Downloading {0} ({1:N0} MB) from GitHub...'
    upd_downloaded = 'Downloaded and verified: {0}'
    upd_verify_fail = 'The downloaded file does not match the SHA-256 published on GitHub. It was deleted; please run the updater again.'
    upd_offline = 'Cannot reach GitHub ({0}). If GitHub is blocked on your network, use a proxy: Update.bat -Proxy http://127.0.0.1:7890'
    upd_download_only = 'The package is saved in {0}. Close the game and run Update.bat -Apply to install it.'
    upd_game_running = 'The game is running. The package was downloaded; close the game and run Update.bat -Apply.'
    upd_apply_missing = 'No downloaded package for version {0} was found. Run Update.bat without -Apply first.'
    upd_applying = 'Starting the setup of version {0}...'
    upd_done = 'Update finished.'
    upd_failed = 'The setup ended with exit code {0}. Details: {1}\GtaNativeSub\logs'
    upd_bad_url = 'Refusing to download from an unexpected address: {0}'
    upd_bad_proxy = 'Unsupported proxy address ({0}). Use http://host:port or https://host:port.'
    upd_apply_offline = 'GitHub is unreachable; installing the newest package that was downloaded earlier.'
    upd_press_enter = 'Press Enter to close'
    upd_usage = 'Usage: Update.bat [-Proxy http://127.0.0.1:7890] [-Check] [-DownloadOnly] [-Apply] [-All] [-RunnerPath <folder>] [-LoaderDirectory <name>] [-Language en|zh-Hans|...]'
}

function T([string]$Key) {
    $format = $null
    if ($script:UpdStrings.ContainsKey($Key)) { $format = $script:UpdStrings[$Key] }
    if (-not $format -and $script:UpdFallback.ContainsKey($Key)) { $format = $script:UpdFallback[$Key] }
    if (-not $format) { $format = $Key }
    if ($args.Count -eq 0) { return $format }
    return ($format -f $args)
}

function Say([string]$Text, [string]$Color = 'Gray') {
    if ($script:UpdLogWriter) { $script:UpdLogWriter.WriteLine($Text) }
    Write-Host $Text -ForegroundColor $Color
}

function Fail([string]$Text) {
    Say $Text 'Red'
    $script:UpdExit = 1
}

function Pause-BeforeExit {
    if ($NoPause -or $Yes -or [Console]::IsInputRedirected) { return }
    try {
        Write-Host ''
        [void](Read-Host (T 'upd_press_enter'))
    } catch {}
}

# ---- language / strings ----------------------------------------------------
$script:UpdStrings = @{}
$script:UpdDiscover = $false
$script:UpdLang = 'en'
$uiScript = Join-Path $PSScriptRoot 'ui.ps1'
if (Test-Path -LiteralPath (Join-Path $PSScriptRoot 'i18n') -PathType Container) {
    if (-not (Test-Path -LiteralPath $uiScript -PathType Leaf)) {
        throw 'ui.ps1 is missing next to update.ps1; keep the installer folder together.'
    }
    . $uiScript
    try {
        $utf8 = New-Object System.Text.UTF8Encoding($false)
        if ([Console]::OutputEncoding.CodePage -ne 65001) { [Console]::OutputEncoding = $utf8 }
    } catch {}
    Import-NsrLanguage (Resolve-NsrLanguage $Language)
    $script:UpdStrings = $script:NsrStrings
    $script:UpdLang = $script:NsrLang
}
$discoverScript = Join-Path $PSScriptRoot 'discover.ps1'
if (Test-Path -LiteralPath $discoverScript -PathType Leaf) {
    . $discoverScript
    $script:UpdDiscover = $true
}
$script:UpdLogWriter = $null
if (Get-Command Start-NsrLog -ErrorAction SilentlyContinue) {
    try {
        Start-NsrLog (Join-Path $env:LOCALAPPDATA 'GtaNativeSub\logs')
        $script:UpdLogWriter = $script:NsrLogWriter
    } catch {}
}

function Get-UpdVersion([string]$Text) {
    if ($Text -match '(\d+)\.(\d+)\.(\d+)') { return [version]('{0}.{1}.{2}' -f $Matches[1], $Matches[2], $Matches[3]) }
    return $null
}

function Get-UpdInstalls {
    $list = New-Object 'System.Collections.Generic.List[object]'
    $seen = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)
    function Add-Install([string]$Loader) {
        if (-not $Loader) { return }
        if (-not (Test-Path -LiteralPath $Loader -PathType Container)) { return }
        $resolved = (Resolve-Path -LiteralPath $Loader).Path.TrimEnd('\')
        if (-not $seen.Add($resolved)) { return }
        $hasAsi = Test-Path -LiteralPath (Join-Path $resolved 'GtaNativeSub.asi') -PathType Leaf
        $hasManifest = Test-Path -LiteralPath (Join-Path $resolved 'GtaNativeSub\install.json') -PathType Leaf
        $hasPayload = Test-Path -LiteralPath (Join-Path $resolved 'GtaNativeSub\NOTICE.txt') -PathType Leaf
        # An install is the ASI plus its data folder (or an install record); a lone ASI file is not one.
        if (-not $hasManifest -and -not ($hasAsi -and $hasPayload)) { return }
        # An extracted release package looks the same but is not an install.
        if (-not $hasManifest -and (Test-Path -LiteralPath (Join-Path $resolved 'installer\setup.ps1') -PathType Leaf)) { return }
        $version = ''
        $notice = Join-Path $resolved 'GtaNativeSub\NOTICE.txt'
        if (Test-Path -LiteralPath $notice -PathType Leaf) {
            $first = Get-Content -LiteralPath $notice -TotalCount 1
            $parsed = Get-UpdVersion $first
            if ($parsed) { $version = $parsed.ToString() }
        }
        $list.Add([pscustomobject]@{ LoaderPath = $resolved; Version = $version })
    }
    Add-Install $RunnerPath
    # Running from <loader>\GtaNativeSub\installer\update.ps1: the loader is two levels up.
    Add-Install (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))
    if ($script:UpdDiscover) {
        foreach ($record in @(Get-NsrInstallRecords)) { Add-Install $record.LoaderPath }
        try {
            $runners = @(Find-NsrRunnerCandidates -SearchRoot '' -GameCandidates @())
            $found = Find-NsrInstallSites -RunnerCandidates $runners -SearchRoot '' -ExcludeDirs @() -BudgetSeconds 6
            foreach ($site in @($found.Sites)) { Add-Install $site.LoaderPath }
        } catch {}
    } else {
        try {
            foreach ($key in @(Get-ChildItem -LiteralPath 'HKCU:\Software\GtaNativeSub\Installs' -ErrorAction SilentlyContinue)) {
                $record = Get-ItemProperty -LiteralPath $key.PSPath -ErrorAction SilentlyContinue
                if ($record -and $record.LoaderPath) { Add-Install ([string]$record.LoaderPath) }
            }
        } catch {}
    }
    return $list.ToArray()
}

function Resolve-UpdProxy([string]$Explicit) {
    if ($Explicit) { return $Explicit.Trim() }
    foreach ($name in @('HTTPS_PROXY', 'https_proxy', 'HTTP_PROXY', 'http_proxy', 'ALL_PROXY', 'all_proxy')) {
        $value = [Environment]::GetEnvironmentVariable($name)
        if ($value) { return $value.Trim() }
    }
    return ''
}

function New-UpdClient([string]$ProxyUrl) {
    $handler = New-Object System.Net.Http.HttpClientHandler
    $handler = New-Object System.Net.Http.HttpClientHandler
    $handler.UseProxy = $true
    if ($ProxyUrl) {
        $webProxy = New-Object System.Net.WebProxy($ProxyUrl, $false)
        $webProxy.BypassProxyOnLocal = $false
        $handler.Proxy = $webProxy
    }
    $client = New-Object System.Net.Http.HttpClient($handler)
    $client.Timeout = [TimeSpan]::FromSeconds(60)
    $client.DefaultRequestHeaders.UserAgent.ParseAdd('GtaNativeSub-Updater')
    return $client
}

function Assert-UpdUrl([string]$Url) {
    $uri = $null
    if (-not ([Uri]::TryCreate($Url, [UriKind]::Absolute, [ref]$uri))) { throw (T 'upd_bad_url' $Url) }
    $allowed = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)
    foreach ($hostName in $script:UpdHosts) { [void]$allowed.Add($hostName) }
    $baseUri = [Uri]$ApiBase
    if ($baseUri.Scheme -eq 'https' -or $baseUri.IsLoopback) { [void]$allowed.Add($baseUri.Host) }
    if (-not $allowed.Contains($uri.Host)) { throw (T 'upd_bad_url' $Url) }
    if ($uri.Scheme -ne 'https' -and -not $uri.IsLoopback) { throw (T 'upd_bad_url' $Url) }
    return $uri
}

function Get-UpdRelease($Client) {
    $url = $ApiBase.TrimEnd('/') + '/repos/' + $script:UpdRepo + '/releases/latest'
    [void](Assert-UpdUrl $url)
    try {
        $json = $Client.GetStringAsync($url).GetAwaiter().GetResult()
    } catch {
        # Mark every transport failure so the caller can show the proxy hint.
        throw (New-Object System.Net.WebException($_.Exception.Message, $_.Exception))
    }
    $release = $json | ConvertFrom-Json
    $version = Get-UpdVersion ([string]$release.tag_name)
    if (-not $version) { throw ('Release tag is not a version: ' + [string]$release.tag_name) }
    $asset = $null
    foreach ($candidate in @($release.assets)) {
        $name = [string]$candidate.name
        if ($name -eq ('GtaNativeSub-' + $version + '-scarlett-6AF783D4.zip')) { $asset = $candidate; break }
    }
    if (-not $asset) {
        foreach ($candidate in @($release.assets)) {
            if ([string]$candidate.name -like '*.zip') { $asset = $candidate; break }
        }
    }
    $digest = ''
    $size = [int64]0
    $downloadUrl = ''
    $name = ''
    if ($asset) {
        $name = [string]$asset.name
        $digest = ([string]$asset.digest -replace '^sha256:', '').ToLowerInvariant()
        $size = [int64]$asset.size
        $downloadUrl = [string]$asset.browser_download_url
    }
    $published = ''
    if ($release.published_at) { $published = ([DateTime]$release.published_at).ToString('yyyy-MM-dd') }
    return [pscustomobject]@{
        Version = $version; Tag = [string]$release.tag_name; Published = $published
        Url = [string]$release.html_url; Asset = $name; Digest = $digest; Size = $size; DownloadUrl = $downloadUrl
    }
}

function Get-UpdSha256([string]$Path) {
    $sha = [System.Security.Cryptography.SHA256]::Create()
    $stream = [IO.File]::OpenRead($Path)
    try { return (([BitConverter]::ToString($sha.ComputeHash($stream))) -replace '-', '').ToLowerInvariant() }
    finally { $stream.Dispose(); $sha.Dispose() }
}

function Test-UpdPackage([string]$Path, $Release) {
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { return $false }
    if ($Release.Size -gt 0 -and (Get-Item -LiteralPath $Path).Length -ne $Release.Size) { return $false }
    if ($Release.Digest -and (Get-UpdSha256 $Path) -ne $Release.Digest) { return $false }
    return $true
}

function Save-UpdDownload($Client, $Release) {
    if (-not (Test-Path -LiteralPath $script:UpdDownloadDir -PathType Container)) {
        New-Item -ItemType Directory -Force -Path $script:UpdDownloadDir | Out-Null
    }
    $target = Join-Path $script:UpdDownloadDir $Release.Asset
    if (Test-UpdPackage $target $Release) { return $target }
    if (-not $Release.DownloadUrl) { throw 'The latest release has no downloadable ZIP asset.' }
    $uri = Assert-UpdUrl $Release.DownloadUrl
    $appending = $false
    Say (T 'upd_download' $Release.Asset ([Math]::Round($Release.Size / 1MB, 0))) 'Cyan'
    $part = $target + '.part'
    # Resume an interrupted download: ask GitHub for the remaining bytes. The final
    # size and SHA-256 are verified below either way, so a stale .part is harmless.
    $resumeFrom = [int64]0
    if (Test-Path -LiteralPath $part -PathType Leaf) {
        $resumeFrom = (Get-Item -LiteralPath $part).Length
        if ($Release.Size -gt 0 -and $resumeFrom -ge $Release.Size) { $resumeFrom = 0 }
    }
    if ($resumeFrom -eq 0 -and (Test-Path -LiteralPath $part)) { Remove-Item -LiteralPath $part -Force }
    $request = New-Object System.Net.Http.HttpRequestMessage ([Net.Http.HttpMethod]::Get), $uri
    if ($resumeFrom -gt 0) { $request.Headers.Range = New-Object System.Net.Http.Headers.RangeHeaderValue($resumeFrom, $null) }
    $response = $client.SendAsync($request, [Net.Http.HttpCompletionOption]::ResponseHeadersRead).GetAwaiter().GetResult()
    try {
        # Returns the response on .NET Core but void on .NET Framework: discard it.
        [void]$response.EnsureSuccessStatusCode()
        $appending = ($response.StatusCode -eq [Net.HttpStatusCode]::PartialContent) -and $resumeFrom -gt 0
        if (-not $appending) { $resumeFrom = 0 }
        $total = $response.Content.Headers.ContentLength
        if ($appending -and $total) { $total = $total + $resumeFrom }
        if (-not $total -or $total -le 0) { $total = $Release.Size }
        $source = $response.Content.ReadAsStreamAsync().GetAwaiter().GetResult()
        $file = if ($appending) { [IO.File]::Open($part, [IO.FileMode]::Append) } else { [IO.File]::Create($part) }
        $buffer = New-Object byte[] (4MB)
        $done = $resumeFrom
        $watch = [Diagnostics.Stopwatch]::StartNew()
        $lastPercent = -1
        try {
            while (($read = $source.Read($buffer, 0, $buffer.Length)) -gt 0) {
                $file.Write($buffer, 0, $read)
                $done += $read
                if ($total -gt 0) {
                    $percent = [int](($done * 100) / $total)
                    if ($percent -ne $lastPercent) {
                        $lastPercent = $percent
                        $speed = 0
                        if ($watch.Elapsed.TotalSeconds -gt 0) { $speed = [int]($done / 1KB / $watch.Elapsed.TotalSeconds) }
                        $status = '{0}%  {1:N0} / {2:N0} MB  {3:N0} KB/s' -f $percent, ($done / 1MB), ($total / 1MB), $speed
                        try { Write-Progress -Activity (T 'upd_title') -Status $status -PercentComplete $percent } catch {}
                    }
                }
            }
        } finally {
            $file.Dispose()
            $source.Dispose()
        }
        try { Write-Progress -Activity (T 'upd_title') -Completed } catch {}
    } catch {
        $response.Dispose()
        if (-not $appending -and (Test-Path -LiteralPath $part)) { Remove-Item -LiteralPath $part -Force -ErrorAction SilentlyContinue }
        if ($_.Exception -is [System.Net.WebException]) { throw }
        throw (New-Object System.Net.WebException($_.Exception.Message, $_.Exception))
    }
    $response.Dispose()
    $sizeOk = ($Release.Size -le 0) -or ((Get-Item -LiteralPath $part).Length -eq $Release.Size)
    $digestOk = (-not $Release.Digest) -or ((Get-UpdSha256 $part) -eq $Release.Digest)
    if (-not ($sizeOk -and $digestOk)) {
        Remove-Item -LiteralPath $part -Force
        if ($appending) {
            # The resumed bytes did not add up (stale or damaged .part): start over once.
            return (Save-UpdDownload $Client $Release)
        }
        throw (T 'upd_verify_fail')
    }
    Move-Item -LiteralPath $part -Destination $target -Force
    return $target
}

function Expand-UpdPackage([string]$Zip, [string]$Version) {
    $dir = Join-Path $script:UpdDownloadDir ('package-' + $Version)
    $setup = Find-UpdSetup $dir
    if ($setup) { return $setup }
    if (Test-Path -LiteralPath $dir) { Remove-Item -LiteralPath $dir -Recurse -Force }
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::ExtractToDirectory($Zip, $dir)
    $setup = Find-UpdSetup $dir
    if (-not $setup) {
        Remove-Item -LiteralPath $dir -Recurse -Force -ErrorAction SilentlyContinue
        throw 'The downloaded package does not contain installer\setup.ps1.'
    }
    return $setup
}

function Find-UpdSetup([string]$Dir) {
    if (-not (Test-Path -LiteralPath $Dir -PathType Container)) { return $null }
    $direct = Join-Path $Dir 'installer\setup.ps1'
    if (Test-Path -LiteralPath $direct -PathType Leaf) { return $direct }
    foreach ($child in @(Get-ChildItem -LiteralPath $Dir -Directory -ErrorAction SilentlyContinue)) {
        $nested = Join-Path $child.FullName 'installer\setup.ps1'
        if (Test-Path -LiteralPath $nested -PathType Leaf) { return $nested }
    }
    return $null
}

function Get-UpdLocalPackages {
    # Packages downloaded earlier, newest version first (used by -Apply when offline).
    $found = @()
    if (Test-Path -LiteralPath $script:UpdDownloadDir -PathType Container) {
        foreach ($file in @(Get-ChildItem -LiteralPath $script:UpdDownloadDir -File -Filter 'GtaNativeSub-*-scarlett-*.zip')) {
            $version = Get-UpdVersion $file.Name
            if ($version) { $found += [pscustomobject]@{ Version = $version; Path = $file.FullName } }
        }
    }
    return @($found | Sort-Object Version -Descending)
}

function Invoke-UpdSetup([string]$Setup, [string]$Action, [string]$Version, [string]$TargetLoader) {
    $host9 = (Get-Process -Id $PID).Path
    if (-not $host9) { $host9 = 'powershell.exe' }
    $setupArgs = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $Setup, '-Action', $Action, '-NoPause', '-Language', $script:UpdLang)
    if ($TargetLoader) { $setupArgs += @('-RunnerPath', $TargetLoader) }
    elseif ($RunnerPath) { $setupArgs += @('-RunnerPath', $RunnerPath) }
    if ($LoaderDirectory) { $setupArgs += @('-LoaderDirectory', $LoaderDirectory) }
    if ($Yes) { $setupArgs += '-Yes' }
    Say (T 'upd_applying' $Version) 'Cyan'
    & $host9 @setupArgs 2>&1 | ForEach-Object { Say ([string]$_) }
    return $LASTEXITCODE
}

# ---- main ------------------------------------------------------------------
$script:UpdExit = 0
$client = $null
Add-Type -AssemblyName System.Net.Http
try { [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12 } catch {}
try {
    Say ('GtaNativeSub updater  [' + $script:UpdLang + ']') 'White'
    $proxyUrl = Resolve-UpdProxy $Proxy
    if ($proxyUrl -and $proxyUrl -notmatch '^https?://') { throw (T 'upd_bad_proxy' $proxyUrl) }
    if ($proxyUrl) { Say (T 'upd_proxy' $proxyUrl) }
    elseif (-not $Check) { Say (T 'upd_proxy_system') }

    $installs = @(Get-UpdInstalls)
    foreach ($install in $installs) { Say (T 'upd_installed' $install.Version $install.LoaderPath) }
    if ($installs.Count -eq 0 -and -not $Check) { Say (T 'upd_no_install') 'Yellow' }

    $release = $null
    $client = New-UpdClient $proxyUrl
    Say (T 'upd_checking')
    try {
        $release = Get-UpdRelease $client
    } catch {
        if (-not $Apply) { throw }
        Say (T 'upd_apply_offline') 'Yellow'
    }
    if ($client) { $client.Dispose(); $client = $null }
    $client = $null

    if ($release) {
        Say (T 'upd_latest' $release.Version $release.Published)
        $needsUpdate = $installs.Count -eq 0
        foreach ($install in $installs) {
            if (-not $install.Version -or (Get-UpdVersion $install.Version) -lt $release.Version) { $needsUpdate = $true }
        }
        if (-not $needsUpdate) {
            Say (T 'upd_up_to_date' $release.Version) 'Green'
        } else {
            $versioned = @($installs | Where-Object { $_.Version })
            if ($versioned.Count -gt 0) { Say (T 'upd_available' $versioned[0].Version $release.Version) 'Green' }
        }
        if ($Check) {
            Pause-BeforeExit
            exit 0
        }
        if (-not $needsUpdate -and -not $DownloadOnly) {
            Pause-BeforeExit
            exit 0
        }
    }

    $gameRunning = $null -ne (Get-Process -Name 'game_scarlett_master' -ErrorAction SilentlyContinue)
    if (-not $release) {
        # -Apply without GitHub: use the newest package that was downloaded earlier.
        $local = @(Get-UpdLocalPackages)
        if ($local.Count -eq 0) { throw (T 'upd_apply_missing' '?') }
        $release = [pscustomobject]@{
            Version = $local[0].Version; Tag = ''; Published = ''; Url = ''; Asset = (Split-Path -Leaf $local[0].Path)
            Digest = ''; Size = (Get-Item -LiteralPath $local[0].Path).Length; DownloadUrl = ''
        }
        $installs = @(Get-UpdInstalls)
        Say (T 'upd_latest' $release.Version $release.Published)
    }

    $client = New-UpdClient $proxyUrl
    $zip = Save-UpdDownload $client $release
    $client.Dispose(); $client = $null
    Say (T 'upd_downloaded' $zip) 'Green'

    if ($DownloadOnly) {
        Say (T 'upd_download_only' $zip) 'Yellow'
    } elseif ($gameRunning) {
        Say (T 'upd_game_running') 'Yellow'
    } else {
        $setup = Expand-UpdPackage $zip $release.Version
        $action = if ($installs.Count -gt 0) { 'Update' } else { 'Install' }
        $targets = @('')
        if ($installs.Count -eq 1) { $targets = @($installs[0].LoaderPath) }
        if ($All -and $installs.Count -gt 1) { $targets = @($installs | ForEach-Object { $_.LoaderPath }) }
        foreach ($targetLoader in $targets) {
            $code = Invoke-UpdSetup $setup $action $release.Version $targetLoader
            if ($code -ne 0) { Fail (T 'upd_failed' $code $env:LOCALAPPDATA) }
        }
        if ($script:UpdExit -eq 0) { Say (T 'upd_done') 'Green' }
    }
} catch {
    $message = $_.Exception.Message
    if ($_.Exception.InnerException -and $_.Exception.InnerException.Message) { $message = $_.Exception.InnerException.Message }
    # Compare type names as text: the System.Net.Http types are not loaded before the first request.
    $typeNames = @($_.Exception.GetType().FullName)
    if ($_.Exception.InnerException) { $typeNames += $_.Exception.InnerException.GetType().FullName }
    $networkError = @($typeNames | Where-Object { $_ -match 'HttpRequestException|WebException|SocketException|OperationCanceledException|TaskCanceledException' }).Count -gt 0
    if ($networkError) { Fail (T 'upd_offline' $message) } else { Fail $message }
} finally {
    if ($client) { $client.Dispose() }
    if ($script:UpdLogWriter) { $script:UpdLogWriter.Dispose() }
}
Pause-BeforeExit
exit $script:UpdExit

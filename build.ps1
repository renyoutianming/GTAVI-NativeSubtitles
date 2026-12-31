param(
    [switch]$Test,
    [switch]$TestOnly
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$rootLong = $root
Add-Type -Namespace GtaNativeSubBuild -Name NativePath -MemberDefinition @'
[System.Runtime.InteropServices.DllImport("kernel32.dll", CharSet = System.Runtime.InteropServices.CharSet.Unicode, SetLastError = true)]
public static extern uint GetShortPathNameW(string longPath, System.Text.StringBuilder shortPath, uint capacity);
'@
$shortRoot = [System.Text.StringBuilder]::new(32768)
$shortLength = [GtaNativeSubBuild.NativePath]::GetShortPathNameW($root, $shortRoot, 32768)
if ($shortLength -gt 0 -and $shortLength -lt 32768) { $root = $shortRoot.ToString() }
$vswhere = 'C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe'
$installation = $null
if (Test-Path $vswhere) {
    $installation = (& $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)
}
if (-not $installation) {
    $candidates = @(
        'C:\Program Files\Microsoft Visual Studio\18\Community',
        'C:\Program Files\Microsoft Visual Studio\2022\Community',
        'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools'
    )
    $installation = $candidates | Where-Object { Test-Path (Join-Path $_ 'VC\Auxiliary\Build\vcvars64.bat') } | Select-Object -First 1
}
if (-not $installation) { throw 'Visual Studio C++ x64 tools were not found.' }
$vcvars = Join-Path $installation 'VC\Auxiliary\Build\vcvars64.bat'
if (-not (Test-Path $vcvars)) { throw "vcvars64.bat not found: $vcvars" }

$build = Join-Path $root '.temp\build'
$dist = Join-Path $root 'dist'
$buildLong = Join-Path $rootLong '.temp\build'
$distLong = Join-Path $rootLong 'dist'
$ansi = [System.Text.Encoding]::GetEncoding([System.Globalization.CultureInfo]::CurrentCulture.TextInfo.ANSICodePage)
New-Item -ItemType Directory -Force -Path $buildLong,$distLong | Out-Null

function Invoke-Cl([string]$responseFile) {
    $batch = Join-Path $buildLong 'invoke-cl.bat'
    $commands = @(
        '@echo off',
        ('call "' + $vcvars + '" >nul'),
        ('cd /d "' + $build + '"'),
        ('cl /nologo @"' + $responseFile + '"'),
        'exit /b %errorlevel%'
    )
    [System.IO.File]::WriteAllLines($batch, $commands, $ansi)
    & $batch
    if ($LASTEXITCODE -ne 0) { throw "C++ compilation failed with exit code $LASTEXITCODE" }
}

    $testResponse = Join-Path $build 'test.rsp'
    $testLines = @(
        '/std:c++17', '/utf-8', '/O2', '/MT', '/EHsc', '/W4',
        ('/I"' + (Join-Path $root 'src') + '"'),
        ('/Fe"' + (Join-Path $build 'test_text_index.exe') + '"'),
        ('"' + (Join-Path $root 'src\text_index.cpp') + '"'),
        ('"' + (Join-Path $root 'tests\test_text_index.cpp') + '"')
    )
    [System.IO.File]::WriteAllLines($testResponse, $testLines, $ansi)
    Invoke-Cl $testResponse
    & (Join-Path $buildLong 'test_text_index.exe') $buildLong
    if ($LASTEXITCODE -ne 0) { throw 'Text-index unit tests failed.' }

    if (-not $TestOnly) {
        $response = Join-Path $build 'plugin.rsp'
        $minhook = Join-Path $root 'third_party\minhook'
        $lines = @(
            '/std:c++17', '/utf-8', '/O2', '/MT', '/EHsc', '/W4', '/LD',
            ('/I"' + (Join-Path $root 'src') + '"'),
            ('/I"' + (Join-Path $root 'third_party\vise') + '"'),
            ('/I"' + (Join-Path $minhook 'include') + '"'),
            ('/I"' + (Join-Path $minhook 'src') + '"'),
            ('/I"' + (Join-Path $minhook 'src\hde') + '"'),
            ('/Fe"' + (Join-Path $dist 'GtaNativeSub.asi') + '"'),
            ('"' + (Join-Path $root 'src\plugin.cpp') + '"'),
            ('"' + (Join-Path $root 'src\bridge.cpp') + '"'),
            ('"' + (Join-Path $root 'src\menu.cpp') + '"'),
            ('"' + (Join-Path $root 'src\overlay.cpp') + '"'),
            ('"' + (Join-Path $root 'src\i18n.cpp') + '"'),
            ('"' + (Join-Path $root 'src\text_index.cpp') + '"'),
            ('"' + (Join-Path $root 'src\config.cpp') + '"'),
            ('"' + (Join-Path $root 'src\update.cpp') + '"'),
            ('"' + (Join-Path $minhook 'src\buffer.c') + '"'),
            ('"' + (Join-Path $minhook 'src\hook.c') + '"'),
            ('"' + (Join-Path $minhook 'src\trampoline.c') + '"'),
            ('"' + (Join-Path $minhook 'src\hde\hde64.c') + '"')
        )
        [System.IO.File]::WriteAllLines($response, $lines, $ansi)
        Invoke-Cl $response
        foreach ($extension in @('lib','exp')) {
            $generated = Join-Path $distLong ("GtaNativeSub.$extension")
            if (Test-Path $generated) { Move-Item -Force $generated (Join-Path $buildLong ("GtaNativeSub.$extension")) }
        }
        # Refresh the worker zipapp used by restricted mod managers and by the
        # --bridge-bundle integration test. Skipped in a source checkout that
        # has no git-ignored runtime/worker_assets assets.
        $bundlePython = Join-Path $rootLong 'runtime\python.exe'
        $bundleScript = Join-Path $rootLong 'tools\build_worker_bundle.py'
        $bundleAssets = Join-Path $rootLong 'worker_assets'
        $bundleOutput = Join-Path $bundleAssets 'worker_bundle.txt'
        if ((Test-Path -LiteralPath $bundlePython -PathType Leaf) -and
            (Test-Path -LiteralPath $bundleAssets -PathType Container) -and
            (Test-Path -LiteralPath $bundleScript -PathType Leaf)) {
            & $bundlePython $bundleScript --root $rootLong --output $bundleOutput
            if ($LASTEXITCODE -ne 0) { throw 'Worker bundle build failed.' }
        }
        if ($Test) {
            $integrationResponse = Join-Path $build 'integration.rsp'
            $integrationLines = @(
                '/std:c++17', '/utf-8', '/O2', '/MT', '/EHsc', '/W4',
                ('/I"' + (Join-Path $root 'third_party\vise') + '"'),
                ('/I"' + (Join-Path $minhook 'include') + '"'),
                ('/I"' + (Join-Path $minhook 'src') + '"'),
                ('/I"' + (Join-Path $minhook 'src\hde') + '"'),
                ('/Fe"' + (Join-Path $build 'test_integration.exe') + '"'),
                ('"' + (Join-Path $root 'tests\test_integration.cpp') + '"'),
                ('"' + (Join-Path $minhook 'src\buffer.c') + '"'),
                ('"' + (Join-Path $minhook 'src\hook.c') + '"'),
                ('"' + (Join-Path $minhook 'src\trampoline.c') + '"'),
                ('"' + (Join-Path $minhook 'src\hde\hde64.c') + '"')
            )
            [System.IO.File]::WriteAllLines($integrationResponse, $integrationLines, $ansi)
            Invoke-Cl $integrationResponse
            & (Join-Path $buildLong 'test_integration.exe') (Join-Path $distLong 'GtaNativeSub.asi') $buildLong
            if ($LASTEXITCODE -ne 0) { throw 'VISE native-hook integration test failed.' }
            & (Join-Path $buildLong 'test_integration.exe') (Join-Path $distLong 'GtaNativeSub.asi') $buildLong '--bad-profile'
            if ($LASTEXITCODE -ne 0) { throw 'Mismatched-build safety test failed.' }
            & (Join-Path $buildLong 'test_integration.exe') (Join-Path $distLong 'GtaNativeSub.asi') $buildLong '--subtitle-add'
            if ($LASTEXITCODE -ne 0) { throw 'subtitle_add third-argument integration test failed.' }
            & (Join-Path $buildLong 'test_integration.exe') (Join-Path $distLong 'GtaNativeSub.asi') $buildLong '--menu'
            if ($LASTEXITCODE -ne 0) { throw 'In-game settings menu integration test failed.' }
            & (Join-Path $buildLong 'test_integration.exe') (Join-Path $distLong 'GtaNativeSub.asi') $buildLong '--menu-en'
            if ($LASTEXITCODE -ne 0) { throw 'Localised settings menu integration test failed.' }
            & (Join-Path $buildLong 'test_integration.exe') (Join-Path $distLong 'GtaNativeSub.asi') $buildLong '--bridge' $rootLong
            if ($LASTEXITCODE -ne 0) { throw 'Audio caption bridge integration test failed.' }
            & (Join-Path $buildLong 'test_integration.exe') (Join-Path $distLong 'GtaNativeSub.asi') $buildLong '--bridge-bundle' $rootLong
            if ($LASTEXITCODE -ne 0) { throw 'Bundled worker fallback integration test failed.' }
            & (Join-Path $buildLong 'test_integration.exe') (Join-Path $distLong 'GtaNativeSub.asi') $buildLong '--no-manager' $rootLong
            if ($LASTEXITCODE -ne 0) { throw 'Missing subtitle manager handling test failed.' }
            & (Join-Path $buildLong 'test_integration.exe') (Join-Path $distLong 'GtaNativeSub.asi') $buildLong '--overlay-caption' $rootLong
            if ($LASTEXITCODE -ne 0) { throw 'Overlay audio caption integration test failed.' }
        }
    }

if (-not $TestOnly) {
    $binary = Join-Path $distLong 'GtaNativeSub.asi'
    $hash = Get-FileHash -Algorithm SHA256 $binary
    Write-Host ("Built {0} ({1} bytes)" -f $binary, (Get-Item $binary).Length)
    Write-Host ("SHA256 " + $hash.Hash)
}
Write-Host 'Build and tests completed.'

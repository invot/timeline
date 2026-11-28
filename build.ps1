param(
    [ValidateSet('all', 'tests', 'smoke', 'configure')][string]$Target = 'all',
    [ValidateRange(1, 65535)][int]$Jobs = 4,
    [ValidateSet('Auto', 'MSVC', 'MinGW')][string]$Toolchain = 'Auto',
    [string]$JuceDir = $env:TIMELINE_JUCE_DIR
)

$ErrorActionPreference = 'Stop'
$toolRoot = Join-Path $PSScriptRoot '../SightLine/.tools'
$bundledCmake = Join-Path $toolRoot 'cmake-3.31.6-windows-x86_64/bin/cmake.exe'
$mingw = [IO.Path]::GetFullPath((Join-Path $toolRoot 'mingw64/bin')).Replace('\', '/')
$hasMinGW = (Test-Path -LiteralPath $bundledCmake) -and (Test-Path -LiteralPath "$mingw/c++.exe")

if ($Toolchain -eq 'Auto') {
    $Toolchain = if ($hasMinGW) { 'MinGW' } else { 'MSVC' }
}

$configureArgs = @()
if ($Toolchain -eq 'MinGW') {
    if (!$hasMinGW) { throw "The bundled CMake and MinGW tools are required under $toolRoot." }
    $cmake = $bundledCmake
    $shim = (Join-Path $PSScriptRoot 'Source/platform/mingw_uia_shim.h').Replace('\', '/')
    # JUCE configures its host tools in a separate build that reads CXXFLAGS.
    $mingwFlags = "-include utility -include cstring -include cstdint -include cstdio -include `"$shim`" -static"
    $configureArgs = @(
        '-G', 'MinGW Makefiles', '-DCMAKE_BUILD_TYPE=Release',
        "-DCMAKE_C_COMPILER=$mingw/gcc.exe", "-DCMAKE_CXX_COMPILER=$mingw/c++.exe",
        "-DCMAKE_RC_COMPILER=$mingw/windres.exe", "-DCMAKE_MAKE_PROGRAM=$mingw/mingw32-make.exe",
        "-DCMAKE_CXX_FLAGS=$mingwFlags"
    )
} else {
    $cmakeCommand = Get-Command cmake.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if (!$cmakeCommand) { throw 'Install CMake 3.22 or later and add it to PATH.' }
    $cmake = $cmakeCommand.Source
    $configureArgs = @('-A', 'x64', '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded')
}

if (!$JuceDir) {
    $JuceDir = Join-Path $PSScriptRoot '.tools/JUCE-8.0.6'
    if (!(Test-Path -LiteralPath (Join-Path $JuceDir 'CMakeLists.txt'))) {
        $JuceDir = Join-Path $toolRoot 'JUCE-8.0.6'
    }
}
$JuceDir = [IO.Path]::GetFullPath($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($JuceDir))
if ($Target -ne 'tests' -and !(Test-Path -LiteralPath (Join-Path $JuceDir 'CMakeLists.txt') -PathType Leaf)) {
    throw 'JUCE 8.0.6 is required for plug-in builds. See README.md or pass -JuceDir with a JUCE source path.'
}

$buildPath = Join-Path $PSScriptRoot "build/windows-$($Toolchain.ToLowerInvariant())"
$originalPath = $env:PATH
$originalCxxFlags = $env:CXXFLAGS
$originalManifestRc = $env:SIGHTLINE_MANIFEST_RC
try {
    if ($Toolchain -eq 'MinGW') {
        $env:PATH = "$mingw;$originalPath"
        $env:CXXFLAGS = $mingwFlags
        $env:SIGHTLINE_MANIFEST_RC = (Join-Path $PSScriptRoot 'Source/platform/win_manifest.rc').Replace('\', '/')
    }

    & $cmake -S $PSScriptRoot -B $buildPath @configureArgs "-DTIMELINE_JUCE_DIR=$JuceDir"
    if ($LASTEXITCODE -ne 0) { throw "CMake configure failed ($LASTEXITCODE)." }
    if ($Target -eq 'configure') { return }

    $buildTargets = switch ($Target) {
        'tests' { '--target'; 'TimelineTests' }
        'smoke' { '--target'; 'TimelineSmoke' }
    }
    & $cmake --build $buildPath --config Release --parallel $Jobs @buildTargets
    if ($LASTEXITCODE -ne 0) { throw "Build failed ($LASTEXITCODE)." }

    if ($Target -eq 'tests') {
        $ctest = Join-Path (Split-Path $cmake) 'ctest.exe'
        & $ctest --test-dir $buildPath -C Release --output-on-failure -R '^TimelineDSP$'
        if ($LASTEXITCODE -ne 0) { throw "DSP tests failed ($LASTEXITCODE)." }
    } elseif ($Target -eq 'smoke') {
        $executableDir = if ($Toolchain -eq 'MSVC') { Join-Path $buildPath 'Release' } else { $buildPath }
        $screenshots = Join-Path $PSScriptRoot 'docs/screenshots'
        & (Join-Path $executableDir 'TimelineSmoke.exe') --snapshot (Join-Path $screenshots 'timeline.png') --snapshot-dir $screenshots
        if ($LASTEXITCODE -ne 0) { throw "Smoke checks failed ($LASTEXITCODE)." }
    } else {
        $artifacts = Join-Path $buildPath 'Timeline_artefacts/Release'
        Write-Host "VST3: $artifacts/VST3/timeline.vst3"
        Write-Host "Standalone: $artifacts/Standalone/timeline.exe"
    }
} finally {
    if ($Toolchain -eq 'MinGW') {
        $env:PATH = $originalPath
        $env:CXXFLAGS = $originalCxxFlags
        $env:SIGHTLINE_MANIFEST_RC = $originalManifestRc
    }
}

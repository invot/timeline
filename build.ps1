param(
    [ValidateSet('all','tests','smoke','configure')][string]$Target = 'all',
    [int]$Jobs = 4
)
$ErrorActionPreference = 'Stop'
$taskRoot = $PSScriptRoot
$toolRoot = Join-Path $taskRoot '..\SightLine\.tools'
$cmake = Join-Path $toolRoot 'cmake-3.31.6-windows-x86_64\bin\cmake.exe'
$mingw = (Join-Path $toolRoot 'mingw64\bin').Replace('\','/')
if (!(Test-Path -LiteralPath $cmake)) { throw "CMake missing: $cmake" }
if (!(Test-Path -LiteralPath "$mingw\c++.exe")) { throw "MinGW missing: $mingw" }
$env:PATH = "$mingw;$(Split-Path $cmake);$env:PATH"
$env:SIGHTLINE_MANIFEST_RC = (Join-Path $taskRoot 'Source\platform\win_manifest.rc').Replace('\','/')
$buildPath = Join-Path $taskRoot 'build'
$flags = '-include utility -include cstring -include cstdint -include cstdio -include ' + (Join-Path $taskRoot 'Source\platform\mingw_uia_shim.h').Replace('\','/') + ' -static'
$env:CXXFLAGS = $flags
if ($Target -eq 'configure' -or !(Test-Path -LiteralPath "$buildPath\CMakeCache.txt")) {
    & $cmake -S $taskRoot -B $buildPath -G 'MinGW Makefiles' '-DCMAKE_BUILD_TYPE=Release' "-DCMAKE_C_COMPILER=$mingw/gcc.exe" "-DCMAKE_CXX_COMPILER=$mingw/c++.exe" "-DCMAKE_RC_COMPILER=$mingw/windres.exe" "-DCMAKE_MAKE_PROGRAM=$mingw/mingw32-make.exe" "-DCMAKE_CXX_FLAGS=$flags"
    if ($LASTEXITCODE -ne 0) { throw "CMake configure failed ($LASTEXITCODE)" }
}
if ($Target -eq 'configure') { exit 0 }
if ($Target -eq 'tests') {
    & $cmake --build $buildPath --target TimelineTests -j $Jobs
    if ($LASTEXITCODE -ne 0) { throw 'Test build failed' }
    & (Join-Path $buildPath 'TimelineTests.exe')
    if ($LASTEXITCODE -ne 0) { throw 'DSP tests failed' }
} elseif ($Target -eq 'smoke') {
    & $cmake --build $buildPath --target TimelineSmoke -j $Jobs
    if ($LASTEXITCODE -ne 0) { throw 'Smoke build failed' }
    & (Join-Path $buildPath 'TimelineSmoke.exe') --snapshot (Join-Path $taskRoot 'docs\screenshots\timeline.png') --snapshot-dir (Join-Path $taskRoot 'docs\screenshots')
    if ($LASTEXITCODE -ne 0) { throw 'Smoke checks failed' }
} else {
    & $cmake --build $buildPath -j $Jobs
    if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
    Write-Host "VST3: $buildPath\Timeline_artefacts\Release\VST3\timeline.vst3"
    Write-Host "Standalone: $buildPath\Timeline_artefacts\Release\Standalone\timeline.exe"
}

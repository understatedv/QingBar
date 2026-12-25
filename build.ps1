# QingBar / Windows x64. CPU sensor resources come from the pinned TraySense v1.3 tree.
[CmdletBinding()]
param(
    [switch]$TestUI
)
$ErrorActionPreference = 'Stop'
$previousPath = $env:Path
Push-Location -LiteralPath $PSScriptRoot
try {
    if ($env:QINGBAR_GCC) { $env:Path = $env:QINGBAR_GCC + ';' + $previousPath }
    $gcc = (Get-Command gcc.exe -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
    $windres = (Get-Command windres.exe -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
    if ((& $gcc -dumpmachine) -notmatch '^x86_64-.*mingw32') { throw 'Use MinGW-w64 x64.' }
    $null = New-Item -ItemType Directory -Force -Path 'build'
    $modules = [ordered]@{
        'IntelMSR.bin'    = '5bfda87500160076158befc77300f81a388d72b11df2c794a3939ebe66777098'
        'AMDFamily17.bin' = '099dc01d6db97ea997fec4a461e191cc64b9d7ce47c9d2153c451c56c2adcf50'
    }
    foreach ($file in $modules.Keys) {
        $dest = Join-Path $PSScriptRoot "pawnio\$file"
        if (-not (Test-Path -LiteralPath $dest -PathType Leaf)) {
            throw "Missing signed sensor resource: $file. See BUILD.md."
        }
        if ((Get-FileHash -LiteralPath $dest -Algorithm SHA256).Hash -ne $modules[$file]) {
            throw "Invalid resource: $file. See BUILD.md."
        }
    }
    $flags = @('-Os','-s','-Wall','-Wextra','-Wno-unused-function','-Wno-missing-field-initializers',
        '-ffunction-sections','-Wl,--gc-sections','-Wl,--no-insert-timestamp',
        '-finput-charset=UTF-8','-fexec-charset=UTF-8','-DCJSON_NESTING_LIMIT=48')
    $libs = @('cjson/cJSON.c','build/qingbar.res','-lwinhttp','-lole32','-loleaut32',
        '-lgdi32','-lshell32','-ladvapi32','-luser32')
    & $windres qingbar.rc -O coff -o build/qingbar.res
    if ($LASTEXITCODE) { throw 'Resource compilation failed' }
    & $gcc @flags -mwindows -o build/QingBar.exe qingbar.c @libs
    if ($LASTEXITCODE) { throw 'QingBar compilation failed' }
    & $gcc @flags -o build/QingBarChecks.exe core_tests.c @libs
    if ($LASTEXITCODE) { throw 'Test compilation failed' }
    & '.\build\QingBarChecks.exe'
    if ($LASTEXITCODE) { throw 'Offline checks failed' }
    if ($TestUI) {
        $null = New-Item -ItemType Directory -Force -Path 'build\qa'
        & $gcc @flags -o build/qa/render.exe render.c @libs
        if ($LASTEXITCODE) { throw 'Taskbar check compilation failed' }
        & '.\build\qa\render.exe'
        if ($LASTEXITCODE) { throw "Taskbar checks failed ($LASTEXITCODE)" }
    }
    Get-FileHash -LiteralPath '.\build\QingBar.exe' -Algorithm SHA256 | Format-List
} finally {
    Pop-Location
    $env:Path = $previousPath
}

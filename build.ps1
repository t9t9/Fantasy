param([switch]$Test,[switch]$SkipTools)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if (!$SkipTools) { & .\tools\toolchain.ps1 }
    $compiler = '.\.tools\llvm\bin\clang++.exe'
    $flags = @('-std=c++20','-O2','-static','-Wall','-Wno-return-type-c-linkage','-Ibuild')
    New-Item -ItemType Directory -Path build,dist -Force | Out-Null
    & .\.tools\rust\bin\rustc.exe src/flight.rs --edition 2021 --crate-type lib -C opt-level=3 -C panic=abort --emit=obj -o build/flight.o
    if ($LASTEXITCODE) { throw 'Rust compilation failed' }
    if (!(Test-Path -LiteralPath build/shaders.exe) -or ((Get-Item tools/shaders.cpp).LastWriteTime -gt (Get-Item build/shaders.exe).LastWriteTime)) {
        & $compiler @flags tools/shaders.cpp -ld3dcompiler_47 -o build/shaders.exe
        if ($LASTEXITCODE) {throw 'Shader compiler build failed'}
    }
    & .\build\shaders.exe
    if ($LASTEXITCODE) {throw 'HLSL compilation failed'}
    & $compiler @flags tools/emblem.cpp -o build/emblem.exe
    if ($LASTEXITCODE) {throw 'Icon generator build failed'}
    & .\build\emblem.exe
    if ($LASTEXITCODE) {throw 'Icon generation failed'}
    & .\.tools\llvm\bin\windres.exe -I. src/game.rc -O coff -o build/game.res
    if ($LASTEXITCODE) {throw 'Resource compilation failed'}
    & $compiler @flags -s -municode -mwindows src/main.cpp build/flight.o build/game.res -o dist/Aurelia.exe -ld3d11 -ldxgi -lgdiplus -lgdi32 -lwinmm -luuid
    if ($LASTEXITCODE) {throw 'C++ build failed'}
    if ($Test) {
        & $compiler @flags tests/course.cpp build/flight.o -o build/course.exe
        if ($LASTEXITCODE) {throw 'Test build failed'}
        & .\build\course.exe
        if ($LASTEXITCODE) {throw 'Course test failed'}
    }
    Write-Host 'Built dist/Aurelia.exe'
} finally {
    Pop-Location
}

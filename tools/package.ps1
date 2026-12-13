$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '..')
try {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = [IO.Path]::GetFullPath((Join-Path $PWD 'dist\Aurelia-Windows-x64.zip'))
    $base = $PWD.Path
    $inputs = @('README.md','build.ps1','.gitignore','dist/Aurelia.exe')
    foreach ($file in (Get-ChildItem src,tools,tests -File | Sort-Object FullName)) {
        $inputs += $file.FullName.Substring($base.Length+1).Replace('\','/')
    }
    $licenses = @{
        'LLVM.txt'='.tools/llvm/LICENSE.TXT'
        'MinGW-runtime.txt'='.tools/llvm/x86_64-w64-mingw32/share/mingw32/COPYING.MinGW-w64-runtime.txt'
        'MinGW.txt'='.tools/llvm/x86_64-w64-mingw32/share/mingw32/COPYING.MinGW-w64.txt'
        'Winpthreads.txt'='.tools/llvm/x86_64-w64-mingw32/share/mingw32/COPYING.winpthreads.txt'
        'Apache-2.0.txt'='.tools/rust/share/doc/rust/licenses/Apache-2.0.txt'
    }
    $zip = [IO.Compression.ZipFile]::Open($archive,[IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach($part in $inputs){
            $source = Join-Path $base $part
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$source,"Aurelia/$part") | Out-Null
        }
        foreach($key in $licenses.Keys){
            $source = Join-Path $base $licenses[$key]
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$source,"Aurelia/notices/$key") | Out-Null
        }
    } finally {
        $zip.Dispose()
    }
    $out = Join-Path $base ('build\check-' + (Get-Date -Format 'yyyyMMddHHmmss'))
    [IO.Compression.ZipFile]::ExtractToDirectory($archive,$out)
    foreach($part in $inputs){
        $original = Get-FileHash -LiteralPath (Join-Path $base $part)
        $extracted = Get-FileHash -LiteralPath (Join-Path $out "Aurelia/$part")
        if($extracted.Hash -ne $original.Hash) { throw "Mismatch in $part" }
    }
    Write-Host "Package contains $($inputs.Count+$licenses.Count) files"
    Push-Location (Join-Path $out 'Aurelia\dist')
    try {
        & .\Aurelia.exe --smoke | Out-String
        if ($LASTEXITCODE -ne 0) { throw "Packaged application test failed $LASTEXITCODE" }
    } finally {
        Pop-Location
    }
    Get-FileHash -LiteralPath $archive | Select-Object -ExpandProperty Hash
} finally {
    Pop-Location
}

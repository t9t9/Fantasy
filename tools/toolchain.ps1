$ErrorActionPreference = 'Stop'
$root = Join-Path $PSScriptRoot '..\.tools'
New-Item -ItemType Directory -Force -Path $root | Out-Null
function Expand-VerifiedTool([string] $url,[string] $checksum,[string] $target,[int] $strip) {
    $archive = Join-Path $root ($url.Split('/')[-1])
    $folder = Join-Path $root $target
    $stamp = Join-Path $root ($checksum + '.ok')
    if (Test-Path -LiteralPath $stamp) { return }
    if (!(Test-Path -LiteralPath $archive) -or (Get-FileHash -LiteralPath $archive).Hash -ne $checksum) {
        curl.exe -fsSL --retry 2 --connect-timeout 15 --max-time 240 -o $archive $url
        if ($LASTEXITCODE -ne 0) { throw "Download failed for $url" }
    }
    if ((Get-FileHash -LiteralPath $archive).Hash -ne $checksum) { throw 'SHA256 mismatch' }
    New-Item -ItemType Directory -Force -Path $folder | Out-Null
    tar.exe -xf $archive -C $folder --strip-components $strip
    if ($LASTEXITCODE -ne 0) { throw "Extraction failed for $url" }
    New-Item -ItemType File -Path $stamp | Out-Null
    Write-Host "Verified and extracted $target"
}
$rust = 'https://static.rust-lang.org/dist/2025-06-26'
Expand-VerifiedTool 'https://github.com/mstorsjo/llvm-mingw/releases/download/20250613/llvm-mingw-20250613-ucrt-x86_64.zip' '45145c035d9246e1de16f1873aa9afa863d93909f4a8f363e2eb38a04031d3c3' 'llvm' 1
Expand-VerifiedTool "$rust/rustc-1.88.0-x86_64-pc-windows-gnu.tar.xz" '50ec6867c2275b94519f8f872dbe2d1c301d8d4cc7b7d13f6d191abec8e01014' 'rust' 2
Expand-VerifiedTool "$rust/rust-std-1.88.0-x86_64-pc-windows-gnu.tar.xz" 'fe70e6ce7d0710c359e25762514f1247b66442ceed53d450d3f0287209d5ae95' 'rust' 2

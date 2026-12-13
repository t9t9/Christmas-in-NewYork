param([string]$LLVM, [string]$Rust, [switch]$Test)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
function Find-BuildTool($preferred, $name, $section) {
    if ($preferred) { return (Join-Path $preferred $name) }
    $tool = Get-Command $name -ErrorAction SilentlyContinue
    if ($tool) { return $tool.Source }
    foreach ($root in @(".tools", "..\.tools")) {
        $found = Get-Item -Path "$root\$section\bin\$name" -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($found) { return $found.FullName }
    }
    throw "Missing $name. Use -LLVM and -Rust to specify the two bin directories."
}
$cc = Find-BuildTool $LLVM "clang++.exe" "llvm"
$rc = Join-Path (Split-Path $cc) 'windres.exe'
$rs = Find-BuildTool $Rust "rustc.exe" "rust"
New-Item -ItemType Directory -Force -Path out | Out-Null
$oldTemp = $env:TEMP
$oldTmp = $env:TMP
try {
$env:TEMP = (Resolve-Path out).Path
$env:TMP = $env:TEMP
& $rs --edition=2021 --crate-type lib --emit=obj --target x86_64-pc-windows-gnu -C panic=abort -C opt-level=3 -C overflow-checks=no src/flight.rs -o out/flight.o
if ($LASTEXITCODE) { throw 'Rust build failed' }
& $rc -i assets.rc -o out/assets.o -O coff
if ($LASTEXITCODE) { throw 'Resource build failed' }
& $cc -std=c++20 -O2 -ffast-math -Wall -Wextra -Wno-missing-field-initializers -DUNICODE -D_UNICODE -DNOMINMAX -static -mwindows -municode src/main.cpp out/flight.o out/assets.o -o ChristmasNight.exe -ld3d11 -ldxgi -ld3dcompiler -lgdiplus -lgdi32 -lwinmm -lole32 -lshlwapi -luuid
if ($LASTEXITCODE) { throw 'C++ build failed' }
if ($Test) {
    & .\ChristmasNight.exe --test | Out-Host
    if ($LASTEXITCODE) { throw 'Game tests failed' }
}
} finally {
    $env:TEMP = $oldTemp
    $env:TMP = $oldTmp
}

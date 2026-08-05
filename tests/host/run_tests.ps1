$ErrorActionPreference = "Stop"

$Root = Resolve-Path (Join-Path $PSScriptRoot "..\..")
$BuildDir = Join-Path $Root "build\host"
$Exe = Join-Path $BuildDir "test_co.exe"

New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null

$Gcc = (Get-Command gcc -ErrorAction Stop).Source

& $Gcc `
    -std=c99 `
    -Wall `
    -Wextra `
    -I (Join-Path $Root "include") `
    (Join-Path $Root "tests\host\test_co.c") `
    (Join-Path $Root "src\co.c") `
    -o $Exe

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

& $Exe

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

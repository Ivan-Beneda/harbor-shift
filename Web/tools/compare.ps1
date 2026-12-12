# Run in a Visual Studio Developer PowerShell prompt.
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path $PSScriptRoot)
try {
    [IO.Directory]::CreateDirectory((Join-Path $PWD '.cache')) | Out-Null
    cl.exe /nologo /EHsc /std:c++20 /W4 /WX /O2 /Fe:.cache/YardNative.exe /Fo.cache/YardNative.obj tests/native.cpp
    if ($LASTEXITCODE) {throw 'Native build failed'}
    $values = @(& ./.cache/YardNative.exe)
    if ($LASTEXITCODE -or $values.Count -ne 12) {throw 'Native solver failed'}
    $expected = Get-Content tests/native.txt
    if (Compare-Object $values $expected -SyncWindow 0) {throw 'Native campaign differs'}
    node --test tests/yard.test.mjs
    if ($LASTEXITCODE) {throw 'WebAssembly comparison failed'}
} finally {
    Pop-Location
}

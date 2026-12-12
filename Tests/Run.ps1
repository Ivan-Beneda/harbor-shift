$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if (!(Get-Command cl.exe -ErrorAction SilentlyContinue)) {
        throw 'Run this script from a Visual Studio Developer PowerShell prompt for x64.'
    }
    cl.exe /nologo /EHsc /std:c++20 /W4 /WX /O2 /Fe:YardTests.exe YardTests.cpp
    if ($LASTEXITCODE) {throw 'Compilation failed'}
    & .\YardTests.exe
    if ($LASTEXITCODE) {throw 'Rule checks failed'}
} finally {
    Pop-Location
}

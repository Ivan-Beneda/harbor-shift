# Check settings after creating a fresh Unreal build, before publishing files.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$settings = Get-Content -Raw -LiteralPath (Join-Path $root 'HarborShift.uproject') | ConvertFrom-Json
$plugin = @($settings.Plugins | Where-Object { $_.Name -eq 'AndroidFileServer' })
if ($plugin.Count -ne 1 -or $plugin[0].Enabled -ne $false) {
    throw 'Keep the Android file server disabled for this project.'
}
$cfg = Join-Path $root 'Config'
foreach ($file in (Get-ChildItem -LiteralPath $cfg -Recurse -File -Filter '*.ini')) {
    if (Select-String -Quiet -LiteralPath $file.FullName -Pattern '^\s*SecurityToken\s*=\s*\S') {
        throw 'A generated security token is present. Stop before staging or sharing files.'
    }
}
Write-Host 'Android file server disabled. No generated token in project configuration.'

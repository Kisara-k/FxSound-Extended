<#
.SYNOPSIS
  Whole check set for this fork: x64 Release build, then the DSP tutorial spot values.
  fxmcp's Go tests run too when Go is installed.
#>
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

& (Join-Path $PSScriptRoot 'build.ps1')

node (Join-Path $root 'web\dsp-tutorial\tests\spot-values.js')
if ($LASTEXITCODE -ne 0) { throw 'DSP tutorial spot values failed.' }

if (Get-Command go -ErrorAction SilentlyContinue) {
    Push-Location (Join-Path $root 'fxmcp')
    try { go test ./...; if ($LASTEXITCODE -ne 0) { throw 'fxmcp tests failed.' } } finally { Pop-Location }
} else {
    Write-Host 'Skipped fxmcp tests: Go is not installed.'
}
Write-Host 'Verify passed.'

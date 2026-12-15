<#
.SYNOPSIS
  Builds fxsound/Project/FxSound.sln with MSBuild (fork-only helper).
.DESCRIPTION
  Finds MSBuild with vswhere, uses the projects' toolset v145 when installed and falls back to v143
  (Visual Studio 2022) otherwise, then restores the tracked bin/ PDB the post-build step overwrites.
  Prerequisites: docs/DEVELOPMENT.md.
#>
param(
    [ValidateSet('Release', 'Debug')] [string] $Configuration = 'Release',
    [ValidateSet('x64', 'Win32', 'ARM64')] [string] $Platform = 'x64',
    [string] $Toolset = 'auto',
    [switch] $KeepBinChanges
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $vswhere)) { throw 'vswhere.exe not found: install Visual Studio with the C++ workload.' }
$msbuild = & $vswhere -latest -prerelease -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuild) { throw 'MSBuild not found.' }

if ($Toolset -eq 'auto') {
    $vsPath = & $vswhere -latest -prerelease -property installationPath
    $platformDir = if ($Platform -eq 'Win32') { 'Win32' } else { $Platform }
    $toolsets = Resolve-Path -ErrorAction SilentlyContinue `
        (Join-Path $vsPath "MSBuild\Microsoft\VC\*\Platforms\$platformDir\PlatformToolsets") |
        ForEach-Object { Get-ChildItem -Directory $_ } | ForEach-Object Name
    $Toolset = if ($toolsets -contains 'v145') { 'v145' } elseif ($toolsets -contains 'v143') { 'v143' } else { throw "No v145 or v143 toolset for $Platform." }
}
# Same lookup order as fxsound/Project/Directory.Build.props.
$juceCandidates = @('C:\JUCE\modules', $env:JUCE_MODULES_DIR,
    $(if ($env:AGENTIC_SHARED_DATA) { Join-Path $env:AGENTIC_SHARED_DATA 'Cache\Downloads\JUCE-9.0.5\modules' }))
$juce = $juceCandidates | Where-Object { $_ -and (Test-Path (Join-Path $_ 'juce_core')) } | Select-Object -First 1
if (-not $juce) { throw 'JUCE 9.0.5 modules not found: see data-manifest.toml.' }
Write-Host "JUCE modules: $juce"
if (-not (Test-Path (Join-Path $root 'Resources\Strings'))) { throw 'Resources submodule missing: run git submodule update --init.' }

Write-Host "MSBuild: $msbuild"
Write-Host "Building $Configuration|$Platform with toolset $Toolset"
& $msbuild (Join-Path $root 'fxsound\Project\FxSound.sln') -m -nologo -verbosity:minimal `
    "-p:Configuration=$Configuration" "-p:Platform=$Platform" "-p:PlatformToolset=$Toolset"
$code = $LASTEXITCODE

if (-not $KeepBinChanges) { git -C $root restore -- "bin/$($Platform -replace 'Win32','x86' -replace 'ARM64','arm64')/FxSound.pdb" }
if ($code -ne 0) { throw "MSBuild failed with exit code $code." }
$exe = Join-Path $root "fxsound\Project\$Platform\$Configuration\App\FxSound.exe"
if (-not (Test-Path $exe)) { throw "Build succeeded but $exe is missing." }
Write-Host "Built $exe"

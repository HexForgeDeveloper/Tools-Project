<#
.SYNOPSIS
    Regenerates the Visual Studio solution for ToolsProject.

.PARAMETER EngineRoot
    Optional engine root override. Defaults to the engine associated with ToolsProject.uproject.
#>
[CmdletBinding()]
param(
    [string]$EngineRoot
)

$ErrorActionPreference = 'Stop'

$projectRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$projectFile = Join-Path $projectRoot 'ToolsProject.uproject'
$solutionFile = Join-Path $projectRoot 'ToolsProject.sln'

if (-not (Test-Path -LiteralPath $projectFile -PathType Leaf)) {
    throw "Project file not found: $projectFile"
}

$buildScriptPath = 'Engine\Build\BatchFiles\Build.bat'
if (-not $EngineRoot) {
    $association = (Get-Content -LiteralPath $projectFile -Raw | ConvertFrom-Json).EngineAssociation
    if (-not $association) {
        throw 'ToolsProject.uproject has no EngineAssociation. Pass -EngineRoot.'
    }

    $registeredRoot = Get-ItemPropertyValue -LiteralPath 'HKCU:\Software\Epic Games\Unreal Engine\Builds' `
        -Name $association -ErrorAction SilentlyContinue
    $launcherRoot = Get-ItemPropertyValue -LiteralPath "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$association" `
        -Name 'InstalledDirectory' -ErrorAction SilentlyContinue
    $defaultRoot = Join-Path $env:ProgramFiles "Epic Games\UE_$association"

    foreach ($candidate in @($registeredRoot, $launcherRoot, $defaultRoot)) {
        if ($candidate -and (Test-Path -LiteralPath (Join-Path $candidate $buildScriptPath) -PathType Leaf)) {
            $EngineRoot = $candidate
            break
        }
    }

    if (-not $EngineRoot) {
        throw "Unreal Engine '$association' was not found. Pass -EngineRoot with the installation directory."
    }
}

$buildScript = Join-Path $EngineRoot $buildScriptPath
if (-not (Test-Path -LiteralPath $buildScript -PathType Leaf)) {
    throw "Unreal Engine build script not found: $buildScript"
}

& $buildScript '-ProjectFiles' "-Project=$projectFile" '-Game'
$exitCode = $LASTEXITCODE

if ($exitCode -ne 0) {
    throw "Project file generation failed with exit code $exitCode."
}

if (-not (Test-Path -LiteralPath $solutionFile -PathType Leaf)) {
    throw "Expected solution file was not found: $solutionFile"
}

Write-Host "Generated $solutionFile"

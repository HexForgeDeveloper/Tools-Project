<#
.SYNOPSIS
    Builds the ToolsProject Unreal Engine editor target.

.DESCRIPTION
    Supports Development Editor and Debug Editor configurations,
    interactive configuration selection, build logging,
    execution time measurement and exit code handling.

.PARAMETER EngineRoot
    Unreal Engine installation or source directory. Defaults to UE_ROOT,
    then the EngineAssociation in ToolsProject.uproject (registry or standard installation path).

.PARAMETER Configuration
    Build configuration: Development or Debug.

.EXAMPLE
    .\Build-Project.ps1

.EXAMPLE
    .\Build-Project.ps1 -Configuration Development

.EXAMPLE
    .\Build-Project.ps1 -Configuration Debug
#>

[CmdletBinding()]
param(
    [string]$EngineRoot = $env:UE_ROOT,

    [ValidateSet("Development", "Debug")]
    [string]$Configuration
)

$ErrorActionPreference = "Stop"

$ProjectName = "ToolsProject"
$TargetName = "ToolsProjectEditor"
$Platform = "Win64"

# Project paths
$ProjectRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$ProjectFile = Join-Path $ProjectRoot "$ProjectName.uproject"
$LogDirectory = Join-Path $ProjectRoot "Saved\BuildLogs"
$BuildScriptPath = "Engine\Build\BatchFiles\Build.bat"

if (-not (Test-Path -LiteralPath $ProjectFile -PathType Leaf)) {
    throw "Project file not found: $ProjectFile"
}

# Explicit EngineRoot takes precedence over UE_ROOT (the parameter default).
# Otherwise, resolve the project's engine association, including source builds.
if ([string]::IsNullOrWhiteSpace($EngineRoot)) {
    $Association = (Get-Content -LiteralPath $ProjectFile -Raw | ConvertFrom-Json).EngineAssociation
    if ([string]::IsNullOrWhiteSpace($Association)) {
        throw "Project has no EngineAssociation. Specify -EngineRoot or UE_ROOT."
    }

    $RegisteredRoot = Get-ItemPropertyValue -LiteralPath 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -Name $Association -ErrorAction SilentlyContinue
    $LauncherRoot = Get-ItemPropertyValue -LiteralPath "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$Association" -Name 'InstalledDirectory' -ErrorAction SilentlyContinue

    $Candidates = @($RegisteredRoot, $LauncherRoot)
    if ($Association -match '^\d+\.\d+(?:\.\d+)?$') {
        $Candidates += Join-Path $env:ProgramFiles "Epic Games\UE_$Association"
    }

    foreach ($Candidate in $Candidates) {
        if ($Candidate -and (Test-Path -LiteralPath (Join-Path $Candidate $BuildScriptPath) -PathType Leaf)) {
            $EngineRoot = $Candidate
            break
        }
    }

    if ([string]::IsNullOrWhiteSpace($EngineRoot)) {
        throw "Unreal Engine '$Association' was not found. Specify -EngineRoot or UE_ROOT."
    }
}

# Validate the selected engine without silently falling back to another version.
$BuildScript = Join-Path $EngineRoot $BuildScriptPath
if (-not (Test-Path -LiteralPath $BuildScript -PathType Leaf)) {
    throw "Unreal Engine build script not found: $BuildScript"
}

$EngineRoot = (Resolve-Path -LiteralPath $EngineRoot).ProviderPath
$BuildScript = Join-Path $EngineRoot $BuildScriptPath
$InstalledBuild = Join-Path $EngineRoot "Engine\Build\InstalledBuild.txt"

# Interactive configuration selection
while (-not $Configuration) {

    Clear-Host

    Write-Host "==================================================" -ForegroundColor Cyan
    Write-Host "              ToolsProject Builder" -ForegroundColor Cyan
    Write-Host "==================================================" -ForegroundColor Cyan

    Write-Host ""
    Write-Host " Engine: $EngineRoot"
    Write-Host ""
    Write-Host " [1] Development Editor" -ForegroundColor Green
    Write-Host " [2] Debug Editor" -ForegroundColor Yellow
    Write-Host ""
    Write-Host " [0] Exit" -ForegroundColor Gray
    Write-Host ""

    $Selection = Read-Host "Select build configuration"

    switch ($Selection) {
        "1" {
            $Configuration = "Development"
        }

        "2" {
            $Configuration = "Debug"
        }

        "0" {
            exit 0
        }

        default {
            Write-Host "Invalid selection." -ForegroundColor Red
            Read-Host "Press Enter to continue" | Out-Null
        }
    }
}

# Validate Debug configuration compatibility
if ($Configuration -eq "Debug") {

    if (Test-Path -LiteralPath $InstalledBuild -PathType Leaf) {

        Write-Host ""
        Write-Host "ERROR: Debug Editor is not supported." -ForegroundColor Red
        Write-Host ""
        Write-Host "The selected Unreal Engine is an installed distribution."
        Write-Host "Debug Editor requires a compatible source build of Unreal Engine."
        Write-Host ""
        Write-Host "Current engine: $EngineRoot"
        Write-Host ""
        Write-Host "Use -EngineRoot to specify a source engine directory."
        Write-Host ""

        exit 1
    }
}

# Prepare build logs
New-Item -ItemType Directory -Path $LogDirectory -Force | Out-Null

$Timestamp = Get-Date -Format "yyyy-MM-dd_HH-mm-ss-fff"
$LogFile = Join-Path $LogDirectory "${TargetName}_${Configuration}_${Timestamp}.log"

# UnrealBuildTool arguments
$BuildArguments = @(
    $TargetName
    $Platform
    $Configuration
    "-Project=$ProjectFile"
    "-WaitMutex"
    "-NoHotReloadFromIDE"
)

# Display build information
Write-Host ""
Write-Host "===============================================================================" -ForegroundColor Cyan
Write-Host "                   BUILD STARTED" -ForegroundColor Cyan
Write-Host "===============================================================================" -ForegroundColor Cyan
Write-Host ""

Write-Host "Project:       $ProjectName"
Write-Host "Target:        $TargetName"
Write-Host "Configuration: $Configuration Editor"
Write-Host "Platform:      $Platform"
Write-Host "Engine:        $EngineRoot"
Write-Host "Project file:  $ProjectFile"
Write-Host "Log file:      $LogFile"

Write-Host ""

# Start build timer
$Timer = [System.Diagnostics.Stopwatch]::StartNew()
$BuildExitCode = 1

$PreviousErrorActionPreference = $ErrorActionPreference

try {

    # Preserve native compiler output and handle its exit code explicitly.
    $ErrorActionPreference = "Continue"
    $PSNativeCommandUseErrorActionPreference = $false

    & $BuildScript @BuildArguments 2>&1 |
        Tee-Object -FilePath $LogFile

    $BuildExitCode = $LASTEXITCODE
}
catch {
    Write-Host $_.Exception.Message -ForegroundColor Red
    $BuildExitCode = 1
}
finally {
    $ErrorActionPreference = $PreviousErrorActionPreference
    $Timer.Stop()
}

# Display build result
Write-Host ""
Write-Host "===============================================================================" -ForegroundColor Cyan

if ($BuildExitCode -eq 0) {
    Write-Host "                 BUILD SUCCESSFUL" -ForegroundColor Green
}
else {
    Write-Host "                   BUILD FAILED" -ForegroundColor Red
}

Write-Host "===============================================================================" -ForegroundColor Cyan
Write-Host ""

Write-Host "Project:       $ProjectName"
Write-Host "Target:        $TargetName"
Write-Host "Configuration: $Configuration Editor"
Write-Host "Platform:      $Platform"
Write-Host "Elapsed:       $($Timer.Elapsed.ToString('hh\:mm\:ss'))"
Write-Host "Exit code:     $BuildExitCode"
Write-Host "Log file:      $LogFile"

Write-Host ""

exit $BuildExitCode
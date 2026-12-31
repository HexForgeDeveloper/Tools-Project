<#
.SYNOPSIS
    Dispatches the manual Tools-Project CI workflow.
.PARAMETER EngineVersion
    Unreal Engine source branch: 5.5 or 5.8. Prompts when omitted.
.EXAMPLE
    ./Run-CI.ps1
.EXAMPLE
    ./Run-CI.ps1 -EngineVersion 5.8
.EXAMPLE
    ./Run-CI.ps1 -EngineVersion 5.5 -WhatIf
#>

[CmdletBinding(SupportsShouldProcess)]
param(
    [ValidateSet('5.5', '5.8')]
    [string]$EngineVersion
)

$ErrorActionPreference = 'Stop'
$repository = 'HexForgeDeveloper/Tools-Project'

while (-not $EngineVersion) {
    switch (Read-Host 'Select Unreal Engine: 1 = 5.5, 2 = 5.8, 0 = Exit') {
        '1' { $EngineVersion = '5.5' }
        '2' { $EngineVersion = '5.8' }
        '0' { return }
        default { Write-Warning 'Select 1, 2 or 0.' }
    }
}

$arguments = @('workflow', 'run', 'ci.yml', '--repo', $repository, '--ref', 'main', '-f', "engine=$EngineVersion")
if (-not $PSCmdlet.ShouldProcess($repository, "gh $($arguments -join ' ')")) {
    return
}

$gh = Get-Command gh -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $gh) { throw 'GitHub CLI (gh) is required. Install it and run gh auth login.' }

& $gh.Source @arguments
if ($LASTEXITCODE -ne 0) { throw "CI dispatch failed: $LASTEXITCODE" }

Write-Host "CI requested for UE $EngineVersion. Track progress at https://github.com/$repository/actions"

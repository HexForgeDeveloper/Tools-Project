<#
.SYNOPSIS
    Dispatches the manual Tools-Project plugin synchronization workflow.
.PARAMETER EngineVersion
    Unreal Engine source branch: 5.5 or 5.8. Prompts when omitted.
.PARAMETER Publish
    Publishes validated changes after explicit confirmation. Defaults to dry-run.
.EXAMPLE
    ./Run-CD.ps1
.EXAMPLE
    ./Run-CD.ps1 -EngineVersion 5.8
.EXAMPLE
    ./Run-CD.ps1 -EngineVersion 5.5 -Publish
.EXAMPLE
    ./Run-CD.ps1 -EngineVersion 5.5 -Publish -WhatIf
#>

[CmdletBinding(SupportsShouldProcess)]
param(
    [ValidateSet('5.5', '5.8')]
    [string]$EngineVersion,

    [switch]$Publish
)

$ErrorActionPreference = 'Stop'
$repository = 'HexForgeDeveloper/Tools-Project'
$interactive = -not $PSBoundParameters.ContainsKey('EngineVersion')

while (-not $EngineVersion) {
    switch (Read-Host 'Select Unreal Engine: 1 = 5.5, 2 = 5.8, 0 = Exit') {
        '1' { $EngineVersion = '5.5' }
        '2' { $EngineVersion = '5.8' }
        '0' { return }
        default { Write-Warning 'Select 1, 2 or 0.' }
    }
}

if ($interactive -and -not $PSBoundParameters.ContainsKey('Publish')) {
    do {
        $mode = (Read-Host 'Select mode: 1 = Dry-run [default], 2 = Publish, 0 = Exit').Trim()
        if ($mode -eq '0') { return }
        if ($mode -notin @('', '1', '2')) { Write-Warning 'Select 1, 2 or 0.' }
    } until ($mode -in @('', '1', '2'))
    $Publish = $mode -eq '2'
}

$publishValue = $Publish.IsPresent.ToString().ToLowerInvariant()
$arguments = @('workflow', 'run', 'cd.yml', '--repo', $repository, '--ref', 'main', '-f', "engine=$EngineVersion", '-f', "publish=$publishValue")
if (-not $PSCmdlet.ShouldProcess($repository, "gh $($arguments -join ' ')")) {
    return
}

if ($Publish -and (Read-Host "Publish validated plugins for UE $EngineVersion. Type PUBLISH to confirm") -cne 'PUBLISH') {
    Write-Host 'Cancelled. No workflow dispatched.'
    return
}

$gh = Get-Command gh -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $gh) { throw 'GitHub CLI (gh) is required. Install it and run gh auth login.' }

& $gh.Source @arguments
if ($LASTEXITCODE -ne 0) { throw "CD dispatch failed: $LASTEXITCODE" }

Write-Host "CD requested for UE $EngineVersion (publish=$publishValue). Track progress at https://github.com/$repository/actions"

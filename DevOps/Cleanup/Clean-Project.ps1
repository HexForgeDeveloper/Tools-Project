<# .SYNOPSIS Interactively removes selected generated project files; -WhatIf previews only. #>
[CmdletBinding()]
param([switch]$WhatIf)
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Split-Path -Parent (Split-Path -Parent $PSScriptRoot)))
if (-not (Test-Path -LiteralPath (Join-Path $root 'ToolsProject.uproject'))) { throw 'Project descriptor not found.' }

function Test-PlainPath([string]$Path) {
    <# .SYNOPSIS Rejects paths outside the project and paths containing filesystem links. #>
    $full = [IO.Path]::GetFullPath($Path)
    if (-not $full.StartsWith($root + '\', [StringComparison]::OrdinalIgnoreCase)) { throw "Outside project: $full" }
    $cursor = $full
    while ($cursor) {
        if ((Test-Path -LiteralPath $cursor) -and ((Get-Item -LiteralPath $cursor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw "Filesystem link: $cursor" }
        $cursor = Split-Path -Parent $cursor
    }
}

Write-Host '1. Quick: Intermediate and Binaries (project and source plugins)'
Write-Host '2. Deep: quick cleanup plus .vs and solution files'
Write-Host '0. Exit'
$mode = Read-Host 'Select 0, 1 or 2'
if ($mode -eq '0') { return }
if ($mode -notin @('1','2')) { throw 'Invalid selection; nothing deleted.' }
$targets = @((Join-Path $root 'Intermediate'), (Join-Path $root 'Binaries'))
$plugins = Join-Path $root 'Plugins'
if (Test-Path -LiteralPath $plugins) {
    Test-PlainPath $plugins
    $pending = @($plugins)
    while ($pending.Count) {
        $directory = $pending[0]
        $pending = @($pending | Select-Object -Skip 1)
        foreach ($child in Get-ChildItem -LiteralPath $directory -Directory -Force) {
            if ($child.Attributes -band [IO.FileAttributes]::ReparsePoint) { continue }
            if (@(Get-ChildItem -LiteralPath $child.FullName -Filter '*.uplugin' -File).Count) {
                $source = Join-Path $child.FullName 'Source'
                if (Test-Path -LiteralPath $source) {
                    Test-PlainPath $source
                    $targets += Join-Path $child.FullName 'Intermediate'
                    $targets += Join-Path $child.FullName 'Binaries'
                }
            } else { $pending += $child.FullName }
        }
    }
}
if ($mode -eq '2') {
    $targets += Join-Path $root '.vs'
    $targets += @(Get-ChildItem -LiteralPath $root -File -Force | Where-Object { $_.Extension -in @('.sln','.slnx') } | ForEach-Object FullName)
    foreach ($name in @('Saved','DerivedDataCache')) {
        do {
            $answer = (Read-Host "Keep ${name}? [Y/n; yes/no]").Trim().ToLowerInvariant()
            $valid = $answer -in @('','y','yes','n','no')
            if (-not $valid) { Write-Host 'Enter Y to keep, N to remove, or press Enter to keep.' }
        } until ($valid)
        if ($answer -in @('n','no')) { $targets += Join-Path $root $name }
    }
}
$targets = @($targets | Sort-Object -Unique | Where-Object { Test-Path -LiteralPath $_ })
foreach ($target in $targets) {
    Test-PlainPath $target
    # Reject links anywhere inside a deletion target before the first deletion.
    if ((Get-Item -LiteralPath $target -Force).PSIsContainer) {
        $queue = @($target)
        while ($queue.Count) {
            $directory = $queue[0]; $queue = @($queue | Select-Object -Skip 1)
            foreach ($entry in Get-ChildItem -LiteralPath $directory -Force) {
                if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Filesystem link: $($entry.FullName)" }
                if ($entry.PSIsContainer) { $queue += $entry.FullName }
            }
        }
    }
}
$targets | ForEach-Object { Write-Host "DELETE: $_" }
if ($WhatIf -or -not $targets.Count) { Write-Host 'Nothing deleted.'; return }
$running = @(Get-CimInstance Win32_Process | Where-Object {
    $_.Name -match '^(UnrealEditor.*|UE4Editor.*|UnrealBuildTool|dotnet|cl|link)\.exe$' -and
    $_.CommandLine -and ($_.CommandLine -match [regex]::Escape($root) -or $_.CommandLine -match 'ToolsProject')
})
if ($running.Count) { throw 'Close the project editor and build processes before cleaning.' }
if ((Read-Host 'Delete these paths? Type DELETE to confirm') -cne 'DELETE') { Write-Host 'Cancelled.'; return }
foreach ($target in $targets) {
    Test-PlainPath $target
    Remove-Item -LiteralPath $target -Recurse -Force
}
Write-Host 'Cleanup complete. Regenerate solution files and rebuild the editor target.'

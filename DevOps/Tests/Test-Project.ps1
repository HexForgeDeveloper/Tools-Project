<#
.SYNOPSIS Builds the editor and verifies every selected headless automation case.
.PARAMETER EngineRoot
Engine installation matching the project's EngineAssociation. Defaults to UE_ROOT or the associated Epic Games installation.
.PARAMETER CompilerVersion
Optional MSVC version for reproducible builds on runners with multiple toolchains.
.PARAMETER Filter
Optional plugin, dot-delimited test group, or full automation test path. Omit for all headless tests.
.PARAMETER HtmlReport
Prepare the native Unreal HTML viewer using the local DevOps/Tests/data bower cache. Optional; CI needs no viewer dependencies.
.EXAMPLE
./Test-Project.ps1 -Filter ValidatorX
.EXAMPLE
./Test-Project.ps1 -Filter ValidatorX.Utils.Node.NullCases
.EXAMPLE
./Test-Project.ps1 -Filter ValidatorX -HtmlReport
#>
[CmdletBinding()]
param(
    [string]$EngineRoot = $env:UE_ROOT,
    [ValidatePattern('^\d+\.\d+\.\d+$')]
    [string]$CompilerVersion,
    [ValidatePattern('^[A-Za-z0-9_]+(?:\.[A-Za-z0-9_]+)*$')]
    [string]$Filter,
    [switch]$HtmlReport
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$project = Join-Path $projectRoot 'ToolsProject.uproject'
$association = (Get-Content -LiteralPath $project -Raw | ConvertFrom-Json).EngineAssociation
if (-not $EngineRoot) {
    if ($association -notmatch '^\d+\.\d+$') { throw 'Specify -EngineRoot for a custom engine association.' }
    $EngineRoot = Join-Path $env:ProgramFiles "Epic Games\UE_$association"
}
$build = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
foreach ($required in @($build, $editor, $project)) {
    if (-not (Test-Path -LiteralPath $required -PathType Leaf)) { throw "Not found: $required" }
}

$groups = @('ContentBrowserToolkit', 'CppTemplateGenerator', 'DataAssetManager', 'OutlinerToolkit', 'PerformanceInspector', 'TextureChannelPacker', 'UNotepad', 'ValidatorX', 'WireBundle')
$namePattern = '(?:IMPLEMENT_\w*AUTOMATION_TEST|BEGIN_DEFINE_SPEC)\s*\(\s*\w+\s*,\s*"((?:' + ($groups -join '|') + ')\.[A-Za-z0-9_.]+)"'
$names = @(Get-ChildItem (Join-Path $projectRoot 'Plugins') -Recurse -File -Filter '*.cpp' |
    Where-Object { $_.FullName -notmatch '[\\/](Intermediate|Binaries)[\\/]' } |
    ForEach-Object {
        $text = [IO.File]::ReadAllText($_.FullName)
        foreach ($match in [regex]::Matches($text, $namePattern)) { $match.Groups[1].Value }
    } | Where-Object { $_ -notmatch '\.(h|cpp)$' -and $_ -notmatch '\.UI' -and $_ -notmatch '^WireBundle\..*Material' } | Sort-Object -Unique)

if ($Filter) {
    if ($Filter -match '\.(h|cpp)$|\.UI|^WireBundle\..*Material') {
        throw "Filter is not eligible for headless tests: $Filter"
    }
    $selected = @($names | Where-Object {
        $_ -eq $Filter -or $_.StartsWith("$Filter.", [StringComparison]::OrdinalIgnoreCase)
    })
    if (-not $selected.Count) {
        # A complex test or spec can expose a child case only at runtime.
        if (@($names | Where-Object { $Filter.StartsWith("$_.", [StringComparison]::OrdinalIgnoreCase) }).Count) {
            $selected = @($Filter)
        } else {
            throw "No headless tests match filter '$Filter'."
        }
    }
    $names = $selected
} else {
    foreach ($group in $groups) {
        if (-not @($names | Where-Object { $_.StartsWith("$group.") }).Count) {
            throw "No headless tests discovered for $group"
        }
    }
}


if ($HtmlReport) {
    $viewerCache = Join-Path $PSScriptRoot 'data'
    $engineViewer = Join-Path $EngineRoot 'Engine\Content\Automation'
    $viewerComponents = Join-Path $viewerCache 'bower_components'
    $viewerImages = Join-Path $engineViewer 'img'
    $cachedManifest = Join-Path $viewerCache 'bower.json'
    $engineManifest = Join-Path $engineViewer 'bower.json'
    $viewerTemplate = Join-Path $engineViewer 'Report-Template.html'

    if (-not (Test-Path -LiteralPath $viewerComponents -PathType Container) -or
        -not (Test-Path -LiteralPath $cachedManifest -PathType Leaf)) {
        throw 'HTML viewer cache missing. Copy the selected engine Automation/bower.json to DevOps/Tests/data and run bower install there.'
    }
    if ((Get-FileHash -LiteralPath $cachedManifest).Hash -ne (Get-FileHash -LiteralPath $engineManifest).Hash) {
        throw 'HTML viewer cache does not match the selected engine. Refresh the local bower.json and dependencies.'
    }

    $assetReferences = [regex]::Matches((Get-Content -Raw -LiteralPath $viewerTemplate),
        '(?i)(?:src|href)\s*=\s*["'']/?((?:bower_components|img)/[^"''?#]+)')
    foreach ($asset in $assetReferences) {
        $relativePath = $asset.Groups[1].Value
        $assetRoot = if ($relativePath.StartsWith('bower_components/')) { $viewerCache } else { $engineViewer }
        if (-not (Test-Path -LiteralPath (Join-Path $assetRoot $relativePath) -PathType Leaf)) {
            throw "Missing HTML viewer asset: $relativePath. Refresh local viewer dependencies."
        }
    }
}

# A unique report directory prevents old results from satisfying a new run.
$reportRoot = Join-Path $projectRoot ('Saved\CI\' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $reportRoot -Force | Out-Null
if ($env:GITHUB_OUTPUT) {
    "report-path=Saved/CI/$(Split-Path -Leaf $reportRoot)" | Add-Content -LiteralPath $env:GITHUB_OUTPUT -Encoding utf8
}
$revision = & git -C $projectRoot rev-parse HEAD
if ($LASTEXITCODE -ne 0) { throw 'Cannot identify source revision.' }
$engineVersion = Get-Content (Join-Path $EngineRoot 'Engine/Build/Build.version') -Raw | ConvertFrom-Json
if ($association -match '^\d+\.\d+$' -and $association -ne "$($engineVersion.MajorVersion).$($engineVersion.MinorVersion)") {
    throw 'Project EngineAssociation does not match the selected engine.'
}
@{ Revision = $revision; Engine = $engineVersion; EngineRoot = $EngineRoot; CompilerVersion = $CompilerVersion } |
    ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $reportRoot 'Source.json') -Encoding utf8
$buildArguments = @('ToolsProjectEditor', 'Win64', 'Development', "-Project=$project", '-WaitMutex', '-NoHotReloadFromIDE', '-MaxParallelActions=4')
if ($CompilerVersion) { $buildArguments += "-CompilerVersion=$CompilerVersion" }
& $build @buildArguments 2>&1 |
    Tee-Object -FilePath (Join-Path $reportRoot 'Build.log')
if ($LASTEXITCODE -ne 0) { throw "Editor build failed: $LASTEXITCODE" }

$names | Set-Content -LiteralPath (Join-Path $reportRoot 'SelectedTests.txt')
$automationFilter = $names -join '+'
& $editor $project '-unattended' '-nopause' '-nosplash' '-nosound' '-NullRHI' `
    "-ExecCmds=Automation RunTests $automationFilter" '-TestExit=Automation Test Queue Empty' `
    "-ReportExportPath=$reportRoot" "-abslog=$(Join-Path $reportRoot 'Automation.log')"
$automationExitCode = $LASTEXITCODE
if ($HtmlReport) {
    $htmlPath = Join-Path $reportRoot 'index.html'
    if (Test-Path -LiteralPath $htmlPath -PathType Leaf) {
        Copy-Item -LiteralPath $viewerComponents -Destination $reportRoot -Recurse
        Copy-Item -LiteralPath $viewerImages -Destination $reportRoot -Recurse
        Write-Host "HTML report: $htmlPath"
        Write-Host "Serve from project root: http-server `"$reportRoot`" -a 127.0.0.1 -p 8081 -c-1"
    } elseif ($automationExitCode -eq 0) {
        throw 'Automation did not produce index.html.'
    }
}
if ($automationExitCode -ne 0) { throw "Automation process failed: $automationExitCode" }

$reportPath = Join-Path $reportRoot 'index.json'
if (-not (Test-Path -LiteralPath $reportPath)) { throw 'Automation did not produce index.json.' }
$report = Get-Content -LiteralPath $reportPath -Raw | ConvertFrom-Json
$results = @($report.tests)
if (-not $results.Count) { throw 'Automation report contains no tests.' }
if ($Filter -and @($results | Where-Object {
    $_.fullTestPath -ne $Filter -and -not $_.fullTestPath.StartsWith("$Filter.", [StringComparison]::OrdinalIgnoreCase)
}).Count) {
    throw "Automation report contains tests outside filter '$Filter': $reportPath"
}
foreach ($name in $names) {
    # Complex tests and specs report child cases under the declared prefix.
    $result = @($results | Where-Object { $_.fullTestPath -eq $name -or $_.fullTestPath.StartsWith("$name.") })
    if (-not $result.Count -or @($result | Where-Object { $_.state -ne 'Success' }).Count) {
        throw "Test failed, missing, or incomplete: $name (see $reportPath)"
    }
}
if (@($results | Where-Object { $_.state -ne 'Success' }).Count) {
    throw "Automation report contains unsuccessful tests: $reportPath"
}
Write-Host "Passed $($results.Count) tests. Reports: $reportRoot"

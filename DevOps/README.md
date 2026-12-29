# Development scripts

## Build and automation tests

`Tests/Test-Project.ps1` builds `ToolsProjectEditor` for Win64 Development and runs headless tests from the nine existing plugin automation groups with NullRHI. Test names containing `.UI` and WireBundle Material tests are excluded because they can require native editor windows; these scenarios require a separate run with rendering. A missing report, missing selected test, unsuccessful test, or build error fails validation. Reports and logs are written to a unique directory under `Saved/CI`.

```powershell
.\DevOps\Tests\Test-Project.ps1 -EngineRoot 'C:\Program Files\Epic Games\UE_5.5'
```

The `Sync plugins` workflow requires a dedicated Windows x64 self-hosted runner with the custom label `unreal-5.5`, PowerShell 7 (`pwsh`), Git, UE 5.5, Visual Studio C++ tools, and the Windows SDK. Register the runner through repository Settings > Actions > Runners > New self-hosted runner. Keep it online for validation jobs. Set the repository Actions variable `UE_ROOT` if the engine is outside `C:\Program Files\Epic Games\UE_5.5`.

Pushes to `5.5` trigger this workflow. For manual dispatch, select the `5.5` branch; runs selected on other branches are skipped. Do not enable untrusted pull-request execution on this runner. Use an isolated runner machine or VM rather than a workstation holding unrelated credentials. Synchronization waits for successful validation and uses exactly the triggering commit, rather than a later revision of another branch. Until a matching runner is online, jobs wait in the queue and synchronization does not run.

The UE 5.5 synchronization chain is `Tools-Project/5.5` -> `Tools-Plugins/5.5` ->
the standalone plugin repositories' `5.5` branches. Pushes to `main` do not export
plugin changes. Other engine versions need a separate explicit branch mapping.

## Formatting

Double-click `Formatting/Format-Code.bat` or run it from a terminal. It launches the companion PowerShell script with a process-local execution policy; no administrator rights or permanent policy change is needed. The window stays open to show the result. Set `FORMAT_CODE_NO_PAUSE=1` to disable the pause for automation.

Run from PowerShell (any working directory):

```powershell
& C:\Git\Tools-Project\DevOps\Formatting\Format-Code.bat
```

The script modifies C/C++ source and header files throughout the project using the root `.clang-format`. Generated, build, cache, and ThirdParty directories are excluded. Symbolic links and junctions are not followed. C#, JSON, and Unreal assets are not formatted.

Check without modifying files (a failed check returns an error):

```powershell
.\DevOps\Formatting\Format-Code.ps1 -Check
```

The formatter is discovered through PATH or Visual Studio Installer. To select a specific LLVM version:

```powershell
.\DevOps\Formatting\Format-Code.ps1 -ClangFormatPath 'C:\Program Files\LLVM\bin\clang-format.exe'
```

Use the same clang-format version across the team for consistent results. Review the Git diff after formatting.

## Test module policy

All automation tests must live in dedicated test modules named `<PluginName>Tests`.
Do not place test implementations or automation framework includes in production
Editor or Runtime modules. Test modules depend on the production module; production
modules must not depend on test modules. Existing tests should follow this rule
when moved or extended.

ContentBrowserToolkit tests live in `ContentBrowserToolkit/Source/ContentBrowserToolkitTests`,
a dedicated Editor module registered in the plugin descriptor and loaded at PostEngineInit.
The production module has no dependency on the test module. CI retains the
`ContentBrowserToolkit.Audit.*` test names.

## Interactive cleanup

Double-click `Cleanup/Clean-Project.bat`. Quick cleanup removes project and source-plugin
`Intermediate` and `Binaries`. Deep cleanup also removes `.vs` and solution files,
then asks whether to keep `Saved` and the project `DerivedDataCache` (default: keep).
Nested plugins are supported; binaries of plugins without sources are preserved.
The script lists selected paths and requires typing `DELETE` before removal.
Use `./DevOps/Cleanup/Clean-Project.ps1 -WhatIf` to preview without deleting anything.
Close project editors and builds first. Links and junctions in deletion paths are
rejected. `Content`, `Source`, `Config`, `Build` and global engine caches are not targets.
After cleanup, regenerate project files and rebuild. Set `CLEAN_PROJECT_NO_PAUSE=1`
to prevent the BAT wrapper from pausing after completion.

## UE 5.8 validation and synchronization

`.github/workflows/validate-ue58.yml` validates pushes and trusted same-repository
pull requests targeting `main` or `5.8`, and supports manual dispatch on either branch. Fork PRs and
PR authors without OWNER/MEMBER/COLLABORATOR association are skipped on the persistent
self-hosted runner. A maintainer must review those contributions before running them.
The checkout is pinned to the event SHA (the merge revision for pull requests),
verified before execution, and recorded with the engine version in `Source.json`.

Use a Windows X64 runner labeled `unreal-5.8`. The existing local Tools-Project runner
can carry both engine labels when both installations are available; one runner executes
one job at a time. The listener must be online. A manually started listener does not
restart automatically after reboot.

Repository variables `UE_ROOT_5_8` and `UE58_MSVC_VERSION` override the defaults
`C:\Program Files\Epic Games\UE_5.8` and `14.50.35717`. These defaults match the verified
local installation. The compiler is explicit because a fresh CI checkout has no local
Saved/UnrealBuildTool configuration. Select a toolchain installed on the runner.

```powershell
./DevOps/Tests/Test-Project.ps1 -EngineRoot 'C:\Program Files\Epic Games\UE_5.8' -CompilerVersion '14.50.35717'
```

Missing or failed tests fail validation. The step exposes its unique report directory
before the build starts, so failure logs can be uploaded without including stale reports
from earlier runs. Artifacts include build/automation logs, selected test names and
source metadata. The validation job has read-only repository permissions. The existing
`5.5` synchronization workflow is unchanged.

After successful validation, pushes to `5.8` publish the same source SHA to
`Tools-Plugins/5.8` using the existing `TOOLS_PLUGINS_DEPLOY_KEY`. Pull requests
never publish. The `main` branch is the primary UE 5.8 development line: push, PR
and manual runs validate without export, even when **publish** is enabled.
On `5.8`, manual dispatch publishes only when **publish** is explicitly enabled.
Only the nine managed plugin directories are staged; generated/local files are excluded.
The downstream collection workflow exports changed payloads to the three standalone
`5.8` branches. A `5.8` run never pushes to `5.5` or `main`; no-op exports create no commits.

Before enabling publication, create `5.8` branches in Tools-Plugins,
CppTemplateGenerator, TextureChannelPacker and DataAssetManager from their existing
`5.5` branches, and install the version-aware downstream workflow in Tools-Plugins/5.8.
The downstream job skips the branch-creation event so the old bootstrap payload is
not exported; the first validated upstream update starts normal synchronization.
The deploy keys must have write access to their matching repositories. Version `5.5`
continues using its existing independent publication chain.

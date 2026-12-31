# ToolsProject Plugin Guide

**English** | [Русский](Plugins.ru.md)

[Back to the repository overview](../README.md)

![ToolsProject editor workspace](Images/ToolsProjectImage.jpg)

ToolsProject is an Unreal Engine editor tooling workspace. Its nine established plugins cover C++ creation, content auditing, Data Assets, scene organization, performance recording, textures, editing, validation, and graph organization. IntelligentViewport is experimental on UE 5.8.

## Overview

| Plugin | Purpose | Full documentation |
| --- | --- | --- |
| CppTemplateGenerator | Native subclasses and ordinary C++ classes from the Tools menu. | [README](../Plugins/CppTemplateGenerator/README.md) |
| ContentBrowserToolkit | Content Browser filters, asset relationships, folder audits and migration previews. | [README](../Plugins/ContentBrowserToolkit/README.md) |
| DataAssetManager | Data Asset browsing, bulk editing, validation, comparison and references. | [README](../Plugins/DataAssetManager/README.md) |
| OutlinerToolkit | Actor columns, filters, batch operations and scene audits. | [README](../Plugins/OutlinerToolkit/README.md) |
| PerformanceInspector | Live timing graphs, gameplay captures, markers, budgets and reports. | [README](../Plugins/PerformanceInspector/PerformanceInspector/README.md) |
| TextureChannelPacker | Pack, repack, unpack, preview and save texture-channel presets. | [README](../Plugins/TextureChannelPacker/README.md) |
| UNotepad | Dockable source, text, JSON, CSV and Verse editing. | [README](../Plugins/UNotepad/README.md) |
| ValidatorX | Searchable Blueprint and Material validation dashboard. | [README](../Plugins/ValidatorX/README.md) |
| WireBundle | Native reroute bundles, shape editing, alignment, collapse and obstacle-aware routing. | [README](../Plugins/WireBundle/README.md) |
| IntelligentViewport (experimental) | Search loaded actors by name, tag, component or material; select and focus results. | [README](../Plugins/IntelligentViewport/README.md) |

## Requirements and installation

- Use `5.5` for Unreal Engine 5.5 or `5.8` for Unreal Engine 5.8. The primary development branch `main` uses UE 5.8.
- Windows x64, matching engine installation, Visual Studio C++ toolchain and Windows SDK are required for verified editor builds. The UE 5.8 CI toolchain selects MSVC `14.50.35717`.
- Generate project files for `ToolsProject.uproject` and build `ToolsProjectEditor` in Development Editor. For individual plugins, copy the complete folder to the host project's `Plugins` directory and rebuild the host Editor target.

See [Quick Start](../README.md#quick-start) and the plugin's README for installation and engine/platform limits.

## Project modules

| Module | Type |
| --- | --- |
| `ToolsProject` | Runtime project module |
| `ToolsProjectEditor` | Editor project module |
| `CppTemplateGenerator`, `ContentBrowserToolkit`, `DataAssetManager`, `OutlinerToolkit`, `TextureChannelPacker`, `UNotepad`, `ValidatorX`, `WireBundle` | Editor plugin modules |
| `PerformanceInspectorRuntime` | Runtime capture module |
| `PerformanceInspectorEditor` | Editor panel and PIE integration |
| `IntelligentViewport` | Experimental editor module |

Test modules are listed below. Full plugin instructions are maintained in their own READMEs to avoid conflicting documentation.

## Technical reference

### OutlinerToolkit

Column identifiers: `HiddenInGame`, `ActorLock`, `SimulatePhysics`, `SetMobility`, `Tick`, `CastShadows`, `Nanite`, `NaniteKeepTrianglePercent`, `CollisionPreset`, `GenerateOverlapEvents`, `CustomDepth`, `CustomDepthStencil`, `ActorTags`.

Audit criteria: `TickEnabled`, `NoFolder`, `EditorOnly`, `TooManyComponents`, `BadActorScale`, `BadComponentScale`, `PhysicsEnabled`, `InvalidPhysicsMobility`, `OverlapEvents`, `MovableShadows`, `InvalidStaticMesh`, `InvalidMaterials`, `TooManyMaterials`. Filter by severity and issue type, inspect actor details, apply supported fixes, or persist ignored issues.

### PerformanceInspector

The live graph supports 100, 300 and 1000 samples, per-metric visibility, automatic scaling, and 60/30 FPS or unlocked budgets. The runtime `UPerformanceCaptureSubsystem` records sessions, adds categorized event markers, returns an `FPerformanceCaptureReport` and identifies the dominant CPU Game, CPU Render, CPU RHI, GPU or Unknown bottleneck. Use Blueprint functions in `UPerformanceCaptureBlueprintLibrary` or the subsystem directly.

Command-line capture flags (assign numeric values after `=`):

| Purpose | Flags |
| --- | --- |
| Capture control | `-PerformanceInspectorAutoCapture`, `-PerformanceInspectorCaptureDuration=` |
| Average limits | `-PerformanceInspectorMinAverageFPS=`, `-PerformanceInspectorMaxAverageFrameTimeMs=`, `-PerformanceInspectorMaxAverageGameThreadTimeMs=`, `-PerformanceInspectorMaxAverageRenderThreadTimeMs=`, `-PerformanceInspectorMaxAverageInputLatencyTimeMs=`, `-PerformanceInspectorMaxAverageRHITTimeMs=` |
| Peak limits | `-PerformanceInspectorMaxPeakFrameTimeMs=`, `-PerformanceInspectorMaxPeakGameThreadTimeMs=`, `-PerformanceInspectorMaxPeakRenderThreadTimeMs=`, `-PerformanceInspectorMaxPeakInputLatencyTimeMs=`, `-PerformanceInspectorMaxPeakRHITTimeMs=` |
| Completion | `-PerformanceInspectorExitOnComplete`, `-PerformanceInspectorFailOnThresholdFailure` |

### UNotepad

Default source extensions: `h`, `hh`, `hpp`, `hxx`, `inl`, `ipp`, `cpp`, `cc`, `cxx`, `cs`, `verse`. The editor supports line comments, duplication, move line, whitespace cleanup, tab/space conversion, LF/CRLF normalization, final newline and header/source navigation. Verse highlighting is lexical only; semantic diagnostics, completion and compilation are not integrated. Build Verse in UEFN.

### ValidatorX

| Category | Validator identifiers |
| --- | --- |
| Blueprint | `BranchConditionValidator`, `EmptyBranchValidator`, `DeadBranchValidator`, `DebugCallValidator`, `DefaultAssignmentValidator`, `EmptyFunctionValidator`, `EmptyMacroValidator`, `UnusedFunctionValidator`, `UnusedMacroValidator`, `UnusedNodeValidator`, `GlobalVariableNeverUsedValidator`, `LocalVariableNeverUsedValidator`, `LocalGlobalNameConflictValidator`, `CircularDependencyValidator`, `LongFunctionValidator`, `TickUsageValidator`, `UnhandledCastFailureValidator`, `UnboundEventDispatcherValidator` |
| Material | `MaterialPositionOffsetValidator`, `TextureSampleCountMaterialValidator`, `TranslucentMaterialValidator`, `TwoSidedMaterialValidator` |

Validator findings require review; enabled state is persisted in config. Node-specific findings can link to Blueprint graph locations.

## Testing

| Plugin | Automation module |
| --- | --- |
| CppTemplateGenerator | `CppTemplateGeneratorTests` |
| ContentBrowserToolkit | `ContentBrowserToolkitTests` |
| DataAssetManager | `DataAssetManagerTests` |
| OutlinerToolkit | `OutlinerToolkitTests` |
| PerformanceInspector | `PerformanceInspectorRuntime` (`WITH_DEV_AUTOMATION_TESTS`) |
| TextureChannelPacker | `TextureChannelPackerTests` |
| UNotepad | `UNotepadTests` |
| ValidatorX | `ValidatorXTests` |
| WireBundle | `WireBundleTests` |
| IntelligentViewport | `IntelligentViewportTests` (experimental, separate verification) |

From the repository root on the appropriate branch:

```powershell
./DevOps/Tests/Test-Project.ps1 -EngineRoot 'C:\Program Files\Epic Games\UE_5.8' -CompilerVersion '14.50.35717'
```

For UE 5.5, select its installation and omit the 5.8-specific compiler argument. If neither `-EngineRoot` nor `UE_ROOT` is set, the runner selects the installed engine from the project's EngineAssociation. See [DevOps guide](../DevOps/README.md).

The recorded [UE 5.5 CI](https://github.com/HexForgeDeveloper/Tools-Project/actions/runs/52932927347) and [UE 5.8 CI](https://github.com/HexForgeDeveloper/Tools-Project/actions/runs/52933362059) each passed 266 headless tests for their tested revisions. Headless CI excludes `.UI` and WireBundle Material scenarios. Run the separate [TextureChannelPacker rendered tests](../Plugins/TextureChannelPacker/Tests/README.md) and [WireBundle rendered UI suite](../Plugins/WireBundle/README.md#automation-driver-ui-suite) as needed. Headless validation does not establish full UI or packaged-plugin readiness.

For local C++ analysis, see [Static analysis with clang-tidy](StaticAnalysis.md).

## Distribution and synchronization

```text
Tools-Project/5.5 -> Tools-Plugins/5.5 -> standalone repositories/5.5
Tools-Project/5.8 -> Tools-Plugins/5.8 -> standalone repositories/5.8
```

Upstream CI and CD are separate manual workflows defined on `main`. CI builds and tests the selected version branch on the Windows self-hosted runner; CD on GitHub-hosted Ubuntu verifies successful reports for the current branch SHA and prepares a dry-run diff. Publishing requires explicit `publish=true`; a non-empty publication may trigger downstream synchronization. A no-op creates no commit.

[Tools-Plugins](https://github.com/HexForgeDeveloper/Tools-Plugins) contains the nine managed plugins. The standalone repositories are [CppTemplateGenerator](https://github.com/HexForgeDeveloper/CppTemplateGenerator), [TextureChannelPacker](https://github.com/HexForgeDeveloper/TextureChannelPacker) and [DataAssetManager](https://github.com/HexForgeDeveloper/DataAssetManager). IntelligentViewport is not exported. Synchronization updates source payloads, not packaged releases; standalone README files are maintained independently.

See [CI/CD setup and commands](../DevOps/README.md#cicd-workflows).

## Status and contributing

ToolsProject is actively developed; APIs, UI and validation rules may evolve. DataAssetManager is beta in the source workspace, and IntelligentViewport is experimental. Keep contributions focused and run the relevant automation tests. See [MIT License](../LICENSE).

# Data Asset Manager

**English** | [Русский](README.ru.md)

Data Asset Manager is an Unreal Editor plugin that brings Data Asset browsing, editing, comparison, and validation into one workspace.

When a project contains many Data Assets, opening them individually makes it harder to review settings, compare variants, and track unsaved changes. Data Asset Manager provides a searchable list across configured project folders and enabled project plugin content roots, with embedded Details panels for editing selected assets.

![Data Asset Manager workspace](Resources/DataAssetManagerImage.jpg)

**Status:** beta in Tools-Project. This branch targets Unreal Engine 5.8 on Windows. The source checkout includes the dedicated test module; standalone packages omit it. Build and run the automated checks for the current revision before publishing a release package.

## Features

- **Find the assets you need.** Search by asset name and combine class, project plugin, Modified Only and Invalid Only filters. Search does not inspect arbitrary property values.
- **Review and edit several assets in one window.** Inspect separate Details panels for the selected assets, or open Unreal's Property Matrix for tabular editing.
- **Compare two variants.** View editable top-level property differences between assets of the same class and copy supported values in either direction.
- **Track unsaved work.** Use Modified Only to find dirty Data Assets and save selected assets or all dirty Data Assets within the scan scope, including entries hidden by filters.
- **Check your data rules.** Run each asset's `IsDataValid` implementation and inspect errors and warnings in Message Log. Invalid Only filters validation results; it is not continuous background validation and does not provide project-specific rules automatically.
- **Inspect dependencies.** Review package dependencies and referencers with Reference Inspector, then navigate to related assets or Unreal's Reference Viewer.
- **Reduce repetitive editing.** Create, rename, duplicate, move and delete assets through Unreal's asset tools. Exchange property values through JSON, reset properties to defaults, randomize supported numeric/color values and reorder array elements. Supported numeric properties have configurable randomization ranges.
- **Use existing Unreal tools from the same workspace.** Open selected assets, locate them in Content Browser, copy references or paths, inspect metadata, and launch Size Map, Asset Audit or source control tools.

## Example workflow

Configure `/Game/Data` as a scan directory, filter a Data Asset class, and select the entries you want to review. Edit their properties in the manager, compare two variants with **DataAsset Diff**, run validation, then save your changes without opening a separate editor for every asset.

Data Asset Manager manages Data Asset instances in the editor. It uses Unreal's existing asset tools and validation hooks. It does not configure runtime asset loading, cooking or Primary Asset rules for you.

## Installation

### Packaged Win64 release

1. Download the Win64 plugin package for your engine version from [DataAssetManager releases](https://github.com/HexForgeDeveloper/DataAssetManager/releases). The UE 5.8 package was verified on UE 5.8.4 for Windows.
2. Close Unreal Editor and extract the `DataAssetManager` folder into `<YourProject>/Plugins/`, so the descriptor is at `<YourProject>/Plugins/DataAssetManager/DataAssetManager.uplugin`.
3. Open the project and enable **DataAssetManager** in the Plugins window if needed. Restart if requested.
4. Open **Tools > Data Asset Manager**.

The packaged Win64 release was verified in a content-only project without rebuilding. A package for a different engine version or platform may require a source build.

### Source distribution

1. Close Unreal Editor and copy the complete folder containing `DataAssetManager.uplugin` to `<YourProject>/Plugins/DataAssetManager`.
2. Generate project files and build your project's Editor target with an Unreal-compatible C++ toolchain.
3. Open the project, enable **DataAssetManager** if needed, and open **Tools > Data Asset Manager**.

For a content-only project without an Editor target, use the matching packaged release or build the plugin with Unreal AutomationTool `BuildPlugin` first.

The plugin declares dependencies on **Editor Scripting Utilities** and **Asset Manager Editor**. Both are editor plugins; the manager has no runtime module.

## First use

1. Open **Project Settings > Plugins > DataAssetManager**.
2. Configure **Scanned Asset Directories** using Unreal package paths such as `/Game/Data`. The default is `/Game`.
3. Configure **Excluded Scan Asset Types** if some classes should be hidden.
4. Open the manager and select one or more assets to inspect their separate Details panels.
5. Save the selected assets after editing. **Save All** applies to dirty Data Assets in the manager scan scope, including entries hidden by filters.

Enabled project plugin content roots are also scanned. Use **Validate Selected** or **Validate All** to populate validation results; rerun validation after editing when you need updated results. Invalid Only becomes available when validation finds invalid assets.

The Documentation menu opens the configurable **Documentation URL**; it does not open a page when that setting is empty.

## Randomization controls

Numeric properties provide expandable **Min** and **Max** controls for randomization. Expansion is tracked separately for each Data Asset selection, so expanding controls on one asset does not expand them on another. Custom ranges are shared across assets for the same property; properties declared on different types have separate ranges.

Until you customize a range, its bounds follow the current randomization defaults in **Project Settings > Plugins > DataAssetManager**, constrained by the property's `ClampMin` and `ClampMax` metadata and numeric type limits. Settings changes apply the next time the controls read their bounds, without reopening the manager.

Use the range reset button to discard a custom range and restore the current Project Settings defaults with the same property constraints. Resetting the range does not change the asset's property value or expand or collapse its controls. A custom range remains in effect until reset, even when Project Settings change.

## Comparison and references

Select two assets of the same class and choose **DataAsset Diff**. The comparison shows editable top-level property differences. Copy buttons apply a property value to the opposite asset and refresh the comparison.

Properties containing instanced objects can be compared, but copying them is not supported. Rejected copies leave the target unchanged.

Reference Inspector displays package dependencies, referencers and unresolved dependency packages. A "potentially unused" result is an inspection hint, not proof that an asset is safe to delete: dynamically constructed paths and external consumers may not be represented by registry references.

## Undo, saving and JSON

Property copy, reset, JSON import, color randomization and array reordering have automated Undo/Redo coverage. These checks do not establish undo support for every property type or every editor operation.

Rename and move retain standard Unreal Asset Tools behavior; the plugin does not guarantee Ctrl+Z recovery for these operations. Deletion uses Unreal's confirmation workflow and may invalidate transaction history. Saving writes packages to disk; Undo changes editor state and does not restore a previous file revision.

Reset to class defaults currently skips an entire asset when editable containers or structs contain instanced object references, preserving its existing data. Direct instanced object properties are supported.

JSON is a property interchange format, not a complete package backup or asset migration format. Referenced assets must be available in the receiving project. Numeric integer randomization accepts only finite intervals and restricts double-based bounds to exactly representable integers within `+/- (2^53 - 1)` and the property type limits.

## Source layout

- `Source/DataAssetManager/Public` and `Private`: editor module API and implementation.
- `UI`: main manager and independent creation, comparison and reference inspection windows.
- `Services`: asset operations, registry subscription ownership and integer randomization.
- `Models`: asset list sorting and filtering.
- `Customization`: Details panel commands and property extensions.
- `Source/DataAssetManagerTests`: dedicated editor automation module. Production code does not depend on this module.

## Tests

In Unreal Editor, open the Automation tab in Session Frontend, select the `DataAssetManager` group and run the tests. The same group can be run from a terminal:

```powershell
& '<UE>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' '<Project>.uproject' `
    -unattended -nopause -nosplash -nosound -NullRHI `
    '-ExecCmds=Automation RunTests DataAssetManager' `
    '-TestExit=Automation Test Queue Empty' `
    '-ReportExportPath=<AbsoluteReportDirectory>'
```

Replace the engine, project and report paths. Inspect the exported report; a zero process exit code alone does not prove all requested tests ran successfully. NullRHI tests exercise logic and widget construction, not visual rendering or physical mouse/keyboard interactions.

Test assets are generated in process-specific package directories. Keep generated artifacts, `Binaries`, `Intermediate` and test reports out of a source release.

## UE 5.8 release verification

Verified on 2026-12-14 with Unreal Engine 5.8.4, Win64 Development and MSVC 14.50.35717:

- All 64 DataAssetManager automation cases passed with rendering enabled, including the three Modified Only refresh scenarios excluded from the standard headless CI selection.
- Unreal AutomationTool `BuildPlugin` successfully produced a standalone package without the test module.
- The packaged plugin loaded in a fresh content-only project. Interactive checks covered property editing, saving, Modified Only refresh, Diff property copying, folder hierarchy and moving two assets.
- Production source files matched the `5.8` branches of Tools-Plugins and the standalone DataAssetManager repository.

These checks cover this Windows configuration. They do not establish compatibility with other engine versions or platforms. Use the engine's preferred compiler toolchain when building from source; the verified package used MSVC 14.50 rather than 14.38.

## License

See [LICENSE](LICENSE). Unreal Engine and its components remain subject to their own terms.

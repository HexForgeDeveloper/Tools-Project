<p align="center">
  <img src="Docs/Images/ToolsProjectImage.jpg" alt="ToolsProject plugins inside Unreal Editor" width="1000">
</p>

<h1 align="center">ToolsProject</h1>

<p align="center"><strong>English</strong> | <a href="README.ru.md">Русский</a></p>

<p align="center">
  <strong>A focused collection of Unreal Engine editor tools for faster, cleaner production workflows.</strong>
</p>

<p align="center">
  Nine established plugins and one experimental plugin for content management, editor productivity, validation, performance analysis, and graph organization.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Unreal%20Engine-5.5%20%7C%205.8-303846" alt="Unreal Engine 5.5 and 5.8 branches">
  <img src="https://img.shields.io/badge/Platform-Windows-0078D4" alt="Windows">
  <img src="https://img.shields.io/badge/Plugins-10-6D5BD0" alt="Ten plugins, including one experimental plugin">
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-2E9E5B" alt="MIT License"></a>
</p>

<p align="center">
  <a href="#quick-start">Quick Start</a> •
  <a href="#one-workspace-ten-focused-tools">The Toolkit</a> •
  <a href="Docs/Plugins.md">Full Documentation</a> •
  <a href="#testing">Testing</a>
</p>

---

## One workspace. Ten focused tools.

ToolsProject brings everyday Unreal Editor improvements into one coherent workspace. Use the complete project or take individual plugins into your own toolchain.

| Tool | Focus | Highlights |
| --- | --- | --- |
| [**CppTemplateGenerator**](Plugins/CppTemplateGenerator/README.md) | C++ workflow | Create native subclasses from configured parents or plain C++ classes through Unreal's None template. |
| [**ContentBrowserToolkit**](Plugins/ContentBrowserToolkit/README.md) | Content audit | Trace map usage, preview folder migration, and compare asset settings directly in the Content Browser. |
| [**DataAssetManager**](Plugins/DataAssetManager/README.md) | Data Assets | Browse, filter, validate, compare, and maintain Data Assets in bulk. |
| [**OutlinerToolkit**](Plugins/OutlinerToolkit/README.md) | Scene organization | Add useful Outliner columns, actor batch actions, filters, and world audits. |
| [**PerformanceInspector**](Plugins/PerformanceInspector/PerformanceInspector/README.md) | Performance | Capture frame metrics, inspect live graphs, add markers, and export reports. |
| [**TextureChannelPacker**](Plugins/TextureChannelPacker/README.md) | Textures | Pack, repack, unpack, and preview texture channels through reusable presets. |
| [**UNotepad**](Plugins/UNotepad/README.md) | Editing | Edit text, source code, JSON, CSV, and Verse without leaving Unreal Editor. |
| [**ValidatorX**](Plugins/ValidatorX/README.md) | Validation | Manage project validators from a searchable Data Validation dashboard. |
| [**WireBundle**](Plugins/WireBundle/README.md) | Graphs | Organize Blueprint and Material wires with native reroute bundles. |
| [**IntelligentViewport — Experimental**](Plugins/IntelligentViewport/README.md) | Viewport search | Find loaded actors by name, tag, component name or material; inspect matches, select results and focus actors. |

<p align="center">
  <a href="Docs/Plugins.md"><strong>Explore the complete plugin guide</strong></a>
</p>

**Experimental:** Intelligent Viewport is available on main and 5.8. Its APIs and behavior may change; it is not included in the existing nine-plugin export pipeline.

## A closer look

<table>
  <tr>
    <td width="50%">
      <a href="Plugins/DataAssetManager/README.md"><img src="Plugins/DataAssetManager/Resources/DataAssetManagerImage.jpg" alt="Data Asset Manager"></a>
    </td>
    <td width="50%">
      <a href="Plugins/OutlinerToolkit/README.md"><img src="Plugins/OutlinerToolkit/Resources/OutlinerToolkitImage.jpg" alt="Outliner Toolkit"></a>
    </td>
  </tr>
  <tr>
    <td width="50%">
      <a href="Plugins/PerformanceInspector/PerformanceInspector/README.md"><img src="Plugins/PerformanceInspector/PerformanceInspector/Resources/PIImage.jpg" alt="Performance Inspector"></a>
    </td>
    <td width="50%">
      <a href="Plugins/TextureChannelPacker/README.md"><img src="Plugins/TextureChannelPacker/Resources/TextureChannelPackerImage.jpg" alt="Texture Channel Packer"></a>
    </td>
  </tr>
</table>

## Quick Start

### Choose an engine branch

| Branch | Engine | Verification |
| --- | --- | --- |
| [`5.5`](https://github.com/HexForgeDeveloper/Tools-Project/tree/5.5) | UE 5.5 | [266 headless tests passed](https://github.com/HexForgeDeveloper/Tools-Project/actions/runs/52932927347) at `73238d8`. |
| [`main`](https://github.com/HexForgeDeveloper/Tools-Project/tree/main) | UE 5.8 | Primary development branch; manual CI selects the engine-version branch. |
| [`5.8`](https://github.com/HexForgeDeveloper/Tools-Project/tree/5.8) | UE 5.8 | [266 headless tests passed](https://github.com/HexForgeDeveloper/Tools-Project/actions/runs/52933362059) at `8c3efe5`. |

Use Windows x64, the matching Unreal Engine installation, a compatible Visual Studio
C++ toolchain and Windows SDK. The verified UE 5.8 CI configuration explicitly selects
MSVC `14.50.35717`; see [development scripts](DevOps/README.md) for CI setup.

### Open the workspace

```powershell
git clone --branch main https://github.com/HexForgeDeveloper/Tools-Project.git
cd Tools-Project
```

For the UE 5.8 export branch, use `--branch 5.8`. For UE 5.5, use `--branch 5.5` instead. Close the editor before switching
engine branches. Regenerate project files and rebuild with the selected engine;
previously generated binaries and project files may need cleaning after a switch.

1. Generate Visual Studio project files for `ToolsProject.uproject` using the matching engine.
2. Build `ToolsProjectEditor` for **Win64 / Development Editor**.
3. Open `ToolsProject.uproject` with that engine and launch the tools from the editor menus or toolbar.

Each plugin has its own README linked in the table above. Performance Inspector's
installable folder is nested at `Plugins/PerformanceInspector/PerformanceInspector`.
See the [plugin guide](Docs/Plugins.md) for the full feature reference.

### Use individual plugins

The plugins are synchronized to [Tools-Plugins](https://github.com/HexForgeDeveloper/Tools-Plugins). Select the same `5.5` or `5.8` branch as your host engine, copy the required plugin folder into your project's `Plugins` directory, regenerate project files, and build the Editor target. CppTemplateGenerator, TextureChannelPacker and DataAssetManager also have standalone repositories linked from the [plugin guide](Docs/Plugins.md#distribution-and-synchronization).

## Testing

The project-wide runner builds the editor and verifies the selected headless tests
from all nine plugin groups. Run from the repository root with an explicit engine:

```powershell
./DevOps/Tests/Test-Project.ps1 -EngineRoot 'C:\Program Files\Epic Games\UE_5.8' -CompilerVersion '14.50.35717'
```

For branch `5.5`, pass its UE 5.5 installation to `-EngineRoot` and omit the
5.8-specific compiler argument. Without `-EngineRoot` or `UE_ROOT`, the script
selects the installed engine from the project's EngineAssociation.

Reports are saved to a unique directory under `Saved/CI`. CI excludes `.UI` tests
and WireBundle Material scenarios. The verified [UE 5.5 run](https://github.com/HexForgeDeveloper/Tools-Project/actions/runs/52932927347)
and [UE 5.8 run](https://github.com/HexForgeDeveloper/Tools-Project/actions/runs/52933362059)
each passed 266 headless tests. These runs cover the specific validated revisions,
not full UI coverage or packaged-plugin installation readiness.

For rendered TextureChannelPacker tests, see its [test instructions](Plugins/TextureChannelPacker/Tests/README.md).
For WireBundle's rendered graph scenarios, see its [README](Plugins/WireBundle/README.md).

### GitHub Actions

CI and CD are separate manual workflows defined on `main`. In GitHub Actions,
select **CI - Tools Project**, choose the main workflow branch and engine version,
and run validation on the dedicated Windows self-hosted runner. After a successful
CI for the current version-branch SHA, run **CD - Sync Plugins** on GitHub-hosted
Ubuntu. CD defaults to dry-run; enable **publish** only after reviewing the diff.
The collection exports changed CppTemplateGenerator, TextureChannelPacker and
DataAssetManager payloads to their matching standalone branches.

See [CI/CD setup and commands](DevOps/README.md#cicd-workflows) for the full process.

For local C++ static analysis, run `./DevOps/Analysis/Analyze-Code.ps1 -EngineRoot 'C:\Program Files\Epic Games\UE_5.8' -Plugin ContentBrowserToolkit`.
See the [clang-tidy setup and report guide](Docs/StaticAnalysis.md) for LLVM requirements,
file selection, and diagnostic exit status.

## Project Status

ToolsProject is under active development. The editor tools are usable, but APIs, UI details, and validation rules may continue to evolve.

Contributions are welcome. Keep changes focused and run the relevant automation tests for modified plugins.

## License

Released under the [MIT License](LICENSE).

# ValidatorX

**English** | [Русский](README.ru.md)

Manage additional Blueprint and Material rules for Unreal Editor's Data Validation system.

![ValidatorX dashboard](Resources/ValidatorXImage.jpg)

## Compatibility

Use the source from the branch matching your engine: **5.5** for UE 5.5, or
**5.8** for UE 5.8. This source line uses UE 5.8 on **main** and the **5.8** export branch. Build the host project's
Editor target with a compatible Visual Studio C++ toolchain and Windows SDK.

The Tools-Project UE **5.8.4 / Windows x64** editor build and this plugin's selected
headless automation tests passed in the [verified CI run](https://github.com/HexForgeDeveloper/Tools-Project/actions/runs/46699692122).
That run does not establish complete UI coverage or validate a packaged plugin in
another project. Other platforms and engine versions require separate verification.
Rebuild source plugins for the target engine; compiled binaries are engine-specific.


## Getting started

Copy the complete `ValidatorX` folder into your project's `Plugins` directory. For a source installation, regenerate project files and build the Editor target. Enable **ValidatorX** in **Edit > Plugins** and restart when prompted.

1. Open **Tools > Open ValidatorX**.
2. Search the dashboard and enable the rules you want to apply. Use the bulk controls to enable or disable all listed rules. The enabled states are saved to config.
3. Run Unreal's asset validation from the Content Browser and review findings in **Message Log**. Node-specific findings can include links to the Blueprint graph location.

## Rule coverage

| Asset type | Examples |
| --- | --- |
| Blueprint | Unconnected branch conditions and execution paths, debug calls, unused functions and variables, long functions, unhandled cast failures, and unbound dispatchers. |
| Material | World Position Offset, texture sample count, translucent blend modes, and two-sided rendering. |

Rules report findings for review. For example, a two-sided material can be intentional for foliage. Enable the rules that match your project's conventions.

Run the `ValidatorX` Automation group for dashboard state, validation rules, and graph utilities.

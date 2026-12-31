# CppTemplateGenerator

**English** | [Русский](README.ru.md)

[![C++ Template Generator Demo](https://img.youtube.com/vi/bXFA1NqigD4/maxresdefault.jpg)](https://www.youtube.com/watch?v=bXFA1NqigD4)

Create native Unreal subclasses from configured parents, or an ordinary C++ class through Unreal's None template. The **New C++ Template...** submenu sits directly below **New C++ Class...** in the Tools menu.

## Compatibility

Use the source from the branch matching your engine: **5.5** for UE 5.5, or
**5.8** for UE 5.8. This source line uses UE 5.8 on **main** and the **5.8** export branch. Build the host project's
Editor target with a compatible Visual Studio C++ toolchain and Windows SDK.

The Tools-Project UE **5.8.4 / Windows x64** editor build and this plugin's selected
headless automation tests passed in the [verified CI run](https://github.com/HexForgeDeveloper/Tools-Project/actions/runs/46699692122).
That run does not establish complete UI coverage or validate a packaged plugin in
another project. Other platforms and engine versions require separate verification.
Rebuild source plugins for the target engine; compiled binaries are engine-specific.


## Requirements and installation

This is an editor-only source plugin. See the compatibility requirements above.

Close Unreal Editor, copy the complete `CppTemplateGenerator` folder into `<YourProject>/Plugins/`, then reopen the project and enable **C++ Template Generator** under Edit > Plugins. Restart when prompted. Keep only one installed copy of the plugin across the project and engine directories.

For a source checkout, regenerate project files and build the project's Editor target in Development configuration. A packaged Win64 plugin includes compiled editor modules for the matching engine version.

## Supported behavior

The initial list contains Actor, ActorComponent, Pawn, Character, GameModeBase and HUD. Configure the list in Project Settings > Plugins > C++ Template Generator, or use Template Settings in the submenu. Native subclasses of Actor and ActorComponent are supported; final class eligibility is checked by Unreal's wizard.

Adding the first C++ class to a Blueprint-only project creates the project's source module. If Unreal asks you to close the editor and build from the IDE, close it, build `<YourProject>Editor` for Win64 Development, then reopen the project. The class becomes available after successful compilation.

## Usage

1. Enable CppTemplateGenerator and restart Unreal Editor.
2. Open **Tools → Programming → New C++ Template… → Template Settings…**.
3. Configure **Template Classes**. Native Actor and ActorComponent subclasses are supported; duplicates, deprecated/replaced classes and Blueprint-generated classes are rejected. An empty slot is allowed while editing settings.
4. Choose a class in **New C++ Template…**, then choose the new class name and module in Unreal's wizard.
5. Complete the wizard and compile the generated class using the project's normal C++ workflow.

The plugin selects a parent class or Unreal's EmptyCpp template; it does not supply arbitrary file templates or copy the selected class's implementation. A working C++ toolchain is required by Unreal's wizard. Unreal performs the final module/export and class-name checks.

## Plain C++ class (None)

The **New C++ Class...** entry inside **New C++ Template...** opens Unreal's
standard wizard with **None** as its only featured template. Choose **None**, click
**Next**, and select the class name, module and destination path. The engine creates
an ordinary `.h` / `.cpp` class with a constructor and destructor, without `UCLASS`,
`GENERATED_BODY` or a UObject parent. This entry is separate from the configured
**Template Classes** list and does not require adding an empty settings slot.

This is the plugin submenu entry, not the top-level **New C++ Class...** command.
The wizard still performs its normal name, module and path checks; this shortcut
does not skip the template-selection page or provide custom file generation.

## Verification

Run the `CppTemplateGenerator` Automation group. It covers settings sanitization, empty slots during editing, unsupported classes and menu registration/cleanup/re-registration.

To check the setup in your project, create an Actor and an Actor Component through the submenu and compile them. Restart the editor to confirm that changes to the parent class list persist.

The existing automated settings and menu-lifecycle tests do not verify the new
plain-class action or its generated files. Plain-class creation was manually
reported working by the author; that is separate from automated coverage.

## Troubleshooting

- Missing menu: confirm that the plugin is enabled and the editor was restarted.
- Missing class entry: check that the configured class is native, supported and not deprecated or replaced.
- Compilation failure: inspect the UnrealBuildTool output and verify the C++ toolchain and selected module. Class generation and compilation are handled by Unreal.
- Diagnostic category: `LogCppTemplateGenerator` in Output Log.

## License

MIT; see the included [LICENSE](LICENSE).

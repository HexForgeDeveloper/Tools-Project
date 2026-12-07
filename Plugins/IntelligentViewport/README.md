# Intelligent Viewport prototype

An experimental UE 5.8 editor plugin that adds one button to the Level Viewport
toolbar, in the left section after the Transform controls. Depending on the
toolbar's label settings, the button can appear as an information icon. Its tooltip
identifies it as **Intelligent Viewport**.

Click it to display **Intelligent Viewport: toolbar button works.** The action also
writes to `LogIntelligentViewport`. It does not modify the scene, selection or camera.

## Build and try

This prototype is enabled in the ToolsProject copy on branch
`test/Intelligent_viewport`. Generate project files, build `ToolsProjectEditor`
with UE 5.8, and open that copy of `ToolsProject.uproject`. Check the **Level
Viewport** toolbar, not the editor's top-level Tools menu or an asset preview.
Restart the editor after installing or enabling the plugin.

## Automation

Run `IntelligentViewport.Toolbar.RegistrationAndCleanup` from the Automation window.
The separate `IntelligentViewportTests` module verifies the real menu entry, nonempty
label/tooltip, insertion anchor, repeated registration and cleanup.
It does not prove rendered placement or the notification's visual appearance;
check those by clicking the button in the editor.

No Workspaces, Inspector or selection tools are implemented. This is not a release.

# Intelligent Viewport

**English** | [Русский](README.ru.md)

![Search Actors panel in the Unreal Editor Level Viewport](Resources/ActorSearch.png)

**Experimental — UE 5.8 editor plugin, version 0.1.0.**

Search actors through their names, tags, components and assigned materials from
**Search Actors** in the Level Viewport toolbar. Review why each actor matched,
manage selection, and focus a result without closing the search panel.

This plugin is under development. Its API and behavior may change.

## Search fields

| Field | Searched value |
| --- | --- |
| All fields | Any of the fields below; one matching field is sufficient. |
| Actor name | The actor's displayed editor label. |
| Actor tag | Values in the actor's Tags array. |
| Component name | Names of components owned by the actor. |
| Material | Names of materials assigned to mesh component slots, including instance overrides. |

**Contains** searches for a substring; **Exact** matches the complete value.
Both ignore letter case. Leading and trailing query whitespace is trimmed.
An empty query returns no results. Each actor appears once with its matching
fields and values listed beneath its label.

## Usage

1. Open a level and choose **Search Actors** in its Level Viewport toolbar.
2. Select a search field and enter a query, such as `Wall` or `Camera`.
3. Choose **Contains** or **Exact**. Results refresh after a short typing delay.
4. Use **Select** to replace actor selection with all results, **Add** to extend
   selection, or **Remove** to remove results from selection without deleting actors.
5. Double-click a result to select its actor and focus the source viewport.
   The panel stays open. Focus is blocked during PIE and when the viewport is
   locked to an actor.

The toolbar button may appear as an icon depending on toolbar label settings.

## Scope and limitations

- Searches loaded actors in the source viewport's editor world only.
- Does not load World Partition actors or search every asset in the Content Browser.
- Material matching uses assigned material names; it does not search parent chains.
- Actor tags and component names are supported; component tags and class-name
  queries are not implemented.
- Search itself does not change actor properties. Selection actions and focus
  change editor selection and the camera.
- Closing and reopening Search Actors preserves its query and filters for that viewport during the current session. Results refresh on reopening.
- **Clear Search** clears the text, results and selected rows without changing filters or scene selection. The search-box clear icon also clears the query.
- Editor selection restrictions still apply; matched and selected counts can differ.
- Workspaces, scene inspection and relationship visualization are not implemented.

## Installation and compatibility

Use the source on the `main` or `5.8` branch of Tools-Project with UE 5.8.
The plugin is enabled for the project's Editor target. For another source project,
copy the entire `IntelligentViewport` folder into `Plugins`, enable the plugin,
regenerate Visual Studio project files, and build the host Editor target.
Restart the editor after enabling or rebuilding the plugin.

The plugin is marked experimental in its descriptor and is not enabled by default
in other projects. It is not currently included in the existing nine-plugin export
to Tools-Plugins and has no separate plugin repository.

## Verification

The UE 5.8 Windows x64 DebugGame build passed with MSVC 14.50.35740
(toolchain folder `14.50.35717`). Six cases in the separate
`IntelligentViewportTests` module passed:

```text
IntelligentViewport.Search.FocusThrottleLifecycle
```

They cover null input, an empty actor reference, cancellation without a viewport,
panel destruction, independent throttle owners and repeated cleanup.
Manual editor checks covered focus between actors while the popup remained open
and the first focus after reopening it.

This is not full automated coverage of search matching, selection, camera animation
or the rendered UI. The older `IntelligentViewport.Toolbar.RegistrationAndCleanup`
test still targets the initial prototype button and requires updating for the
current Search Actors menu. These results do not establish packaged-plugin readiness.

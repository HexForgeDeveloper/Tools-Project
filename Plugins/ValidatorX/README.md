# ValidatorX

**English** | [Русский](README.ru.md)

Manage additional Blueprint, Animation Blueprint, and Material rules for Unreal Editor's Data Validation system.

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
2. Filter the dashboard using the **Type** dropdown and text search together, then enable the desired rules. The category list is generated from registered validators. **Enable All** and **Disable All** affect every registered rule, including filtered-out rows. The enabled states are saved to config.
3. Run Unreal's asset validation from the Content Browser and review findings in **Message Log**. Node-specific findings can include links to the Blueprint graph location.

## Rule coverage

| Asset type | Examples |
| --- | --- |
| Blueprint | Unconnected branch conditions and execution paths, debug calls, unused functions and variables, long functions, unhandled cast failures, and unbound dispatchers. |
| Animation Blueprint | Independently enabled branch conditions, empty branches, debug calls, unhandled cast failures, unused nodes and Sequence pins; structurally unreachable State Machine states. |
| Material | World Position Offset, texture sample count, translucent blend modes, and two-sided rendering. |

Rules report findings for review. For example, a two-sided material can be intentional for foliage. Enable the rules that match your project's conventions.

### Expensive Calls in Tick

Enable **Expensive Calls In Tick Validator** to find potentially expensive
`UGameplayStatics` queries reachable from Event Tick or AI Tick:
`GetAllActorsOfClass`, `GetAllActorsWithTag`, and `GetAllActorsWithInterface`.
For example, connecting Event Tick to Get All Actors Of Class produces a finding
with a **Jump to Expensive Call** action. Prefer cached references or event-driven
updates when appropriate.

The rule follows execution connections within a graph, including both branch
paths, and reports each matching call once. It does not expand functions or
macros, evaluate branch conditions, or measure runtime cost. Disconnected
queries and queries reached only from other events are not reported.
It is independent of Tick Usage Validator. Use the dashboard to toggle it and
**Project Settings > Plugins > ValidatorX > Severity** to set Warning (non-blocking)
or Error (blocking); Default retains the usual ValidatorX warning with an invalid
validation result. Project asset exclusions apply.

### Unused Nodes and Sequence Pins

Enable **Unused Node Validator** for ordinary Blueprints or **Unused Anim Node
Validator** for Animation Blueprints. They share the implementation, but each has
an independent dashboard toggle and project severity. The rules report
unlinked events, calls, macros and variable nodes according to existing
connection heuristics, plus disconnected visible execution pins on Sequence
nodes (for example, an unused Then 0). Nodes inside Comment Boxes are exempt.
Optional outputs on other node types and ordinary data pins are not reported by
the Sequence check. Use **Jump to Sequence** to locate the node.

### Shared Animation Blueprint Graph Rules

The **Animation Blueprint** category provides separate **Anim Branch Condition**,
**Anim Empty Branch**, **Anim Debug Call**, and **Anim Unhandled Cast Failure**
validators. They reuse the ordinary Blueprint analysis across the asset's graphs,
including Event Graph and functions, without registering duplicate findings for
the same asset. Each has its own toggle and severity.

- Branch Condition: an unconnected condition input uses its default value.
- Empty Branch: both Then and Else execution outputs are disconnected.
- Debug Call: matches PrintString, PrintText and names starting with DrawDebug,
  including disconnected or commented calls; this is a name-based heuristic.
- Unhandled Cast Failure: a connected success path has an unconnected Cast Failed
  output. Pure casts without execution pins do not match.

These rules retain the original Blueprint heuristics and navigation actions. The
ordinary Blueprint counterparts no longer run on Animation Blueprint assets.
Enable the animation counterparts separately; previous Blueprint preferences
remain unchanged. Project exclusions apply to both groups.

### Unreachable Animation States

Enable **Unreachable Anim State Validator** under the **Animation Blueprint**
category to identify states in a State Machine with no structural path from
Entry. For example, a disconnected state or isolated cycle produces a finding
with a **Jump to Unreachable State** action.

The rule follows directed transitions, including automatic rules, resolves
selected and global source aliases and single-state target aliases, and follows
valid conduits. Disabled transitions (where supported by the engine) do not create
paths. It skips machines with missing or ambiguous connections, unsupported
bidirectional transitions, or invalid conduit entry instead of duplicating
compiler diagnostics. It does not evaluate transition conditions or guarantee
that a structurally reachable state will execute at runtime.

The rule has an independent dashboard toggle and uses the existing project
severity overrides and asset exclusions.

Run the `ValidatorX` Automation group for dashboard state, validation rules, and graph utilities.

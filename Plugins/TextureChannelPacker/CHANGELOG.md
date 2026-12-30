# Changelog

## 1.0.0

Initial stable release for Unreal Engine 5.5 and 5.8 on Windows x64.

### Features

- Pack channels from multiple textures, Repack channels from a single texture,
  and Unpack selected channels into separate grayscale assets.
- Independent RGBA source mappings and byte constants (0-255).
- Source-format-aware processing for eight integer and floating-point formats.
- RGB and isolated-channel previews, including rendered Slate preview validation.
- Built-in ORM presets, reusable project presets, pattern-based input selection,
  and configurable output settings.
- Compact Repack mappings and contextual tooltips for operation modes, presets,
  actions, preview channels, and output controls.

### Reliability

- Unique output asset names protect existing source and destination assets.
- Input validation, per-buffer memory limits, cooperative cancellation,
  and best-effort rollback of newly created Unpack outputs.
- Separate automation test module covering processing, settings, assets and UI.

### Validation

- UE 5.5.4 and UE 5.8.4 editor builds on Windows x64.
- 266 headless project tests passed on each engine version.
- 52 TextureChannelPacker tests passed without warnings on each engine version,
  including the rendered preview test.
- Independent BuildPlugin packages passed the same 52 tests in separate projects.

Only the listed engine versions and platform were verified. See the [README](README.md)
for supported workflows and limitations.

# Visual styles

All seven styles are built into Nova UI and selectable in the standalone
showcase under Appearance. Classic is the library default; the showcase starts
with Slate. Construct a theme outside an ImGui frame and apply it:

```cpp
Nova::Theme theme = Nova::ThemeForStyle(Nova::VisualStyle::Ember);
Nova::ApplyTheme(theme);
```

| Style | Description |
| --- | --- |
| Classic | Original dark Nova UI design. |
| Eclipse / Orbit | Midnight violet palette and floating capsule controls. |
| Nebula | Graphite surfaces, restrained lilac lighting and compact pill navigation. |
| Vanguard | Dark blue graphite panels, angular controls and cyan selection indicators. |
| Mono | Grayscale ultra-minimal surfaces, slim underlined controls and typography-led hierarchy. |
| Ember | Steel-blue surfaces, coral accents and compact inset controls. |
| Slate | Matte charcoal, cool blue accents, outlined slider handles and understated navigation. |

The dedicated constructors are `EclipseOrbitTheme()`, `NebulaTheme()`,
`VanguardTheme()`, `MonoTheme()`, `EmberTheme()` and `SlateTheme()`.
`Nova::DrawAtmosphere(theme)` is an optional window-local ambient-light pass
called before drawing controls in a window. It does nothing for styles that
disable ambient lighting.

Adjust the returned theme's colors, spacing, scale, rounding and animation
settings before applying it. See [the developer guide](Guide.md) for more examples.

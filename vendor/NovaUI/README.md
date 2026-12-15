# Nova UI

A customizable, native C++ UI framework built on Dear ImGui, with its own
widgets, animations and visual styles.

**Version:** 1.26.0-rc.2 · C++17 core / C++20 extras · Windows & Linux

## Quick start — make your own app

**Start in [main.cpp](main.cpp).** You only need to edit this file to build a standalone Nova application. Window creation, rendering, input, DPI, custom caption controls and startup/close animations are handled by the optional native application host.

**Windows** — install Visual Studio 2022 or MSVC Build Tools with **Desktop development with C++**:

```bat
build.bat
run.bat
```

**Linux (Ubuntu/Zorin)** — install SDL2, OpenGL and X11 development dependencies:

```sh
sudo apt install build-essential pkg-config libsdl2-dev libgl1-mesa-dev libx11-dev libxext-dev
sh build.sh
sh run.sh
```

Both build and run **NovaApp** from the root `main.cpp`. Set the title, size and theme in `Nova::AppOptions`. Add widgets in the drawing callback:

```cpp
#include <nova/app.hpp>

int main()
{
    Nova::AppOptions options;
    options.Title = "My application";
    options.Width = 560;
    options.Height = 340;
    options.Resizable = false;
    options.Theme = Nova::SlateTheme();

    int clicks = 0;
    return Nova::RunApplication(options, [&](Nova::AppContext& app)
    {
        if (Nova::Button("Click me", {}, app.Theme))
            ++clicks;
        ImGui::Text("Clicks: %d", clicks);
    });
}
```

Keep your application state outside the drawing callback. For a UI exported by NovaUI Designer, include the generated header and call `DrawDesignedUI(state, app.Theme)` inside the callback, with a persistent state instance. Set `ContentPadding = 0` if you want to use exact artboard coordinates; for a multi-window project use the optional third callback to call its generated `NovaDesignedProject::DrawProject(state, app.Theme.Scale)` outside the host window.

### Explore the full showcase

The full original component showcase is still included. Build and run it separately:

```bat
build.bat showcase
run.bat showcase
```

On Linux: `sh build.sh showcase` and `sh run.sh showcase`.

![Nova UI component showcase in the Nebula theme](docs/previews/showcase.png)

<details>
<summary>Preview gallery — all seven themes and standalone demos</summary>

**Themes**

![Classic, Eclipse / Orbit, Nebula, Vanguard, Mono, Ember and Slate](docs/previews/themes.png)

**Nova Explorer** — example file browser built with Nova UI.

![Nova Explorer](docs/previews/explorer.png)

**Nova Bone Studio** — fictional 3D rig visualization built with Nova UI.

![Nova Bone Studio in the Ember theme](docs/previews/bone-studio.png)

</details>

## Features

- Seven themes: Classic, Eclipse / Orbit, Nebula, Vanguard, Mono, Ember and Slate.
- Animated controls, horizontal and vertical navigation, inline color pickers and responsive layouts.
- Tables, virtualized ListView, forms, galleries, command palette, custom icons and images.
- Optional drawing effects, timelines, notifications, console and settings profiles.

## Use Nova UI in your project

Include [nova/nova.hpp](include/nova/nova.hpp) in your existing ImGui application.
With CMake, add Nova UI as a subdirectory and link `Nova::UI`. For the standalone native host, enable `NOVA_BUILD_APP` and link `Nova::App` (see the [developer guide](docs/Guide.md#standalone-application-host)).
The core uses Dear ImGui 1.92.9b; do not link a second ImGui copy.

## Documentation

- [Developer guide](docs/Guide.md) — integration, build options, widgets and tests.
- [Themes](docs/Themes.md) — visual styles and customization.
- [Release notes](docs/Release-notes.md) — feature details and examples.
- [BasicGraphicsHook](https://github.com/0xB7D/BasicGraphicsHook) — graphics overlay framework with Nova UI bundled.

**Status:** Source release candidate. The original widget APIs and showcase are retained. The new application frame has headless tests; native backend validation remains pending.

[Dear ImGui license](third_party/LICENSE.txt)

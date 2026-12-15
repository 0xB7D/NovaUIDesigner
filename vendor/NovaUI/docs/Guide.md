# Nova UI developer guide

For a short introduction, see the [README](../README.md). For new widgets and examples, see the [release notes](Release-notes.md) and [themes](Themes.md).

## Standalone application host

For new standalone apps, start with the root [main.cpp](../main.cpp), which is the only file you need to change initially. Build/run without arguments to launch your own app. Use `build.bat showcase` / `run.bat showcase` (or `sh build.sh showcase` / `sh run.sh showcase` on Linux) to browse the original showcase.

`<nova/app.hpp>` provides the optional `Nova::App` CMake target (C++20). Native hosts use Win32/DX11 and SDL2/OpenGL3. The lower-level `Nova::UI` target still works exactly as before without the application host.

| Option | Meaning |
| --- | --- |
| `Title` | Native window and Nova caption title (UTF-8). |
| `Width`, `Height` | Initial logical window size. |
| `MinWidth`, `MinHeight` | Minimum logical size when resizable. |
| `Resizable` | Enable native resize borders and maximize. |
| `CustomTitleBar` | Use Nova caption or the OS title bar. Linux can fall back to OS chrome if native hit-testing is unavailable. |
| `TitleBar` | Existing Nova caption configuration: icon, centered title, colors, buttons, height, etc. |
| `ContentPadding` | Logical pixels of padding around the app drawing area. |
| `Theme` | Any Nova theme. |

`RunApplication(options, draw, drawWindows)` runs the main-thread event loop and returns an exit code. The required drawing callback receives `AppContext&` and runs inside an active, scrollable content child. Do not call `ImGui::NewFrame`, `Render`, or create a second ImGui context. The optional third callback runs outside the host's ImGui window so it can draw standalone ImGui windows. The context exposes the current DPI-adjusted theme, logical `ContentSize`, and `Drops` for current-frame file-drop events. Use `SetTheme(theme)`, `Close()` and `ReplayStartup()` to request host updates. Keep your persistent state outside the callbacks.

For NovaUI Designer exports, include your generated header and construct the state once before calling `RunApplication`. Draw a single exported content region using `DrawDesignedUI(state, app.Theme)`. In a multi-window project, draw `NovaDesignedProject::DrawProject(state, app.Theme.Scale)` from the optional third callback. These are ImGui windows inside the one native application host; they are not additional OS windows.

To configure CMake for the starter only:

```sh
cmake -S . -B build -DNOVA_BUILD_APP=ON -DNOVA_BUILD_DEMO=OFF -DNOVA_BUILD_TESTS=OFF
cmake --build build --config Release
```

`NovaApp` is the sample executable target. If embedding Nova in another CMake project, `NOVA_BUILD_APP` defaults off; enable it to get `Nova::App`. The `NOVA_BUILD_STARTER` option controls whether to build the sample executable. For a custom target link `Nova::App` and keep one normal `main()` entry point. On Windows, use a console CMake target or include `platform/win32/entry.cpp` for the GUI subsystem.

If you already own your renderer or native host, continue to use only `Nova::UI`, `Nova::ApplyTheme` and the widgets. The application host is entirely optional.

## Optional modules

The core adds responsive columns, cards, searchable dropdowns, multi-select, range sliders, knobs, progress indicators and animated confirmation dialogs. Call only the controls you need. Appearance panels, consoles, notifications and advanced visual effects stay off the screen until your code requests them.

Optional headers live in `include/nova/`. Use C++20 for the complete set via `<nova/extras.hpp>`, or include individual headers.

| Header | Features |
| --- | --- |
| `elements.hpp`, `console.hpp` | Toasts, key capture, RGB accent editing and a filterable log |
| `drawing.hpp`, `effects.hpp` | Background and foreground layers, gradients, shadows and glows |
| `animation.hpp`, `timeline.hpp` | Typed tweens, keyframes, playback and looping |
| `window.hpp` | Embedded panel minimize and restore, optional shadow and smooth scrolling |
| `fonts.hpp`, `icons.hpp` | Named fonts, scoped font changes and vector icons |
| `input.hpp`, `profiles.hpp` | Shortcuts, conflict detection and named settings profiles |

For example, call this each frame between `ImGui::NewFrame()` and `ImGui::Render()`. The notification finishes even when the panel closes.

```cpp
#include <nova/extras.hpp>

void DrawSettings(bool& visible)
{
    Nova::Input::SetVisible(visible);
    if (visible)
    {
        if (ImGui::Begin("Settings", &visible))
        {
            if (ImGui::Button("Test notification"))
                Nova::Log::Info("Hello from Nova UI", true);
            Nova::Console("Events");
        }
        ImGui::End();
    }
    Nova::DrawNotifications();
}
```

You can also call `Nova::Draw::Background()` and `Nova::Draw::Foreground()` outside the visibility check. Use the UI thread for all ImGui calls. Keep one `Nova::WindowMotion` per embedded window and enable `WindowOptions::AnimateWindow` explicitly. OS window transitions remain under the control of the desktop.

Profiles use an application name and a separate Nova UI directory under LOCALAPPDATA on Windows or XDG_CONFIG_HOME (default ~/.config) on Linux. No settings are written automatically. See [the optional module tests](../tests/test_extras.cpp) for a settings example.

## Quick start — Zorin OS / Ubuntu / Debian

Install build dependencies once:

```sh
sudo apt update
sudo apt install build-essential pkg-config libsdl2-dev libgl1-mesa-dev libx11-dev libxext-dev
```

Extract the source archive, open a terminal in the extracted `NovaUI` directory, and run:

```sh
sh build.sh
sh run.sh
```

The Linux executable is `build/NovaShowcase` (not a Windows EXE). The scripts use GCC by default and require SDL2 2.0.18 or newer and an OpenGL 3.2-capable driver. Override the compiler with `CXX=clang++ sh build.sh` if desired. No Wine, Proton, or Windows SDK is needed.

- SDL2 provides native windows, keyboard, mouse, clipboard, and compositor integration. The renderer is Dear ImGui's OpenGL3 backend.
- The custom title bar calls native minimize, maximize/restore, and close operations. Caption dragging and edge/corner resizing use SDL's platform hit-testing when the active video driver supports it. A native decorated frame is used automatically when hit-testing is unavailable; specify `sh run.sh --native-titlebar` to force this fallback if your compositor handles borderless windows poorly. The original controls remain visible in fallback mode.
- The OS/compositor controls native minimize and maximize animations. The same Nova startup and optional reverse-close effects from v0.2.0 are retained. Use `sh run.sh --no-animations` to start with animations disabled.
- X11/Wayland window-manager behavior (especially double-click caption maximize, maximize-state flags, snapping and native corners) depends on the SDL driver and compositor. Native X11 rounded corners are enabled by default in the Linux showcase; snap-layout behavior still depends on the compositor. Display scaling is handled separately from OpenGL framebuffer scaling. On Linux, SDL's DPI estimates may vary across displays.
- No system files or desktop settings are modified. This is a standalone native application, not a replacement for Zorin's desktop shell.

Optional CMake workflow:

```sh
sudo apt install cmake
cmake -S . -B build-cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-cmake -j
ctest --test-dir build-cmake --output-on-failure
./build-cmake/NovaShowcase
```

Run the headless core tests with `sh test.sh`. The Linux showcase also offers a finite render smoke test:

```sh
sh run.sh --smoke-test
# Optional: use SDL's offscreen driver and Mesa software rendering on a headless machine:
SDL_VIDEODRIVER=offscreen LIBGL_ALWAYS_SOFTWARE=1 sh run.sh --smoke-test
```

The smoke test checks actual nonuniform framebuffer pixels and OpenGL errors across all nine showcase pages in both orientations, plus the host's caption drag/control/resize hit-test routing. Offscreen rendering cannot test real window-manager actions.

## Quick start — Windows

Requirements: Visual Studio 2022 / MSVC Build Tools with **Desktop development with C++** and a Windows SDK. The scripts automatically try to locate the x64 MSVC environment if you aren't already in a developer prompt.

1. Extract the ZIP.
2. Run `build.bat`.
3. Run `run.bat` or open `build\NovaShowcase.exe`.

The demo is a standalone resizable Win32 app using DirectX 11. It supports native minimize/maximize/restore/close, caption dragging, double-click maximize when enabled, and DPI changes. The startup effect fades and scales ImGui client content within the fixed-size native window, and honors the Windows client-animation preference at launch. Minimize/maximize/restore are native system commands, so Windows controls their timing and visuals. An optional custom reverse close effect is off by default. Its native window uses the Windows 11 DWM corner hint (the OS chooses the actual native corner radius). Windows 11's native maximize-button snap-layout hover menu isn't implemented by the custom control; native keyboard/drag snapping remains an OS capability. Hiding a control only hides the UI button, not native keyboard or system-menu operations.

The **General**, **Inputs**, **Appearance**, and **Title bar** pages showcase the components. General includes the global animation toggle. Appearance includes startup/close options and a Replay startup button. Appearance lets you switch between horizontal/vertical tabs and customize the radius and accent. The Title bar page lets you try every combination of the controls and optional icon / centered title.

Alternatively, with CMake:

```bat
cmake -S . -B build-cmake
cmake --build build-cmake --config Release
ctest --test-dir build-cmake -C Release --output-on-failure
```

## Use in an existing ImGui application

Add `include/` to your include paths and compile all C++ files in `src/` (plus your existing matching ImGui sources). Do not compile a second copy of ImGui if your project already links it. All core components operate in your current ImGui context, use ImGui's own input/layout system, and don't call Win32 or DirectX. Renderer compatibility depends on the ImGui backend you are using; Win32/DX11 and SDL2/OpenGL3 hosts are provided here. No native changes are required merely to use the widgets.

```cpp
#include "nova/nova.hpp"

Nova::Theme theme;
bool enabled = true;
float volume = 0.65f;
char name[128] = "Guest";
int selected = 0;

// Call once after ImGui::CreateContext(), outside a frame,
// or again between frames when the theme or DPI changes:
Nova::ApplyTheme(theme);

// In your normal ImGui frame:
if (ImGui::Begin("Settings"))
{
    Nova::Toggle("Enable feature", &enabled, {}, theme);

    Nova::SliderOptions slider;
    slider.Style = Nova::SliderStyle::Integrated;
    slider.Format = "%.2f";
    Nova::SliderFloat("Volume", &volume, 0.0f, 1.0f, slider, theme);

    Nova::TextBox("Username", name, sizeof(name), {}, theme);

    Nova::ButtonOptions button;
    button.Accent = true;
    if (Nova::Button("Save", button, theme))
    {
        // Save settings here.
    }
}
ImGui::End();
```

Using CMake in another project: `add_subdirectory(NovaUI)`, then link `Nova::UI`. An existing target named `imgui` can be reused. Set `NOVA_BUILD_DEMO=OFF` and `NOVA_BUILD_TESTS=OFF` if you only want the library.

## Components

### Title bar

```cpp
Nova::TitleBarConfig config;
config.Title = "My Application";
config.CenterTitle = true;
config.ShowIcon = true;
config.ShowMinimize = true;
config.ShowMaximize = false;
config.ShowClose = true;

Nova::TitleBarResult bar = Nova::TitleBar("my_caption", config, theme);
```

All three controls are independent. Visible controls pack rightward in minimize/maximize/close order. Centering uses the entire bar, with symmetric title clipping so it can't collide with controls. Height, diameter, spacing, padding, and colors are configurable. Symbols are hidden by default. Enable `ShowSymbols` or `ShowSymbolsOnHover` to display them. Omitting the call gives no custom title bar. Use `ImGuiWindowFlags_NoTitleBar` (or a full-client undecorated ImGui root window) when drawing your own bar.

The result contains a `WindowAction` and a screen-space draggable rectangle. Your platform host must implement the action and use the rectangle for dragging. In a single-viewport Win32 host with ImGui client coordinates starting at (0,0), convert screen coordinates to client coordinates for `ContainsDragPoint`. See `demo/main_win32.cpp` for the native adapter. For an ordinary movable ImGui window, handle the result yourself (e.g. closing a panel rather than the OS window). The title bar is a draw-and-input component, not an OS window manager.

`ShowIcon=true` displays a small built-in Nova mark if no texture is supplied. Assign `ApplicationIcon.Texture` to a valid ImGui texture reference to display your own icon. The caller owns textures and their lifetime.

### Buttons

```cpp
Nova::ButtonOptions o;
o.Size = ImVec2(120, 36);
o.Accent = true;
o.Enabled = true;
Nova::Button("Apply", o, theme);
```

Neutral, selected or accented surfaces, shared corner rounding, hover/press feedback, disabled state, optional texture icon and sizing.

### Toggle

```cpp
Nova::ToggleOptions o;
o.AlignRight = true;
Nova::Toggle("Automatic updates", &enabled, o, theme);
```

Pill-shaped track and round handle. Adjust width, height, label visibility, label placement and right alignment. The track always rounds to half of its height. Changes return true; the caller owns the boolean.

### Float slider

```cpp
Nova::SliderOptions o;
o.Style = Nova::SliderStyle::Classic;  // alternative: Integrated
o.Step = 0.05f;                       // 0 = continuous
o.Format = "%.2f";
o.ShowLabel = true;
o.ShowValue = true;
o.DirectInput = true;
Nova::SliderFloat("Speed", &volume, 0.0f, 1.0f, o, theme);
```

Set `theme.DefaultSliderStyle` to Classic or Integrated; individual sliders override it with their Style option. Classic: rounded track, white circular handle, external value display. Integrated: rounded container, accent fill, centered value and no visible handle. Drag/click for adjustment; Ctrl+click or keyboard navigation input to type a number. Manual input clamps to the range; step snapping is anchored to the minimum with endpoints accessible. Use finite ordered bounds and a valid printf-style floating-point format; the format controls precision (e.g. `"%.3f"`, `"%.1f%%"`). Direct entry is independent of value-display visibility. Set `Enabled=false` to disable editing.

### Text boxes

```cpp
Nova::TextBoxOptions o;
o.Placeholder = "Search something...";
o.ClearButton = true;
Nova::TextBox("Search", name, sizeof(name), o, theme);
```

Single-line, multiline, password, numeric (decimal text filtering), read-only and disabled input; optional left/right texture icon, placeholder and clear control. Numeric mode filters characters; it is not a numeric parser or validator. Supply a writable null-terminated buffer of the specified capacity. For advanced ImGui callback-based input, call native ImGui InputText directly. The flags option is for flags not requiring callbacks.

### Inline color picker

```cpp
ImVec4 color{0.23f,0.43f,0.77f,1.f};
Nova::ColorPickerOptions picker;
picker.Alpha = true;
Nova::ColorPicker("Color",&color,picker,theme);
```

The persistent swatch expands and collapses compact RGBA fields with a height/fade animation. Drag any channel or Ctrl+click it to type a value from 0 to 255. No popup, duplicated swatches or HSV/hex inputs. Set `Alpha=false` for RGB-only editing, `Width=0` for the available width, or `Duration=0` to skip the animation. State is local to the ImGui window and ID; the color remains caller-owned. The Appearance demo and optional AccentPicker helper use this component.

### Tab navigation

```cpp
Nova::TabItem pages[] = {{"General"}, {"Appearance"}, {"Settings"}};
Nova::TabOptions o;
o.Orientation = Nova::TabOrientation::Horizontal;
o.Dock = true;
o.CenterDock = true;
o.StretchDock = true;
o.Height = 26.0f;
Nova::Tabs("navigation", pages, 3, &selected, o, theme);
```

Set `Dock = true` for a floating rounded navigation island sized to its compact tabs (Width is an optional maximum). The dock is centered in the available content region by default; set `CenterDock = false` for a left-aligned island. Set `StretchDock = true` to extend the rounded background to Width (or the available width) while retaining the compact centered tab group. Tab order remains left to right. For vertical navigation, set `StretchDock = true` with `Container = true` to extend the sidebar to the remaining content height while keeping its tabs compact and top aligned. Dock overrides MenuBar for horizontal tabs. Set `MenuBar = true` instead for a full-width horizontal navigation bar with a subtle bottom divider. Draw it immediately after your title bar, before a scrollable page child, to keep it pinned. The original rounded tab group remains available (`Dock = false`, `MenuBar = false`). Horizontal or vertical, optional container / labels / icons, equal or natural-width horizontal tabs, disabled tabs and neutral selected styling. The active page index is caller-owned. Draw the page after the tabs; for vertical layout use `ImGui::SameLine()` and a child region. For many tabs use a broader/scrollable container; NovaUI does not auto-wrap or scroll tab rows. Each widget label supports ImGui's `##unique_id` convention.

## Theme and layout

`theme.Rounding` defaults to **8 logical pixels**. Pass the same theme into widgets and use `ApplyTheme` to style stock ImGui windows/widgets consistently. The pill switch and classic slider use geometry-specific roundness. `theme.Scale` sets logical pixel scaling, while `ApplyTheme` replaces the current ImGui style and configures font DPI scaling. Do not manually pre-scale widget sizes as well. Set `theme.Animations.Enabled=false` for instant transitions. Individual durations are also configurable. The legacy `AnimationSeconds` field defaults to -1 (use individual timings); a positive value globally overrides enabled widget/panel durations, while zero disables every Nova animation. Fonts are selected by the host; the Windows demo attempts Segoe UI, the Linux demo attempts Ubuntu or DejaVu Sans, and both fall back to ImGui's default vector font.

Icon textures use Dear ImGui 1.92's `ImTextureRef`; supply the proper renderer-owned ID, plus optional UV coordinates, and keep the texture alive until rendering has completed.

## Animations (v0.2.0)

Widget animations are frame-rate independent and stored per ImGui context/window/widget ID. Default durations:

| Motion | Default |
|---|---:|
| Button hover | 120 ms |
| Button press / release | 80 ms |
| Toggle handle and color | 180 ms |
| Float slider hover | 120 ms |
| Text focus | 150 ms |
| Dock selected highlight | 220 ms |
| Tab content entrance | 150 ms |
| Window control hover / press | 120 / 80 ms |
| Startup | 300 ms |
| Optional custom close | 150 ms |

The dock draws one moving neutral background underneath the selected tab. Its position and width interpolate independently but share the same easing curve. Tab clicks and keyboard focus stay tied to actual tab geometry, not the moving background. Toggle/button/slider actions remain immediate; only their presentation interpolates.

```cpp
Nova::Theme theme;
theme.Animations.Enabled = true;
theme.Animations.ButtonHover = 0.12f;
theme.Animations.Toggle = 0.18f;
theme.Animations.DockSelection = 0.22f;
theme.Animations.DockCurve = Nova::Easing::EaseOutCubic;

// Disable only the text-field focus animation:
theme.Animations.TextFocus = 0.0f;
Nova::ApplyTheme(theme);
```

Pass the same theme to the Nova widgets. The reusable caller-owned Tween supports Linear, EaseOutCubic and EaseInOutCubic. Target changes retarget from the current displayed value instead of jumping; no platform timer or hidden background thread is used.

### Tab content fade

```cpp
Nova::Tabs("navigation", pages, 3, &selected, options, theme);
Nova::BeginTabContent("page", selected, theme);
// Draw only the selected page here.
Nova::EndTabContent();
```

Pair the scope every frame. On selection change the newly selected page fades in; this is not a crossfade with an old page. The initial page is fully visible so it can participate in the separate startup animation. Use TabContentAlpha if you need the value without a style scope.

### Startup and optional close

```cpp
Nova::PresentationAnimation entrance;
// Once, after setting up your theme and before the first rendered frame.
entrance.Start(theme);

// Each frame, after your host updates DeltaTime and submits the UI:
Nova::PresentationFrame motion = entrance.Tick(ImGui::GetIO().DeltaTime);
ImGui::Render();
Nova::ApplyPresentation(ImGui::GetDrawData(), motion);
// Render the transformed draw data with your usual ImGui backend.
```

Defaults: 300 ms, fade-in, scale from 96% to 100%, ease-out cubic. Set `theme.Animations.Startup.Enabled=false` to skip launch motion, `Fade=false` for scale only, or `InitialScale=1.0f` for fade only. `BeginClose(theme)` returns true if a configured reverse animation should run; enable `ReverseOnClose` and set `CloseDuration` first. Wait for the returned frame's Finished flag before destroying the native window. The demo handles this automatically, including Alt+F4 and minimized/occluded-window close requests.

ApplyPresentation mutates **fresh ImGui draw data once per render**: it transforms vertices and clip rectangles and modulates vertex alpha. It is a backend-independent client-content effect, not native OS-window geometry or a composited desktop fade. During the brief transform, the host must map hit testing to the transformed geometry or finish the animation when input arrives. The included Win32 host finishes startup on mouse/keyboard input. Do not apply twice to the same frame. For a custom renderer callback that paints outside ImGui draw lists, handle its presentation independently.

### Embedded panel transitions

Native windows should use their platform's system minimize/maximize/restore behavior. For a panel that lives *inside* an ImGui application use caller-owned geometry animation:

```cpp
Nova::PanelAnimation panel;
panel.Reset({ImVec2(100,100), ImVec2(400,300), 1.0f, true});
panel.TransitionTo({ImVec2(0,0), ImVec2(800,600), 1.0f, true},
                   Nova::PanelTransitionKind::Maximize, theme);

// Every frame, before ImGui::Begin():
const Nova::PanelFrame frame = panel.Tick(ImGui::GetIO().DeltaTime);
ImGui::SetNextWindowPos(frame.Position);
ImGui::SetNextWindowSize(frame.Size);
ImGui::PushStyleVar(ImGuiStyleVar_Alpha, frame.Opacity);
// ImGui::Begin / draw / ImGui::End
ImGui::PopStyleVar();
```

PanelTransitionKind supports Minimize (200 ms), Maximize (220 ms), Restore (220 ms) and Close (150 ms). The caller chooses the destination rectangle/opacity, stores restore geometry, and hides the panel once a close transition finishes. The core does not assume an in-app taskbar or manage native window lifetimes.

## Tests

`test.bat` runs headless C++ tests on Windows using MSVC. On Linux or another POSIX machine with a C++20 compiler, run `sh test.sh`. CMake registers the suite with CTest. Add `-DNOVA_BUILD_EXTRAS_TESTS=ON` to include the C++20 tests. For headless builds use `-DNOVA_BUILD_DEMO=OFF -DNOVA_BUILD_LINUX_HOST=OFF`.

The tests simulate ImGui frames and actual input events without needing a GPU or window. Tests cover title bar visibility combinations and actions, enabled/disabled controls, slider dragging/steps/direct input, text editing and clear, horizontal/vertical navigation and compact menu-bar and dock interaction, DPI-style reapplication, tween retargeting and timing, dock highlight motion, press shrink, symbol-free title controls, presentation transforms, panel transitions, page fades, and rendering the showcase's pages. Native Windows/DX11 execution needs a Windows machine, and real Linux compositor behavior needs a graphical desktop session.

## Layout

```
include/nova/nova.hpp   Public API
src/animation.cpp      Tween, page fades, startup and panel animations
src/theme.cpp          Theme and shared style
src/titlebar.cpp       Configurable circular controls
src/widgets.cpp        Button, toggle, slider, tabs
src/textbox.cpp        Text input wrapper
src/advanced.cpp       Advanced controls and indicators
src/components.cpp     Components and navigation
src/inputs.cpp         Selection and confirmation dialogs
src/layout.cpp         Responsive columns and spacing
src/structure.cpp      Trees, tables, accordions and split panels
src/workspace.cpp      Workspace tools and command palette
src/forms.cpp          Form inputs and navigation
src/collection.cpp     Collections, feedback and ListView
src/detail.hpp         Private drawing/animation helpers
demo/                  Win32/DX11 host, SDL2/OpenGL3 host, and shared showcase
tests/                 Headless interaction tests
third_party/           Dear ImGui core, Win32/DX11, SDL2/OpenGL3 backends
```

Third-party Dear ImGui is MIT-licensed; its original copyright and license are in `third_party/LICENSE.txt`. The core slider interaction pattern is adapted from Dear ImGui's MIT-licensed SliderScalar. No system fonts are redistributed. SDL2 is a system dependency, not redistributed in this archive. Linux backends are from the Dear ImGui v1.92.9b tag and use its MIT license.

## Native rounded Linux windows (v0.3.1)

The optional SDL2/X11 helper is separate from the portable ImGui core. Add
`platform/linux/rounded_window.cpp` to a Linux host and link SDL2, X11 and Xext,
or set `NOVA_BUILD_LINUX_HOST=ON` and link `Nova::Linux` in CMake.

```cpp
#include <SDL.h>
#include <nova/rounded_window.hpp>

// Keep one instance per SDL window, after creating the window.
Nova::RoundedWindow corners;

// Each frame, after processing window events:
const bool maximized = SDL_GetWindowFlags(window) &
    (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_FULLSCREEN);
corners.Update(window, maximized ? 0 : int(theme.Rounding * theme.Scale));
```

The helper updates the mask only when size or radius changes; zero resets the
native shape. Use it for borderless windows only, and make the outer ImGui
window square so there is no duplicate painted corner. Regular widget rounding
is unchanged. On X11 or XWayland, the X server clips the actual window.
The showcase prefers XWayland when available on a Wayland desktop unless
the SDL driver is explicitly selected. Direct Wayland and unsupported X11
servers fall back to rectangular native windows. Use `--square-corners` to opt
out, or `--native-titlebar` to request native decorations.

Core-only consumers can set both `NOVA_BUILD_DEMO=OFF` and
`NOVA_BUILD_LINUX_HOST=OFF` and need no SDL/X11 dependencies.
Windows host behavior remains unchanged.

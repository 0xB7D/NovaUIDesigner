# NovaUI Designer v0.7.3

A native visual C++ UI designer built on the bundled NovaUI 1.26.0-rc.2.
Design your application, preview it, then export ordinary C++ using NovaUI APIs.
No Python is required to build or run the application.

## Build

**Windows 11:** Install Visual Studio 2022 Build Tools with Desktop development with C++.
Run `build.bat`, then `run.bat` (Win32/DX11).

**Linux (Zorin/Ubuntu):**
```bash
sudo apt install build-essential cmake pkg-config libsdl2-dev libx11-dev libxext-dev libgl-dev
bash build.sh
bash run.sh
```
SDL2/OpenGL host, optional native X11 rounded-window helper.

## Workflow

- Search the categorized component palette; click or drag onto the artboard.
- Select an item to move, resize, duplicate, delete, or change its layering.
- Expand **Widget settings** for type-specific properties: text modes, initial values, numeric limits and steps, choices, icons, charts and data, etc.
- Expand **Appearance** for per-widget colors, rounding, font size, opacity, and tooltip.
- Select **Window** in the hierarchy for artboard size, title, NovaUI theme preset, colors and motion settings.
- **Preview** uses a separate state copy. Return to Design to change the initial values.
- **C++ Source**, **Copy C++**, and **Export** use the same widget catalog as the preview.
- **Open** shows a file browser; navigate to a folder, select a `.novaui` file and click Open project (or double-click it). You can also paste a file or folder path. **Save** writes to the project path in the inspector (default `design.novaui`); opening a file updates this path. v0.1.0 and v0.2.0 projects load automatically. Single-window formats 1–7 load automatically. v0.7.2 saves the multi-window NOVA-PROJECT format, with each window stored as an independent version-7 document. Older projects retain their previous resize behavior. Keep a backup for use with earlier editors.

## v0.7.3 – Editor theme selector

Use **Editor theme** at the top of the right-hand panel in Design, Preview,
or C++ Source. Choose Classic, Eclipse Orbit, Nebula, Vanguard, Mono, Ember
or Slate (default). The editor retains its compact workspace layout and
applies the selected visual style on the next frame.

The selection is a personal preference, saved separately in
`%LOCALAPPDATA%/NovaUIDesigner/preferences.ini` on Windows, or
`$XDG_CONFIG_HOME/NovaUIDesigner/preferences.ini` (default
`~/.config/NovaUIDesigner/preferences.ini`) on Linux. Missing or invalid
settings keep the Slate default. The project theme under Window properties,
preview state, undo history, and exported C++ are independent and unchanged.
The project format and NovaUI dependency have not changed.

## v0.7.2 – Export a complete Nova application

The generated UI header now contains `MakeDesignedAppOptions()` when
the NovaUI native host (`<nova/app.hpp>`, introduced in 1.26.0-rc.2) is
available. It exports the title, logical width and height, resize policy,
theme (including custom palette and animations), custom title-bar settings,
zero content padding and safe minimum sizes. Custom Nova title bars add
their configured height to the client size; standard title bars use OS
decorations outside the designed content size.

For a new standalone app:

1. In the designer, select **Window** in the hierarchy. Set the title, artboard
   size, theme and window controls as usual.
2. In **Project** properties set **Export header** and **Export main.cpp** to
   the desired files in your NovaUI project (e.g. `DesignedUI.hpp` and
   `main.cpp`).
3. Select **C++ Source → Export app files**. Confirm only if you intend to
   replace an existing main.cpp. Or select **main.cpp** / **Copy main.cpp** to
   inspect or copy the generated entry point.
4. Build NovaUI using its normal `build.bat` / `run.bat` (Windows) or
   `sh build.sh` / `sh run.sh` (Linux). Use NovaUI 1.26.0-rc.2 or newer.

The generated single-window starter is essentially:

```cpp
#include <nova/app.hpp>
#include "DesignedUI.hpp"

int main()
{
    auto options = MakeDesignedAppOptions();
    DesignedUIState state;
    // Bind your application callbacks on state.events here.
    return Nova::RunApplication(options, [&](Nova::AppContext& app)
    {
        state.drops.Events.swap(app.Drops.Events);
        DrawDesignedUI(state, app.Theme);
        state.drops.Clear();
    });
}
```

Once you add business logic to main.cpp, use the normal **Export** toolbar
button to regenerate only the UI header. The main entry point reads the new
options from that header automatically on the next build. Export app files
replaces an existing main only after explicit confirmation.

For multiple windows, `NovaDesignedProject::MakeDesignedAppOptions()`
creates a resizable outer native host with a suitable initial size and the
first window's theme. The individual windows still use their own settings,
including initial visibility and resize policy. Each `Window_N` namespace
also exports its own `MakeDesignedAppOptions()`. The generated app uses
`DrawProject` in the host's additional-windows callback; it creates ImGui
windows within the one native host, not separate native OS windows. Bind
your event handlers and any multi-window file-drop routing in application
code.

The original C++ UI header works with older NovaUI core-only applications as
well: the application helper is compiled conditionally if the app header is
available. Existing project files remain compatible; the save schema has
not changed. Examples include the matching `WindowChromeExample_main.cpp`
and `MultiWindowExample_main.cpp` entry points.

## v0.7.1 – Resizable windows

Select **Window** in the hierarchy and open **Window controls**. Turn
**Resizable** off to lock that designed window to its artboard dimensions.
This applies independently to each window, with either standard ImGui or
custom Nova title bars. Design-mode artboard dimensions remain editable.

Single-window Preview removes the resize handle and Preview size control for
fixed windows. Preview all prevents mouse resizing of fixed windows. Exported
standalone and multi-window wrappers set `ImGuiWindowFlags_NoResize` and
enforce the designed size for fixed windows; resizable windows preserve the
previous first-use sizing behavior. This setting is separate from responsive
layout rules and maximize/minimize action settings. Native host window
behavior remains the application's responsibility when embedding content via
`DrawDesignedUI`.

The setting is saved in version-7 documents; older documents default to
resizable. The MultiWindowExample has a resizable Login and fixed-size
Settings window for comparison.

## v0.7.0 – Multi-window projects

Use **Windows (1)** on the top toolbar to add, duplicate or delete project
windows (up to 32). Once a project has multiple windows, select them in the
left-hand **Windows** list or the toolbar menu. Each has its own widgets,
nested pages, responsive rules, theme, title-bar settings and widget undo/redo.
Use the normal component clipboard to copy widgets between windows. Window
creation, duplication, deletion and project metadata are not part of the
widget undo history; deleting a window requires confirmation.

With **Window** selected in the hierarchy, the **Project window** section
lets you set a unique C++ window name and whether the window is visible on
startup. Empty or invalid/duplicate names receive a stable `window_<id>`
fallback. Window titles may be identical; each window has a unique internal ID.

**Preview** starts a fresh runtime snapshot and previews the selected design
window. Switch preview windows via the toolbar Windows menu; values are kept
independently. **Preview all** opens the initially visible windows together
as movable ImGui windows inside the designer. Use the launcher to show/hide
windows, including ones initially hidden. Close a custom title bar or ordinary
ImGui window to hide just that preview. The event log prefixes actions with
the window title; application callbacks are not executed inside the editor.

**Copy C++ / Export** exports all windows together when the project has two or
more windows. Each gets an isolated namespace, and the project has a single
state structure. Example:

```cpp
#include "MultiWindowExample.hpp"

NovaDesignedProject::ProjectState ui;

// Initialize once, after constructing ui:
void BindEvents()
{
    ui.login.ui.events.OnOpenSettings = [&] {
        ui.settings.open = true;
    };
}

// Each ImGui frame, outside an existing Begin/End block:
void DrawApp()
{
    NovaDesignedProject::DrawProject(ui);
}
```

Set `ui.settings.open = false` to hide the Settings window. State remains
allocated across closing/reopening. Custom close controls hide their window;
minimize/maximize requests remain available as `ui.login.ui.windowAction` for
your host to handle. This creates multiple ImGui windows within one application
host, not separate native OS windows. Designer previews log control actions
without running your application logic; preview all handles close by hiding
only the affected window.

A project with just one window continues exporting the original
`DesignedUIState` / `DrawDesignedUI` / `DrawDesignedWindow` API, so existing
applications need no changes.

Load `examples/MultiWindowExample.novaui` for a Login window and an initially
hidden Settings window. Its generated header and sample callback binding are
included.

## v0.6.1 – Window controls

Select **Window** in the hierarchy, expand **Window controls** and enable
**Custom Nova title bar**. Toggle minimize, maximize/restore and close
independently, center the title, choose a built-in icon, and customize title
bar height, control spacing, size, padding and colors. Control symbols can
be visible or hover-only (themes with outline-style controls always show
their symbols, as in NovaUI itself). The built-in Nova diamond is the default
icon when enabled; the picker uses NovaUI's vector icons.

The custom title bar is shown in Design and Preview and saved in the project.
Preview writes control actions to the event log instead of closing or
minimizing the editor. Older projects retain their original title bars until
the custom title bar is enabled.

`DrawDesignedUI(state, theme)` continues to render the window content only.
`DrawDesignedWindow(state, theme)` draws the configured custom title bar
when enabled. Use a persistent state with this overload and read
`state.windowAction` after drawing; the host handles native window actions
and supplies `state.windowMaximized` / `state.windowMinimized`. For native
host integration, `DrawDesignedTitleBar(theme, maximized, minimized)`
returns Nova's title bar result with control actions and drag bounds.
The generated drawing code does not invoke operating-system window APIs.

See `examples/WindowChromeExample.novaui` and its matching generated header.

## v0.6.0 – Events and signals

Select a widget and expand **Events & binding**. The optional State variable
sets the member name in the generated `DesignedUIState`. The available event
fields depend on the widget type:

- **OnClick**: push buttons (including icon/image/floating buttons and dialog
  launch buttons), or title-bar actions.
- **OnChange**: changes to interactive values such as text, checkbox state,
  sliders, ranges, selections, dates, colors, list data and file drops.
  Menu/command selections report each chosen action.
- **OnSubmit**: textbox Enter (Ctrl+Enter for multiline).
- **OnTabChanged**: tabs, segmented navigation, animated tabs and sidebars.

Use a valid C++ identifier for each state member or callback name. An empty
state name preserves `widget_ID`. Duplicate/invalid state names safely fall
back to numeric members, with an inspector warning; invalid handlers are
not exported. Duplicating/pasting valid named widgets creates unique state
names. Callbacks with the same name intentionally share one handler.

Enter Preview to interact with the widgets and see the last 128 signals in
**Event log**. Both bound and unbound events are shown, but entered text,
passwords and file contents are never logged. Preview only reports signals;
it does not execute application callbacks.

### Connect application logic

For example, name a textbox `username` and give a button the OnClick
handler `OnLoginClicked`. The following belongs in your application, not
inside the generated header:

```cpp
DesignedUIState ui;
ui.events.OnLoginClicked = [&ui]()
{
    // Access the generated widget's real state.
    const std::string username = ui.username.input;
    // Your application logic goes here.
};

// Each frame, inside your ImGui window:
DrawDesignedUI(ui, MakeDesignedTheme());
```

All event handlers are optional `std::function<void()>` members. Widget
values live in named state structs, e.g. `ui.username.input`,
`ui.remember.checked`, `ui.tabs.index`, and slider `ui.volume.value`.
Read/write them directly for binding, taking care not to overflow text
buffers (128 bytes). Events report interactive changes during drawing,
not ordinary assignment to a state member before drawing. Some controls
may normalize out-of-range values at draw time. Events are dispatched
after drawing the widgets and restoring their ImGui stack. The callbacks
are not intended to draw new widgets; maintain application state instead.
Keep the UI state and captured objects alive across frames.

Open `examples/EventsExample.novaui` and test its signals. Exported
`EventsExample.hpp` is paired with `EventsExample_logic.hpp`, which
demonstrates how to store your logic outside the generated file so
re-exporting the UI does not overwrite your code.

## v0.5.1 – Project opening fix

Open now shows a cross-platform, in-app file picker for `.novaui` projects.
Browse folders, navigate up, enter a full path or double-click a project.
An error is displayed if a project is missing or invalid; the current
design remains untouched. Opening a project updates the Save path.
No project schema changes or extra platform libraries are required.

## v0.5.0 – Responsive layouts

- Select **Window** in the hierarchy and expand **Responsive layout** to choose
  Absolute, Horizontal, Vertical or Grid layout. Set padding, spacing and grid
  column count. Select a tab page and use its **Page layout** section for
  independent layout rules, including nested tab pages.
- Select an individual widget and expand **Responsive layout**. Set Dock to
  None, Left, Right, Top, Bottom or Fill. Docks consume available space in
  hierarchy order before the remaining widgets are arranged.
- **Anchors** work in absolute mode: Left/Right and Top/Bottom preserve edge
  offsets; selecting both opposing edges stretches the widget; neither anchors
  the widget to the center. Original coordinates are the design reference.
- **Width/height policy**: Fixed uses the authored extent; Auto uses that
  widget type's catalog default (not text-content measurement); Expand shares
  leftover row/column space or fills the cell/cross-axis. Grid uses equal
  cells. If space is insufficient, boxes shrink or disappear rather than
  allocating negative-sized child windows.
- Layout-managed widgets can be selected normally, but direct drag and resize
  are disabled. Use the properties panel for preferred sizes and layout rules;
  use Move earlier/later to change order. Absolute fixed-size widgets retain
  the original drag/resize tools.
- Changing layout rules turns on **Resize with host window** automatically.
  Turn it off to retain the authored content extent when exporting.
- In **Preview**, drag the blue bottom-right handle or open **Preview size**
  to test different widths and heights. Preview geometry and runtime state are
  independent of the authored design. Design mode still supports zoom and pan.
- The exact same layout solver is embedded in the exported header: no designer
  runtime, project file, Python dependency or extra layout library is required.
  The available content region is used when responsive export is enabled.

Example generated integration (logical coordinates are multiplied by theme scale):
```cpp
DesignedUIState ui;
auto theme = MakeDesignedTheme();
// Inside your existing ImGui window:
DrawDesignedUI(ui, theme);
// Optional explicit content size in screen pixels:
DrawDesignedUI(ui, theme, ImVec2(800, 480));
```

Open `examples/ResponsiveExample.novaui` and resize it in Preview to see a
vertical layout with an expanding input, tabs, and a nested grid. The
corresponding `ResponsiveExample.hpp` is ready to include.

Current scope: the root artboard and each navigation page act as layout
containers. Arbitrary nested grouping containers and content-measured Auto
size are not yet implemented. Very small boxes may clip widget visuals;
increase the preview extent or reduce padding/spacing.

## v0.4.0 – Advanced editing

| Action | How |
| --- | --- |
| Select multiple siblings | Ctrl/Shift-click in the canvas or hierarchy |
| Marquee select | Drag from empty canvas space; Ctrl/Shift adds to selection |
| Move a group | Drag any selected widget; relative spacing is preserved |
| Align / distribute / match size | Multi-selection Properties panel or Edit > Align |
| Undo / redo | Ctrl+Z / Ctrl+Y (or Ctrl+Shift+Z) |
| Cut / copy / paste / duplicate | Ctrl+X / Ctrl+C / Ctrl+V / Ctrl+D |
| Select page siblings | Ctrl+A |
| Delete selection | Delete |
| Deselect | Escape |
| Nudge | Arrow keys (Shift = 8 pixels) |
| Layer order | Edit > Bring forward / Send backward |
| Zoom | Percentage menu (50%, 75%, 100%, 125%, 150%, 200%) |
| Pan | Middle mouse drag; percentage menu > Reset view |

Selection is scoped to siblings on the same page. Copy/duplicate preserves the
complete nested page subtree and assigns fresh widget and page IDs. Paste uses
the selected widget's parent page, or the current insertion page when nothing
is selected. The component clipboard is internal to the designer; the system
clipboard remains available for C++ export and text editing. A single drag or
continuous property edit is one undo step; up to 64 steps are retained per
open project. Undo/redo, canvas zoom and selection are editor-only; project format was version 3 in v0.4.0 and upgrades to version 4 in v0.5.0. Preview always uses
normal canvas scale and independent runtime state. Group move into another
page is not supported (move individual widgets using the existing hierarchy).
Equal-gap distribution requires at least three controls and enough room in
the current bounding box; otherwise the operation does not change the design.

## v0.3.1 fix

Widget display labels can be cleared without creating an empty ImGui ID. The editor and exported C++ use stable hidden widget IDs, while placeholders and literal display text stay unchanged. Empty standalone window titles also receive a hidden ID. Existing v3 designs remain compatible.

## Tab and page designer (new in 0.3.0)

1. Add **Tabs** in the Navigation category. It creates a container with two
   pages (General and Settings). Animated tabs, sidebar and segmented controls
   support the same page system.
2. Select a page in the hierarchy or click **Edit page** in the tab owner's
   Pages inspector. The canvas now edits that page independently.
3. Place widgets as usual. Position and size are relative to the selected page.
   Alternatively click a tab directly in the root Design canvas and drag
   components onto its visible content area.
4. Use **Parent** or **Window** to return to the overall design. To change
   tab names, order, initial page, navigation extent or page gap, select the
   tab owner and expand Pages. Add or remove pages there; deleting a page asks
   for confirmation and also removes its descendant widgets.
5. Drag an existing widget onto another page in the hierarchy, or use its
   **Move to page** inspector. Moving preserves the widget ID, clamping its
   local coordinates to the target area. Root Window is also a target.
6. Click **Preview** to navigate the complete application. Values on inactive
   pages remain alive until the preview is reset by returning to Design and
   re-entering Preview.

Nested tab groups are supported. Moving a container into its own descendants
is rejected. Duplicating a container duplicates all descendant widgets and
pages with new stable IDs. Up to 16 pages per navigation container and 16
levels of page ancestry are supported.

Legacy v0.2.0 navigation-only controls remain unchanged when loading.
Select one and click **Pages > Enable pages** to convert its existing labels
to pages and enlarge its content area.

In exported C++, each page gets its own DrawDesignedPage_ID function and
navigation dispatches only the selected page. DesignedUIState keeps the state
of every widget, including hidden widgets; for example `ui.widget_1.index`
controls the first tab group's active index in the bundled TabbedExample.
Initial tab selection is configured separately from the editor's active page.

## 55 components

- **Basic:** label, button, icon button, icon image, image button, floating action, separator.
- **Inputs:** textbox (single-line, multiline, password, numeric), checkbox, toggle, slider, range slider, vertical slider, knob, radio button/group, search dropdown, multi-select, color picker, float/int stepper, tags, date/time, rating, scrollbar.
- **Navigation:** segmented control, tabs, animated tabs, sidebar, breadcrumbs, pagination.
- **Display:** progress, badge, spinner/dots, mini graph, chart (line/area/bars), status bar, skeleton.
- **Structure:** tree leaf/node, accordion, card, collapsible card, split panel, title bar, columns.
- **Data:** data table, list view, image gallery, editable list, file drop zone.
- **Dialogs:** confirmation dialog, command palette, context menu.

List options use pipe separators, e.g. `Home|Settings|About`. Charts accept numeric samples separated by pipes. Built-in vector icons are available in the inspector.

## C++ export and application state

The exported header contains `MakeDesignedTheme()`, `DesignedUIState`,
`DrawDesignedUI(state, theme)` (inside your own ImGui window), and the optional
`DrawDesignedWindow(state, theme)` regular ImGui window wrapper.
Keep the state alive across frames and apply the theme once when setting up the app.

Example using the provided login project:

```cpp
#include "NovaLogin.hpp"

static auto theme = MakeDesignedTheme();
static DesignedUIState ui;

// In your ImGui frame, outside an existing Begin/End:
DrawDesignedWindow(ui, theme);

if (ui.widget_9.clicked)
{
    // Login action: ui.widget_11.input contains the username.
}
if (ui.widget_10.clicked)
{
    // Register action.
}
```

Widget IDs appear in the property inspector and correspond to the members in
the exported state. Buttons expose a per-draw click event. Native title bars expose
a WindowAction for your host to handle. Image and image-button state accepts a
Nova::Icon, including a borrowed renderer texture.

## Scope and limitations

- Placement remains absolute within the root or active page. Tabs, animated tabs,
  sidebar and segmented controls accept arbitrary nested widgets. Cards, panels,
  accordions, columns and split panels still use sample content; they are not yet
  editable general-purpose containers. Resize widget bounding boxes to expose
  expanded content (for instance the inline date picker).
- Imported raster image assets and gallery texture management are not implemented
  in the designer. Icon image/button support vector icons and can receive a
  renderer-owned texture in exported application code. Gallery tiles are sample art.
- Tables, lists, and charts export editable initial data; wire live data sources,
  sort logic, file-drop host events and application actions in your own program.
- Selecting a theme changes the designed UI, not the editor's own Slate theme.
  The default export wrapper is a regular ImGui window. To use your own native
  title bar, call DrawDesignedUI inside an appropriate no-title window and wire
  the WindowAction result.
- Native Windows/Linux app builds still need machine testing.

## Development

The catalog definition lives in `tools/generate_catalog.py`. The checked-in
generated headers and switches are sufficient to compile; regenerate them with
`python3 tools/generate_catalog.py` after modifying catalog definitions.

```bash
cmake -S . -B test-build -DDESIGNER_BUILD_APP=OFF -DDESIGNER_BUILD_TESTS=ON
cmake --build test-build --parallel
ctest --test-dir test-build --output-on-failure
```

Verified with GCC: v1/v2 project migration, v3 save/load round trip, nested page ownership, reorder/reparent/duplicate/delete and cycle rejection, component selection and drag, actual editor tab switching and page-local palette drop, focused page editing, all 55 render paths, generated all-widget and login C++, and generated tab clicks including independent state retention, nested switching and hidden page button event isolation. These are headless tests, not a native desktop visual QA pass.

## Examples

- `examples/NovaLogin-v1.novaui`: the original 368 x 112 two-button login layout,
  in v1 format for compatibility testing.
- `examples/NovaLogin.hpp`: its regenerated v0.7.3 C++ source.
- `examples/WidgetCatalog.hpp`: generated code for all 55 widget types, as a
  compilation/reference example. Not a curated UI layout.

- `examples/TabbedExample.novaui`: two independent pages, with a nested tab group on Settings. Open it through the Open file browser.
- `examples/TabbedExample.hpp`: its generated standalone C++ header.

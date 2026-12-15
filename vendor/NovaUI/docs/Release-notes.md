# Nova UI release notes

## 1.26.0-rc.2 — simpler application start

- Root `main.cpp` and optional native `Nova::App` host; no renderer or platform boilerplate in user app code.
- Build/run scripts launch the starter by default; use the `showcase` argument for the original demo.
- Native window settings, DPI scaling, title bar, file drops, theme changes and close/startup requests are exposed through `AppOptions` and `AppContext`.
- Headless application-frame tests cover content callbacks, controls and independent additional ImGui windows. The existing widget implementation and demo are retained. Native host execution still needs verification on Windows/Linux.


Detailed API additions and examples from v1.21 through v1.26. See the [README](../README.md) for the current version and build instructions.

## v1.26 ListView

A reusable file-list / asset-browser widget, inspired by Nova Explorer's improved
file list. It does not replace or change the existing `DataTable` API.

- Rounded, full-width hover and selection, theme-aware panel and keyboard focus.
- Aligned, clickable sort headings, icon padding and UTF-8-safe ellipsis (including
  literal `##` in filenames). Fixed widths shrink in narrow views; zero widths stretch.
- Optional vector/texture icons using `Nova::Icon`, disabled rows, empty states,
  caller-owned sort state, and fixed-height virtualization for large lists.
- Single click selects, double click or focused Enter activates. Sort and selection
  are caller-owned, so sorting does not invalidate a stable row key.

```cpp
static Nova::ListViewState sort{0, false};
static std::string selection = "notes";
const Nova::ListViewColumn columns[] = {{"Name", 0}, {"Type", 100}};
const char* cells[] = {"Notes.md", "Document"};
const Nova::ListViewRow rows[] = {
    {"notes", cells, 2, Nova::Icons::Image(Nova::Icons::Type)}
};
auto result = Nova::ListView("files", columns, 2, rows, 1, selection.c_str(), sort);
if (result.Clicked >= 0) selection = rows[result.Clicked].Key;
if (result.Activated >= 0) { /* open caller-owned resource */ }
if (result.SortChanged) { /* sort rows next frame using sort.SortColumn/Descending */ }
```

All keys must be unique and stable; cells and keys are borrowed during the call.
Use `ListViewOptions` for row/header sizes, spacing, height, optional header,
reserved icon space, disabled state and empty text. The Structure showcase
demonstrates sorting and selection next to the original table.

## v1.25 image and icon system

The **Icons** showcase demonstrates the shared `Nova::Icon` representation:
vector painters and borrowed renderer textures (including atlas regions with
custom UVs and preserved source aspect ratio). No decoding, GPU allocation or
file I/O is performed in the core.

- `TextureImage` wraps a texture reference, source dimensions, optional UVs and tint.
- `Image` draws a static aspect-fit preview; optional stretch, border, tooltip.
- `IconButton` draws a compact icon-only themed button with a stable caller ID.
- `ImageButton` fills a padded button with a texture or painter. Clicks return
  true just like `Button`; the caller owns selection and actions.
- `ButtonOptions` adds `ImagePosition`, `ImageSize`, `ImageSpacing`,
  `HorizontalPadding` without changing previous aggregate field order.
- `ToggleOptions` adds label images on either side, plus `OnImage` and
  `OffImage` in the animated thumb. `ThumbImageSize` is bounded by the actual
  theme thumb geometry; use a larger track for legible symbols. Vector thumb icons
  get automatic contrast by default; disable `AutoThumbTint` to preserve an explicit tint.
  Raster textures always retain their own tint.
- 20 new original built-in vector painters (32 total); no icon font dependency.

```cpp
#include <nova/nova.hpp>
#include <nova/icons.hpp>
Nova::ButtonOptions button;
button.Image = Nova::Icons::Image(Nova::Icons::Folder);
button.ImagePosition = Nova::IconPosition::Right;
if (Nova::Button("Open", button)) { /* caller action */ }

Nova::ToggleOptions toggle;
toggle.Image = Nova::Icons::Image(Nova::Icons::Volume);
toggle.OnImage = Nova::Icons::Image(Nova::Icons::Check, IM_COL32(20,20,20,255));
toggle.OffImage = Nova::Icons::Image(Nova::Icons::Cross, IM_COL32(20,20,20,255));
toggle.Width = 58; toggle.Height = 30;
Nova::Toggle("Audio", &enabled, toggle);

// Host decodes/uploads its own image. Keep the texture alive through rendering.
auto image = Nova::TextureImage(textureRef, {1920,1080});
Nova::Image(image, {{160,90}});
Nova::ImageButton("preview", image);
```

The standalone uses an ImGui-owned RGBA atlas region for its custom raster
preview (refreshes UVs when drawing). Native host resource loading remains
the application's responsibility; PNG/JPEG decoding is not bundled.
Existing vector icon, tab, titlebar and textbox APIs remain source-compatible.

## v1.24 collections and feedback (phase four)

The **Gallery** showcase completes the original widget roadmap. All components
are opt-in and use caller-owned data.
- `ImageGallery`: selectable responsive grid, borrowed ImGui textures with
  aspect-fit and UVs, optional custom preview painter. No file decoding or
  texture ownership in the core. The sample uses original procedural artwork.
- `Pagination`: zero-based page, previous/next, nearby pages and first/last
  shortcuts when space permits, compact display on narrow layouts.
- `FloatingActionButton`: anchors to the visible bottom-right corner of its
  window or child. Draw after the content; reserve that corner from other inputs.
  Supports an optional icon and tooltip (default is a plus).
- `EditableList`: select, edit, add, remove and reorder caller-owned strings
  using a 127-byte UTF-8 draft buffer. Configure the item limit.
- `Rating`: integer zero-to-maximum rating with hover preview and optional clear.
- `Skeleton`: animated shimmer placeholders with theme reduced-motion support.
- `Scrollbar`: horizontal or vertical track with proportional thumb, drag,
  track click and focused keyboard adjustment. Caller supplies content/viewport
  extents and applies the returned offset to their scrollable content. This
  is standalone, not a global override of Dear ImGui scrollbars.

Add `src/collection.cpp` to manual source lists. No new dependencies.

## v1.23 navigation and forms (phase three)

The **Forms** showcase adds reusable C++17 components:
- `Breadcrumbs`: clickable ancestors, current item, wrapping on narrow layouts.
- `StatusBar`: a full-width status strip with neutral/success/warning/error accents.
  Draw it in normal flow or in a host-reserved footer; does not pin itself.
- `TagInput`: caller-owned UTF-8 strings and draft, add with Enter or +, remove
  by clicking a chip. Trims ASCII whitespace, rejects empty/duplicate tags
  (case-sensitive), preserves rejected text, supports a caller-set tag limit.
- `RadioButton` / `RadioGroup`: single-selection choice, using caller-owned integer.
- `DatePicker`: inline Gregorian calendar, Monday-first, range 0001–9999,
  browse months (Shift-click arrows browses years), choose a day to commit and
  close. `DaysInMonth`, `IsValidDate` and `Weekday` are independent helpers.
- `TimePicker`: two bounded 24-hour numeric steppers (hours/minutes), no
  timezone or scheduling side effects.

Add `src/forms.cpp` to manual source lists. No new dependencies.

## v1.22 interactive studio widgets (phase two)

The **Studio** showcase page demonstrates three more opt-in C++17 components:

- `Chart`: read-only line, area and grouped-bar plots, multi-series colors, optional
  sample labels, automatic/manual range, hover tooltips and returned clicked sample.
  Dense lines/areas retain bucket extrema and gaps; dense bars are sampled for drawing.
- `CommandPalette`: searchable labels, details and keywords, Up/Down selection,
  Enter/click activation and Escape dismissal. It returns an original item index;
  the caller runs the action. The showcase opens it with Ctrl+K.
- `FileDropZone`: accepts native host-provided UTF-8 paths at client coordinates
  and in-app ImGui payloads named NOVA_FILE_PATH. It does not open or read any file.
  Feed `FileDropQueue::Push(path,position)` from the host, draw the zone, then clear
  any remaining events at frame end. Native SDL2/Win32 showcase adapters are included;
  SDL2 uses the current mouse position because its drop events lack coordinates.

Add `src/workspace.cpp` to manual source lists. The standalone host adapters are
separate from the renderer-independent core. Native OS drag/drop requires platform
runtime testing.

## v1.21 structural widgets (phase one)

Five opt-in components are now available in the C++17 core, with examples on the
standalone showcase's **Structure** page:

- `SplitPanel`: caller-owned ratio, horizontal/vertical orientation, per-pane minimum sizes, draggable divider and keyboard adjustment.
- `BeginTreeNode` / `EndTreeNode` and `TreeLeaf`: nested animated, clipped branches and caller-controlled leaf selection.
- `BeginDataTable` / `EndDataTable`: sortable/resizable columns, optional striped rows and a scrolling frozen header. Read `GetDataTableSort()` and sort your own model.
- `BeginAccordionItem` / `EndAccordionItem`: sections sharing one caller-owned active index; -1 closes all.
- `StepperInt` and `StepperFloat`: editable, bounded values and repeatable increment/decrement controls. Enter commits typed values.

Node and accordion body heights are explicit logical-pixel budgets; call matching End
only when Begin returns true. All components can be used independently and follow the
current Nova theme. Add `src/structure.cpp` if listing source files manually.

### Widget roadmap

All four planned phases are implemented as of v1.24. Further platform validation and stabilization are recommended before a stable release.

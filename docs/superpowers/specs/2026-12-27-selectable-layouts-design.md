# Selectable dashboard layouts

## Goal

Pick the frame's theme on the settings page from layouts built into the
firmware. The first release has two:

- **Classic**: the original default screen (red header bar, progress bar, three
  columns, latest activity table), ported from commit `bc07fe3` without visual
  changes.
- **Editorial**: the current `dashboard.cpp` screen, unchanged.

Out of scope: per-layout colour or stat options, building layouts in the
browser, and other mockups. The setup and QR screens do not change.

## Structure

| File | Contents |
|---|---|
| `firmware/dashboard.h` | `DashboardData` and `dashboardDraw(gfx, data, layout)` |
| `firmware/layout_logic.h` | The list of layout IDs and names, and the lookup with fallback. No Arduino dependencies, so it is host-testable |
| `firmware/dashboard.cpp` | Calls the draw function of the selected layout |
| `firmware/layout_classic.cpp` | Classic drawing |
| `firmware/layout_editorial.cpp` | Editorial drawing |
| `firmware/layouts.h` | Declarations of the draw functions |

Each layout owns its positions, colours and fonts. It only draws, because it
runs once per page of the display buffer.

Adding a layout means one new drawing file and one entry in the list.

`DashboardData` gains what Classic needs and Editorial does not: the Classic
header text (with the user's name) and a low-battery flag (blue header).

## Setting

- `Settings.layout` is saved in Preferences with the other settings.
- The default is `classic`, so an updated frame looks as it did before.
- An unknown or missing value also gives `classic`.

## Web UI

- `GET /api/settings` returns `layout` and the list of `{id, name}`.
- `POST /api/settings` accepts `layout` and rejects unknown IDs.
- The settings page shows a "Layout" dropdown filled from that list.
- A changed layout always redraws the frame, even if no activity changed.

## Testing

- Host tests: lookup, fallback and validation of layout IDs.
- `tools/preview.sh` renders every layout to a PNG with sample data, so a
  layout can be checked without flashing.
- `tests/run.sh` and `tools/build.sh` must pass.

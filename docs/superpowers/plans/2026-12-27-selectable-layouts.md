# Selectable Layouts Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Choose between the Classic and Editorial screens on the settings page.

**Architecture:** One `LAYOUT_LIST` macro names every layout and its draw function. `dashboardDraw` looks the saved ID up in it. Each layout is a separate file that only draws.

**Tech Stack:** Arduino C++ (ESP32-S3), Adafruit GFX, GxEPD2, host tests with `c++`.

**Spec:** `docs/superpowers/specs/2026-12-27-selectable-layouts-design.md`

## Global Constraints

- IDs are `classic` and `editorial`. The default and the fallback are `classic`.
- Classic looks exactly as in commit `bc07fe3`. Editorial is unchanged.
- No commits: the user has not asked for one.
- Leave the unrelated uncommitted edits in `web_pages.h` and `README.md` alone.

---

### Task 1: Layout list and Classic header text

**Files:** Create `firmware/layout_logic.h`. Modify `firmware/dashboard_logic.h`, `tests/test_dashboard_logic.cpp`.

**Produces:** `LAYOUTS[]` of `LayoutInfo{id, name}`, `int layoutIndex(const std::string&)` (0 if unknown), `bool validLayout(const std::string&)`, `std::string classicTitle(custom, name, period, year, month, week)`.

- [ ] Add failing tests

```cpp
assert(layoutIndex("classic") == 0);
assert(layoutIndex("editorial") == 1);
assert(layoutIndex("") == 0 && layoutIndex("bento") == 0);
assert(validLayout("editorial") && !validLayout("") && !validLayout("Editorial"));
assert(classicTitle("My run", "Ann", 0, 2026, 12, 52) == "My run");
assert(classicTitle("", "Ann", 0, 2026, 12, 52) == "Ann's Strava Stats 2026");
assert(classicTitle("", "", 1, 2026, 2, 7) == "Strava Stats February");
assert(classicTitle("", "", 2, 2026, 5, 21) == "Strava Stats Week 21");
```

- [ ] Run `tests/run.sh`; expect a compile failure.
- [ ] `layout_logic.h`:

```cpp
#pragma once
#include <string>

// One line per layout: id, name on the settings page, draw function.
// The first is the default.
#define LAYOUT_LIST(X)                 \
  X("classic", "Classic", drawClassic) \
  X("editorial", "Editorial", drawEditorial)

struct LayoutInfo {
  const char *id;
  const char *name;
};

#define LAYOUT_INFO(id, name, draw) {id, name},
static const LayoutInfo LAYOUTS[] = {LAYOUT_LIST(LAYOUT_INFO)};
#undef LAYOUT_INFO
static const int LAYOUT_COUNT = sizeof(LAYOUTS) / sizeof(LAYOUTS[0]);

inline bool validLayout(const std::string &id) {
  for (const LayoutInfo &layout : LAYOUTS) {
    if (id == layout.id) return true;
  }
  return false;
}

inline int layoutIndex(const std::string &id) {
  for (int i = 0; i < LAYOUT_COUNT; i++) {
    if (id == LAYOUTS[i].id) return i;
  }
  return 0;
}
```

- [ ] Add `classicTitle` to `dashboard_logic.h`, reproducing `getHeaderTitle()` from `bc07fe3`.
- [ ] Run `tests/run.sh`; expect a pass.

### Task 2: Two layout files and the preview tool

**Files:** Rename `firmware/dashboard.cpp` to `firmware/layout_editorial.cpp`. Create `firmware/layouts.h`, `firmware/layout_classic.cpp`, a new `firmware/dashboard.cpp`, `tools/preview.sh`, `tools/preview/` (host stubs and `main.cpp`). Modify `firmware/dashboard.h`.

**Produces:** `void dashboardDraw(Adafruit_GFX&, const DashboardData&, const std::string &layout)`; `drawClassic`, `drawEditorial` with `(Adafruit_GFX&, const DashboardData&)`; new fields `std::string classicHeader`, `bool lowBattery`.

- [ ] Editorial: rename its `dashboardDraw` to `drawEditorial`, include `layouts.h`.
- [ ] Classic: port the page-loop body of `drawDashboard()` in `bc07fe3`. `display` becomes `gfx`; `W`, `H` become `gfx.width()`, `gfx.height()`; `kmDone`, `YEARLY_GOAL`, `timeHours`, `activitiesCount`, `SPORT_TYPE`, `lastDateStr`, `lastTitle`, `lastDistKm`, `lastMovingSecs`, `lastAvgSpeedKph`, `lastPolyline` become the matching `DashboardData` fields. Header colour is blue on low battery, otherwise red. The status font is bold when `statusColor` is not black.
- [ ] Dispatcher:

```cpp
#include "dashboard.h"
#include "layout_logic.h"
#include "layouts.h"

#define LAYOUT_DRAW(id, name, draw) draw,
static void (*const DRAW[])(Adafruit_GFX &, const DashboardData &) = {LAYOUT_LIST(LAYOUT_DRAW)};
#undef LAYOUT_DRAW

void dashboardDraw(Adafruit_GFX &gfx, const DashboardData &data, const std::string &layout) {
  DRAW[layoutIndex(layout)](gfx, data);
}
```

- [ ] `tools/preview.sh` compiles the layouts against the GFX library and writes `build/preview/<id>.png` for every entry in `LAYOUTS`.
- [ ] Run it and inspect both images. Compare Classic with the old code, and Editorial with the earlier render.

### Task 3: Setting, web page and redraw

**Files:** Modify `firmware/settings_store.{h,cpp}`, `firmware/web_server.cpp`, `firmware/web_pages.h`, `firmware/Stravaframe.ino`, `README.md`.

- [ ] `Settings` gets `String layout;`. Load: `LAYOUTS[layoutIndex(prefs.getString("layout", "").c_str())].id`. Save: reject `!validLayout(...)` with "Unknown layout", then `put(prefs, "layout", incoming.layout)`.
- [ ] `getSettings` returns `layout` and `layouts: [{id, name}]`. `postSettings` reads `layout` and counts it in `changed`.
- [ ] Page: add `<select id="layout">`, fill it in `load()` with `textContent`, add `layout` to `FIELDS`.
- [ ] Sketch: keep a `LAYOUT` global from `loadConfiguration()`, set `classicHeader` and `lowBattery` in `dashboardData()`, pass `LAYOUT` to `dashboardDraw`.
- [ ] In `applySavedSettings`, when the layout changed, set `lastDrawnActivitiesCount = -1` so the next update redraws.
- [ ] README: mention the Layout setting and `tools/preview.sh`.
- [ ] Run `tests/run.sh`, `tools/preview.sh`, `tools/build.sh`; all pass.

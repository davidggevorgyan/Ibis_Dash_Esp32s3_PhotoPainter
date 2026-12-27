# Easy Layouts Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans (or superpowers:subagent-driven-development) to implement this plan task by task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Anyone, the owner included, can add a dashboard layout with one command and one drawing file, see it in every important state without a frame, and have pull requests checked automatically.

**Architecture:** Layouts stay compiled-in C++ drawing functions. Around them: preview cases, one shared copy of the fonts, shared drawing helpers, one-line registration with a scaffold script, pull request checks and a contributing guide.

**Tech Stack:** C++11 (Arduino-ESP32 2.0.17), Adafruit GFX, Python 3 standard library, Swift (font generator, macOS), Bash, GitHub Actions.

**Spec:** this document.

## Global Constraints

- Existing Classic and Editorial screens must stay pixel-identical. Task 1 creates the baseline that proves it.
- Keep the layout ids `classic` and `editorial`; frames store them in NVS.
- No new dependencies.
- Do not commit, push, release or flash unless the owner asks. Commit steps below apply only then.
- Do not stage unrelated files already in the working tree (`README.md` edits by others, `design/`, `.DS_Store`, the maintainability plan).

## Files

| File | Responsibility |
|---|---|
| `tools/preview/main.cpp`, `encode.py`, `preview.sh` | Render each layout in each case |
| `tools/make_fonts.swift`, `firmware/dashboard_fonts.{h,cpp}` | One shared copy of the Barlow fonts |
| `firmware/draw_helpers.{h,cpp}` | Text and line drawing shared by layouts |
| `firmware/dashboard_logic.h` | Pure calculations shared by layouts |
| `firmware/layouts.h`, `tools/new_layout.py` | Registration and scaffolding |
| `tests/test_layouts.py` | Scaffold and thumbnail checks |
| `.github/workflows/checks.yml` | Pull request checks |
| `CONTRIBUTING.md` | How to add a layout |

---

### Task 1: Preview every important case

**Files:**
- Modify: `tools/preview/main.cpp` (the `main` function), `tools/preview/encode.py`, `tools/preview.sh`

**Interfaces:**
- Produces: `build/preview/<id>.png` (typical case, also the settings thumbnail) and `build/preview/cases/<id>-<case>.png` for `goal_passed`, `empty`, `long_text`, `low_battery`.

- [ ] **Step 1: Replace `main` in `tools/preview/main.cpp`** (add `#include <GxEPD2.h>` next to the other includes)

```cpp
static DashboardData typical() {
  DashboardData data;
  data.title = dashboardTitle("", 0, 2026, 12, 52);
  data.classicHeader = classicTitle("", "Alex", 0, 2026, 12, 52);
  data.sport = "Run";
  data.km = 2100;
  data.goalKm = 2400;
  data.target = targetShare(0, 2026, 12, 24, 357, 4);
  data.hours = 182.67f;
  data.count = 196;
  data.date = "2026-12-24";
  data.lastKm = 8.09f;
  data.lastSeconds = 2495;
  data.status = "Updated: 26-12-26";
  for (int i = 0; i <= 120; i++) {
    float a = i * 6.2831853f / 120, r = 1 + 0.18f * sinf(5 * a);
    data.route.push_back({52.0f + 0.01f * r * sinf(a), 4.0f + 0.016f * r * cosf(a)});
  }
  return data;
}

struct Case {
  const char *suffix;  // "" is the typical screen, also used as the settings thumbnail
  DashboardData data;
};

static std::vector<Case> cases() {
  DashboardData passed = typical();
  passed.km = 2520;

  DashboardData empty = typical();
  empty.title = dashboardTitle("", 0, 0, 0, 0);
  empty.km = empty.hours = empty.lastKm = 0;
  empty.count = empty.lastSeconds = 0;
  empty.target = -1;
  empty.date = "";
  empty.note = "No activities yet";
  empty.route.clear();

  DashboardData longText = typical();
  const char *title = "Sunday long rides around the whole lake and back again";
  longText.title = dashboardTitle(title, 0, 2026, 12, 52);
  longText.classicHeader = title;
  longText.sport = "Ride";
  longText.km = 12345.6f;
  longText.goalKm = 10000;
  longText.hours = 1234.5f;
  longText.count = 999;
  longText.lastKm = 212.4f;
  longText.lastSeconds = 38000;
  longText.lastSpeedKph = 20.1f;

  DashboardData low = typical();
  low.lowBattery = true;
  low.status = "Battery: 12%";
  low.statusColor = GxEPD_RED;

  return {{"", typical()}, {"goal_passed", passed}, {"empty", empty}, {"long_text", longText}, {"low_battery", low}};
}

int main(int argc, char **argv) {
  if (argc != 2) return 1;
  const std::string out = argv[1];
  static Canvas canvas;
  for (const Case &c : cases()) {
    for (const LayoutInfo &layout : LAYOUTS) {
      dashboardDraw(canvas, c.data, layout.id);
      const std::string suffix = c.suffix;
      canvas.save(suffix.empty() ? out + "/" + layout.id + ".ppm" : out + "/cases/" + layout.id + "-" + suffix + ".ppm");
    }
  }
}
```

Also add `#include <vector>`.

- [ ] **Step 2: Convert the case images in `encode.py`** by adding after the header loop:

```python
for source in sorted((out / "cases").glob("*.ppm")):
    source.with_suffix(".png").write_bytes(png(source.read_bytes()))
    source.unlink()
```

- [ ] **Step 3: In `preview.sh`**, replace the `mkdir` and `rm -f` lines with:

```bash
rm -rf "$OUT"
mkdir -p "$OUT/cases"
```

and add `ls "$OUT/cases"` after the last `ls`.

- [ ] **Step 4: Run and verify**

Run: `tools/preview.sh && git diff --exit-code firmware/layout_previews.h`
Expected: two thumbnails, eight case images, no header change.

- [ ] **Step 5: Look at all ten images.** Report any overflow or overlap to the owner; fixing it changes the screens, so it is not part of this plan.

- [ ] **Step 6: Save the baseline:** `rm -rf build/preview-before && cp -R build/preview build/preview-before`

- [ ] **Step 7: Commit** — `git add tools/preview tools/preview.sh && git commit -m "Preview each layout in every important case"`

---

### Task 2: One shared copy of the fonts

`dashboard_fonts.h` defines the fonts `static`, so every file that includes it gets its own copy (about 55 KB for all seven).

**Files:**
- Modify: `tools/make_fonts.swift`, `tools/preview.sh`
- Regenerate: `firmware/dashboard_fonts.h`; create: `firmware/dashboard_fonts.cpp`

**Interfaces:**
- Produces: `extern const GFXfont fontHuge, fontLarge, fontDistance, fontValue, fontUnit, fontText, fontLabel;` and the `FONT_<NAME>_SHIFT` constants.

- [ ] **Step 1: In `make_fonts.swift`, replace the `var lines = [...]` block with:**

```swift
let banner = [
  "// Generated by tools/make_fonts.swift - do not edit.",
  "// Barlow Condensed, SIL Open Font License 1.1 (tools/fonts/OFL.txt).",
]
var header = banner + ["#pragma once", "#include <Adafruit_GFX.h>", ""]
var lines = banner + ["#include \"dashboard_fonts.h\"", ""]
```

- [ ] **Step 2: Replace from `lines.append("static const int FONT_...` to the end of the file with:**

```swift
  header.append("static const int FONT_\(spec.name.uppercased())_SHIFT = \(spec.shift);")
  header.append("extern const GFXfont font\(spec.name);")
  lines.append("static const uint8_t font\(spec.name)Bitmaps[] PROGMEM = {")
  for start in stride(from: 0, to: data.count, by: 16) {
    let row = data[start..<min(start + 16, data.count)].map { String(format: "0x%02X", $0) }
    lines.append("  " + row.joined(separator: ", ") + ",")
  }
  lines.append("};")
  lines.append("static const GFXglyph font\(spec.name)Glyphs[] PROGMEM = {")
  lines += glyphs
  lines.append("};")
  lines.append("const GFXfont font\(spec.name) PROGMEM = {(uint8_t *)font\(spec.name)Bitmaps,")
  lines.append("  (GFXglyph *)font\(spec.name)Glyphs, \(first), \(last), \(min(spec.size, 255))};")
  lines.append("")
}

for (name, content) in [("dashboard_fonts.h", header + [""]), ("dashboard_fonts.cpp", lines)] {
  try content.joined(separator: "\n").write(to: root.appendingPathComponent("firmware/" + name),
                                            atomically: true, encoding: .utf8)
}
```

Update the file's top comment to name both generated files.

- [ ] **Step 3: Regenerate:** `swift tools/make_fonts.swift`

- [ ] **Step 4: In `preview.sh`**, add `"$ROOT"/firmware/dashboard_fonts.cpp` to the compile command after `dashboard.cpp`.

- [ ] **Step 5: Verify pixels:** `tools/preview.sh && diff -r build/preview-before build/preview && git diff --exit-code firmware/layout_previews.h`
Expected: no output from either comparison.

- [ ] **Step 6: Verify the build has one copy**

Run: `tools/build.sh dev && $HOME/.stravaframe-tools/data/packages/esp32/tools/xtensa-esp32s3-elf-gcc/*/bin/xtensa-esp32s3-elf-nm -C build/obj/Stravaframe.ino.elf | grep -c 'fontHugeBitmaps'`
Expected: `1`

- [ ] **Step 7: Commit** — `git add tools firmware/dashboard_fonts.* && git commit -m "Share one copy of the dashboard fonts between layouts"`

---

### Task 3: Shared drawing helpers

**Files:**
- Create: `firmware/draw_helpers.h`, `firmware/draw_helpers.cpp`
- Modify: `firmware/dashboard_logic.h`, `firmware/layout_editorial.cpp`, `firmware/layout_classic.cpp`, `tools/preview.sh`, `tests/test_dashboard_logic.cpp`

**Interfaces:**
- Produces in `dashboard_logic.h`: `bool knownSport(const std::string&)`, `std::string activitiesLabel(const std::string&)`, `float progressDone(float km, float goal)`, `float progressTick(float km, float goal, float target)`, `struct Pixel {int x; int y;}`, `std::vector<Pixel> fitRoute(const std::vector<Point>&, int left, int top, int width, int height)`.
- Produces in `draw_helpers.h`: `textWidth`, `drawText`, `fittedText`, `drawThickLine` (signatures below).

- [ ] **Step 1: Add failing tests** before the final `std::puts` in `tests/test_dashboard_logic.cpp`:

```cpp
  assert(activitiesLabel("Run") == "RUNS" && activitiesLabel("Yoga") == "ACTIVITIES");
  assert(progressDone(1200, 2400) == 0.5f && progressDone(3000, 2400) == 1.0f && progressDone(10, 0) == 0.0f);
  assert(progressTick(100, 200, 0.75f) == 0.75f);
  assert(progressTick(400, 200, 0.75f) == 0.5f);  // past the goal the line marks the goal
  assert(progressTick(100, 200, -1) < 0 && progressTick(100, 0, 0.5f) < 0);

  std::vector<Pixel> pixels = fitRoute({{0, 0}, {0, 0.001f}, {0.001f, 0.001f}}, 10, 20, 100, 100);
  assert(pixels.size() == 3);
  assert(pixels[0].x == 10 && pixels[0].y == 120 && pixels[2].x == 110 && pixels[2].y == 20);
  assert(fitRoute({{0, 0}}, 0, 0, 10, 10).empty());
```

- [ ] **Step 2: Run `tests/run.sh`.** Expected: compile error, `activitiesLabel` not declared.

- [ ] **Step 3: Add to `dashboard_logic.h`** after `overGoal` (and `#include <algorithm>` at the top):

```cpp
inline bool knownSport(const std::string &sport) {
  return sport == "Run" || sport == "Ride" || sport == "Swim" || sport == "Hike" || sport == "Walk";
}

// "RUNS", or "ACTIVITIES" for a sport without its own word.
inline std::string activitiesLabel(const std::string &sport) {
  return knownSport(sport) ? upperCase(sport) + "S" : "ACTIVITIES";
}

// Share of the progress bar to fill, 0 to 1.
inline float progressDone(float km, float goal) {
  return goal > 0 ? std::min(std::max(km / goal, 0.0f), 1.0f) : 0;
}

// Where the line goes on the progress bar, 0 to 1; negative means no line. Before the goal
// it is where the bar should reach today, past the goal it marks the goal.
inline float progressTick(float km, float goal, float target) {
  if (goal <= 0) return -1;
  if (overGoal(km, goal)) return goal / km;
  return std::min(target, 1.0f);
}

struct Pixel {
  int x;
  int y;
};

// Fits a route into a box, keeping its shape. Empty when there is nothing to draw.
inline std::vector<Pixel> fitRoute(const std::vector<Point> &route, int left, int top, int width, int height) {
  if (route.size() < 2) return {};
  float minLat = route[0].lat, maxLat = minLat, minLon = route[0].lon, maxLon = minLon;
  for (const Point &p : route) {
    minLat = std::min(minLat, p.lat);
    maxLat = std::max(maxLat, p.lat);
    minLon = std::min(minLon, p.lon);
    maxLon = std::max(maxLon, p.lon);
  }
  // A degree of longitude is shorter than a degree of latitude away from the equator.
  float lonScale = cosf((minLat + maxLat) / 2 * 0.01745329f);
  float spanX = std::max((maxLon - minLon) * lonScale, 1e-6f);
  float spanY = std::max(maxLat - minLat, 1e-6f);
  float scale = std::min(width / spanX, height / spanY);
  float offsetX = left + (width - spanX * scale) / 2;
  float offsetY = top + (height - spanY * scale) / 2;
  std::vector<Pixel> pixels;
  for (const Point &p : route) {
    pixels.push_back({(int)lroundf(offsetX + (p.lon - minLon) * lonScale * scale),
                      (int)lroundf(offsetY + (maxLat - p.lat) * scale)});
  }
  return pixels;
}
```

- [ ] **Step 4: Create `firmware/draw_helpers.h`**

```cpp
#pragma once
#include <Adafruit_GFX.h>

#include <string>

// Drawing shared by the layouts. spacing is extra pixels between letters.

// Width of the text as drawText() draws it.
int textWidth(const GFXfont &font, const std::string &text, int spacing = 0);

// Draws with its baseline at y and returns the x position after the text.
int drawText(Adafruit_GFX &gfx, const GFXfont &font, int x, int y, const std::string &text, uint16_t color,
             int spacing = 0);

// The text, cut and ended with "..." if it is wider than width.
std::string fittedText(const GFXfont &font, std::string text, int width, int spacing = 0);

// A line 7 pixels thick with round ends.
void drawThickLine(Adafruit_GFX &gfx, int x0, int y0, int x1, int y1, uint16_t color);
```

- [ ] **Step 5: Create `firmware/draw_helpers.cpp`**

```cpp
#include "draw_helpers.h"

#include <algorithm>
#include <cstdlib>

int textWidth(const GFXfont &font, const std::string &text, int spacing) {
  if (text.empty()) return 0;
  int width = 0;
  for (char c : text) {
    if (c < (char)font.first || c > (char)font.last) continue;
    width += font.glyph[c - font.first].xAdvance + spacing;
  }
  return width - spacing;
}

int drawText(Adafruit_GFX &gfx, const GFXfont &font, int x, int y, const std::string &text, uint16_t color,
             int spacing) {
  gfx.setFont(&font);
  gfx.setTextColor(color);
  gfx.setCursor(x, y);
  for (char c : text) {
    gfx.write(c);
    if (spacing) gfx.setCursor(gfx.getCursorX() + spacing, y);
  }
  return gfx.getCursorX();
}

std::string fittedText(const GFXfont &font, std::string text, int width, int spacing) {
  if (textWidth(font, text, spacing) <= width) return text;
  while (!text.empty() && textWidth(font, text + "...", spacing) > width) text.pop_back();
  return text + "...";
}

void drawThickLine(Adafruit_GFX &gfx, int x0, int y0, int x1, int y1, uint16_t color) {
  int steps = std::max(std::max(std::abs(x1 - x0), std::abs(y1 - y0)), 1);
  for (int i = 0; i <= steps; i++) {
    gfx.fillCircle(x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps, 3, color);
  }
}
```

- [ ] **Step 6: Update `layout_editorial.cpp`**
  - Add `#include "draw_helpers.h"`; delete its `textWidth`, `drawText`, `fitted` and `drawThickLine`.
  - In every `textWidth(gfx, ...)` call drop `gfx`; change both `fitted(gfx, ...)` calls to `fittedText(...)`.
  - In `drawProgress`, replace the `done` and `tick` lines with `float done = progressDone(data.km, data.goalKm);` and `const float tick = progressTick(data.km, data.goalKm, data.target);`, and the line's condition and position with `if (tick >= 0) { int x = LEFT + (int)(LEFT_WIDTH * tick); ...`.
  - In `drawCounts`, replace the label loop with `std::string label = activitiesLabel(data.sport);`.
  - Replace `drawRoute` with:

```cpp
static void drawRoute(Adafruit_GFX &gfx, const std::vector<Point> &route) {
  std::vector<Pixel> pixels = fitRoute(route, PANEL_LEFT + 6, 108, 188, 162);
  if (pixels.empty()) return;
  for (size_t i = 1; i < pixels.size(); i++) {
    drawThickLine(gfx, pixels[i - 1].x, pixels[i - 1].y, pixels[i].x, pixels[i].y, GxEPD_WHITE);
  }
  gfx.fillCircle(pixels[0].x, pixels[0].y, 10, GxEPD_BLACK);
}
```

- [ ] **Step 7: Update `layout_classic.cpp`**
  - Delete `sportName`.
  - Use `std::string activities = activitiesLabel(data.sport);` and `std::string latest = "LATEST " + (knownSport(data.sport) ? upperCase(data.sport) : data.sport);`.
  - Set `displayPct = progressDone(data.km, data.goalKm);` and `tick = progressTick(data.km, data.goalKm, data.target);`; draw the line when `tick >= 0` at `barX + 2 + (int)((barW - 4) * tick)`.
  - Keep its own `textWidth` and route drawing: switching would move pixels.

- [ ] **Step 8: In `preview.sh`**, add `"$ROOT"/firmware/draw_helpers.cpp` to the compile command.

- [ ] **Step 9: Verify:** `tests/run.sh && tools/preview.sh && diff -r build/preview-before build/preview && tools/build.sh dev`
Expected: tests pass, no image difference, build succeeds.

- [ ] **Step 10: Commit** — `git add firmware tests tools/preview.sh && git commit -m "Share drawing helpers between layouts"`

---

### Task 4: One command to start a layout

**Files:**
- Modify: `firmware/layouts.h`, `tests/run.sh`
- Create: `tools/new_layout.py`, `tests/test_layouts.py`

**Interfaces:**
- Produces: `tools/new_layout.py <id> "<Name>"`, creating `firmware/layout_<id>.cpp` with `draw<Id>()` and one `LAYOUT_LIST` line.

- [ ] **Step 1: Replace `firmware/layouts.h`** so declarations come from the list:

```cpp
#pragma once
#include "dashboard.h"
#include "layout_logic.h"

// Each layout only draws, so it can run once per page of the display buffer.
#define LAYOUT_DECLARE(id, name, draw) void draw(Adafruit_GFX &gfx, const DashboardData &data);
LAYOUT_LIST(LAYOUT_DECLARE)
#undef LAYOUT_DECLARE
```

- [ ] **Step 2: Write `tests/test_layouts.py`**

```python
import re
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import new_layout  # noqa: E402


class LayoutsTest(unittest.TestCase):
    def test_every_layout_has_a_thumbnail(self):
        logic = (ROOT / "firmware/layout_logic.h").read_text()
        previews = (ROOT / "firmware/layout_previews.h").read_text()
        for ident in re.findall(r'^\s+X\("([^"]+)",', logic, re.M):
            self.assertIn(f'"/preview/{ident}.png"', previews, "run tools/preview.sh")

    def test_new_layout_adds_a_file_and_one_line(self):
        with tempfile.TemporaryDirectory() as tmp:
            firmware = Path(tmp) / "firmware"
            firmware.mkdir()
            shutil.copy(ROOT / "firmware/layout_logic.h", firmware)
            before = (firmware / "layout_logic.h").read_text()

            new_layout.add(Path(tmp), "bento", "Bento")

            after = (firmware / "layout_logic.h").read_text()
            self.assertEqual(after.count("\n"), before.count("\n") + 1)
            self.assertIn(') \\\n  X("bento", "Bento", drawBento)\n', after)
            self.assertIn("void drawBento(", (firmware / "layout_bento.cpp").read_text())
            for bad in ("bento", "classic", "Bad", "a-b", ""):
                with self.assertRaises(ValueError):
                    new_layout.add(Path(tmp), bad, "Name")


if __name__ == "__main__":
    unittest.main()
```

The test uses the id `bento`; it works on a copy of `layout_logic.h`, so rename the id if a real layout ever takes it.

- [ ] **Step 3: Add to the end of `tests/run.sh`:** `python3 -m unittest discover -s tests -p 'test_*.py'`

- [ ] **Step 4: Run `tests/run.sh`.** Expected: `ModuleNotFoundError: new_layout`.

- [ ] **Step 5: Create `tools/new_layout.py`** and `chmod +x` it

```python
#!/usr/bin/env python3
"""Creates a new dashboard layout: tools/new_layout.py <id> "<Name>"."""
import re
import sys
from pathlib import Path

TEMPLATE = """\
// {name}: describe the idea here.
#include <GxEPD2.h>

#include "dashboard_fonts.h"
#include "draw_helpers.h"
#include "layouts.h"

// The screen is 800x480. DashboardData in dashboard.h lists everything you can show.
void {draw}(Adafruit_GFX &gfx, const DashboardData &data) {{
  gfx.setTextWrap(false);
  gfx.fillScreen(GxEPD_WHITE);
  drawText(gfx, fontLabel, 32, 40, fittedText(fontLabel, data.title, 736, 3), GxEPD_BLACK, 3);
  drawText(gfx, fontHuge, 28, 260 - FONT_HUGE_SHIFT, formatTotalKm(data.km), GxEPD_BLACK);
  drawText(gfx, fontUnit, 32, 320, "KILOMETRES", GxEPD_BLACK, 10);
  drawText(gfx, fontText, 32, 380, goalText(data.km, data.goalKm).done, GxEPD_BLACK);
  drawText(gfx, fontLabel, 32, 460, data.status, data.statusColor);
  gfx.setTextWrap(true);
}}
"""


def add(root, ident, name):
    logic = root / "firmware/layout_logic.h"
    source = root / f"firmware/layout_{ident}.cpp"
    text = logic.read_text()
    if not re.fullmatch(r"[a-z][a-z0-9]{0,15}", ident):
        raise ValueError("the id must be up to 16 lower-case letters and digits, starting with a letter")
    if not name or '"' in name or "\\" in name:
        raise ValueError("the name must not be empty or contain quotes or backslashes")
    if source.exists() or f'X("{ident}",' in text:
        raise ValueError(f"layout {ident} already exists")

    draw = "draw" + ident.capitalize()
    pattern = r"(#define LAYOUT_LIST\(X\)[^\n]*\\\n(?:[^\n]*\\\n)*)([^\n]*)\n"
    updated, count = re.subn(
        pattern, lambda m: f'{m[1]}{m[2]} \\\n  X("{ident}", "{name}", {draw})\n', text, count=1)
    if count != 1:
        raise ValueError("LAYOUT_LIST not found in layout_logic.h")

    source.write_text(TEMPLATE.format(name=name, draw=draw))
    logic.write_text(updated)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    try:
        add(Path(__file__).resolve().parent.parent, sys.argv[1], sys.argv[2])
    except ValueError as error:
        sys.exit(str(error))
    print(f"Created firmware/layout_{sys.argv[1]}.cpp. Edit it, then run tools/preview.sh")
```

- [ ] **Step 6: Verify:** `tests/run.sh`. Expected: all pass.

- [ ] **Step 7: Try it for real, then remove it**

Run: `tools/new_layout.py bento "Bento" && tools/preview.sh && tests/run.sh && tools/build.sh dev`
Expected: the preview and build succeed and `build/preview/bento.png` shows the starter screen. `tests/run.sh` fails only in `test_new_layout`, because `bento` now exists; use another id to avoid that. Then delete `firmware/layout_bento.cpp`, remove its `LAYOUT_LIST` line, rerun `tools/preview.sh`, and check `git status` shows no leftovers.

- [ ] **Step 8: Commit** — `git add firmware/layouts.h tools/new_layout.py tests && git commit -m "Add a script that starts a new layout"`

---

### Task 5: Check pull requests

**Files:** Create `.github/workflows/checks.yml`

- [ ] **Step 1: Create the workflow**

```yaml
name: Checks

on:
  pull_request:
  push:
    branches: [main]

permissions:
  contents: read

jobs:
  build:
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/checkout@v4
      - uses: actions/setup-python@v5
        with:
          python-version: "3.12"
      - run: pip install pyserial==3.5   # needed by the core's esptool.py
      - run: tests/run.sh
      - run: tools/setup.sh
      - run: tools/preview.sh
      - uses: actions/upload-artifact@v4
        with:
          name: layout-previews
          path: build/preview
      - run: tools/build.sh
```

Thumbnails are not compared byte for byte: rendering on another machine can differ by a pixel. Reviewers look at the artifact.

- [ ] **Step 2: Validate the YAML:** `ruby -ryaml -e 'YAML.load_file(".github/workflows/checks.yml")'`
The workflow itself can only be verified after a push.

- [ ] **Step 3: Commit** — `git add .github/workflows/checks.yml && git commit -m "Check pull requests"`

---

### Task 6: Contributing guide

**Files:** Create `CONTRIBUTING.md`; modify `README.md` (the "To add a layout" paragraph)

- [ ] **Step 1: Create `CONTRIBUTING.md`**

```markdown
# Contributing

## Add a layout

A layout is one C++ function that draws the 800x480 screen. You don't need a frame.
You need Apple Silicon macOS or x86-64 Linux.

    tools/setup.sh                      # once
    tools/new_layout.py bento "Bento"   # id and the name shown in settings
    # edit firmware/layout_bento.cpp
    tools/preview.sh                    # build/preview/ and build/preview/cases/
    tests/run.sh

Open a pull request with the new file, the changed `layout_logic.h` and
`layout_previews.h`, and a picture from `build/preview/`. If `layout_previews.h`
conflicts, run `tools/preview.sh` again instead of merging it by hand.

### What you get

- `DashboardData` in `firmware/dashboard.h`: everything that can be shown.
- `firmware/draw_helpers.h`: text, shortening with "..." and thick lines.
- `firmware/dashboard_logic.h`: number and date formats, the progress bar share and
  target line, and `fitRoute()` to place a route in a box.
- `firmware/dashboard_fonts.h`: Barlow Condensed. `fontHuge` and `fontLarge` have only
  digits, commas and full stops; `fontDistance` also has spaces and dashes.

### Rules

- Only draw. The function runs once for each part of the screen, so no network,
  storage or changing state.
- Six colours: black, white, red, yellow, blue and green (`GxEPD_*`). No greys or smooth
  edges; avoid one-pixel details.
- Check every picture in `build/preview/cases/`: goal passed, no activities, long text
  and low battery.
- Show `data.status` in `data.statusColor`; it warns about a low battery.
- Reuse the fonts above. A new font takes flash space and can only be generated on macOS.
- Don't change the other layouts' screens in the same pull request.
```

- [ ] **Step 2: In `README.md`** replace the three lines starting "To add a layout" with:

```markdown
To add a layout, follow [CONTRIBUTING.md](CONTRIBUTING.md).
```

- [ ] **Step 3: Follow the guide once** with a throwaway id, as in Task 4 step 7, and remove it.

- [ ] **Step 4: Commit** — `git add CONTRIBUTING.md && git add -p README.md && git commit -m "Explain how to add a layout"` (stage only this paragraph)

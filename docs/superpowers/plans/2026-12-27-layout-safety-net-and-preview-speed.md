# Layout Safety Net and Preview Speed Test Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Measure whether the frame can draw a live preview quickly enough, and make overlaps, cut-off text and accidental changes in any layout fail automatically before fields become customizable.

**Architecture:** `PreviewImage` is an Adafruit GFX screen in memory that the settings server sends as a BMP. Layouts report named rectangles (`Part`) to a `Parts` listener while drawing; on the frame it ignores them, in the check it records them and tests every pixel. Approved pictures of today's screens catch everything else.

**Tech Stack:** C++17, Adafruit GFX, ESP32 Arduino core 2.0.17, Python 3 standard library, bash.

**Spec:** `docs/superpowers/specs/2026-12-27-customizable-frame-design.md`, build order steps 1 and 2. Steps 3 to 5 (dates; goals and stats; settings page) get their own plans, because the page depends on the speed measured here.

## Global Constraints

- The three screens must look exactly as today: `tests/check_screens.py` reports no change in this plan. The only drawing changes are Editorial's smaller time when pace and time collide (also on long or slow outings), Editorial's goal tick kept inside the bar, Classic's wrapping and Filled's heading width. No approved picture changes.
- No text overlaps, is cut off or loses characters in any layout. Parts side by side are at least 8 px apart. Only the title may end in `...`.
- A new picture should arrive within 2 seconds of a change.
- Layout code only draws: no network, storage or changing state.
- No new libraries. `tests/run.sh` keeps working without `tools/setup.sh`.
- Comments only where the code needs one.
- Work in the current checkout. Do not commit, push or create branches unless the owner asks. Each task ends with a review of `git diff` instead.
- Flash the frame only after the owner says yes.

Diffs below are complete and apply with `git apply`. `tools/setup.sh` must have run once.

## Files

| File | Responsibility |
|---|---|
| `firmware/preview_image.h` | New: the screen as a BMP in memory |
| `firmware/web_server.cpp`, `web_server.h` | `GET /api/preview.bmp` |
| `tools/preview/canvas.h`, `samples.h` | Split from `main.cpp`, so the checks can use them |
| `firmware/draw_helpers.h` | `Part` and `Parts` |
| `firmware/dashboard.*`, `layouts.h`, `layout_*.cpp` | Pass on and report the parts |
| `tests/check_layouts.sh`, `check_preview_image.cpp`, `check_layouts.cpp` | Checks that draw the layouts; need the graphics library |
| `tests/check_screens.py`, `tests/screens/` | Approved pictures and their comparison |
| `tools/new_layout.py`, `CONTRIBUTING.md`, `.github/workflows/checks.yml` | New layouts and pull requests use the checks |

---

### Task 1: Preview image from the frame

**Files:**
- Create: `firmware/preview_image.h`, `tools/preview/canvas.h`, `tools/preview/samples.h`, `tests/check_preview_image.cpp`, `tests/check_layouts.sh`
- Modify: `tools/preview/main.cpp`, `firmware/web_server.cpp`, `firmware/web_server.h`

**Interfaces:**
- Consumes: `dashboardDraw(Adafruit_GFX &, const DashboardData &, const std::string &layout)`, `DashboardData dashboardData()` in `Stravaframe.ino`, `settingsLoad().layout`, `validLayout()`
- Produces: `PreviewImage(uint8_t *buffer)` with `PreviewImage::SIZE`; `Canvas` with `uint32_t rgb(int x, int y) const` and `save()`; `struct Case {std::string suffix; DashboardData data;}`, `typical()` and `cases()`; `GET /api/preview.bmp?layout=<id>`

- [ ] **Step 1: Split the preview program**

Create `tools/preview/canvas.h`:

````cpp
// The 800x480 screen in memory, for drawing layouts on a computer.
#pragma once
#include <Adafruit_GFX.h>

#include <cstdio>
#include <string>

class Canvas : public Adafruit_GFX {
 public:
  Canvas() : Adafruit_GFX(800, 480) {}

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x >= 0 && x < 800 && y >= 0 && y < 480) pixels[y * 800 + x] = color;
  }

  // 0xRRGGBB
  uint32_t rgb(int x, int y) const {
    const uint16_t p = pixels[y * 800 + x];
    return (uint32_t)((p >> 11) * 255 / 31) << 16 | (uint32_t)(((p >> 5) & 63) * 255 / 63) << 8 | (p & 31) * 255 / 31;
  }

  void save(const std::string &path) {
    FILE *f = fopen(path.c_str(), "wb");
    fprintf(f, "P6\n800 480\n255\n");
    for (int i = 0; i < 800 * 480; i++) {
      const uint32_t color = rgb(i % 800, i / 800);
      const unsigned char bytes[3] = {(unsigned char)(color >> 16), (unsigned char)(color >> 8), (unsigned char)color};
      fwrite(bytes, 1, 3, f);
    }
    fclose(f);
  }

 private:
  uint16_t pixels[800 * 480];
};
````

Create `tools/preview/samples.h`:

````cpp
// Sample data for the pictures in build/preview/.
#pragma once
#include <GxEPD2.h>

#include <cmath>
#include <string>
#include <vector>

#include "dashboard.h"

static DashboardData typical() {
  DashboardData data;
  data.title = dashboardTitle("", "Morning Run", 0, 2026, 12, 52);
  data.sport = "Run";
  data.distance = 2100;
  data.goal = 2400;
  data.target = targetShare(0, 2026, 12, 24, 357, 4);
  data.hours = 182.67f;
  data.count = 196;
  data.date = "2026-12-24";
  data.lastDistance = 8.09f;
  data.lastSeconds = 2495;
  data.status = "Updated: 26-12-26";
  for (int i = 0; i <= 120; i++) {
    float a = i * 6.2831853f / 120, r = 1 + 0.18f * sinf(5 * a);
    data.route.push_back({52.0f + 0.01f * r * sinf(a), 4.0f + 0.016f * r * cosf(a)});
  }
  return data;
}

struct Case {
  std::string suffix;  // "" is the typical screen, also used as the settings thumbnail
  DashboardData data;
};

static std::vector<Case> cases() {
  DashboardData passed = typical();
  passed.distance = 2520;

  DashboardData empty = typical();
  empty.title = dashboardTitle("", "", 0, 0, 0, 0);
  empty.distance = empty.hours = empty.lastDistance = 0;
  empty.count = empty.lastSeconds = 0;
  empty.target = -1;
  empty.date = "";
  empty.note = "No activities yet";
  empty.route.clear();

  DashboardData longText = typical();
  const char *title = "Sunday long rides around the whole lake and back again";
  longText.title = dashboardTitle(title, "", 0, 2026, 12, 52);
  longText.sport = "Ride";
  longText.distance = 12345.6f;
  longText.goal = 10000;
  longText.hours = 1234.5f;
  longText.count = 999;
  longText.lastDistance = 212.4f;
  longText.lastSeconds = 38000;
  longText.lastSpeed = 20.1f;

  DashboardData low = typical();
  low.lowBattery = true;
  low.status = "Battery: 12%";
  low.statusColor = GxEPD_RED;

  DashboardData miles = typical();
  miles.useMiles();
  DashboardData milesPassed = passed;
  milesPassed.useMiles();
  DashboardData milesRide = longText;
  milesRide.useMiles();

  return {{"", typical()},       {"goal_passed", passed},        {"empty", empty},
          {"long_text", longText}, {"low_battery", low},         {"miles", miles},
          {"miles_passed", milesPassed}, {"miles_ride", milesRide}};
}
````

Replace all of `tools/preview/main.cpp`:

````cpp
// Draws every layout with sample data into <out dir>/<id>.ppm and cases/<id>-<case>.ppm.
#include <string>

#include "canvas.h"
#include "dashboard.h"
#include "layout_logic.h"
#include "samples.h"

int main(int argc, char **argv) {
  if (argc != 2) return 1;
  const std::string out = argv[1];
  static Canvas canvas;
  for (const Case &c : cases()) {
    for (const LayoutInfo &layout : LAYOUTS) {
      dashboardDraw(canvas, c.data, layout.id);
      canvas.save(c.suffix.empty() ? out + "/" + layout.id + ".ppm" : out + "/cases/" + layout.id + "-" + c.suffix + ".ppm");
    }
  }
}
````

- [ ] **Step 2: Confirm the pictures did not change**

Run: `tools/preview.sh && git diff --stat firmware/layout_previews.h`
Expected: the pictures are listed and `git diff` prints nothing.

- [ ] **Step 3: Write the failing check**

Create `tests/check_preview_image.cpp`:

````cpp
// The settings page's preview must show exactly what the layouts draw. Run with tests/check_layouts.sh.
#include <cstdio>
#include <vector>

#include "canvas.h"
#include "layout_logic.h"
#include "preview_image.h"
#include "samples.h"

static uint32_t read32(const std::vector<uint8_t> &image, size_t at) {
  return image[at] | image[at + 1] << 8 | image[at + 2] << 16 | (uint32_t)image[at + 3] << 24;
}

static bool fail(const char *what) {
  std::printf("preview image: %s\n", what);
  return false;
}

static bool check() {
  static Canvas expected;
  for (const LayoutInfo &layout : LAYOUTS) {
    std::vector<uint8_t> image(PreviewImage::SIZE + 1, 0xAB);
    PreviewImage preview(image.data());
    // Off the screen: must not touch the memory around the picture.
    preview.drawPixel(-1, 0, GxEPD_RED);
    preview.drawPixel(800, 479, GxEPD_RED);
    preview.drawPixel(0, 480, GxEPD_RED);
    const DashboardData data = cases()[1].data;  // goal passed: uses the most colours
    dashboardDraw(preview, data, layout.id);
    dashboardDraw(expected, data, layout.id);

    if (image.back() != 0xAB) return fail("wrote past the end");
    if (image[0] != 'B' || image[1] != 'M' || read32(image, 2) != 192118 || read32(image, 10) != 118 ||
        read32(image, 18) != 800 || (int32_t)read32(image, 22) != -480 || image[28] != 4) {
      return fail("wrong header");
    }
    for (int y = 0; y < 480; y++) {
      for (int x = 0; x < 800; x++) {
        const uint8_t pair = image[118 + y * 400 + x / 2];
        const int index = x % 2 ? pair & 15 : pair >> 4;
        if (read32(image, 54 + 4 * index) != expected.rgb(x, y)) return fail("a pixel differs from the screen");
      }
    }
  }
  return true;
}

int main() {
  if (!check()) return 1;
  std::puts("preview image check passed");
}
````

Create `tests/check_layouts.sh`:

````bash
#!/usr/bin/env bash
# Draws the layouts on this computer and checks them. Needs tools/setup.sh once.
set -euo pipefail
source "$(dirname "$0")/../tools/env.sh"

GFX="$TOOLS/user/libraries/Adafruit_GFX_Library"
mkdir -p "$ROOT/build"
for check in check_preview_image; do
  c++ -std=c++17 -O1 -w -DARDUINO=100 -I"$ROOT/tools/preview/stub" -I"$ROOT/tools/preview" -I"$GFX" -I"$ROOT/firmware" \
    "$ROOT/tests/$check.cpp" "$ROOT"/firmware/{dashboard,dashboard_fonts,draw_helpers}.cpp "$ROOT"/firmware/layout_*.cpp \
    "$GFX/Adafruit_GFX.cpp" -o "$ROOT/build/$check"
  "$ROOT/build/$check"
done
````

Run: `chmod +x tests/check_layouts.sh && tests/check_layouts.sh`
Expected: FAIL with `'preview_image.h' file not found`

- [ ] **Step 4: Write the preview image**

Create `firmware/preview_image.h`:

````cpp
#pragma once
#include <Adafruit_GFX.h>
#include <GxEPD2.h>

#include <cstring>

// Draws the screen as a 16-colour BMP in memory the caller provides.
class PreviewImage : public Adafruit_GFX {
 public:
  static const int WIDTH_PX = 800;
  static const int HEIGHT_PX = 480;
  static const size_t HEADER_SIZE = 118;
  static const size_t SIZE = HEADER_SIZE + WIDTH_PX / 2 * HEIGHT_PX;

  // buffer holds SIZE bytes.
  explicit PreviewImage(uint8_t *buffer) : Adafruit_GFX(WIDTH_PX, HEIGHT_PX), image(buffer) {
    memset(image, 0, HEADER_SIZE);
    image[0] = 'B';
    image[1] = 'M';
    put32(2, SIZE);
    put32(10, HEADER_SIZE);
    put32(14, 40);
    put32(18, WIDTH_PX);
    put32(22, -HEIGHT_PX);  // negative: the top row comes first
    image[26] = 1;          // planes
    image[28] = 4;          // bits per pixel
    for (int i = 0; i < COLORS; i++) put32(54 + 4 * i, palette()[i].rgb);
    fillScreen(GxEPD_WHITE);
  }

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x < 0 || y < 0 || x >= WIDTH_PX || y >= HEIGHT_PX) return;
    uint8_t &pair = image[HEADER_SIZE + y * (WIDTH_PX / 2) + x / 2];
    pair = x % 2 ? (pair & 0xF0) | index(color) : (pair & 0x0F) | index(color) << 4;
  }

  void fillScreen(uint16_t color) override {
    memset(image + HEADER_SIZE, index(color) * 0x11, SIZE - HEADER_SIZE);
  }

 private:
  struct Ink {
    uint16_t color;
    uint32_t rgb;
  };
  static const int COLORS = 6;

  uint8_t *image;

  // The colours of the pictures made by tools/preview.sh.
  static const Ink *palette() {
    static const Ink INKS[COLORS] = {
        {GxEPD_BLACK, 0x000000}, {GxEPD_WHITE, 0xFFFFFF}, {GxEPD_RED, 0xFF0000},
        {GxEPD_GREEN, 0x00FF00}, {GxEPD_BLUE, 0x0000FF},  {GxEPD_YELLOW, 0xFFFF00},
    };
    return INKS;
  }

  static uint8_t index(uint16_t color) {
    for (int i = 0; i < COLORS; i++) {
      if (palette()[i].color == color) return i;
    }
    return 0;
  }

  void put32(size_t at, uint32_t value) {
    for (int i = 0; i < 4; i++) image[at + i] = value >> (8 * i);
  }
};
````

- [ ] **Step 5: Run the check**

Run: `tests/check_layouts.sh`
Expected: `preview image check passed`

- [ ] **Step 6: Serve it**

> **Note:** The preview route in the repository supersedes the one listed here, because reviews strengthened it.

````diff
diff --git a/firmware/web_server.cpp b/firmware/web_server.cpp
index 43a3987..e0f80bb 100644
--- a/firmware/web_server.cpp
+++ b/firmware/web_server.cpp
@@ -10,10 +10,12 @@
 #include <esp_task_wdt.h>
 
 #include "USBCDC.h"
+#include "dashboard.h"
 #include "firmware_version.h"
 #include "ota_update.h"
 #include "layout_logic.h"
 #include "layout_previews.h"
+#include "preview_image.h"
 #include "settings_logic.h"
 #include "settings_store.h"
 #include "web_auth.h"
@@ -293,6 +295,24 @@ static void getPreview() {
   }
 }
 
+// The screen as it would be drawn now, optionally with another layout.
+static void getPreviewImage() {
+  const String layout = server.hasArg("layout") ? server.arg("layout") : settingsLoad().layout;
+  if (!validLayout(layout.c_str())) return fail(400, "Unknown layout");
+  uint8_t *buffer = static_cast<uint8_t *>(ps_malloc(PreviewImage::SIZE));
+  if (!buffer) return fail(503, "Not enough memory for the preview");
+
+  const unsigned long started = millis();
+  PreviewImage image(buffer);
+  dashboardDraw(image, dashboardData(), layout.c_str());
+  const unsigned long drawn = millis();
+  server.sendHeader("Cache-Control", "no-store");
+  server.send_P(200, "image/bmp", reinterpret_cast<PGM_P>(buffer), PreviewImage::SIZE);
+  free(buffer);
+  USBSerial.printf("[web] preview %s: drawn in %lu ms, sent in %lu ms\n", layout.c_str(), drawn - started,
+                   millis() - drawn);
+}
+
 static void getState() {
   JsonDocument doc;
   doc["mode"] = !authHasPassword() ? "setup" : loggedIn() ? "ready" : "login";
@@ -521,6 +541,7 @@ static void addRoutes() {
   route("/api/setup", HTTP_POST, postSetup, false);
   route("/api/login", HTTP_POST, postLogin, false);
   route("/api/logout", HTTP_POST, postLogout, true);
+  route("/api/preview.bmp", HTTP_GET, getPreviewImage, true);
   route("/api/settings", HTTP_GET, getSettings, true);
   route("/api/settings", HTTP_POST, postSettings, true);
   route("/api/wifi", HTTP_POST, postWifi, true);
diff --git a/firmware/web_server.h b/firmware/web_server.h
index 67d4870..d5a6ba6 100644
--- a/firmware/web_server.h
+++ b/firmware/web_server.h
@@ -11,7 +11,10 @@ bool webTakeRefreshRequest();
 bool webTakeWifiRequest(String &ssid, String &password);
 void webSetWifiResult(bool ok);
 
+struct DashboardData;
+
 // Provided by the sketch.
+DashboardData dashboardData();  // what the screen would show now
 void applySavedSettings(bool credentialsChanged);
 bool updatePowerOk();  // on USB power, or the battery is full enough to install firmware
 String latestActivityName();  // as the header would show it, or ""
````

- [ ] **Step 7: Build and run all tests**

Run: `tests/run.sh && tools/build.sh`
Expected: tests pass, `Sketch uses` about 1,545,000 bytes, and `build/stravaframe.bin` is listed.

- [ ] **Step 8: Review the change**

Run: `git status --short && git diff`
Expected: only the files of this task.

---

### Task 2: Speed test on the real frame

**Files:**
- Modify: `docs/superpowers/specs/2026-12-27-customizable-frame-design.md` (Live preview)

**Interfaces:**
- Consumes: `GET /api/preview.bmp?layout=<id>` and its log line `[web] preview <id>: drawn in <n> ms, sent in <n> ms`
- Produces: the decision that the settings page plan needs: live preview, or ready-made pictures

- [ ] **Step 1: Ask the owner for permission to flash the connected frame.** Stop here until they agree. Tasks 3 and 4 do not depend on this task and can be done meanwhile.

- [ ] **Step 2: Flash**

Run: `tools/build.sh && tools/flash.sh`
Expected: esptool ends with `Hash of data verified.` for both images. Settings are kept.

- [ ] **Step 3: Measure**

Ask the owner to log in at `http://stravaframe.local`. Start the log, which sends an unknown command and then listens for two minutes:

Run: `python3 tools/serial_cmd.py PING 120`

While it runs, the owner opens each of these three times:
`http://stravaframe.local/api/preview.bmp?layout=classic`, `?layout=editorial`, `?layout=filled`.

Expected: nine `[web] preview` lines, and each picture shows the frame's own data with correct colours.

- [ ] **Step 4: Record the result**

In the spec, under "Live preview", add the slowest "drawn" and "sent" time of each layout. If every sum is at most 2,000 ms, the page uses the live preview. If not, it uses the fallback the spec describes, and `firmware/preview_image.h`, its route and its check are removed. Tell the owner which it is.

---

### Task 3: Approved pictures of today's screens

This comes before any layout is touched, so the pictures show today's screens.

**Files:**
- Create: `tests/check_screens.py`, `tests/screens/` (24 generated pictures, about 200 KB)
- Modify: `tests/test_layouts.py`

**Interfaces:**
- Consumes: `build/preview/**/*.png` from `tools/preview.sh`
- Produces: `compare(rendered: Path, approved: Path) -> list[str]`, `APPROVED: Path`, and `tests/check_screens.py [--approve]`

- [ ] **Step 1: Write the failing test**

````diff
diff --git a/tests/test_layouts.py b/tests/test_layouts.py
index 24cdf6a..0ef9da2 100644
--- a/tests/test_layouts.py
+++ b/tests/test_layouts.py
@@ -1,15 +1,30 @@
 import re
 import shutil
+import struct
 import sys
 import tempfile
 import unittest
+import zlib
 from pathlib import Path
 
 ROOT = Path(__file__).resolve().parent.parent
-sys.path.insert(0, str(ROOT / "tools"))
+sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tests")]
+import check_screens  # noqa: E402
 import new_layout  # noqa: E402
 
 
+def rewrite(path, level, first_pixel=0):
+    """Recompresses a picture, optionally giving its first pixel another palette colour."""
+    data = path.read_bytes()
+    start = data.index(b"IDAT")
+    end = start + 4 + struct.unpack(">I", data[start - 4:start])[0]
+    rows = bytearray(zlib.decompress(data[start + 4:end]))
+    rows[1] = first_pixel
+    body = b"IDAT" + zlib.compress(bytes(rows), level)
+    path.write_bytes(data[:start - 4] + struct.pack(">I", len(body) - 4) + body
+                     + struct.pack(">I", zlib.crc32(body)) + data[end + 4:])
+
+
 class LayoutsTest(unittest.TestCase):
     def test_every_layout_has_a_thumbnail(self):
         logic = (ROOT / "firmware/layout_logic.h").read_text()
@@ -17,6 +32,44 @@ class LayoutsTest(unittest.TestCase):
         for ident in re.findall(r'^\s+X\("([^"]+)",', logic, re.M):
             self.assertIn(f'"/preview/{ident}.png"', previews, "run tools/preview.sh")
 
+    def test_changed_missing_and_new_pictures_are_noticed(self):
+        with tempfile.TemporaryDirectory() as tmp:
+            rendered = Path(tmp)
+            self.assertEqual(check_screens.compare(rendered, check_screens.APPROVED), ["no pictures, run tools/preview.sh"])
+            shutil.copytree(check_screens.APPROVED, rendered, dirs_exist_ok=True)
+            self.assertEqual(check_screens.compare(rendered, check_screens.APPROVED), [])
+
+            shutil.copy(rendered / "filled.png", rendered / "classic.png")
+            (rendered / "editorial.png").rename(rendered / "bento.png")
+            problems = check_screens.compare(rendered, check_screens.APPROVED)
+            self.assertEqual([problem.split(":")[0] for problem in problems], ["bento.png", "editorial.png", "classic.png"])
+
+    def test_only_changed_pixels_count(self):
+        with tempfile.TemporaryDirectory() as tmp:
+            rendered = Path(tmp) / "rendered"
+            shutil.copytree(check_screens.APPROVED, rendered)
+            picture = rendered / "classic.png"
+            rewrite(picture, level=1)
+            self.assertNotEqual(picture.read_bytes(), (check_screens.APPROVED / "classic.png").read_bytes())
+            self.assertEqual(check_screens.compare(rendered, check_screens.APPROVED), [])
+
+            rewrite(picture, level=9, first_pixel=1)
+            self.assertEqual(check_screens.compare(rendered, check_screens.APPROVED), ["classic.png: 1 pixel changed"])
+
+            data = bytearray(picture.read_bytes())
+            data[23] -= 1  # one row less
+            picture.write_bytes(data)
+            self.assertEqual(check_screens.compare(rendered, check_screens.APPROVED), ["classic.png: size changed"])
+
+    def test_approving_nothing_keeps_the_approved_pictures(self):
+        with tempfile.TemporaryDirectory() as tmp:
+            rendered, approved = Path(tmp) / "rendered", Path(tmp) / "approved"
+            rendered.mkdir()
+            shutil.copytree(check_screens.APPROVED, approved)
+            with self.assertRaisesRegex(SystemExit, "^no pictures, run tools/preview.sh$"):
+                check_screens.approve(rendered, approved)
+            self.assertEqual(check_screens.compare(approved, check_screens.APPROVED), [])
+
     def test_new_layout_adds_a_file_and_one_line(self):
         with tempfile.TemporaryDirectory() as tmp:
             firmware = Path(tmp) / "firmware"
````

Run: `python3 -m unittest discover -s tests -p 'test_*.py'`
Expected: FAIL with `No module named 'check_screens'`

- [ ] **Step 2: Write the comparison**

Create `tests/check_screens.py`:

````python
#!/usr/bin/env python3
"""Compares the pictures of tools/preview.sh with the approved ones in tests/screens/.

tests/check_screens.py            fails when any pixel changed
tests/check_screens.py --approve  makes the current pictures the approved ones
"""
import shutil
import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RENDERED = ROOT / "build/preview"
APPROVED = ROOT / "tests/screens"


def pixels(path):
    """The size and the colour of every pixel of a PNG written by tools/preview/encode.py."""
    data, chunks, at = path.read_bytes(), {}, 8
    while at < len(data):
        size, = struct.unpack(">I", data[at:at + 4])
        chunks[data[at + 4:at + 8]] = data[at + 8:at + 8 + size]
        at += size + 12
    width, height = struct.unpack(">II", chunks[b"IHDR"][:8])
    palette = [chunks[b"PLTE"][i:i + 3] for i in range(0, len(chunks[b"PLTE"]), 3)]
    rows = zlib.decompress(chunks[b"IDAT"])
    return (width, height), [palette[i] for y in range(height) for i in rows[y * (width + 1) + 1:(y + 1) * (width + 1)]]


def difference(first, second):
    """What changed between two pictures, or None. The same pixels can be compressed differently."""
    if first.read_bytes() == second.read_bytes():
        return None
    (size, a), (other_size, b) = pixels(first), pixels(second)
    if size != other_size:
        return "size changed"
    count = sum(x != y for x, y in zip(a, b))
    return f"{count} pixel{'s' if count > 1 else ''} changed" if count else None


def pictures(folder):
    return {str(path.relative_to(folder)): path for path in folder.rglob("*.png")}


def compare(rendered, approved):
    new, old = pictures(rendered), pictures(approved)
    if not new:
        return ["no pictures, run tools/preview.sh"]
    problems = [f"{name}: not approved yet" for name in sorted(new.keys() - old.keys())]
    problems += [f"{name}: no longer drawn" for name in sorted(old.keys() - new.keys())]
    for name in sorted(new.keys() & old.keys()):
        change = difference(new[name], old[name])
        if change:
            problems.append(f"{name}: {change}")
    return problems


def approve(rendered, approved):
    new = pictures(rendered)
    if not new:
        sys.exit("no pictures, run tools/preview.sh")
    shutil.rmtree(approved, ignore_errors=True)
    for name, path in new.items():
        (approved / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(path, approved / name)


if __name__ == "__main__":
    if sys.argv[1:] == ["--approve"]:
        approve(RENDERED, APPROVED)
        sys.exit()
    found = compare(RENDERED, APPROVED)
    if found:
        sys.exit("\n".join(found) + "\nLook at build/preview/. If the change is intended, run tests/check_screens.py --approve")
    print("screens match the approved pictures")
````

- [ ] **Step 3: Approve today's screens and run the tests**

Run: `git status --short firmware/layout_*.cpp` and expect no output: the layouts are still untouched.

Run: `chmod +x tests/check_screens.py && tools/preview.sh && tests/check_screens.py --approve && tests/check_screens.py && tests/run.sh`
Expected: `screens match the approved pictures`, then all tests pass.

- [ ] **Step 4: Prove it notices a small move**

In `firmware/layout_editorial.cpp` change `LEFT - 4, 252 - shift` to `LEFT - 9, 252 - shift`.
Run: `tools/preview.sh && tests/check_screens.py`
Expected: FAIL, naming the eight Editorial pictures.
Undo the change, run the same again and expect `screens match the approved pictures`. `git diff firmware` shows nothing from this task.

---

### Task 4: Parts and the overlap check

> **Note:** The code in the repository supersedes the listings in this task, because reviews strengthened it.

**Files:**
- Create: `tests/check_layouts.cpp`
- Modify: `tests/check_layouts.sh`, `firmware/draw_helpers.h`, `firmware/dashboard.h`, `firmware/dashboard.cpp`, `firmware/layouts.h`, `firmware/layout_classic.cpp`, `firmware/layout_editorial.cpp`, `firmware/layout_filled.cpp`, `tools/new_layout.py`, `CONTRIBUTING.md`, `.github/workflows/checks.yml`

**Interfaces:**
- Consumes: `Canvas`, `Case`, `typical()`, `cases()` (Task 1); `tests/check_screens.py` (Task 3)
- Produces: `struct Part {const char *name; int x, y, width, height;}`; `class Parts` with `virtual void begin(const Part &)` and `virtual void end()`; `dashboardDraw(gfx, data, layout, Parts &)`; layout functions `void draw(Adafruit_GFX &, const DashboardData &, Parts &)`. Part names: `title`, `total`, `progress`, `period1`, `period2`, `heading`, `date`, `route`, `latest1`, `latest2`, `latest3`, `status`. The settings page uses these names for its clickable spots.

- [ ] **Step 1: Write the failing check**

Create `tests/check_layouts.cpp`:

````cpp
// Draws every layout with difficult data and fails when parts overlap, anything is drawn outside its
// part or the screen, or a font lacks a character. Run with tests/check_layouts.sh.
#include <cstring>
#include <set>

#include "canvas.h"
#include "dashboard_fonts.h"
#include "layout_logic.h"
#include "samples.h"

static const int GAP = 8;  // least space between parts side by side

class CheckCanvas : public Canvas, public Parts {
 public:
  std::set<std::string> problems;

  void start() {
    parts.clear();
    inPart = false;
  }

  void begin(const Part &part) override {
    if (part.x < 0 || part.y < 0 || part.width <= 0 || part.height <= 0 || part.x + part.width > 800 ||
        part.y + part.height > 480) {
      problems.insert(std::string(part.name) + " leaves the screen");
    }
    for (const Part &other : parts) {
      if (!strcmp(other.name, part.name)) problems.insert(std::string(part.name) + " is drawn twice");
      if (part.x < other.x + other.width + GAP && other.x < part.x + part.width + GAP &&
          part.y < other.y + other.height && other.y < part.y + part.height) {
        problems.insert(std::string(other.name) + " and " + part.name + " overlap or are too close");
      }
    }
    parts.push_back(part);
    inPart = true;
  }

  void end() override { inPart = false; }

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x < 0 || y < 0 || x >= 800 || y >= 480) problems.insert(where() + " draws off the screen");
    if (inPart) {
      const Part &part = parts.back();
      if (x < part.x || y < part.y || x >= part.x + part.width || y >= part.y + part.height) {
        problems.insert(where() + " draws outside its part");
      }
    }
    Canvas::drawPixel(x, y, color);
  }

  size_t write(uint8_t c) override {
    if (!inPart) problems.insert("text is drawn outside any part");
    if (!gfxFont || c < gfxFont->first || c > gfxFont->last) {
      problems.insert(where() + " uses a font without '" + std::string(1, (char)c) + "'");
    }
    return Adafruit_GFX::write(c);
  }

 private:
  std::vector<Part> parts;
  bool inPart = false;

  std::string where() const { return inPart ? parts.back().name : "the background"; }
};

static std::vector<Case> hardCases() {
  std::vector<Case> all = cases();
  auto add = [&](const std::string &name, const DashboardData &data) { all.push_back({name, data}); };

  for (const char *sport : {"Run", "Ride", "Swim", "Hike", "Walk"}) {
    for (bool miles : {false, true}) {
      for (bool route : {true, false}) {
        DashboardData data = typical();
        data.sport = sport;
        data.title = "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW";
        data.distance = 88888;
        data.goal = 100000;
        data.hours = 8784;
        data.count = 9999;
        data.date = "2026-05-27";  // WED 27 MAY, the widest
        data.lastDistance = 999.9f;
        data.lastSeconds = 99 * 3600 + 59 * 60 + 59;
        data.lastSpeed = 99.9f;
        if (!route) data.route.clear();
        if (miles) data.useMiles();
        add(std::string("longest ") + sport + (miles ? " mi" : " km") + (route ? " route" : " no route"), data);
      }
    }
  }
  for (float share : {0.0f, 0.001f, 0.5f, 0.9999f, 1.0f, 1.001f, 5.0f, 40.0f}) {
    for (float target : {-1.0f, 0.003f, 1.0f}) {
      DashboardData data = typical();
      data.distance = data.goal * share;
      data.target = target;
      add("share " + std::to_string(share) + " target " + std::to_string(target), data);
    }
  }
  for (const char *status : {"", "Updated: Never", "Battery: 100%", "Charging: 100%", "Charged: 100%"}) {
    DashboardData data = typical();
    data.status = status;
    data.lowBattery = data.statusColor = strstr(status, "Charged") ? GxEPD_GREEN : GxEPD_BLACK;
    add(std::string("status ") + status, data);
  }
  DashboardData noDistance = typical();
  noDistance.lastDistance = 0;
  add("no distance", noDistance);
  DashboardData noGoal = typical();
  noGoal.goal = 0;
  add("no goal", noGoal);
  // Routes much wider or taller than their place.
  for (bool wide : {true, false}) {
    DashboardData data = typical();
    data.route = {{52, 4}, {wide ? 52.0f : 53.0f, wide ? 5.0f : 4.0f}};
    add(wide ? "wide route" : "tall route", data);
  }
  return all;
}

// The check has to notice mistakes, so it is given some.
static bool noticesMistakes() {
  static CheckCanvas canvas;
  auto found = [&](const char *text) {
    bool any = false;
    for (const std::string &problem : canvas.problems) any = any || problem.find(text) != std::string::npos;
    canvas.problems.clear();
    canvas.start();
    return any;
  };
  canvas.setTextWrap(false);
  canvas.begin({"a", 10, 10, 100, 40});
  canvas.begin({"b", 100, 40, 100, 40});
  if (!found("overlap")) return false;
  canvas.begin({"a", 10, 10, 100, 40});
  canvas.begin({"b", 113, 10, 100, 40});
  if (!found("too close")) return false;
  canvas.begin({"a", 760, 10, 100, 40});
  if (!found("leaves the screen")) return false;
  canvas.begin({"a", 10, 10, 20, 40});
  drawText(canvas, fontText, 10, 40, "too long", GxEPD_BLACK);
  if (!found("outside its part")) return false;
  canvas.fillRect(790, 0, 20, 5, GxEPD_BLACK);
  if (!found("off the screen")) return false;
  canvas.begin({"a", 0, 0, 800, 480});
  drawText(canvas, fontHuge, 10, 200, "5:13 km", GxEPD_BLACK);
  if (!found("without 'k'")) return false;
  canvas.begin({"a", 0, 0, 800, 480});
  drawText(canvas, fontText, 10, 200, "5:13", GxEPD_BLACK);
  return canvas.problems.empty();
}

int main() {
  if (!noticesMistakes()) {
    std::puts("the layout check does not notice mistakes");
    return 1;
  }
  static CheckCanvas canvas;
  int screens = 0, failed = 0;
  for (const Case &c : hardCases()) {
    for (const LayoutInfo &layout : LAYOUTS) {
      canvas.start();
      canvas.problems.clear();
      dashboardDraw(canvas, c.data, layout.id, canvas);
      screens++;
      for (const std::string &problem : canvas.problems) {
        std::printf("%s, %s: %s\n", layout.id, c.suffix.empty() ? "typical" : c.suffix.c_str(), problem.c_str());
        failed++;
      }
    }
  }
  if (failed) return 1;
  std::printf("layout check passed: %d screens\n", screens);
}
````

In `tests/check_layouts.sh` change `for check in check_preview_image; do` to:

```bash
for check in check_preview_image check_layouts; do
```

Run: `tests/check_layouts.sh`
Expected: FAIL to compile, because `Parts` does not exist

- [ ] **Step 2: Add the parts interface**

````diff
diff --git a/firmware/dashboard.cpp b/firmware/dashboard.cpp
index 8d569c3..5c97237 100644
--- a/firmware/dashboard.cpp
+++ b/firmware/dashboard.cpp
@@ -3,9 +3,14 @@
 #include "layouts.h"
 
 #define LAYOUT_DRAW(id, name, draw) draw,
-static void (*const DRAW[])(Adafruit_GFX &, const DashboardData &) = {LAYOUT_LIST(LAYOUT_DRAW)};
+static void (*const DRAW[])(Adafruit_GFX &, const DashboardData &, Parts &) = {LAYOUT_LIST(LAYOUT_DRAW)};
 #undef LAYOUT_DRAW
 
+void dashboardDraw(Adafruit_GFX &gfx, const DashboardData &data, const std::string &layout, Parts &parts) {
+  DRAW[layoutIndex(layout)](gfx, data, parts);
+}
+
 void dashboardDraw(Adafruit_GFX &gfx, const DashboardData &data, const std::string &layout) {
-  DRAW[layoutIndex(layout)](gfx, data);
+  Parts ignored;
+  dashboardDraw(gfx, data, layout, ignored);
 }
diff --git a/firmware/dashboard.h b/firmware/dashboard.h
index 15a12b4..e44679f 100644
--- a/firmware/dashboard.h
+++ b/firmware/dashboard.h
@@ -5,6 +5,7 @@
 #include <vector>
 
 #include "dashboard_logic.h"
+#include "draw_helpers.h"
 
 // Everything a layout can show. Distances come with their unit, see Distances.
 struct DashboardData : Distances {
@@ -25,4 +26,5 @@ struct DashboardData : Distances {
 };
 
 // Draws with the layout of that id. Only draws, so it can run once per page of the display buffer.
+void dashboardDraw(Adafruit_GFX &gfx, const DashboardData &data, const std::string &layout, Parts &parts);
 void dashboardDraw(Adafruit_GFX &gfx, const DashboardData &data, const std::string &layout);
diff --git a/firmware/draw_helpers.h b/firmware/draw_helpers.h
index 2165318..60763cb 100644
--- a/firmware/draw_helpers.h
+++ b/firmware/draw_helpers.h
@@ -3,6 +3,24 @@
 
 #include <string>
 
+// A named rectangle of the screen. Everything a layout draws for it stays inside, and no two parts
+// of a screen may overlap. tests/check_layouts.sh checks both.
+struct Part {
+  const char *name;
+  int x;
+  int y;
+  int width;
+  int height;
+};
+
+// Told about each part just before it is drawn. The default ignores them.
+class Parts {
+ public:
+  virtual ~Parts() {}
+  virtual void begin(const Part &) {}
+  virtual void end() {}  // back to backgrounds and dividers
+};
+
 // Drawing shared by the layouts. spacing is extra pixels between letters.
 
 // Width of the text as drawText() draws it.
diff --git a/firmware/layouts.h b/firmware/layouts.h
index 8bea764..11a70c8 100644
--- a/firmware/layouts.h
+++ b/firmware/layouts.h
@@ -3,6 +3,6 @@
 #include "layout_logic.h"
 
 // Each layout only draws, so it can run once per page of the display buffer.
-#define LAYOUT_DECLARE(id, name, draw) void draw(Adafruit_GFX &gfx, const DashboardData &data);
+#define LAYOUT_DECLARE(id, name, draw) void draw(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts);
 LAYOUT_LIST(LAYOUT_DECLARE)
 #undef LAYOUT_DECLARE
````

- [ ] **Step 3: Report the parts in Classic**

The latest columns are drawn one at a time now, so each is one part. Wrapping is off, and the white rectangle behind the route is gone because the screen is already white.

````diff
diff --git a/firmware/layout_classic.cpp b/firmware/layout_classic.cpp
index 25b24df..968accf 100644
--- a/firmware/layout_classic.cpp
+++ b/firmware/layout_classic.cpp
@@ -75,7 +75,7 @@ static int textWidth(Adafruit_GFX &gfx, const GFXfont &font, const char *text) {
   return w;
 }
 
-void drawClassic(Adafruit_GFX &gfx, const DashboardData &data) {
+void drawClassic(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
   const int W = gfx.width();
   const int H = gfx.height();
   const uint16_t accent = data.lowBattery ? GxEPD_BLUE : GxEPD_RED;
@@ -89,6 +89,7 @@ void drawClassic(Adafruit_GFX &gfx, const DashboardData &data) {
   bool goalExceeded = overGoal(data.distance, data.goal);
   float displayPct = progressDone(data.distance, data.goal);
 
+  gfx.setTextWrap(false);
   gfx.fillScreen(GxEPD_WHITE);
 
   const int margin = 20;
@@ -108,10 +109,12 @@ void drawClassic(Adafruit_GFX &gfx, const DashboardData &data) {
   const std::string fitted = fittedText(FreeSansBold24pt7b, data.title, W - 2 * margin);
   const char *header = fitted.c_str();
   int headerWidth = textWidth(gfx, FreeSansBold24pt7b, header);
+  parts.begin({"title", margin - 4, 8, W - 2 * margin + 8, 54});
   print(gfx, FreeSansBold24pt7b, GxEPD_WHITE, (W - headerWidth) / 2, 48, header);
 
   // ===== DISTANCE SECTION =====
   int distLabelY = topAnchor;
+  parts.begin({"total", margin + innerPad, distLabelY - 30, W - 2 * (margin + innerPad), 74});
   print(gfx, heading, accent, margin + innerPad, distLabelY, "DISTANCE");
 
   int distValueY = distLabelY + labelToValue;
@@ -123,6 +126,7 @@ void drawClassic(Adafruit_GFX &gfx, const DashboardData &data) {
   int barY = distValueY + barGapAbove;
   int barW = (W - 2 * margin) - 2 * innerPad;
 
+  parts.begin({"progress", barX, barY - 6, barW, barH + 34});
   gfx.drawRect(barX, barY, barW, barH, GxEPD_BLACK);
   gfx.drawRect(barX + 1, barY + 1, barW - 2, barH - 2, GxEPD_BLACK);
 
@@ -162,10 +166,12 @@ void drawClassic(Adafruit_GFX &gfx, const DashboardData &data) {
   int x3 = margin + 2 * (colW + colGap);
 
   std::string activities = activitiesLabel(data.sport);
+  parts.begin({"period1", x1 + innerPad, runsLabelY - 30, colW - innerPad, 74});
   print(gfx, heading, accent, x1 + innerPad, runsLabelY, activities.c_str());
   print(gfx, value, GxEPD_BLACK, x1 + innerPad, runsValueY, std::to_string(data.count).c_str());
 
   int timeLabelWidth = textWidth(gfx, heading, "TIME");
+  parts.begin({"period2", x2, runsLabelY - 30, colW, 74});
   print(gfx, heading, accent, x2 + (colW - timeLabelWidth) / 2, runsLabelY, "TIME");
 
   int hours = (int)data.hours;
@@ -176,7 +182,7 @@ void drawClassic(Adafruit_GFX &gfx, const DashboardData &data) {
 
   int routeTopY = runsLabelY - 32;
   int routeH = H - routeTopY - 30;
-  gfx.fillRect(x3, routeTopY, colW, routeH, GxEPD_WHITE);
+  parts.begin({"route", x3 + 2, routeTopY, colW - 2, routeH});
   print(gfx, heading, accent, x3 + innerPad, runsLabelY, "LAST ROUTE");
   const int titleAreaHeight = 45;
   drawRoute(gfx, data.route, x3, routeTopY + titleAreaHeight, colW, routeH - titleAreaHeight);
@@ -186,10 +192,12 @@ void drawClassic(Adafruit_GFX &gfx, const DashboardData &data) {
   int latestW = colW * 2 + colGap;
 
   std::string latest = "LATEST " + (knownSport(data.sport) ? upperCase(data.sport) : data.sport);
+  parts.begin({"heading", margin + innerPad, latestLabelY - 30, latestW - innerPad, 40});
   print(gfx, heading, accent, margin + innerPad, latestLabelY, latest.c_str());
 
   int dateNameY = latestLabelY + labelToValue;
   const std::string &date = data.date.empty() ? data.note : data.date;
+  parts.begin({"date", margin + innerPad, dateNameY - 22, latestW - innerPad, 30});
   print(gfx, value, GxEPD_BLACK, margin + innerPad, dateNameY, date.c_str());
 
   int colHeaderY = dateNameY + headerGapSmall;
@@ -198,23 +206,21 @@ void drawClassic(Adafruit_GFX &gfx, const DashboardData &data) {
   int col3X = margin + innerPad + 2 * (latestW - 2 * innerPad) / 3;
 
   const bool ride = data.sport == "Ride";
-  print(gfx, small, GxEPD_BLACK, col1X, colHeaderY, "Distance");
-  print(gfx, small, GxEPD_BLACK, col2X, colHeaderY, ride ? "Avg Speed" : "Pace");
-  print(gfx, small, GxEPD_BLACK, col3X, colHeaderY, "Time");
-
-  int valY = colHeaderY + headerGapSmall;
+  std::string latestDistance = "--", latestSpeed = "--", latestTime = "--";
   if (data.lastDistance > 0) {
     snprintf(text, sizeof(text), "%.2f %s", data.lastDistance, data.unit());
-    print(gfx, value, GxEPD_BLACK, col1X, valY, text);
+    latestDistance = text;
 
-    snprintf(text, sizeof(text), "--");
     if (ride) {
-      if (data.lastSpeed > 0.1f) snprintf(text, sizeof(text), "%.1f %s", data.lastSpeed, data.speedUnit());
+      if (data.lastSpeed > 0.1f) {
+        snprintf(text, sizeof(text), "%.1f %s", data.lastSpeed, data.speedUnit());
+        latestSpeed = text;
+      }
     } else if (data.lastDistance > 0.01) {
       int pace = (int)(data.lastSeconds / data.lastDistance);
       snprintf(text, sizeof(text), "%d:%02d /%s", pace / 60, pace % 60, data.unit());
+      latestSpeed = text;
     }
-    print(gfx, value, GxEPD_BLACK, col2X, valY, text);
 
     int totalMin = data.lastSeconds / 60;
     if (totalMin >= 60) {
@@ -222,17 +228,27 @@ void drawClassic(Adafruit_GFX &gfx, const DashboardData &data) {
     } else {
       snprintf(text, sizeof(text), "%dm %02ds", totalMin, data.lastSeconds % 60);
     }
-    print(gfx, value, GxEPD_BLACK, col3X, valY, text);
-  } else {
-    print(gfx, value, GxEPD_BLACK, col1X, valY, "--");
-    print(gfx, value, GxEPD_BLACK, col2X, valY, "--");
-    print(gfx, value, GxEPD_BLACK, col3X, valY, "--");
+    latestTime = text;
   }
 
+  const int valY = colHeaderY + headerGapSmall;
+  const int colWidth = col2X - col1X - 8;
+  auto column = [&](const char *name, int x, const char *label, const std::string &columnValue) {
+    parts.begin({name, x, colHeaderY - 16, colWidth, headerGapSmall + 24});
+    print(gfx, small, GxEPD_BLACK, x, colHeaderY, label);
+    print(gfx, value, GxEPD_BLACK, x, valY, columnValue.c_str());
+  };
+  column("latest1", col1X, "Distance", latestDistance);
+  column("latest2", col2X, ride ? "Avg Speed" : "Pace", latestSpeed);
+  column("latest3", col3X, "Time", latestTime);
+
   // ===== STATUS INDICATOR =====
   // Low battery and fully charged are coloured and bold.
   const GFXfont &statusFont = data.statusColor == GxEPD_BLACK ? FreeSans9pt7b : small;
   const char *status = data.status.c_str();
   int statusWidth = textWidth(gfx, statusFont, status);
+  parts.begin({"status", W - statusWidth - margin, H - 28, statusWidth + 4, 24});
   print(gfx, statusFont, data.statusColor, W - statusWidth - margin, H - 12, status);
+  parts.end();
+  gfx.setTextWrap(true);
 }
````

- [ ] **Step 4: Report the parts in Editorial**

The time takes the next smaller font when it would come within 8 px of the speed.

````diff
diff --git a/firmware/layout_editorial.cpp b/firmware/layout_editorial.cpp
index b8e2bb5..3e5a0ce 100644
--- a/firmware/layout_editorial.cpp
+++ b/firmware/layout_editorial.cpp
@@ -15,7 +15,8 @@ static const int PANEL = 548;
 static const int PANEL_LEFT = 576;
 static const int PANEL_RIGHT = 776;
 
-static void drawTotal(Adafruit_GFX &gfx, const DashboardData &data) {
+static void drawTotal(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
+  parts.begin({"total", 24, 80, 504, 240});
   std::string total = formatTotal(data.distance);
   bool fits = textWidth(fontHuge, total, -2) <= LEFT_WIDTH;
   const GFXfont &font = fits ? fontHuge : fontLarge;
@@ -24,7 +25,8 @@ static void drawTotal(Adafruit_GFX &gfx, const DashboardData &data) {
   drawText(gfx, fontUnit, LEFT, 312, data.unitWord(), GxEPD_BLACK, 10);
 }
 
-static void drawProgress(Adafruit_GFX &gfx, const DashboardData &data) {
+static void drawProgress(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
+  parts.begin({"progress", LEFT, 344, LEFT_WIDTH, 52});
   float done = progressDone(data.distance, data.goal);
   gfx.fillRect(LEFT, 356, LEFT_WIDTH, 2, GxEPD_BLACK);
   gfx.fillRect(LEFT, 353, (int)(LEFT_WIDTH * done), 8, GxEPD_RED);
@@ -55,11 +57,14 @@ static void drawProgress(Adafruit_GFX &gfx, const DashboardData &data) {
   drawText(gfx, fontText, x + 18, 385, goal.rest, GxEPD_BLACK);
 }
 
-static void drawCounts(Adafruit_GFX &gfx, const DashboardData &data) {
+static void drawCounts(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
   std::string label = activitiesLabel(data.sport);
+  parts.end();
   gfx.fillRect(LEFT, 402, LEFT_WIDTH, 1, GxEPD_BLACK);
+  parts.begin({"period1", LEFT, 410, 150, 62});
   drawText(gfx, fontLabel, LEFT, 427, label, GxEPD_BLACK, 3);
   drawText(gfx, fontValue, LEFT, 467, std::to_string(data.count), GxEPD_BLACK);
+  parts.begin({"period2", LEFT + 158, 410, LEFT_WIDTH - 158, 62});
   drawText(gfx, fontLabel, LEFT + 158, 427, data.sport == "Swim" ? "HOURS IN THE WATER" : "HOURS ON THE ROAD",
            GxEPD_BLACK, 3);
   drawText(gfx, fontValue, LEFT + 158, 467, formatHours(data.hours), GxEPD_BLACK);
@@ -74,8 +79,10 @@ static void drawRoute(Adafruit_GFX &gfx, const std::vector<Point> &route) {
   gfx.fillCircle(pixels[0].x, pixels[0].y, 10, GxEPD_BLACK);
 }
 
-static void drawLatest(Adafruit_GFX &gfx, const DashboardData &data) {
+static void drawLatest(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
+  parts.end();
   gfx.fillRect(PANEL, 0, gfx.width() - PANEL, gfx.height(), GxEPD_RED);
+  parts.begin({"heading", PANEL_LEFT, 22, 218, 24});
   drawText(gfx, fontLabel, PANEL_LEFT, 40, "LATEST " + upperCase(data.sport), GxEPD_WHITE, 3);
   std::string date = data.date.empty() ? upperCase(data.note) : formatActivityDate(data.date);
   if (date.empty()) date = "--";
@@ -83,14 +90,18 @@ static void drawLatest(Adafruit_GFX &gfx, const DashboardData &data) {
   const GFXfont &dateFont = textWidth(fontValue, date) <= dateWidth  ? fontValue
                             : textWidth(fontUnit, date) <= dateWidth ? fontUnit
                                                                      : fontLabel;
+  parts.begin({"date", PANEL_LEFT, 46, 218, 46});
   drawText(gfx, dateFont, PANEL_LEFT, 82, fittedText(dateFont, date, dateWidth), GxEPD_WHITE);
+  parts.begin({"route", PANEL_LEFT - 5, 97, 210, 184});
   drawRoute(gfx, data.route);
 
   bool latest = data.lastDistance > 0;
   char distance[16] = "--";
   if (latest) snprintf(distance, sizeof(distance), "%.*f", data.lastDistance < 100 ? 2 : 1, data.lastDistance);
+  parts.begin({"latest1", PANEL_LEFT - 2, 284, 226, 106});
   drawText(gfx, fontDistance, PANEL_LEFT - 2, 358, distance, GxEPD_WHITE);
   drawText(gfx, fontLabel, PANEL_LEFT, 383, data.unitWord(), GxEPD_WHITE, 3);
+  parts.end();
   gfx.fillRect(PANEL_LEFT, 394, PANEL_RIGHT - PANEL_LEFT, 2, GxEPD_WHITE);
   if (!latest) return;
 
@@ -103,30 +114,41 @@ static void drawLatest(Adafruit_GFX &gfx, const DashboardData &data) {
     snprintf(text, sizeof(text), "%.1f", data.lastSpeed);
     speed = text;
   }
+  const std::string speedUnit = ride ? std::string(data.speedUnit()) : std::string("/") + data.unit();
+  const int speedWidth = textWidth(fontUnit, speed) + 4 + textWidth(fontLabel, speedUnit);
+  parts.begin({"latest2", PANEL_LEFT, 400, speedWidth, 44});
   int x = drawText(gfx, fontUnit, PANEL_LEFT, 434, speed, GxEPD_WHITE);
-  drawText(gfx, fontLabel, x + 4, 434, ride ? std::string(data.speedUnit()) : std::string("/") + data.unit(),
-           GxEPD_WHITE);
+  drawText(gfx, fontLabel, x + 4, 434, speedUnit, GxEPD_WHITE);
   std::string duration = formatDuration(data.lastSeconds);
-  drawText(gfx, fontUnit, PANEL_RIGHT + 4 - textWidth(fontUnit, duration), 434, duration, GxEPD_WHITE);
+  const int durationRight = PANEL_RIGHT + 4;
+  const bool fits = PANEL_LEFT + speedWidth + 8 + textWidth(fontUnit, duration) <= durationRight;
+  const GFXfont &durationFont = fits ? fontUnit : fontText;
+  const int durationWidth = textWidth(durationFont, duration);
+  parts.begin({"latest3", durationRight - durationWidth, 400, durationWidth, 44});
+  drawText(gfx, durationFont, durationRight - durationWidth, 434, duration, GxEPD_WHITE);
 }
 
-static void drawStatus(Adafruit_GFX &gfx, const DashboardData &data) {
+static void drawStatus(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
   if (data.status.empty()) return;
   int width = textWidth(fontLabel, data.status) + 14;
   int left = gfx.width() - 10 - width;
+  parts.begin({"status", left, 449, width, 23});
   gfx.fillRect(left, 449, width, 23, GxEPD_WHITE);
   drawText(gfx, fontLabel, left + 7, 467, data.status, data.statusColor);
 }
 
-void drawEditorial(Adafruit_GFX &gfx, const DashboardData &data) {
+void drawEditorial(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
   gfx.setTextWrap(false);
   gfx.fillScreen(GxEPD_WHITE);
+  parts.begin({"title", LEFT, 22, LEFT_WIDTH, 26});
   drawText(gfx, fontLabel, LEFT, 40, fittedText(fontLabel, upperCase(data.title), LEFT_WIDTH, 3), GxEPD_BLACK, 3);
+  parts.end();
   gfx.fillRect(LEFT, 54, LEFT_WIDTH, 2, GxEPD_BLACK);
-  drawTotal(gfx, data);
-  drawProgress(gfx, data);
-  drawCounts(gfx, data);
-  drawLatest(gfx, data);
-  drawStatus(gfx, data);
+  drawTotal(gfx, data, parts);
+  drawProgress(gfx, data, parts);
+  drawCounts(gfx, data, parts);
+  drawLatest(gfx, data, parts);
+  drawStatus(gfx, data, parts);
+  parts.end();
   gfx.setTextWrap(true);
 }
````

- [ ] **Step 5: Report the parts in Filled number**

````diff
diff --git a/firmware/layout_filled.cpp b/firmware/layout_filled.cpp
index a520818..832d956 100644
--- a/firmware/layout_filled.cpp
+++ b/firmware/layout_filled.cpp
@@ -62,7 +62,8 @@ static void eachTextPixel(const GFXfont &font, int x, int y, const std::string &
   }
 }
 
-static void drawTotal(Adafruit_GFX &gfx, const DashboardData &data) {
+static void drawTotal(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
+  parts.begin({"total", 12, 54, 776, 308});
   const std::string total = formatTotal(data.distance);
   const TotalFont *choice = TOTAL_FONTS;
   while (choice != std::end(TOTAL_FONTS) - 1 && textWidth(*choice->font, total) > RIGHT - LEFT) choice++;
@@ -95,37 +96,47 @@ static void drawTotal(Adafruit_GFX &gfx, const DashboardData &data) {
 }
 
 // "first  •  second"; the fonts have no bullet.
-static void drawPair(Adafruit_GFX &gfx, int x, int y, const std::string &first, const std::string &second) {
+static void drawPair(Adafruit_GFX &gfx, Parts &parts, const char *firstName, const char *secondName, int x, int y,
+                     const std::string &first, const std::string &second) {
+  parts.begin({firstName, x, y - 20, textWidth(fontText, first), 26});
   x = drawText(gfx, fontText, x, y, first, GxEPD_BLACK);
+  parts.end();
   gfx.fillCircle(x + 11, y - 7, 2, GxEPD_BLACK);
+  parts.begin({secondName, x + 22, y - 20, textWidth(fontText, second), 26});
   drawText(gfx, fontText, x + 22, y, second, GxEPD_BLACK);
 }
 
-static void drawSeason(Adafruit_GFX &gfx, const DashboardData &data) {
+static void drawSeason(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
+  parts.begin({"progress", LEFT, 370, 336, 70});
   const GoalText goal = goalText(data.distance, data.goal, data.unit());
   drawText(gfx, fontUnit, LEFT, 402, goal.done.empty() ? std::string(data.unitWord()) : goal.done, GxEPD_BLACK);
   drawText(gfx, fontText, LEFT, 432, goal.rest, GxEPD_RED);
   std::string counts = activitiesLabel(data.sport);
   for (char &c : counts) c += 'a' - 'A';
-  drawPair(gfx, LEFT, 461, std::to_string(data.count) + " " + counts, formatHours(data.hours) + " hours");
+  drawPair(gfx, parts, "period1", "period2", LEFT, 461, std::to_string(data.count) + " " + counts,
+           formatHours(data.hours) + " hours");
 }
 
-static void drawLatest(Adafruit_GFX &gfx, const DashboardData &data) {
+static void drawLatest(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
+  parts.end();
   gfx.fillRect(372, 374, 3, 88, GxEPD_BLACK);
   if (data.lastDistance <= 0) {
     std::string note = upperCase(data.date.empty() ? data.note : "No distance yet");
     if (note.empty()) note = "--";
+    parts.begin({"heading", LATEST_LEFT, 406, RIGHT - LATEST_LEFT, 24});
     drawText(gfx, fontLabel, LATEST_LEFT, 424, fittedText(fontLabel, note, RIGHT - LATEST_LEFT, 2), GxEPD_RED, 2);
     return;
   }
 
   const std::vector<Pixel> route = fitRoute(data.route, ROUTE_LEFT, 376, 120, 80);
-  const int right = route.empty() ? RIGHT : ROUTE_LEFT - 12;
+  const int right = route.empty() ? RIGHT : ROUTE_LEFT - 17;
   const std::string title = "LATEST " + upperCase(data.sport) + "  " + formatActivityDate(data.date);
+  parts.begin({"heading", LATEST_LEFT, 372, right - LATEST_LEFT, 24});
   drawText(gfx, fontLabel, LATEST_LEFT, 390, fittedText(fontLabel, title, right - LATEST_LEFT, 1), GxEPD_RED, 1);
 
   char text[16];
   snprintf(text, sizeof(text), "%.*f", data.lastDistance < 100 ? 2 : 1, data.lastDistance);
+  parts.begin({"latest1", LATEST_LEFT, 397, right - LATEST_LEFT, 43});
   const int x = drawText(gfx, fontValue, LATEST_LEFT, 433, text, GxEPD_BLACK);
   drawText(gfx, fontText, x + 6, 433, data.unit(), GxEPD_BLACK);
 
@@ -134,24 +145,30 @@ static void drawLatest(Adafruit_GFX &gfx, const DashboardData &data) {
     snprintf(text, sizeof(text), "%.1f", data.lastSpeed);
     speed = std::string(data.lastSpeed > 0.1f ? text : "--") + " " + data.speedUnit();
   }
-  drawPair(gfx, LATEST_LEFT, 461, speed, formatDuration(data.lastSeconds));
+  drawPair(gfx, parts, "latest2", "latest3", LATEST_LEFT, 461, speed, formatDuration(data.lastSeconds));
 
   if (route.empty()) return;
+  parts.begin({"route", ROUTE_LEFT - 9, 366, 139, 100});
   for (size_t i = 1; i < route.size(); i++) {
     drawThickLine(gfx, route[i - 1].x, route[i - 1].y, route[i].x, route[i].y, GxEPD_BLUE);
   }
   gfx.fillCircle(route[0].x, route[0].y, 9, GxEPD_RED);
 }
 
-void drawFilled(Adafruit_GFX &gfx, const DashboardData &data) {
+void drawFilled(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
   gfx.setTextWrap(false);
   gfx.fillScreen(GxEPD_WHITE);
   const int statusLeft = RIGHT - textWidth(fontLabel, data.status);
-  drawText(gfx, fontLabel, LEFT, 40, fittedText(fontLabel, upperCase(data.title), std::min(statusLeft - 24 - LEFT, 540), 2),
-           GxEPD_BLACK, 2);
-  drawText(gfx, fontLabel, statusLeft, 40, data.status, data.statusColor);
-  drawTotal(gfx, data);
-  drawSeason(gfx, data);
-  drawLatest(gfx, data);
+  const int titleWidth = std::min(statusLeft - 24 - LEFT, 540);
+  parts.begin({"title", LEFT, 22, titleWidth, 26});
+  drawText(gfx, fontLabel, LEFT, 40, fittedText(fontLabel, upperCase(data.title), titleWidth, 2), GxEPD_BLACK, 2);
+  if (!data.status.empty()) {
+    parts.begin({"status", statusLeft, 22, RIGHT - statusLeft, 26});
+    drawText(gfx, fontLabel, statusLeft, 40, data.status, data.statusColor);
+  }
+  drawTotal(gfx, data, parts);
+  drawSeason(gfx, data, parts);
+  drawLatest(gfx, data, parts);
+  parts.end();
   gfx.setTextWrap(true);
 }
````

- [ ] **Step 6: Run both checks**

Run: `tests/check_layouts.sh && tools/preview.sh && tests/check_screens.py`
Expected: `preview image check passed`, `layout check passed: 237 screens` and `screens match the approved pictures`.

If a picture changed, fix the layout. Do not approve new pictures in this plan.

- [ ] **Step 7: Make new layouts start with parts**

````diff
diff --git a/tools/new_layout.py b/tools/new_layout.py
index 25eafad..dd4fd19 100755
--- a/tools/new_layout.py
+++ b/tools/new_layout.py
@@ -13,14 +13,21 @@ TEMPLATE = """\
 #include "layouts.h"
 
 // The screen is 800x480. DashboardData in dashboard.h lists everything you can show.
-void {draw}(Adafruit_GFX &gfx, const DashboardData &data) {{
+// Everything is drawn inside a part {{name, x, y, width, height}}. Parts never overlap, and those
+// side by side are at least 8 pixels apart. tests/check_layouts.sh checks it.
+void {draw}(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {{
   gfx.setTextWrap(false);
   gfx.fillScreen(GxEPD_WHITE);
+  parts.begin({{"title", 32, 22, 736, 26}});
   drawText(gfx, fontLabel, 32, 40, fittedText(fontLabel, upperCase(data.title), 736, 3), GxEPD_BLACK, 3);
+  parts.begin({{"total", 24, 80, 752, 250}});
   drawText(gfx, fontHuge, 28, 260 - FONT_HUGE_SHIFT, formatTotal(data.distance), GxEPD_BLACK);
   drawText(gfx, fontUnit, 32, 320, data.unitWord(), GxEPD_BLACK, 10);
+  parts.begin({{"progress", 32, 356, 736, 34}});
   drawText(gfx, fontText, 32, 380, goalText(data.distance, data.goal, data.unit()).done, GxEPD_BLACK);
+  parts.begin({{"status", 32, 442, 736, 26}});
   drawText(gfx, fontLabel, 32, 460, data.status, data.statusColor);
+  parts.end();
   gfx.setTextWrap(true);
 }}
 """
@@ -55,4 +62,4 @@ if __name__ == "__main__":
         add(Path(__file__).resolve().parent.parent, sys.argv[1], sys.argv[2])
     except ValueError as error:
         sys.exit(str(error))
-    print(f"Created firmware/layout_{sys.argv[1]}.cpp. Edit it, then run tools/preview.sh")
+    print(f"Created firmware/layout_{sys.argv[1]}.cpp. Edit it, then run tools/preview.sh and tests/check_layouts.sh")
````

Run: `python3 tools/new_layout.py bento "Bento" && tests/check_layouts.sh`
Expected: `layout check passed: 316 screens`

Remove the trial layout: delete `firmware/layout_bento.cpp`, and in `firmware/layout_logic.h` delete the `X("bento", ...)` line and the ` \` that was added to the line before it. `git diff firmware/layout_logic.h` must print nothing.

- [ ] **Step 8: Run the checks on pull requests and describe them**

````diff
diff --git a/.github/workflows/checks.yml b/.github/workflows/checks.yml
index 552b431..c147361 100644
--- a/.github/workflows/checks.yml
+++ b/.github/workflows/checks.yml
@@ -19,9 +19,11 @@ jobs:
       - run: pip install pyserial==3.5   # needed by the core's esptool.py
       - run: tests/run.sh
       - run: tools/setup.sh
+      - run: tests/check_layouts.sh
       - run: tools/preview.sh
       - uses: actions/upload-artifact@v4
         with:
           name: layout-previews
           path: build/preview
+      - run: tests/check_screens.py
       - run: tools/build.sh
diff --git a/CONTRIBUTING.md b/CONTRIBUTING.md
index 89f240f..dcac10a 100644
--- a/CONTRIBUTING.md
+++ b/CONTRIBUTING.md
@@ -9,16 +9,18 @@ You need Apple Silicon macOS or x86-64 Linux.
     tools/new_layout.py bento "Bento"   # id and the name shown in settings
     # edit firmware/layout_bento.cpp
     tools/preview.sh                    # build/preview/ and build/preview/cases/
+    tests/check_layouts.sh              # nothing overlaps or is cut off
+    tests/check_screens.py --approve    # saves your pictures in tests/screens/
     tests/run.sh
 
 Open a pull request with the new file, the changed `layout_logic.h` and
-`layout_previews.h`, and a picture from `build/preview/`. If `layout_previews.h`
+`layout_previews.h`, the new pictures in `tests/screens/`, and a picture from `build/preview/`. If `layout_previews.h`
 conflicts, run `tools/preview.sh` again instead of merging it by hand.
 
 ### What you get
 
 - `DashboardData` in `firmware/dashboard.h`: everything that can be shown.
-- `firmware/draw_helpers.h`: text, shortening with "..." and thick lines.
+- `firmware/draw_helpers.h`: parts, text, shortening with "..." and thick lines.
 - `firmware/dashboard_logic.h`: number and date formats, the progress bar share and
   target line, and `fitRoute()` to place a route in a box.
 - `firmware/dashboard_fonts.h`: Barlow Condensed. `fontGiant`, `fontJumbo`, `fontHuge`
@@ -28,10 +30,14 @@ conflicts, run `tools/preview.sh` again instead of merging it by hand.
 
 - Only draw. The function runs once for each part of the screen, so no network,
   storage or changing state.
+- Call `parts.begin()` before drawing each title, number, bar or route, and stay inside
+  its rectangle. Parts never overlap, and those side by side are at least 8 pixels apart.
+  Call `parts.end()` before drawing backgrounds and dividers.
 - Six colours: black, white, red, yellow, blue and green (`GxEPD_*`). No greys or smooth
   edges; avoid one-pixel details.
 - Check every picture in `build/preview/cases/`: goal passed, no activities, long text
   and low battery.
 - Show `data.status` in `data.statusColor`; it warns about a low battery.
 - Reuse the fonts above. A new font takes flash space and can only be generated on macOS.
-- Don't change the other layouts' screens in the same pull request.
+- Don't change the other layouts' screens in the same pull request. `git status` must show
+  no changed pictures in `tests/screens/`, only new ones.
````

- [ ] **Step 9: Final verification**

Run: `tests/run.sh && tests/check_layouts.sh && tools/preview.sh && tests/check_screens.py && tools/build.sh`
Expected: everything passes, and `git diff --stat firmware/layout_previews.h` prints nothing.

Run: `git status --short && git diff`
Expected: only files named in this plan. Show the owner the three pictures in `build/preview/`.

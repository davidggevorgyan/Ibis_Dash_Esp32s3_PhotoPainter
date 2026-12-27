// Aurora ridge: the goal is a summit, and the trail up to it is lit as far as you have come.
// Follows design/mockups/unique/2-aurora.html.
#include <GxEPD2.h>

#include <algorithm>
#include <cmath>

#include "dashboard_fonts.h"
#include "draw_helpers.h"
#include "layouts.h"

static const int TRAIL_LEFT = 30;
static const int SUMMIT_X = 740;

static int ridgeAt(int x) {
  return (int)lroundf(340 - 148 * powf((float)x / SUMMIT_X, 1.5f) - 13 * sinf(x / 47.0f) - 5 * sinf(x / 19.0f) +
                      std::max(0, x - SUMMIT_X) * 1.1f);
}

static int farRidgeAt(int x) { return (int)lroundf(292 - 34 * sinf(x / 92.0f + 1) - 14 * sinf(x / 37.0f)); }

// Blue, then red, then yellow towards the horizon.
static uint16_t skyInk(int x, int y) {
  const float position = (y + x * 0.06f) / 372;
  if (position < 0.68f) return dithered((position - 0.42f) / 0.26f, x, y) ? GxEPD_RED : GxEPD_BLUE;
  return dithered((position - 0.68f) / 0.27f, x, y) ? GxEPD_YELLOW : GxEPD_RED;
}

static void drawScene(Adafruit_GFX &gfx, const GoalView &goal) {
  // Without a goal there is no progress to show, so the trail is walked to the top.
  const float done = goal.done.empty() ? 1 : goal.share;
  const int reachedX = TRAIL_LEFT + (int)((SUMMIT_X - TRAIL_LEFT) * done);

  for (int x = 0; x < 800; x++) {
    const int ridge = ridgeAt(x), far = std::min(farRidgeAt(x), ridge);
    for (int y = 0; y < far; y++) gfx.drawPixel(x, y, skyInk(x, y));
    for (int y = far; y < ridge; y++) {
      gfx.drawPixel(x, y, dithered((y - 240) / 110.0f, x, y) ? GxEPD_BLUE : GxEPD_RED);
    }
  }
  gfx.fillCircle(690, 96, 32, GxEPD_YELLOW);  // scenery: high enough to stay clear of the flag
  for (int x = 0; x < 800; x++) {
    const int ridge = ridgeAt(x);
    gfx.drawFastVLine(x, ridge, 480 - ridge, GxEPD_BLACK);
  }

  for (int x = TRAIL_LEFT; x <= reachedX && done > 0; x++) gfx.fillCircle(x, ridgeAt(x), 4, GxEPD_YELLOW);
  for (int x = reachedX + 12; x <= SUMMIT_X; x += 13) gfx.fillCircle(x, ridgeAt(x), 2, GxEPD_WHITE);
  // You are here.
  if (done > 0 && !goal.over && !goal.done.empty()) {
    gfx.fillCircle(reachedX, ridgeAt(reachedX), 14, GxEPD_BLACK);
    gfx.fillCircle(reachedX, ridgeAt(reachedX), 10, GxEPD_WHITE);
  }

  // Where the trail should be lit to today, or the goal once it is passed.
  if (goal.tick < 0) return;
  const int x = TRAIL_LEFT + (int)((SUMMIT_X - TRAIL_LEFT) * goal.tick);
  const int y = ridgeAt(x);
  gfx.fillRect(x - 2, y - 58, 5, 58, GxEPD_WHITE);
  gfx.fillTriangle(x, y - 58, x - 30, y - 46, x, y - 34, GxEPD_WHITE);
}

static void drawTotal(Adafruit_GFX &gfx, const GoalView &goal, Parts &parts) {
  parts.begin({"total", 20, 58, 600, 166});
  const int unitWidth = 14 + textWidth(fontValue, goal.unit);
  const bool large = textWidth(fontLarge, goal.total) + unitWidth <= 580;
  const GFXfont &font = large ? fontLarge : fontDistance;
  const int x = drawText(gfx, font, 28, 196 - (large ? FONT_LARGE_SHIFT : FONT_DISTANCE_SHIFT), goal.total,
                         GxEPD_WHITE);
  drawText(gfx, fontValue, x + 14, 196, goal.unit, GxEPD_WHITE);
}

static void drawPeriod(Adafruit_GFX &gfx, const DashboardData &data, const GoalView &goal, Parts &parts) {
  if (!goal.done.empty()) {
    parts.begin({"progress", 32, 348, 288, 72});
    const GFXfont &done = fittingFont({&fontUnit, &fontText, &fontLabel}, goal.done, 288);
    drawText(gfx, done, 32, 378, goal.done, GxEPD_WHITE);
    const GFXfont &rest = fittingFont({&fontUnit, &fontText, &fontLabel}, goal.rest, 288);
    drawText(gfx, rest, 32, 408, goal.rest, GxEPD_YELLOW);
  }
  drawStatRow(gfx, parts, {32, 420, 288, 52, 438, 466, GxEPD_WHITE},
              {{&fontText, &fontLabel, 4}, {&fontLabel, &fontLabel, 3}}, fontLabel, {"period1", "period2"},
              shownPeriodStats(data));
}

// One of the two small numbers at the right edge.
static void drawSide(Adafruit_GFX &gfx, Parts &parts, const char *name, int top, const Stat &stat) {
  parts.begin({name, 652, top, 120, 48});
  drawText(gfx, fontLabel, 652, top + 18, fittedText(fontLabel, stat.label, 120), GxEPD_YELLOW);
  drawValue(gfx, {{&fontText, &fontLabel, 4}, {&fontLabel, &fontLabel, 3}}, 652, top + 43, 120, stat.value, stat.unit,
            GxEPD_WHITE);
}

static void drawLatest(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  const std::vector<Pixel> route = fitRoute(data.route, 348, 368, 108, 88);
  if (!route.empty()) {
    parts.begin({"route", 330, 352, 144, 120});
    for (size_t i = 1; i < route.size(); i++) {
      drawThickLine(gfx, route[i - 1].x, route[i - 1].y, route[i].x, route[i].y, GxEPD_YELLOW);
    }
    gfx.fillCircle(route[0].x, route[0].y, 9, GxEPD_WHITE);
  }

  parts.begin({"heading", 484, 344, 288, 24});
  const std::string heading =
      "LATEST " + upperCase(data.sport) + "  " + upperCase(data.date.empty() ? data.note : data.date);
  drawText(gfx, fontLabel, 484, 362, fittedText(fontLabel, heading, 288, 1), GxEPD_YELLOW, 1);

  const std::vector<Stat> stats = shownLatestStats(data);
  parts.begin({"latest1", 484, 372, 160, 100});
  drawText(gfx, fontLabel, 484, 390, stats[0].label, GxEPD_YELLOW);
  // Large dashes look like two white blocks.
  if (stats[0].value == "--") {
    drawText(gfx, fontUnit, 484, 430, stats[0].value, GxEPD_WHITE);
  } else {
    drawValue(gfx, {{&fontMedium, &fontUnit, 6}, {&fontValue, &fontText, 5}, {&fontUnit, &fontLabel, 4}}, 484, 459,
              160, stats[0].value, stats[0].unit, GxEPD_WHITE);
  }
  drawSide(gfx, parts, "latest2", 372, stats[1]);
  drawSide(gfx, parts, "latest3", 424, stats[2]);
}

void drawAurora(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  gfx.setTextWrap(false);
  const GoalView goal = goalView(data);
  drawScene(gfx, goal);

  const int statusLeft = 768 - textWidth(fontLabel, data.status);
  const int titleWidth = std::min(statusLeft - 32 - 32, 480);
  parts.begin({"title", 32, 26, titleWidth, 26});
  drawText(gfx, fontLabel, 32, 46, fittedText(fontLabel, upperCase(data.title), titleWidth, 2), GxEPD_WHITE, 2);
  if (!data.status.empty()) {
    parts.begin({"status", statusLeft - 8, 24, 768 - statusLeft + 16, 30});
    // A warning needs a light background to stay red.
    if (data.statusColor == GxEPD_RED) {
      gfx.fillRect(statusLeft - 8, 27, 768 - statusLeft + 16, 24, GxEPD_WHITE);
    }
    const uint16_t color = data.statusColor == GxEPD_BLACK ? GxEPD_WHITE : data.statusColor;
    drawText(gfx, fontLabel, statusLeft, 46, data.status, color);
  }
  drawTotal(gfx, goal, parts);
  drawPeriod(gfx, data, goal, parts);
  drawLatest(gfx, data, parts);
  parts.end();
  gfx.setTextWrap(true);
}

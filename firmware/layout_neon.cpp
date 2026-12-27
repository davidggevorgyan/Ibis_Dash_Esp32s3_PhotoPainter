// Neon track: the goal is one lap of a running track that lights up as you near it.
// Follows design/mockups/unique/1-neon.html.
#include <GxEPD2.h>

#include <algorithm>
#include <cmath>

#include "dashboard_fonts.h"
#include "draw_helpers.h"
#include "layouts.h"

// The track is two straights and two half circles around the middle of the screen.
static const int X0 = 238;
static const int X1 = 562;
static const int CY = 240;
static const int RADIUS = 208;
static const int HALF_BAND = 22;  // three lanes on each side of RADIUS
static const float STRAIGHT = X1 - X0;
static const float ARC = 3.14159265f * RADIUS;
static const float LAP = 2 * (STRAIGHT + ARC);

// Share of a lap from the top centre, clockwise.
static float lapAt(int x, int y) {
  float s;
  if (x > X1) {
    s = STRAIGHT / 2 + (atan2f(y - CY, x - X1) + 1.5707963f) * RADIUS;
  } else if (x < X0) {
    s = 1.5f * STRAIGHT + ARC + (atan2f(CY - y, X0 - x) + 1.5707963f) * RADIUS;
  } else if (y > CY) {
    s = STRAIGHT / 2 + ARC + (X1 - x);
  } else {
    s = x - 400;
  }
  return fmodf(s + LAP, LAP) / LAP;
}

// The point at that share of a lap, r away from the middle line of the track.
static Pixel lapPoint(float share, float r) {
  float s = fmodf(share, 1.0f) * LAP, x, y;
  if (s < STRAIGHT / 2) return {(int)lroundf(400 + s), (int)lroundf(CY - r)};
  s -= STRAIGHT / 2;
  if (s < ARC) {
    x = X1 + r * sinf(s / RADIUS);
    y = CY - r * cosf(s / RADIUS);
  } else if ((s -= ARC) < STRAIGHT) {
    x = X1 - s;
    y = CY + r;
  } else if ((s -= STRAIGHT) < ARC) {
    x = X0 - r * sinf(s / RADIUS);
    y = CY + r * cosf(s / RADIUS);
  } else {
    x = X0 + s - ARC;
    y = CY - r;
  }
  return {(int)lroundf(x), (int)lroundf(y)};
}

// Yellow to red to blue along the lit part.
static uint16_t heatInk(float position, int x, int y) {
  if (position < 0.45f) return dithered(position / 0.45f, x, y) ? GxEPD_RED : GxEPD_YELLOW;
  return dithered((position - 0.62f) / 0.38f, x, y) ? GxEPD_BLUE : GxEPD_RED;
}

static void drawTrack(Adafruit_GFX &gfx, const GoalView &goal) {
  gfx.fillScreen(GxEPD_BLACK);
  // Without a goal there is no progress to show, so the whole lap is lit.
  const float done = goal.done.empty() ? 1 : goal.share;
  const float inner = RADIUS - HALF_BAND, outer = RADIUS + HALF_BAND;
  for (int y = 0; y < 480; y++) {
    for (int x = 0; x < 800; x++) {
      const float dx = x - std::min(std::max(x, X0), X1), dy = y - CY;
      const float squared = dx * dx + dy * dy;
      if (squared < inner * inner || squared > outer * outer) continue;
      if (fmodf(sqrtf(squared) - inner, 15.4f) >= 12) continue;  // the gap between lanes
      const float lap = lapAt(x, y);
      if (done > 0 && lap <= done) {
        gfx.drawPixel(x, y, heatInk(lap / std::max(done, 0.01f), x, y));
      } else if (dithered(0.3f, x, y)) {
        gfx.drawPixel(x, y, GxEPD_BLUE);
      }
    }
  }
  // Where the lap should reach today, or the goal once it is passed.
  if (goal.tick >= 0) {
    const Pixel from = lapPoint(goal.tick, RADIUS - 30), to = lapPoint(goal.tick, RADIUS + 28);
    drawThickLine(gfx, from.x, from.y, to.x, to.y, GxEPD_WHITE);
  }
  if (done > 0 && !goal.over && !goal.done.empty()) {
    const Pixel head = lapPoint(done, RADIUS);
    gfx.fillCircle(head.x, head.y, 19, GxEPD_BLACK);
    gfx.fillCircle(head.x, head.y, 14, GxEPD_WHITE);
  }
}

static void centred(Adafruit_GFX &gfx, const GFXfont &font, int y, const std::string &text, uint16_t color,
                    int spacing = 0) {
  drawText(gfx, font, 400 - textWidth(font, text, spacing) / 2, y, text, color, spacing);
}

static void drawTotal(Adafruit_GFX &gfx, const DashboardData &data, const GoalView &goal, Parts &parts) {
  const std::vector<Pixel> route = fitRoute(data.route, 514, 140, 156, 108);
  const int left = 110, right = route.empty() ? 690 : 492;
  parts.begin({"total", left, 122, right - left, 156});
  const int unitWidth = 12 + textWidth(fontUnit, goal.unit);
  const bool large = textWidth(fontLarge, goal.total) + unitWidth <= right - left;
  const GFXfont &font = large ? fontLarge : fontDistance;
  const int width = textWidth(font, goal.total);
  const int x = left + (right - left - width - unitWidth) / 2;
  drawText(gfx, font, x, 250 - (large ? FONT_LARGE_SHIFT : FONT_DISTANCE_SHIFT), goal.total, GxEPD_WHITE);
  drawText(gfx, fontUnit, x + width + 12, 250, goal.unit, GxEPD_WHITE);

  if (route.empty()) return;
  parts.begin({"route", 500, 126, 184, 136});
  for (size_t i = 1; i < route.size(); i++) {
    drawThickLine(gfx, route[i - 1].x, route[i - 1].y, route[i].x, route[i].y, GxEPD_YELLOW);
  }
  gfx.fillCircle(route[0].x, route[0].y, 10, GxEPD_WHITE);
}

void drawNeon(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  gfx.setTextWrap(false);
  const GoalView goal = goalView(data);
  drawTrack(gfx, goal);

  if (!data.status.empty()) {
    parts.begin({"status", 196, 60, 408, 26});
    const int x = 400 - textWidth(fontLabel, data.status) / 2;
    // A warning needs a light background to stay red.
    if (data.statusColor == GxEPD_RED) {
      gfx.fillRect(x - 8, 62, textWidth(fontLabel, data.status) + 16, 22, GxEPD_WHITE);
    }
    const uint16_t color = data.statusColor == GxEPD_BLACK ? GxEPD_WHITE : data.statusColor;
    drawText(gfx, fontLabel, x, 79, data.status, color);
  }
  parts.begin({"title", 160, 92, 480, 26});
  centred(gfx, fontLabel, 111, fittedText(fontLabel, upperCase(data.title), 480, 2), GxEPD_YELLOW, 2);

  drawTotal(gfx, data, goal, parts);

  if (!goal.done.empty()) {
    parts.begin({"progress", 140, 282, 520, 28});
    const std::string line = goal.done + "   " + goal.rest;
    const GFXfont &font = fittingFont({&fontText, &fontLabel}, line, 520);
    const int x = drawText(gfx, font, 400 - textWidth(font, line) / 2, 303, goal.done, GxEPD_WHITE);
    drawText(gfx, font, x + textWidth(font, "   "), 303, goal.rest, GxEPD_YELLOW);
  }

  parts.end();
  gfx.fillRect(344, 322, 3, 72, GxEPD_WHITE);
  parts.begin({"heading", 354, 314, 306, 24});
  const std::string heading =
      "LATEST " + upperCase(data.sport) + "  " + upperCase(data.date.empty() ? data.note : data.date);
  drawText(gfx, fontLabel, 354, 332, fittedText(fontLabel, heading, 306, 1), GxEPD_YELLOW, 1);

  const std::initializer_list<ValueFonts> fonts = {
      {&fontUnit, &fontLabel, 4}, {&fontText, &fontLabel, 4}, {&fontLabel, &fontLabel, 3}};
  drawStatRow(gfx, parts, {140, 342, 196, 58, 358, 392, GxEPD_WHITE}, fonts, fontLabel, {"period1", "period2"},
              shownPeriodStats(data));
  drawStatRow(gfx, parts, {354, 342, 306, 58, 358, 392, GxEPD_WHITE}, fonts, fontLabel,
              {"latest1", "latest2", "latest3"}, shownLatestStats(data));
  parts.end();
  gfx.setTextWrap(true);
}

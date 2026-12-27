// Filled number: the total is its own progress bar, filled from left to right.
// Follows design/mockups/unique/5-big-number.html.
#include <GxEPD2.h>

#include <algorithm>

#include "dashboard_fonts.h"
#include "draw_helpers.h"
#include "layouts.h"

static const int LEFT = 28;
static const int RIGHT = 772;
static const int BASELINE = 320;
static const int LATEST_LEFT = 394;
static const int ROUTE_LEFT = 676;
static const int UNIT_GAP = 16;

struct TotalFont {
  const GFXfont *font;
  int shift;
  int size;
};
static const TotalFont TOTAL_FONTS[] = {
    {&fontGiant, FONT_GIANT_SHIFT, 338},
    {&fontJumbo, FONT_JUMBO_SHIFT, 296},
    {&fontHuge, FONT_HUGE_SHIFT, 216},
    {&fontLarge, FONT_LARGE_SHIFT, 160},
};

// Blue to red to yellow. In between, two inks are mixed in an even dot pattern (8x8 Bayer).
static uint16_t gradientInk(float position, int x, int y) {
  static const uint8_t BAYER[8][8] = {
      {0, 32, 8, 40, 2, 34, 10, 42},  {48, 16, 56, 24, 50, 18, 58, 26}, {12, 44, 4, 36, 14, 46, 6, 38},
      {60, 28, 52, 20, 62, 30, 54, 22}, {3, 35, 11, 43, 1, 33, 9, 41},  {51, 19, 59, 27, 49, 17, 57, 25},
      {15, 47, 7, 39, 13, 45, 5, 37}, {63, 31, 55, 23, 61, 29, 53, 21},
  };
  const float threshold = (BAYER[y & 7][x & 7] + 0.5f) / 64;
  if (position < 0.55f) return position / 0.55f > threshold ? GxEPD_RED : GxEPD_BLUE;
  return (position - 0.75f) / 0.25f > threshold ? GxEPD_YELLOW : GxEPD_RED;
}

static bool glyphBit(const GFXfont &font, const GFXglyph &glyph, int column, int row) {
  if (column < 0 || column >= glyph.width || row < 0 || row >= glyph.height) return false;
  const int bit = row * glyph.width + column;
  return font.bitmap[glyph.bitmapOffset + bit / 8] & (0x80 >> (bit % 8));
}

// Calls use(x, y, edge) for every pixel of the text; edge is true on its outline.
template <typename Use>
static void eachTextPixel(const GFXfont &font, int x, int y, const std::string &text, Use use) {
  for (char c : text) {
    if (c < (char)font.first || c > (char)font.last) continue;
    const GFXglyph &glyph = font.glyph[c - font.first];
    for (int row = 0; row < glyph.height; row++) {
      for (int column = 0; column < glyph.width; column++) {
        if (!glyphBit(font, glyph, column, row)) continue;
        const bool edge = !glyphBit(font, glyph, column - 1, row) || !glyphBit(font, glyph, column + 1, row) ||
                          !glyphBit(font, glyph, column, row - 1) || !glyphBit(font, glyph, column, row + 1);
        use(x + glyph.xOffset + column, y + glyph.yOffset + row, edge);
      }
    }
    x += glyph.xAdvance;
  }
}

static void drawTotal(Adafruit_GFX &gfx, const GoalView &goal, Parts &parts) {
  parts.begin({"total", 12, 46, 776, 316});
  drawText(gfx, fontLabel, LEFT, 61, goal.label, GxEPD_BLACK, 2);
  const std::string &total = goal.total;
  const int unitWidth = UNIT_GAP + textWidth(fontValue, goal.unit);
  const TotalFont *choice = TOTAL_FONTS;
  while (choice != std::end(TOTAL_FONTS) - 1 && textWidth(*choice->font, total) + unitWidth > RIGHT - LEFT) choice++;

  const GFXfont &font = *choice->font;
  parts.text(font, total);
  const int width = textWidth(font, total);
  const int left = (gfx.width() - width - unitWidth) / 2;
  const int y = BASELINE - choice->shift;
  // Without a goal there is no progress to show, so the number is simply full.
  const float done = goal.done.empty() ? 1 : goal.share;
  const int fillEnd = left + (int)(width * done);

  eachTextPixel(font, left, y, total, [&](int px, int py, bool edge) {
    if (edge) gfx.fillCircle(px, py, 3, GxEPD_BLACK);
  });
  eachTextPixel(font, left, y, total, [&](int px, int py, bool) {
    const float position = (float)(px - left) / width * 0.85f + (float)(BASELINE - py) / choice->size * 0.2f;
    gfx.drawPixel(px, py, px < fillEnd ? gradientInk(position, px, py) : GxEPD_WHITE);
  });

  drawText(gfx, fontValue, left + width + UNIT_GAP, BASELINE, goal.unit, GxEPD_BLACK);

  // Where the fill should reach today, or the goal once it is passed.
  if (goal.tick < 0) return;
  const int x = left + (int)(width * goal.tick);
  const int top = BASELINE - choice->size * 7 / 10;
  for (int dash = top - 18; dash < BASELINE + 14; dash += 17) {
    gfx.fillRect(x - 2, dash, 4, std::min(10, BASELINE + 14 - dash), GxEPD_BLACK);
  }
  gfx.fillTriangle(x, top - 8, x - 10, top - 22, x + 10, top - 22, GxEPD_BLACK);
}

static void drawStats(Adafruit_GFX &gfx, Parts &parts, int x, int width, const std::vector<const char *> &names,
                      const std::vector<Stat> &stats) {
  drawStatRow(gfx, parts, {x, 406, width, 66, 424, 461, GxEPD_BLACK},
              {{&fontUnit, &fontLabel, 4}, {&fontText, &fontLabel, 4}, {&fontLabel, &fontLabel, 3}}, fontLabel, names, stats);
}

static void drawPeriod(Adafruit_GFX &gfx, const DashboardData &data, const GoalView &goal, Parts &parts) {
  if (!goal.done.empty()) {
    parts.begin({"progress", LEFT, 372, 336, 28});
    const GFXfont &font = fittingFont({&fontText, &fontLabel}, goal.done + goal.rest, 336 - 14);
    const int x = drawText(gfx, font, LEFT, 392, goal.done, GxEPD_BLACK);
    drawText(gfx, font, x + 14, 392, goal.rest, GxEPD_RED);
  }
  drawStats(gfx, parts, LEFT, 336, {"period1", "period2"}, shownPeriodStats(data));
}

static void drawLatest(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  parts.end();
  gfx.fillRect(372, 374, 3, 88, GxEPD_BLACK);

  const std::vector<Pixel> route = fitRoute(data.route, ROUTE_LEFT, 382, 96, 76);
  const int right = route.empty() ? RIGHT : ROUTE_LEFT - 24;
  const std::string title = "LATEST " + upperCase(data.sport) + "  " + upperCase(data.date.empty() ? data.note : data.date);
  parts.begin({"heading", LATEST_LEFT, 372, right - LATEST_LEFT, 24});
  drawText(gfx, fontLabel, LATEST_LEFT, 390, fittedText(fontLabel, title, right - LATEST_LEFT, 1), GxEPD_RED, 1);

  drawStats(gfx, parts, LATEST_LEFT, right - LATEST_LEFT, {"latest1", "latest2", "latest3"}, shownLatestStats(data));

  if (route.empty()) return;
  parts.begin({"route", ROUTE_LEFT - 10, 370, 116, 100});
  for (size_t i = 1; i < route.size(); i++) {
    drawThickLine(gfx, route[i - 1].x, route[i - 1].y, route[i].x, route[i].y, GxEPD_BLUE);
  }
  gfx.fillCircle(route[0].x, route[0].y, 9, GxEPD_RED);
}

void drawFilled(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  gfx.setTextWrap(false);
  gfx.fillScreen(GxEPD_WHITE);
  const int statusLeft = RIGHT - textWidth(fontLabel, data.status);
  const int titleWidth = std::min(statusLeft - 24 - LEFT, 540);
  parts.begin({"title", LEFT, 22, titleWidth, 24});
  drawText(gfx, fontLabel, LEFT, 40, fittedText(fontLabel, upperCase(data.title), titleWidth, 2), GxEPD_BLACK, 2);
  if (!data.status.empty()) {
    parts.begin({"status", statusLeft, 22, RIGHT - statusLeft, 24});
    drawText(gfx, fontLabel, statusLeft, 40, data.status, data.statusColor);
  }
  const GoalView goal = goalView(data);
  drawTotal(gfx, goal, parts);
  drawPeriod(gfx, data, goal, parts);
  drawLatest(gfx, data, parts);
  parts.end();
  gfx.setTextWrap(true);
}

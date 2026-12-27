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
static const int ROUTE_LEFT = 646;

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

static void drawTotal(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  parts.begin({"total", 12, 54, 776, 308});
  const std::string total = formatTotal(data.distance);
  const TotalFont *choice = TOTAL_FONTS;
  while (choice != std::end(TOTAL_FONTS) - 1 && textWidth(*choice->font, total) > RIGHT - LEFT) choice++;

  const GFXfont &font = *choice->font;
  parts.text(font, total);
  const int width = textWidth(font, total);
  const int left = (gfx.width() - width) / 2;
  const int y = BASELINE - choice->shift;
  // Without a goal there is no progress to show, so the number is simply full.
  const float done = data.goal > 0 ? progressDone(data.distance, data.goal) : 1;
  const int fillEnd = left + (int)(width * done);

  eachTextPixel(font, left, y, total, [&](int px, int py, bool edge) {
    if (edge) gfx.fillCircle(px, py, 3, GxEPD_BLACK);
  });
  eachTextPixel(font, left, y, total, [&](int px, int py, bool) {
    const float position = (float)(px - left) / width * 0.85f + (float)(BASELINE - py) / choice->size * 0.2f;
    gfx.drawPixel(px, py, px < fillEnd ? gradientInk(position, px, py) : GxEPD_WHITE);
  });

  // Where the fill should reach today, or the goal once it is passed.
  const float tick = progressTick(data.distance, data.goal, data.target);
  if (tick < 0) return;
  const int x = left + (int)(width * tick);
  const int top = BASELINE - choice->size * 7 / 10;
  for (int dash = top - 18; dash < BASELINE + 14; dash += 17) {
    gfx.fillRect(x - 2, dash, 4, std::min(10, BASELINE + 14 - dash), GxEPD_BLACK);
  }
  gfx.fillTriangle(x, top - 8, x - 10, top - 22, x + 10, top - 22, GxEPD_BLACK);
}

// "first  •  second"; the fonts have no bullet.
static void drawPair(Adafruit_GFX &gfx, Parts &parts, const char *firstName, const char *secondName, int x, int y,
                     const std::string &first, const std::string &second) {
  parts.begin({firstName, x, y - 20, textWidth(fontText, first), 26});
  x = drawText(gfx, fontText, x, y, first, GxEPD_BLACK);
  parts.end();
  gfx.fillCircle(x + 11, y - 7, 2, GxEPD_BLACK);
  parts.begin({secondName, x + 22, y - 20, textWidth(fontText, second), 26});
  drawText(gfx, fontText, x + 22, y, second, GxEPD_BLACK);
}

static void drawSeason(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  parts.begin({"progress", LEFT, 370, 336, 70});
  const GoalText goal = goalText(data.distance, data.goal, data.unit());
  drawText(gfx, fontUnit, LEFT, 402, goal.done.empty() ? std::string(data.unitWord()) : goal.done, GxEPD_BLACK);
  drawText(gfx, fontText, LEFT, 432, goal.rest, GxEPD_RED);
  std::string counts = activitiesLabel(data.sport);
  for (char &c : counts) c += 'a' - 'A';
  drawPair(gfx, parts, "period1", "period2", LEFT, 461, std::to_string(data.count) + " " + counts,
           formatHours(data.hours) + " hours");
}

static void drawLatest(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  parts.end();
  gfx.fillRect(372, 374, 3, 88, GxEPD_BLACK);
  if (data.lastDistance <= 0) {
    std::string note = upperCase(data.date.empty() ? data.note : "No distance yet");
    if (note.empty()) note = "--";
    parts.begin({"heading", LATEST_LEFT, 406, RIGHT - LATEST_LEFT, 24});
    drawText(gfx, fontLabel, LATEST_LEFT, 424, fittedText(fontLabel, note, RIGHT - LATEST_LEFT, 2), GxEPD_RED, 2);
    return;
  }

  const std::vector<Pixel> route = fitRoute(data.route, ROUTE_LEFT, 376, 120, 80);
  const int right = route.empty() ? RIGHT : ROUTE_LEFT - 17;
  const std::string title = "LATEST " + upperCase(data.sport) + "  " + formatActivityDate(data.date);
  parts.begin({"heading", LATEST_LEFT, 372, right - LATEST_LEFT, 24});
  drawText(gfx, fontLabel, LATEST_LEFT, 390, fittedText(fontLabel, title, right - LATEST_LEFT, 1), GxEPD_RED, 1);

  char text[16];
  snprintf(text, sizeof(text), "%.*f", data.lastDistance < 100 ? 2 : 1, data.lastDistance);
  parts.begin({"latest1", LATEST_LEFT, 397, right - LATEST_LEFT, 43});
  const int x = drawText(gfx, fontValue, LATEST_LEFT, 433, text, GxEPD_BLACK);
  drawText(gfx, fontText, x + 6, 433, data.unit(), GxEPD_BLACK);

  std::string speed = formatPace(data.lastSeconds, data.lastDistance) + " /" + data.unit();
  if (data.sport == "Ride") {
    snprintf(text, sizeof(text), "%.1f", data.lastSpeed);
    speed = std::string(data.lastSpeed > 0.1f ? text : "--") + " " + data.speedUnit();
  }
  drawPair(gfx, parts, "latest2", "latest3", LATEST_LEFT, 461, speed, formatDuration(data.lastSeconds));

  if (route.empty()) return;
  parts.begin({"route", ROUTE_LEFT - 9, 366, 139, 100});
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
  parts.begin({"title", LEFT, 22, titleWidth, 26});
  drawText(gfx, fontLabel, LEFT, 40, fittedText(fontLabel, upperCase(data.title), titleWidth, 2), GxEPD_BLACK, 2);
  if (!data.status.empty()) {
    parts.begin({"status", statusLeft, 22, RIGHT - statusLeft, 26});
    drawText(gfx, fontLabel, statusLeft, 40, data.status, data.statusColor);
  }
  drawTotal(gfx, data, parts);
  drawSeason(gfx, data, parts);
  drawLatest(gfx, data, parts);
  parts.end();
  gfx.setTextWrap(true);
}

#include "layouts.h"

#include <GxEPD2.h>

#include <algorithm>
#include <iterator>

#include "dashboard_fonts.h"
#include "draw_helpers.h"

// Layout follows design/mockups/modern/4-editorial.html in e-ink colours.
static const int LEFT = 32;
static const int LEFT_WIDTH = 492;
static const int PANEL = 548;
static const int PANEL_LEFT = 576;
static const int PANEL_RIGHT = 776;

struct TotalFont {
  const GFXfont *font;
  int shift;
};
static const TotalFont TOTAL_FONTS[] = {
    {&fontHuge, FONT_HUGE_SHIFT},
    {&fontLarge, FONT_LARGE_SHIFT},
    {&fontDistance, FONT_DISTANCE_SHIFT},
};

static void drawTotal(Adafruit_GFX &gfx, const GoalView &goal, Parts &parts) {
  parts.begin({"total", 24, 80, 504, 240});
  const int width = LEFT_WIDTH - 8 - textWidth(fontValue, goal.unit);
  const TotalFont *choice = TOTAL_FONTS;
  while (choice != std::end(TOTAL_FONTS) - 1 && textWidth(*choice->font, goal.total, -2) > width) choice++;
  const int x = drawText(gfx, *choice->font, LEFT - 4, 252 - choice->shift, goal.total, GxEPD_BLACK, -2);
  drawText(gfx, fontValue, x + 12, 252, goal.unit, GxEPD_BLACK);
  drawText(gfx, fontUnit, LEFT, 312, goal.label, GxEPD_BLACK, 10);
}

static void drawProgress(Adafruit_GFX &gfx, const GoalView &goal, Parts &parts) {
  if (goal.done.empty()) return;
  parts.begin({"progress", LEFT, 344, LEFT_WIDTH, 52});
  gfx.fillRect(LEFT, 356, LEFT_WIDTH, 2, GxEPD_BLACK);
  gfx.fillRect(LEFT, 353, (int)(LEFT_WIDTH * goal.share), 8, GxEPD_RED);
  // Past the goal the whole bar is the total and the tick marks the goal.
  // Before that, the tick is where the bar should reach today to be on target.
  const int tick = LEFT + (int)(LEFT_WIDTH * goal.tick);
  if (goal.over) gfx.fillRect(tick, 353, LEFT + LEFT_WIDTH - tick, 8, GxEPD_GREEN);
  if (goal.tick >= 0) {
    gfx.fillRect(std::max(LEFT, std::min(tick - 1, LEFT + LEFT_WIDTH - 3)), 348, 3, 18, GxEPD_BLACK);
  }

  const int x = drawText(gfx, fontText, LEFT, 385, goal.done, GxEPD_BLACK);
  if (goal.rest.empty()) return;
  gfx.fillCircle(x + 9, 378, 2, GxEPD_BLACK);
  drawText(gfx, fontText, x + 18, 385, goal.rest, GxEPD_BLACK);
}

static void drawPeriod(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  static const Part places[] = {{"period1", LEFT, 410, 182, 62}, {"period2", LEFT + 190, 410, LEFT_WIDTH - 190, 62}};
  parts.end();
  gfx.fillRect(LEFT, 402, LEFT_WIDTH, 1, GxEPD_BLACK);
  const std::vector<Stat> stats = shownPeriodStats(data);
  for (int i = 0; i < PERIOD_SLOTS; i++) {
    const Part &place = places[i];
    parts.begin(place);
    drawText(gfx, fontLabel, place.x, 427, stats[i].label, GxEPD_BLACK, 3);
    drawValue(gfx, {{&fontValue, &fontText, 6}, {&fontUnit, &fontLabel, 4}}, place.x, 467, place.width, stats[i].value,
              stats[i].unit, GxEPD_BLACK);
  }
}

static void drawRoute(Adafruit_GFX &gfx, const std::vector<Point> &route) {
  std::vector<Pixel> pixels = fitRoute(route, PANEL_LEFT + 6, 104, 188, 150);
  if (pixels.empty()) return;
  for (size_t i = 1; i < pixels.size(); i++) {
    drawThickLine(gfx, pixels[i - 1].x, pixels[i - 1].y, pixels[i].x, pixels[i].y, GxEPD_WHITE);
  }
  gfx.fillCircle(pixels[0].x, pixels[0].y, 10, GxEPD_BLACK);
}

static void drawLatest(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  parts.end();
  gfx.fillRect(PANEL, 0, gfx.width() - PANEL, gfx.height(), GxEPD_RED);
  parts.begin({"heading", PANEL_LEFT, 22, 218, 24});
  drawText(gfx, fontLabel, PANEL_LEFT, 40, "LATEST " + upperCase(data.sport), GxEPD_WHITE, 3);
  std::string date = upperCase(data.date.empty() ? data.note : data.date);
  if (date.empty()) date = "--";
  const int dateWidth = gfx.width() - PANEL_LEFT - 6;
  const GFXfont &dateFont = fittingFont({&fontValue, &fontUnit, &fontLabel}, date, dateWidth);
  parts.begin({"date", PANEL_LEFT, 46, 218, 46});
  drawText(gfx, dateFont, PANEL_LEFT, 82, fittedText(dateFont, date, dateWidth), GxEPD_WHITE);
  parts.begin({"route", PANEL_LEFT - 5, 97, 210, 168});
  drawRoute(gfx, data.route);

  const std::vector<Stat> stats = shownLatestStats(data);
  parts.begin({"latest1", PANEL_LEFT - 2, 268, 222, 104});
  // A comma hangs below its line, where the label is.
  const bool comma = stats[0].value.find(',') != std::string::npos;
  const ValueFonts large = {comma ? &fontMedium : &fontDistance, &fontUnit, 6};
  drawValue(gfx, {large, {&fontMedium, &fontUnit, 6}, {&fontMedium, &fontText, 5}, {&fontValue, &fontText, 5}}, PANEL_LEFT - 2, comma ? 336 : 342, 220,
            stats[0].value, stats[0].unit, GxEPD_WHITE);
  drawText(gfx, fontLabel, PANEL_LEFT, 366, stats[0].label, GxEPD_WHITE, 3);
  parts.end();
  gfx.fillRect(PANEL_LEFT, 376, PANEL_RIGHT - PANEL_LEFT, 2, GxEPD_WHITE);

  drawStatRow(gfx, parts, {PANEL_LEFT, 382, 212, 62, 399, 432, GxEPD_WHITE},
              {{&fontUnit, &fontLabel, 4}, {&fontText, &fontLabel, 4}}, fontLabel, {"latest2", "latest3"},
              {stats[1], stats[2]});
}

static void drawStatus(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  if (data.status.empty()) return;
  int width = textWidth(fontLabel, data.status) + 14;
  int left = gfx.width() - 10 - width;
  parts.begin({"status", left, 449, width, 23});
  gfx.fillRect(left, 449, width, 23, GxEPD_WHITE);
  drawText(gfx, fontLabel, left + 7, 467, data.status, data.statusColor);
}

void drawEditorial(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  gfx.setTextWrap(false);
  gfx.fillScreen(GxEPD_WHITE);
  parts.begin({"title", LEFT, 22, LEFT_WIDTH, 26});
  drawText(gfx, fontLabel, LEFT, 40, fittedText(fontLabel, upperCase(data.title), LEFT_WIDTH, 3), GxEPD_BLACK, 3);
  parts.end();
  gfx.fillRect(LEFT, 54, LEFT_WIDTH, 2, GxEPD_BLACK);
  const GoalView goal = goalView(data);
  drawTotal(gfx, goal, parts);
  drawProgress(gfx, goal, parts);
  drawPeriod(gfx, data, parts);
  drawLatest(gfx, data, parts);
  drawStatus(gfx, data, parts);
  parts.end();
  gfx.setTextWrap(true);
}

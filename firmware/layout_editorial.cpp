#include "layouts.h"

#include <GxEPD2.h>

#include <algorithm>
#include <cmath>

#include "dashboard_fonts.h"
#include "draw_helpers.h"

// Layout follows design/mockups/modern/4-editorial.html in e-ink colours.
static const int LEFT = 32;
static const int LEFT_WIDTH = 492;
static const int PANEL = 548;
static const int PANEL_LEFT = 576;
static const int PANEL_RIGHT = 776;

static void drawTotal(Adafruit_GFX &gfx, const DashboardData &data) {
  std::string total = formatTotal(data.distance);
  bool fits = textWidth(fontHuge, total, -2) <= LEFT_WIDTH;
  const GFXfont &font = fits ? fontHuge : fontLarge;
  int shift = fits ? FONT_HUGE_SHIFT : FONT_LARGE_SHIFT;
  drawText(gfx, font, LEFT - 4, 252 - shift, total, GxEPD_BLACK, -2);
  drawText(gfx, fontUnit, LEFT, 312, data.unitWord(), GxEPD_BLACK, 10);
}

static void drawProgress(Adafruit_GFX &gfx, const DashboardData &data) {
  float done = progressDone(data.distance, data.goal);
  gfx.fillRect(LEFT, 356, LEFT_WIDTH, 2, GxEPD_BLACK);
  gfx.fillRect(LEFT, 353, (int)(LEFT_WIDTH * done), 8, GxEPD_RED);
  // Past the goal the whole bar is the distance done and the tick marks the goal.
  // Before that, the tick is where the bar should reach today to be on target.
  const bool over = overGoal(data.distance, data.goal);
  const float tick = progressTick(data.distance, data.goal, data.target);
  if (over) {
    int goalX = LEFT + (int)(LEFT_WIDTH * tick);
    gfx.fillRect(goalX, 353, LEFT + LEFT_WIDTH - goalX, 8, GxEPD_GREEN);
  }
  if (tick >= 0) {
    int x = LEFT + (int)(LEFT_WIDTH * tick);
    gfx.fillRect(std::min(x - 1, LEFT + LEFT_WIDTH - 3), 348, 3, 18, GxEPD_BLACK);
  }

  GoalText goal = goalText(data.distance, data.goal, data.unit());
  if (goal.done.empty()) return;
  int x = drawText(gfx, fontText, LEFT, 385, goal.done, GxEPD_BLACK);
  if (over) {
    std::string badge = "GOAL REACHED  +" + formatTotal(data.distance - data.goal) + " " + upperCase(data.unit());
    int width = textWidth(fontLabel, badge, 3) + 20;
    gfx.fillRect(LEFT + LEFT_WIDTH - width, 370, width, 24, GxEPD_GREEN);
    drawText(gfx, fontLabel, LEFT + LEFT_WIDTH - width + 10, 388, badge, GxEPD_WHITE, 3);
    return;
  }
  gfx.fillCircle(x + 9, 378, 2, GxEPD_BLACK);
  drawText(gfx, fontText, x + 18, 385, goal.rest, GxEPD_BLACK);
}

static void drawCounts(Adafruit_GFX &gfx, const DashboardData &data) {
  std::string label = activitiesLabel(data.sport);
  gfx.fillRect(LEFT, 402, LEFT_WIDTH, 1, GxEPD_BLACK);
  drawText(gfx, fontLabel, LEFT, 427, label, GxEPD_BLACK, 3);
  drawText(gfx, fontValue, LEFT, 467, std::to_string(data.count), GxEPD_BLACK);
  drawText(gfx, fontLabel, LEFT + 158, 427, data.sport == "Swim" ? "HOURS IN THE WATER" : "HOURS ON THE ROAD",
           GxEPD_BLACK, 3);
  drawText(gfx, fontValue, LEFT + 158, 467, formatHours(data.hours), GxEPD_BLACK);
}

static void drawRoute(Adafruit_GFX &gfx, const std::vector<Point> &route) {
  std::vector<Pixel> pixels = fitRoute(route, PANEL_LEFT + 6, 108, 188, 162);
  if (pixels.empty()) return;
  for (size_t i = 1; i < pixels.size(); i++) {
    drawThickLine(gfx, pixels[i - 1].x, pixels[i - 1].y, pixels[i].x, pixels[i].y, GxEPD_WHITE);
  }
  gfx.fillCircle(pixels[0].x, pixels[0].y, 10, GxEPD_BLACK);
}

static void drawLatest(Adafruit_GFX &gfx, const DashboardData &data) {
  gfx.fillRect(PANEL, 0, gfx.width() - PANEL, gfx.height(), GxEPD_RED);
  drawText(gfx, fontLabel, PANEL_LEFT, 40, "LATEST " + upperCase(data.sport), GxEPD_WHITE, 3);
  std::string date = data.date.empty() ? upperCase(data.note) : formatActivityDate(data.date);
  if (date.empty()) date = "--";
  const int dateWidth = gfx.width() - PANEL_LEFT - 6;
  const GFXfont &dateFont = textWidth(fontValue, date) <= dateWidth  ? fontValue
                            : textWidth(fontUnit, date) <= dateWidth ? fontUnit
                                                                     : fontLabel;
  drawText(gfx, dateFont, PANEL_LEFT, 82, fittedText(dateFont, date, dateWidth), GxEPD_WHITE);
  drawRoute(gfx, data.route);

  bool latest = data.lastDistance > 0;
  char distance[16] = "--";
  if (latest) snprintf(distance, sizeof(distance), "%.*f", data.lastDistance < 100 ? 2 : 1, data.lastDistance);
  drawText(gfx, fontDistance, PANEL_LEFT - 2, 358, distance, GxEPD_WHITE);
  drawText(gfx, fontLabel, PANEL_LEFT, 383, data.unitWord(), GxEPD_WHITE, 3);
  gfx.fillRect(PANEL_LEFT, 394, PANEL_RIGHT - PANEL_LEFT, 2, GxEPD_WHITE);
  if (!latest) return;

  bool ride = data.sport == "Ride";
  std::string speed = "--";
  if (!ride) {
    speed = formatPace(data.lastSeconds, data.lastDistance);
  } else if (data.lastSpeed > 0.1f) {
    char text[16];
    snprintf(text, sizeof(text), "%.1f", data.lastSpeed);
    speed = text;
  }
  int x = drawText(gfx, fontUnit, PANEL_LEFT, 434, speed, GxEPD_WHITE);
  drawText(gfx, fontLabel, x + 4, 434, ride ? std::string(data.speedUnit()) : std::string("/") + data.unit(),
           GxEPD_WHITE);
  std::string duration = formatDuration(data.lastSeconds);
  drawText(gfx, fontUnit, PANEL_RIGHT + 4 - textWidth(fontUnit, duration), 434, duration, GxEPD_WHITE);
}

static void drawStatus(Adafruit_GFX &gfx, const DashboardData &data) {
  if (data.status.empty()) return;
  int width = textWidth(fontLabel, data.status) + 14;
  int left = gfx.width() - 10 - width;
  gfx.fillRect(left, 449, width, 23, GxEPD_WHITE);
  drawText(gfx, fontLabel, left + 7, 467, data.status, data.statusColor);
}

void drawEditorial(Adafruit_GFX &gfx, const DashboardData &data) {
  gfx.setTextWrap(false);
  gfx.fillScreen(GxEPD_WHITE);
  drawText(gfx, fontLabel, LEFT, 40, fittedText(fontLabel, upperCase(data.title), LEFT_WIDTH, 3), GxEPD_BLACK, 3);
  gfx.fillRect(LEFT, 54, LEFT_WIDTH, 2, GxEPD_BLACK);
  drawTotal(gfx, data);
  drawProgress(gfx, data);
  drawCounts(gfx, data);
  drawLatest(gfx, data);
  drawStatus(gfx, data);
  gfx.setTextWrap(true);
}

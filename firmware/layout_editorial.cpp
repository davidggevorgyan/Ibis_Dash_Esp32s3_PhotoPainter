#include "layouts.h"

#include <GxEPD2.h>

#include <algorithm>
#include <cmath>

#include "dashboard_fonts.h"

// Layout follows design/mockups/modern/4-editorial.html in e-ink colours.
static const int LEFT = 32;
static const int LEFT_WIDTH = 492;
static const int PANEL = 548;
static const int PANEL_LEFT = 576;
static const int PANEL_RIGHT = 776;

// Width including the extra letter spacing between characters.
static int textWidth(Adafruit_GFX &gfx, const GFXfont &font, const std::string &text, int spacing = 0) {
  if (text.empty()) return 0;
  int width = 0;
  for (char c : text) {
    if (c < (char)font.first || c > (char)font.last) continue;
    width += font.glyph[c - font.first].xAdvance + spacing;
  }
  return width - spacing;
}

// Draws at a baseline and returns the x position after the text.
static int drawText(Adafruit_GFX &gfx, const GFXfont &font, int x, int y, const std::string &text,
                    uint16_t color, int spacing = 0) {
  gfx.setFont(&font);
  gfx.setTextColor(color);
  gfx.setCursor(x, y);
  for (char c : text) {
    gfx.write(c);
    if (spacing) gfx.setCursor(gfx.getCursorX() + spacing, y);
  }
  return gfx.getCursorX();
}

static std::string fitted(Adafruit_GFX &gfx, const GFXfont &font, std::string text, int width, int spacing = 0) {
  if (textWidth(gfx, font, text, spacing) <= width) return text;
  while (!text.empty() && textWidth(gfx, font, text + "...", spacing) > width) text.pop_back();
  return text + "...";
}

static void drawTotal(Adafruit_GFX &gfx, const DashboardData &data) {
  std::string total = formatTotalKm(data.km);
  bool fits = textWidth(gfx, fontHuge, total, -2) <= LEFT_WIDTH;
  const GFXfont &font = fits ? fontHuge : fontLarge;
  int shift = fits ? FONT_HUGE_SHIFT : FONT_LARGE_SHIFT;
  drawText(gfx, font, LEFT - 4, 252 - shift, total, GxEPD_BLACK, -2);
  drawText(gfx, fontUnit, LEFT, 312, "KILOMETRES", GxEPD_BLACK, 10);
}

static void drawProgress(Adafruit_GFX &gfx, const DashboardData &data) {
  float done = data.goalKm > 0 ? data.km / data.goalKm : 0;
  done = std::min(std::max(done, 0.0f), 1.0f);
  gfx.fillRect(LEFT, 356, LEFT_WIDTH, 2, GxEPD_BLACK);
  gfx.fillRect(LEFT, 353, (int)(LEFT_WIDTH * done), 8, GxEPD_RED);
  // Past the goal the whole bar is the distance done and the tick marks the goal.
  // Before that, the tick is where the bar should reach today to be on target.
  const bool over = overGoal(data.km, data.goalKm);
  float tick = over ? data.goalKm / data.km : data.target;
  if (over) {
    int goalX = LEFT + (int)(LEFT_WIDTH * tick);
    gfx.fillRect(goalX, 353, LEFT + LEFT_WIDTH - goalX, 8, GxEPD_GREEN);
  }
  if (data.goalKm > 0 && tick >= 0) {
    int x = LEFT + (int)(LEFT_WIDTH * std::min(tick, 1.0f));
    gfx.fillRect(std::min(x - 1, LEFT + LEFT_WIDTH - 3), 348, 3, 18, GxEPD_BLACK);
  }

  GoalText goal = goalText(data.km, data.goalKm);
  if (goal.done.empty()) return;
  int x = drawText(gfx, fontText, LEFT, 385, goal.done, GxEPD_BLACK);
  if (over) {
    std::string badge = "GOAL REACHED  +" + formatTotalKm(data.km - data.goalKm) + " KM";
    int width = textWidth(gfx, fontLabel, badge, 3) + 20;
    gfx.fillRect(LEFT + LEFT_WIDTH - width, 370, width, 24, GxEPD_GREEN);
    drawText(gfx, fontLabel, LEFT + LEFT_WIDTH - width + 10, 388, badge, GxEPD_WHITE, 3);
    return;
  }
  gfx.fillCircle(x + 9, 378, 2, GxEPD_BLACK);
  drawText(gfx, fontText, x + 18, 385, goal.rest, GxEPD_BLACK);
}

static void drawCounts(Adafruit_GFX &gfx, const DashboardData &data) {
  std::string label = "ACTIVITIES";
  for (const char *sport : {"Run", "Ride", "Swim", "Hike", "Walk"}) {
    if (data.sport == sport) label = upperCase(data.sport) + "S";
  }
  gfx.fillRect(LEFT, 402, LEFT_WIDTH, 1, GxEPD_BLACK);
  drawText(gfx, fontLabel, LEFT, 427, label, GxEPD_BLACK, 3);
  drawText(gfx, fontValue, LEFT, 467, std::to_string(data.count), GxEPD_BLACK);
  drawText(gfx, fontLabel, LEFT + 158, 427, data.sport == "Swim" ? "HOURS IN THE WATER" : "HOURS ON THE ROAD",
           GxEPD_BLACK, 3);
  drawText(gfx, fontValue, LEFT + 158, 467, formatHours(data.hours), GxEPD_BLACK);
}

static void drawThickLine(Adafruit_GFX &gfx, int x0, int y0, int x1, int y1, uint16_t color) {
  int steps = std::max(std::max(abs(x1 - x0), abs(y1 - y0)), 1);
  for (int i = 0; i <= steps; i++) {
    gfx.fillCircle(x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps, 3, color);
  }
}

static void drawRoute(Adafruit_GFX &gfx, const std::vector<Point> &route) {
  if (route.size() < 2) return;
  const int left = PANEL_LEFT + 6, top = 108, width = 188, height = 162;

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
  auto x = [&](const Point &p) { return (int)lroundf(offsetX + (p.lon - minLon) * lonScale * scale); };
  auto y = [&](const Point &p) { return (int)lroundf(offsetY + (maxLat - p.lat) * scale); };

  for (size_t i = 1; i < route.size(); i++) {
    drawThickLine(gfx, x(route[i - 1]), y(route[i - 1]), x(route[i]), y(route[i]), GxEPD_WHITE);
  }
  gfx.fillCircle(x(route[0]), y(route[0]), 10, GxEPD_BLACK);
}

static void drawLatest(Adafruit_GFX &gfx, const DashboardData &data) {
  gfx.fillRect(PANEL, 0, gfx.width() - PANEL, gfx.height(), GxEPD_RED);
  drawText(gfx, fontLabel, PANEL_LEFT, 40, "LATEST " + upperCase(data.sport), GxEPD_WHITE, 3);
  std::string date = data.date.empty() ? upperCase(data.note) : formatActivityDate(data.date);
  if (date.empty()) date = "--";
  const int dateWidth = gfx.width() - PANEL_LEFT - 6;
  const GFXfont &dateFont = textWidth(gfx, fontValue, date) <= dateWidth ? fontValue : fontUnit;
  drawText(gfx, dateFont, PANEL_LEFT, 82, fitted(gfx, dateFont, date, dateWidth), GxEPD_WHITE);
  drawRoute(gfx, data.route);

  bool latest = data.lastKm > 0;
  char distance[16] = "--";
  if (latest) snprintf(distance, sizeof(distance), "%.*f", data.lastKm < 100 ? 2 : 1, data.lastKm);
  drawText(gfx, fontDistance, PANEL_LEFT - 2, 358, distance, GxEPD_WHITE);
  drawText(gfx, fontLabel, PANEL_LEFT, 383, "KILOMETRES", GxEPD_WHITE, 3);
  gfx.fillRect(PANEL_LEFT, 394, PANEL_RIGHT - PANEL_LEFT, 2, GxEPD_WHITE);
  if (!latest) return;

  bool ride = data.sport == "Ride";
  std::string speed = "--";
  if (!ride) {
    speed = formatPace(data.lastSeconds, data.lastKm);
  } else if (data.lastSpeedKph > 0.1f) {
    char text[16];
    snprintf(text, sizeof(text), "%.1f", data.lastSpeedKph);
    speed = text;
  }
  int x = drawText(gfx, fontUnit, PANEL_LEFT, 434, speed, GxEPD_WHITE);
  drawText(gfx, fontLabel, x + 4, 434, ride ? "km/h" : "/km", GxEPD_WHITE);
  std::string duration = formatDuration(data.lastSeconds);
  drawText(gfx, fontUnit, PANEL_RIGHT + 4 - textWidth(gfx, fontUnit, duration), 434, duration, GxEPD_WHITE);
}

static void drawStatus(Adafruit_GFX &gfx, const DashboardData &data) {
  if (data.status.empty()) return;
  int width = textWidth(gfx, fontLabel, data.status) + 14;
  int left = gfx.width() - 10 - width;
  gfx.fillRect(left, 449, width, 23, GxEPD_WHITE);
  drawText(gfx, fontLabel, left + 7, 467, data.status, data.statusColor);
}

void drawEditorial(Adafruit_GFX &gfx, const DashboardData &data) {
  gfx.setTextWrap(false);
  gfx.fillScreen(GxEPD_WHITE);
  drawText(gfx, fontLabel, LEFT, 40, fitted(gfx, fontLabel, data.title, LEFT_WIDTH, 3), GxEPD_BLACK, 3);
  gfx.fillRect(LEFT, 54, LEFT_WIDTH, 2, GxEPD_BLACK);
  drawTotal(gfx, data);
  drawProgress(gfx, data);
  drawCounts(gfx, data);
  drawLatest(gfx, data);
  drawStatus(gfx, data);
  gfx.setTextWrap(true);
}

// The original screen: red header bar, progress bar, three columns and the latest activity.
#include <GxEPD2.h>

#include "draw_helpers.h"
#include "layouts.h"
#include "screen_fonts.h"

static void drawRoute(Adafruit_GFX &gfx, const std::vector<Point> &pts, int areaX, int areaY, int areaW, int areaH) {
  if (pts.size() < 2) return;
  float minLat = pts[0].lat, maxLat = pts[0].lat;
  float minLon = pts[0].lon, maxLon = pts[0].lon;
  for (auto &p : pts) {
    if (p.lat < minLat) minLat = p.lat;
    if (p.lat > maxLat) maxLat = p.lat;
    if (p.lon < minLon) minLon = p.lon;
    if (p.lon > maxLon) maxLon = p.lon;
  }

  float latRange = maxLat - minLat;
  if (latRange < 1e-6) latRange = 1e-6;
  float lonRange = maxLon - minLon;
  if (lonRange < 1e-6) lonRange = 1e-6;

  const int drawMargin = 2;
  int drawWidth = areaW - (2 * drawMargin);
  int drawHeight = areaH - (2 * drawMargin);

  float routeAspect = lonRange / latRange;
  float zoneAspect = (float)drawWidth / (float)drawHeight;

  int actualDrawWidth, actualDrawHeight;
  int offsetX = 0, offsetY = 0;

  if (routeAspect > zoneAspect) {
    actualDrawWidth = drawWidth;
    actualDrawHeight = (int)(drawWidth / routeAspect);
    offsetY = (drawHeight - actualDrawHeight) / 2;
  } else {
    actualDrawHeight = drawHeight;
    actualDrawWidth = (int)(drawHeight * routeAspect);
    offsetX = (drawWidth - actualDrawWidth) / 2;
  }

  int drawX = areaX + drawMargin;
  int drawY = areaY + drawMargin;

  for (size_t i = 1; i < pts.size(); i++) {
    float normLon0 = (pts[i - 1].lon - minLon) / lonRange;
    float normLat0 = (pts[i - 1].lat - minLat) / latRange;
    float normLon1 = (pts[i].lon - minLon) / lonRange;
    float normLat1 = (pts[i].lat - minLat) / latRange;

    int px0 = drawX + offsetX + (int)(normLon0 * actualDrawWidth);
    int py0 = drawY + offsetY + (int)((1.0 - normLat0) * actualDrawHeight);
    int px1 = drawX + offsetX + (int)(normLon1 * actualDrawWidth);
    int py1 = drawY + offsetY + (int)((1.0 - normLat1) * actualDrawHeight);

    gfx.drawLine(px0, py0, px1, py1, GxEPD_BLACK);
    gfx.drawLine(px0 + 1, py0, px1 + 1, py1, GxEPD_BLACK);
  }
}

static void print(Adafruit_GFX &gfx, const GFXfont &font, uint16_t color, int x, int y, const char *text) {
  gfx.setFont(&font);
  gfx.setTextColor(color);
  gfx.setCursor(x, y);
  gfx.print(text);
}

static int textWidth(Adafruit_GFX &gfx, const GFXfont &font, const char *text) {
  int16_t x, y;
  uint16_t w, h;
  gfx.setFont(&font);
  gfx.getTextBounds(text, 0, 0, &x, &y, &w, &h);
  return w;
}

void drawClassic(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  const int W = gfx.width();
  const int H = gfx.height();
  const uint16_t accent = data.lowBattery ? GxEPD_BLUE : GxEPD_RED;
  const GFXfont &heading = FreeSansBold18pt7b;
  const GFXfont &value = FreeSans12pt7b;
  const GFXfont &small = FreeSansBold9pt7b;

  // Progress bar stops at 100%. Past the goal it stands for the distance done instead.
  float pct = (data.goal > 0) ? (data.distance / data.goal) : 0;
  if (pct < 0) pct = 0;
  bool goalExceeded = overGoal(data.distance, data.goal);
  float displayPct = progressDone(data.distance, data.goal);

  gfx.setTextWrap(false);
  gfx.fillScreen(GxEPD_WHITE);

  const int margin = 20;
  const int innerPad = 18;

  const int headerH = 70;
  const int topAnchor = 121;
  const int labelToValue = 36;
  const int barGapAbove = 16;
  const int barH = 34;
  const int barGapBelow = 20;
  const int headerGapSmall = 30;
  const int sectionGap = 51;

  // ===== HEADER =====
  gfx.fillRect(0, 0, W, headerH, accent);
  const std::string fitted = fittedText(FreeSansBold24pt7b, data.title, W - 2 * margin);
  const char *header = fitted.c_str();
  int headerWidth = textWidth(gfx, FreeSansBold24pt7b, header);
  parts.begin({"title", margin - 4, 8, W - 2 * margin + 8, 54});
  print(gfx, FreeSansBold24pt7b, GxEPD_WHITE, (W - headerWidth) / 2, 48, header);

  // ===== DISTANCE SECTION =====
  int distLabelY = topAnchor;
  parts.begin({"total", margin + innerPad, distLabelY - 30, W - 2 * (margin + innerPad), 74});
  print(gfx, heading, accent, margin + innerPad, distLabelY, "DISTANCE");

  int distValueY = distLabelY + labelToValue;
  char text[64];
  snprintf(text, sizeof(text), "%.1f %s / %d %s", data.distance, data.unit(), (int)data.goal, data.unit());
  print(gfx, value, GxEPD_BLACK, margin + innerPad, distValueY, text);

  int barX = margin + innerPad;
  int barY = distValueY + barGapAbove;
  int barW = (W - 2 * margin) - 2 * innerPad;

  parts.begin({"progress", barX, barY - 6, barW, barH + 34});
  gfx.drawRect(barX, barY, barW, barH, GxEPD_BLACK);
  gfx.drawRect(barX + 1, barY + 1, barW - 2, barH - 2, GxEPD_BLACK);

  int fillW = (int)((barW - 4) * displayPct);
  if (fillW > 0) gfx.fillRect(barX + 2, barY + 2, fillW, barH - 4, GxEPD_GREEN);

  // The black line is the goal once passed, before that where the fill should reach today.
  const float tick = progressTick(data.distance, data.goal, data.target);
  if (goalExceeded) {
    const int goalX = barX + 2 + (int)((barW - 4) * tick);
    gfx.fillRect(goalX, barY + 2, barX + barW - 2 - goalX, barH - 4, GxEPD_BLUE);
  }
  if (tick >= 0) {
    const int targetX = barX + 2 + (int)((barW - 4) * tick);
    gfx.fillRect(targetX - 1, barY - 5, 3, barH + 10, GxEPD_BLACK);
  }

  int pctTextY = barY + barH + barGapBelow;
  if (goalExceeded) {
    snprintf(text, sizeof(text), "+%.1f%% above goal  +%.1f %s above goal", (pct - 1.0f) * 100.0f,
             data.distance - data.goal, data.unit());
  } else {
    float toGo = data.goal - data.distance;
    if (toGo < 0) toGo = 0;
    snprintf(text, sizeof(text), "%.1f%% of goal  %.1f %s to go", displayPct * 100.0f, toGo, data.unit());
  }
  print(gfx, small, GxEPD_BLACK, barX, pctTextY, text);

  // ===== RUNS / TIME / LAST ROUTE =====
  int runsLabelY = pctTextY + sectionGap;
  int runsValueY = runsLabelY + labelToValue;

  int colGap = 14;
  int colW = (W - 2 * margin - 2 * colGap) / 3;
  int x1 = margin;
  int x2 = margin + colW + colGap;
  int x3 = margin + 2 * (colW + colGap);

  std::string activities = activitiesLabel(data.sport);
  parts.begin({"period1", x1 + innerPad, runsLabelY - 30, colW - innerPad, 74});
  print(gfx, heading, accent, x1 + innerPad, runsLabelY, activities.c_str());
  print(gfx, value, GxEPD_BLACK, x1 + innerPad, runsValueY, std::to_string(data.count).c_str());

  int timeLabelWidth = textWidth(gfx, heading, "TIME");
  parts.begin({"period2", x2, runsLabelY - 30, colW, 74});
  print(gfx, heading, accent, x2 + (colW - timeLabelWidth) / 2, runsLabelY, "TIME");

  int hours = (int)data.hours;
  int minutes = (int)((data.hours - hours) * 60);
  snprintf(text, sizeof(text), "%dh %dm", hours, minutes);
  int timeWidth = textWidth(gfx, value, text);
  print(gfx, value, GxEPD_BLACK, x2 + (colW - timeWidth) / 2, runsValueY, text);

  int routeTopY = runsLabelY - 32;
  int routeH = H - routeTopY - 30;
  parts.begin({"route", x3 + 2, routeTopY, colW - 2, routeH});
  print(gfx, heading, accent, x3 + innerPad, runsLabelY, "LAST ROUTE");
  const int titleAreaHeight = 45;
  drawRoute(gfx, data.route, x3, routeTopY + titleAreaHeight, colW, routeH - titleAreaHeight);

  // ===== LATEST ACTIVITY PANEL =====
  int latestLabelY = runsValueY + sectionGap;
  int latestW = colW * 2 + colGap;

  std::string latest = "LATEST " + (knownSport(data.sport) ? upperCase(data.sport) : data.sport);
  parts.begin({"heading", margin + innerPad, latestLabelY - 30, latestW - innerPad, 40});
  print(gfx, heading, accent, margin + innerPad, latestLabelY, latest.c_str());

  int dateNameY = latestLabelY + labelToValue;
  const std::string &date = data.date.empty() ? data.note : data.date;
  parts.begin({"date", margin + innerPad, dateNameY - 22, latestW - innerPad, 30});
  print(gfx, value, GxEPD_BLACK, margin + innerPad, dateNameY, date.c_str());

  int colHeaderY = dateNameY + headerGapSmall;
  int col1X = margin + innerPad;
  int col2X = margin + innerPad + (latestW - 2 * innerPad) / 3;
  int col3X = margin + innerPad + 2 * (latestW - 2 * innerPad) / 3;

  const bool ride = data.sport == "Ride";
  std::string latestDistance = "--", latestSpeed = "--", latestTime = "--";
  if (data.lastDistance > 0) {
    snprintf(text, sizeof(text), "%.2f %s", data.lastDistance, data.unit());
    latestDistance = text;

    if (ride) {
      if (data.lastSpeed > 0.1f) {
        snprintf(text, sizeof(text), "%.1f %s", data.lastSpeed, data.speedUnit());
        latestSpeed = text;
      }
    } else if (data.lastDistance > 0.01) {
      int pace = (int)(data.lastSeconds / data.lastDistance);
      snprintf(text, sizeof(text), "%d:%02d /%s", pace / 60, pace % 60, data.unit());
      latestSpeed = text;
    }

    int totalMin = data.lastSeconds / 60;
    if (totalMin >= 60) {
      snprintf(text, sizeof(text), "%dh %02dm", totalMin / 60, totalMin % 60);
    } else {
      snprintf(text, sizeof(text), "%dm %02ds", totalMin, data.lastSeconds % 60);
    }
    latestTime = text;
  }

  const int valY = colHeaderY + headerGapSmall;
  const int colWidth = col2X - col1X - 8;
  auto column = [&](const char *name, int x, const char *label, const std::string &columnValue) {
    parts.begin({name, x, colHeaderY - 16, colWidth, headerGapSmall + 24});
    print(gfx, small, GxEPD_BLACK, x, colHeaderY, label);
    print(gfx, value, GxEPD_BLACK, x, valY, columnValue.c_str());
  };
  column("latest1", col1X, "Distance", latestDistance);
  column("latest2", col2X, ride ? "Avg Speed" : "Pace", latestSpeed);
  column("latest3", col3X, "Time", latestTime);

  // ===== STATUS INDICATOR =====
  // Low battery and fully charged are coloured and bold.
  const GFXfont &statusFont = data.statusColor == GxEPD_BLACK ? FreeSans9pt7b : small;
  const char *status = data.status.c_str();
  int statusWidth = textWidth(gfx, statusFont, status);
  parts.begin({"status", W - statusWidth - margin, H - 28, statusWidth + 4, 24});
  print(gfx, statusFont, data.statusColor, W - statusWidth - margin, H - 12, status);
  parts.end();
  gfx.setTextWrap(true);
}

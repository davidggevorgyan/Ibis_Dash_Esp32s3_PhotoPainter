// The original screen: red header bar, progress bar, the chosen numbers and the latest activity.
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

  const GoalView goal = goalView(data);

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

  // ===== GOAL SECTION =====
  const int left = margin + innerPad;
  const int barW = W - 2 * left;
  int totalLabelY = topAnchor;
  parts.begin({"total", left, totalLabelY - 30, barW, 74});
  print(gfx, heading, accent, left, totalLabelY, goal.label.c_str());

  int totalValueY = totalLabelY + labelToValue;
  const std::string total = goal.total + " " + goal.unit + (goal.goal.empty() ? "" : " / " + goal.goal);
  print(gfx, value, GxEPD_BLACK, left, totalValueY, total.c_str());

  int barY = totalValueY + barGapAbove;
  int doneTextY = barY + barH + barGapBelow;
  if (!goal.done.empty()) {
    parts.begin({"progress", left, barY - 6, barW, barH + 34});
    gfx.drawRect(left, barY, barW, barH, GxEPD_BLACK);
    gfx.drawRect(left + 1, barY + 1, barW - 2, barH - 2, GxEPD_BLACK);

    // Stops at 100%. Past the goal the bar stands for the total instead.
    int fillW = (int)((barW - 4) * goal.share);
    if (fillW > 0) gfx.fillRect(left + 2, barY + 2, fillW, barH - 4, GxEPD_GREEN);

    // The black line is the goal once passed, before that where the fill should reach today.
    const int tickX = left + 2 + (int)((barW - 4) * goal.tick);
    if (goal.over) gfx.fillRect(tickX, barY + 2, left + barW - 2 - tickX, barH - 4, GxEPD_BLUE);
    if (goal.tick >= 0) gfx.fillRect(tickX - 1, barY - 5, 3, barH + 10, GxEPD_BLACK);

    const int x = drawText(gfx, small, left, doneTextY, goal.percent + " of goal", GxEPD_BLACK);
    drawText(gfx, small, x + 16, doneTextY, goal.rest, GxEPD_BLACK);
  }

  // ===== PERIOD STATS / LAST ROUTE =====
  int periodLabelY = doneTextY + sectionGap;
  int periodValueY = periodLabelY + labelToValue;

  int colGap = 14;
  int colW = (W - 2 * margin - 2 * colGap) / 3;
  int routeX = margin + 2 * (colW + colGap);

  static const char *const periodNames[] = {"period1", "period2"};
  const std::vector<Stat> period = shownPeriodStats(data);
  for (int i = 0; i < PERIOD_SLOTS; i++) {
    const int x = left + i * (colW + colGap);
    const int width = colW - innerPad + 8;
    const GFXfont &labelFont = fittingFont({&heading, &FreeSansBold12pt7b}, period[i].label, width);
    parts.begin({periodNames[i], x, periodLabelY - 30, width, 74});
    print(gfx, labelFont, accent, x, periodLabelY, period[i].label.c_str());
    drawValue(gfx, {{&value, &value, 7}}, x, periodValueY, width, period[i].value, period[i].unit, GxEPD_BLACK);
  }

  int routeTopY = periodLabelY - 32;
  int routeH = H - routeTopY - 30;
  parts.begin({"route", routeX + 2, routeTopY, colW - 2, routeH});
  print(gfx, heading, accent, routeX + innerPad, periodLabelY, "LAST ROUTE");
  const int titleAreaHeight = 45;
  drawRoute(gfx, data.route, routeX, routeTopY + titleAreaHeight, colW, routeH - titleAreaHeight);

  // ===== LATEST ACTIVITY PANEL =====
  int latestLabelY = periodValueY + sectionGap;
  int latestW = colW * 2 + colGap;

  std::string latest = "LATEST " + (knownSport(data.sport) ? upperCase(data.sport) : data.sport);
  parts.begin({"heading", left, latestLabelY - 30, latestW - innerPad, 40});
  print(gfx, heading, accent, left, latestLabelY, latest.c_str());

  int dateY = latestLabelY + labelToValue;
  const std::string &date = data.date.empty() ? data.note : data.date;
  parts.begin({"date", left, dateY - 22, latestW - innerPad, 30});
  print(gfx, value, GxEPD_BLACK, left, dateY, date.c_str());

  static const char *const latestNames[] = {"latest1", "latest2", "latest3"};
  const std::vector<Stat> stats = shownLatestStats(data);
  int statLabelY = dateY + headerGapSmall;
  const int step = (latestW - 2 * innerPad) / LATEST_SLOTS;
  for (int i = 0; i < LATEST_SLOTS; i++) {
    const int x = left + i * step;
    parts.begin({latestNames[i], x, statLabelY - 16, step - 8, headerGapSmall + 24});
    print(gfx, small, GxEPD_BLACK, x, statLabelY, stats[i].label.c_str());
    drawValue(gfx, {{&value, &value, 7}}, x, statLabelY + headerGapSmall, step - 8, stats[i].value, stats[i].unit,
              GxEPD_BLACK);
  }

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

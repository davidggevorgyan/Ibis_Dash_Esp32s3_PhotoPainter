#include <GxEPD2.h>

#include <algorithm>
#include <cmath>

#include "dashboard_fonts.h"
#include "layout_year.h"
#include "layouts.h"

static const uint16_t K = GxEPD_BLACK, W = GxEPD_WHITE, R = GxEPD_RED, G = GxEPD_GREEN;

// The plot of the year adding up.
static const int LEFT = 66, RIGHT = 510, TOP = 174, BASE = 346;

static void drawBackground(Adafruit_GFX &gfx, const YearTheme &theme) {
  gfx.fillScreen(GxEPD_WHITE);
  fillPaint(gfx, theme.banner, 0, 0, 800, 56);
  fillPaint(gfx, theme.strip, 0, 56, 800, 4);
  fillPaint(gfx, theme.rule, 528, 72, 2, 392);
  fillPaint(gfx, theme.rule, 24, 382, 486, 2);
}

// The total with the goal beside it.
static void drawTotal(Adafruit_GFX &gfx, const DashboardData &data, const YearTheme &theme, Parts &parts) {
  const GoalView goal = goalView(data);
  const GFXfont &font = fittingFont({&fontDistance, &fontMedium, &fontValue}, goal.total, 260);
  const int side = std::max(textWidth(font, goal.total) + 52, 200), room = 516 - side;

  parts.begin({"total", 20, 64, side - 28, 100});
  drawText(gfx, font, 24, 146, goal.total, K);

  if (data.goal > 0) {
    parts.begin({"progress", side, 68, 520 - side, 92});
    drawFirstFitting(gfx, {&fontUnit, &fontText, &fontLabel}, {"of " + goal.goal}, side, 96, room, K);
    if (!goal.rest.empty()) {
      drawFirstFitting(gfx, {&fontText, &fontLabel}, {goal.percent + " of goal  -  " + goal.rest, goal.rest}, side, 124,
                       room, K);
    }
    const GoalNumbers g = goalNumbers(data);
    if (data.target >= 0 && g.total >= 0) {
      const float gap = g.total - g.goal * data.target;
      const bool ahead = gap >= 0;
      const float size = data.goalType == "count" ? std::round(std::fabs(gap)) : std::fabs(gap);
      drawFirstFitting(gfx, {&fontText, &fontLabel},
                       {goalAmount(data, size, !ahead) + (ahead ? " ahead of pace" : " behind pace")}, side, 150, room,
                       ahead ? G : R);
    }
  }
  parts.end();
}

// Three pixels thick.
static void stroke(Adafruit_GFX &gfx, float x0, float y0, float x1, float y1, uint16_t color) {
  const int steps = std::max({(int)std::ceil(std::fabs(x1 - x0)), (int)std::ceil(std::fabs(y1 - y0)), 1});
  for (int i = 0; i <= steps; i++) {
    gfx.fillRect(lroundf(x0 + (x1 - x0) * i / steps) - 1, lroundf(y0 + (y1 - y0) * i / steps) - 1, 3, 3, color);
  }
}

static void drawDot(Adafruit_GFX &gfx, int x, int y, int radius, uint16_t color) {
  for (int dy = -radius; dy <= radius; dy++) {
    for (int dx = -radius; dx <= radius; dx++) {
      // Kept clear of the labels on either side.
      if (dx * dx + dy * dy <= radius * radius && x + dx >= 60 && y + dy <= 352) gfx.drawPixel(x + dx, y + dy, color);
    }
  }
}

// 0, 500, 2.5k, 1M
static std::string axisText(float value, float most) {
  char text[16];
  if (value >= 1e6f) snprintf(text, sizeof(text), "%gM", value / 1e6);
  else if (most >= 10000 && value > 0) snprintf(text, sizeof(text), "%gk", value / 1000.0);
  else snprintf(text, sizeof(text), "%g", (double)value);
  return text;
}

// The year adding up against the goal pace.
static void drawChart(Adafruit_GFX &gfx, const DashboardData &data, const YearTheme &theme, Parts &parts,
                      const std::vector<float> &values) {
  const int days = daysInYear(data.log.year), today = std::min(chartDay(data), days - 1);
  const GoalNumbers g = goalNumbers(data);
  std::vector<float> sums(today + 1);
  float sum = 0;
  for (int i = 0; i <= today; i++) sums[i] = sum += values[i];

  float most = std::max({g.goal, g.total, sum}) * 1.04f;
  if (!(most >= 1)) most = 1;
  auto px = [&](int day) { return LEFT + day / (float)(days - 1) * (RIGHT - LEFT); };
  auto py = [&](float value) { return BASE - value / most * (BASE - TOP); };

  parts.begin({"chart", 8, 164, 516, 210});
  const float rough = most / 4.5f, power = powf(10, std::floor(log10f(rough)));
  float step = 10 * power;
  for (float n : {1.0f, 2.0f, 2.5f, 5.0f}) {
    if (n * power >= rough) {
      step = n * power;
      break;
    }
  }
  for (int i = 0; i * step <= most; i++) {
    const int y = lroundf(py(i * step));
    for (int x = LEFT; x < RIGHT; x += 6) gfx.drawFastHLine(x, y, 2, K);
    drawRight(gfx, fontLabel, 56, y + 6, axisText(i * step, most), K);
  }

  const int peak = lroundf(py(sum)), last = lroundf(px(today));
  for (int x = LEFT, day = 0; x <= last; x++) {
    while (day < today && px(day + 1) <= x) day++;
    float value = sums[day];
    if (day < today) value += (sums[day + 1] - value) * std::max(x - px(day), 0.0f) / (px(day + 1) - px(day));
    const int y = lroundf(py(value));
    fillPaint(gfx, theme.area, x, y, 1, BASE - y, peak, BASE);
  }
  float x = LEFT, y = BASE;
  for (int day = 0; day <= today; day++) {
    stroke(gfx, x, y, px(day), py(sums[day]), theme.line);
    x = px(day);
    y = py(sums[day]);
  }

  if (data.goal > 0) {
    const float dx = RIGHT - LEFT, dy = py(g.goal) - BASE, length = std::sqrt(dx * dx + dy * dy);
    for (int at = 0; at <= length; at++) {
      if (at % 16 < 8) gfx.fillRect(lroundf(LEFT + dx * at / length), lroundf(BASE + dy * at / length), 2, 2, K);
    }
  }
  drawDot(gfx, lroundf(x), lroundf(y), 13, theme.dot);
  drawDot(gfx, lroundf(x), lroundf(y), 9, theme.dotCentre);

  static const char *const MONTHS[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                       "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  for (int i = 0; i < 12; i++) drawText(gfx, fontLabel, LEFT + i * 37, 368, MONTHS[i], K);
  parts.end();
}

static void drawWeeks(Adafruit_GFX &gfx, const DashboardData &data, const YearTheme &theme, Parts &parts,
                      const std::vector<float> &values) {
  const std::vector<float> weeks = weekSums(values, data.log.year);
  const float top = *std::max_element(weeks.begin(), weeks.end());
  const std::string what = data.goalType == "time" ? "HOURS"
                         : data.goalType == "count" ? (knownSport(data.sport) ? upperCase(data.sport) + "S" : "ACTIVITIES")
                         : data.goalType == "elevation" ? "CLIMB"
                         : data.miles ? "MILES" : "KM";

  parts.begin({"weekly", 8, 388, 512, 84});
  drawText(gfx, fontLabel, 24, 406, "WEEKLY " + what, theme.head, 2);
  drawRight(gfx, fontLabel, 510, 406, "Best week " + goalAmount(data, std::round(top), false), K);
  for (size_t i = 0; i < weeks.size(); i++) {
    const int height = top > 0 ? lroundf(weeks[i] / top * 50) : 0;
    fillPaint(gfx, theme.bars, 24 + (int)(i * 9.2f), 466 - height, 7, height, 416, 466);
  }
  parts.end();
}

void drawLedger(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  const YearTheme theme = ledgerTheme(data.color);
  drawBackground(gfx, theme);
  drawYearHeader(gfx, data, parts, true);

  const std::vector<float> values = dayValues(data, data.log);
  drawTotal(gfx, data, theme, parts);
  drawChart(gfx, data, theme, parts, values);
  drawWeeks(gfx, data, theme, parts, values);

  const std::vector<std::string> blocks = statsToShow(BLOCKS, data.blocks, data.sport, "");
  for (size_t i = 0; i < std::min(blocks.size(), LEDGER_BLOCKS); i++) {
    const int y = 96 + i * 196;
    parts.begin({i ? "block2" : "block1", 548, y - 22, 228, 196});
    drawBlock(gfx, data, theme, blocks[i], y, 56);
    parts.end();
  }
}

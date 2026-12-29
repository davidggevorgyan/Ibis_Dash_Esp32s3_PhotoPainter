#include <GxEPD2.h>

#include <algorithm>
#include <cmath>

#include "dashboard_fonts.h"
#include "layout_year.h"
#include "layouts.h"

static const uint16_t K = GxEPD_BLACK, R = GxEPD_RED, G = GxEPD_GREEN;

static const char *const MONTHS[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                     "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

static void drawBackground(Adafruit_GFX &gfx, const YearTheme &theme) {
  gfx.fillScreen(GxEPD_WHITE);
  fillPaint(gfx, theme.strip, 0, 52, 800, 6);
  fillPaint(gfx, theme.rule, 24, 334, 752, 2);
  fillPaint(gfx, theme.rule, 524, 348, 2, 120);
}

// A number with its name under it, the column-th of four.
static void drawNumber(Adafruit_GFX &gfx, const std::vector<std::string> &values, int column) {
  drawFirstFitting(gfx, {&fontValue, &fontUnit, &fontText}, values, 24 + column * 196, 102, 180, K);
}

static void drawName(Adafruit_GFX &gfx, const std::vector<std::string> &names, int column, uint16_t color) {
  const int x = 24 + column * 196;
  for (const std::string &name : names) {
    if (textWidth(fontLabel, name, 2) <= 184) return (void)drawText(gfx, fontLabel, x, 136, name, color, 2);
  }
  drawFirstFitting(gfx, {&fontLabel}, names, x, 136, 184, color);
}

// The goal first, then two totals it does not already show and the longest streak.
static void drawStats(Adafruit_GFX &gfx, const DashboardData &data, const YearTheme &theme, Parts &parts) {
  const GoalView goal = goalView(data);
  const GoalNumbers g = goalNumbers(data);
  parts.begin({"total", 24, 64, 188, 50});
  drawNumber(gfx, {goal.total + " " + goal.unit, goal.total}, 0);

  parts.begin({data.goal > 0 ? "progress" : "heading", 20, 116, 188, 26});
  if (data.goal > 0 && data.target >= 0 && g.total >= 0) {
    const float gap = g.total - g.goal * data.target;
    const bool ahead = gap >= 0;
    const float size = data.goalType == "count" ? std::round(std::fabs(gap)) : std::fabs(gap);
    const std::string amount = upperCase(goalAmount(data, size, !ahead)), way = ahead ? " AHEAD" : " BEHIND";
    drawName(gfx, {amount + way, amount.substr(0, amount.find(' ')) + way}, 0, ahead ? G : R);
  } else if (data.goal > 0) {
    drawName(gfx, {goal.percent + " OF GOAL"}, 0, theme.head);
  } else {
    drawName(gfx, {goal.label}, 0, theme.head);
  }

  int column = 1;
  for (const char *type : {"count", "time", "distance"}) {
    if (data.goalType == type || column > 2) continue;
    const std::string id = type;
    std::string value, name;
    if (id == "count") {
      value = numberText(data.totals.count, 0, 999999);
      name = activitiesLabel(data.sport);
    } else if (id == "time") {
      const float hours = data.totals.hours;
      value = hours >= 0 && hours <= 8784 ? formatTotal(hours) + " h" : "--";
      name = "TIME";
    } else {
      const Stat distance = periodStat("distance", data);
      value = distance.unit.empty() ? distance.value : distance.value + " " + distance.unit;
      name = "DISTANCE";
    }
    static const char *const PARTS[] = {"stat2", "stat3"};
    parts.begin({PARTS[column - 1], 24 + column * 196, 64, 188, 80});
    drawNumber(gfx, {value}, column);
    drawName(gfx, {name}, column, theme.head);
    column++;
  }

  const int streak = longestStreak(data.log);
  parts.begin({"stat4", 612, 64, 188, 80});
  drawNumber(gfx, {std::to_string(streak) + (streak == 1 ? " day" : " days")}, 3);
  drawName(gfx, {"LONGEST STREAK"}, 3, theme.head);
  parts.end();
}

// Every day of the year, darker the more time it has.
static void drawCalendar(Adafruit_GFX &gfx, const DashboardData &data, const YearTheme &theme, Parts &parts) {
  const int year = data.log.year, offset = firstWeekday(year), today = std::min(chartDay(data), daysInYear(year) - 1);

  parts.begin({"calendar", 16, 150, 784, 146});
  for (int month = 0, day = 0; month < 12; day += daysInMonth(year, month++)) {
    drawText(gfx, fontLabel, 42 + (day + offset) / 7 * 14, 166, MONTHS[month], K);
  }
  static const char *const DAYS[] = {"M", "W", "F", "S"};
  for (int i = 0; i < 4; i++) drawText(gfx, fontLabel, 20, 188 + i * 34, DAYS[i], K);
  for (int i = 0; i <= today; i++) {
    const int slot = i + offset;
    fillPaint(gfx, theme.shades[heatLevel(data.log.day(i))], 42 + slot / 7 * 14, 174 + slot % 7 * 17, 12, 15);
  }

  parts.begin({"legend", 24, 298, 760, 26});
  drawText(gfx, fontLabel, 42, 318, "TIME PER DAY", theme.head, textWidth(fontLabel, "TIME PER DAY", 2) <= 140 ? 2 : 0);
  static const char *const NAMES[] = {"Rest", "Under 40 min", "40-60 min", "60-90 min", "90 min +"};
  static const int AT[] = {190, 270, 408, 522, 636};
  for (int i = 0; i < 5; i++) {
    fillPaint(gfx, theme.shades[i], AT[i], 303, 16, 16);
    drawText(gfx, fontLabel, AT[i] + 24, 318, NAMES[i], K);
  }
  parts.end();
}

// Room for four characters above a bar.
static std::string barText(float value) {
  char text[16];
  if (value < 999.5f) snprintf(text, sizeof(text), "%.0f", (double)value);
  else if (value < 9950) snprintf(text, sizeof(text), "%.1fk", value / 1000.0);
  else if (value < 999500) snprintf(text, sizeof(text), "%.0fk", value / 1000.0);
  else snprintf(text, sizeof(text), "%.0fM", value / 1e6);
  return text;
}

static void drawMonths(Adafruit_GFX &gfx, const DashboardData &data, const YearTheme &theme, Parts &parts) {
  const std::vector<float> months = monthSums(dayValues(data, data.log), data.log.year);
  const float top = *std::max_element(months.begin(), months.end());
  const std::string what = data.goalType == "time" ? "HOURS"
                         : data.goalType == "count" ? (knownSport(data.sport) ? upperCase(data.sport) + "S" : "ACTIVITIES")
                         : data.goalType == "elevation" ? (data.miles ? "FEET CLIMBED" : "METRES CLIMBED")
                         : data.miles ? "MILES" : "KM";
  int month = 0;
  for (int day = chartDay(data); month < 11 && day >= daysInMonth(data.log.year, month); month++) {
    day -= daysInMonth(data.log.year, month);
  }

  parts.begin({"monthly", 20, 344, 496, 130});
  drawText(gfx, fontLabel, 24, 360, what + " PER MONTH", theme.head, 2);
  for (int i = 0; i < 12; i++) {
    const int x = 24 + i * 40, height = top > 0 ? lroundf(months[i] / top * 62) : 0;
    fillPaint(gfx, theme.bars, x + 4, 448 - height, 30, height, 386, 448);
    if (i <= month) drawCentred(gfx, fontLabel, x + 19, 442 - height, barText(months[i]), K);
    drawCentred(gfx, fontLabel, x + 19, 468, std::string(1, MONTHS[i][0]), K);
  }
  parts.end();
}

void drawHeatmap(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts) {
  const YearTheme theme = heatTheme(data.color);
  drawBackground(gfx, theme);
  drawYearHeader(gfx, data, parts, false);
  drawStats(gfx, data, theme, parts);
  drawCalendar(gfx, data, theme, parts);
  drawMonths(gfx, data, theme, parts);

  const std::vector<std::string> blocks = statsToShow(BLOCKS, data.blocks, data.sport, "");
  if (!blocks.empty()) {
    parts.begin({"block1", 548, 340, 228, 132});
    drawBlock(gfx, data, theme, blocks[0], 360, 34);
    parts.end();
  }
}

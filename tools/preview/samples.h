// Sample data for the pictures in build/preview/.
#pragma once
#include <GxEPD2.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "dashboard.h"

// A made-up year up to today that adds up to the totals, the same every time.
static YearLog sampleLog(const DashboardData &data) {
  YearLog log;
  log.year = 2026;
  const int count = std::min(data.totals.count, data.today + 1);
  if (count <= 0) return log;
  auto noise = [](int i) { return (i * 7919 % 101) / 101.0f; };

  std::vector<std::pair<float, int>> scores;  // the days with an activity are the highest
  for (int i = 0; i <= data.today; i++) {
    const int weekday = (i + firstWeekday(log.year)) % 7;
    const bool habit = weekday == 1 || weekday == 3 || weekday == 6;
    scores.push_back({i >= 250 && i < 273 ? 9 : noise(i) * 0.7f + habit, i});
  }
  std::sort(scores.rbegin(), scores.rend());

  std::vector<std::pair<int, float>> chosen;  // day and how long compared to the others
  float all = 0;
  for (int i = 0; i < count; i++) {
    const int day = scores[i].second;
    const bool sunday = (day + firstWeekday(log.year)) % 7 == 6;
    const float size = (0.6f + noise(day + 17) * 0.8f) * (sunday ? 1.8f : 1);
    chosen.push_back({day, size});
    all += size;
  }
  for (const auto &activity : chosen) {
    int day = activity.first, month = 0;
    for (; day >= daysInMonth(log.year, month); month++) day -= daysInMonth(log.year, month);
    char date[16];
    snprintf(date, sizeof(date), "%d-%02d-%02d", log.year, month + 1, day + 1);
    const float share = activity.second / all;
    log.add(date, data.totals.distance * share, data.totals.hours * share * 3600,
            std::max(data.totals.elevation, 0.0f) * share, false);
  }
  log.bestKm = 10;
  log.bestSeconds = 2710;
  return log;
}

static DashboardData typical() {
  DashboardData data;
  data.title = dashboardTitle("", "Morning Run", 0, 2026, 12, 52);
  data.sport = "Run";
  data.goal = 2400;
  const PeriodDay today = periodDay(0, 2026, 12, 24, 357, 4);
  data.target = today.share();
  data.daysLeft = today.left();
  data.totals.distance = 2100;
  data.totals.hours = 182.67f;
  data.totals.count = 196;
  data.totals.elevation = 18420;
  data.totals.work = 0;
  data.date = formatDate("2026-12-24", DATE_FORMATS[0]);
  data.latest.distance = 8.09f;
  data.latest.seconds = 2495;
  data.latest.speed = 11.67f;
  data.latest.maxSpeed = 16.2f;
  data.latest.elevation = 64;
  data.latest.heartRate = 152;
  data.latest.cadence = 88;
  data.status = "Updated: " + formatDate("2026-12-26", DATE_FORMATS[0]);
  for (int i = 0; i <= 120; i++) {
    float a = i * 6.2831853f / 120, r = 1 + 0.18f * sinf(5 * a);
    data.route.push_back({52.0f + 0.01f * r * sinf(a), 4.0f + 0.016f * r * cosf(a)});
  }
  data.today = 357;
  data.lastDate = "2026-12-24";
  data.shoes = {{"Pegasus 41", 612, 800}, {"Endorphin Speed 3", 530, 600}, {"Trail Glove", 120, 800}};
  data.log = sampleLog(data);
  return data;
}

struct Case {
  std::string suffix;  // "" is the typical screen, also used as the settings thumbnail
  DashboardData data;
};

static std::vector<Case> cases() {
  DashboardData passed = typical();
  passed.totals.distance = 2520;

  DashboardData empty = typical();
  empty.title = dashboardTitle("", "", 0, 0, 0, 0);
  empty.totals = Totals();
  empty.latest = Latest();
  empty.target = -1;
  empty.daysLeft = 0;
  empty.date = "";
  empty.note = "No activities yet";
  empty.route.clear();

  DashboardData longText = typical();
  const char *title = "Sunday long rides around the whole lake and back again";
  longText.title = dashboardTitle(title, "", 0, 2026, 12, 52);
  longText.sport = "Ride";
  longText.goal = 10000;
  longText.totals.distance = 12345.6f;
  longText.totals.hours = 1234.5f;
  longText.totals.count = 999;
  longText.latest.distance = 212.4f;
  longText.latest.seconds = 38000;
  longText.latest.speed = 20.1f;

  DashboardData time = typical();
  time.goalType = "time";
  time.goal = 200;
  time.periodStats = {"elevation", "avg_pace"};
  time.latestStats = {"duration", "heart_rate", "elevation"};

  DashboardData count = typical();
  count.goalType = "count";
  count.goal = 220;
  count.periodStats = {"distance", "weekly"};
  count.latestStats = {"pace", "distance", "duration"};

  DashboardData climb = longText;
  climb.goalType = "elevation";
  climb.goal = 60000;
  climb.miles = true;
  climb.totals.elevation = 51234;
  climb.totals.work = 412345;
  climb.periodStats = {"distance", "work"};
  climb.latest.elevation = 2140;
  climb.latest.power = 184;
  climb.latest.powerMeter = true;
  climb.latestStats = {"elevation", "avg_power", "pace"};

  DashboardData swim = typical();
  swim.sport = "Swim";
  swim.goal = 150;
  swim.totals.distance = 96.4f;
  swim.totals.hours = 33.2f;
  swim.totals.count = 61;
  swim.latest = Latest();
  swim.latest.distance = 2.1f;
  swim.latest.seconds = 2610;
  swim.periodStats = {"count", "avg_pace"};
  swim.route.clear();

  DashboardData low = typical();
  low.lowBattery = true;
  low.status = "Battery: 12%";
  low.statusColor = GxEPD_RED;

  DashboardData miles = typical();
  miles.miles = true;
  DashboardData milesPassed = passed;
  milesPassed.miles = true;
  DashboardData milesRide = longText;
  milesRide.miles = true;

  empty.lastDate = "";
  empty.shoes.clear();

  std::vector<Case> all = {{"", typical()},       {"goal_passed", passed},        {"empty", empty},
                           {"long_text", longText}, {"low_battery", low},         {"miles", miles},
                           {"miles_passed", milesPassed}, {"miles_ride", milesRide},
                           {"goal_time", time},     {"goal_count", count},         {"goal_climb", climb},
                           {"swim", swim}};
  for (Case &c : all) c.data.log = sampleLog(c.data);
  return all;
}

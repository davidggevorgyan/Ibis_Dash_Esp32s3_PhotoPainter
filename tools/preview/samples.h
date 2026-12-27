// Sample data for the pictures in build/preview/.
#pragma once
#include <GxEPD2.h>

#include <cmath>
#include <string>
#include <vector>

#include "dashboard.h"

static DashboardData typical() {
  DashboardData data;
  data.title = dashboardTitle("", "Morning Run", 0, 2026, 12, 52);
  data.sport = "Run";
  data.distance = 2100;
  data.goal = 2400;
  data.target = targetShare(0, 2026, 12, 24, 357, 4);
  data.hours = 182.67f;
  data.count = 196;
  data.date = formatDate("2026-12-24", DATE_FORMATS[0]);
  data.lastDistance = 8.09f;
  data.lastSeconds = 2495;
  data.status = "Updated: " + formatDate("2026-12-26", DATE_FORMATS[0]);
  for (int i = 0; i <= 120; i++) {
    float a = i * 6.2831853f / 120, r = 1 + 0.18f * sinf(5 * a);
    data.route.push_back({52.0f + 0.01f * r * sinf(a), 4.0f + 0.016f * r * cosf(a)});
  }
  return data;
}

struct Case {
  std::string suffix;  // "" is the typical screen, also used as the settings thumbnail
  DashboardData data;
};

static std::vector<Case> cases() {
  DashboardData passed = typical();
  passed.distance = 2520;

  DashboardData empty = typical();
  empty.title = dashboardTitle("", "", 0, 0, 0, 0);
  empty.distance = empty.hours = empty.lastDistance = 0;
  empty.count = empty.lastSeconds = 0;
  empty.target = -1;
  empty.date = "";
  empty.note = "No activities yet";
  empty.route.clear();

  DashboardData longText = typical();
  const char *title = "Sunday long rides around the whole lake and back again";
  longText.title = dashboardTitle(title, "", 0, 2026, 12, 52);
  longText.sport = "Ride";
  longText.distance = 12345.6f;
  longText.goal = 10000;
  longText.hours = 1234.5f;
  longText.count = 999;
  longText.lastDistance = 212.4f;
  longText.lastSeconds = 38000;
  longText.lastSpeed = 20.1f;

  DashboardData low = typical();
  low.lowBattery = true;
  low.status = "Battery: 12%";
  low.statusColor = GxEPD_RED;

  DashboardData miles = typical();
  miles.useMiles();
  DashboardData milesPassed = passed;
  milesPassed.useMiles();
  DashboardData milesRide = longText;
  milesRide.useMiles();

  return {{"", typical()},       {"goal_passed", passed},        {"empty", empty},
          {"long_text", longText}, {"low_battery", low},         {"miles", miles},
          {"miles_passed", milesPassed}, {"miles_ride", milesRide}};
}

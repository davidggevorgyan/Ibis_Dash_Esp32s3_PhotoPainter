#pragma once
#include <Adafruit_GFX.h>

#include <string>
#include <vector>

#include "dashboard_logic.h"

// Everything a layout can show.
struct DashboardData {
  std::string title;
  std::string classicHeader;  // Classic's header, with the user's name
  std::string sport;          // Strava type: Run, Ride, Swim, Hike or Walk
  float km = 0;
  float goalKm = 0;
  float target = -1;  // share of the goal due by today; -1 = clock unknown
  float hours = 0;
  int count = 0;

  std::string date;  // latest activity, "2026-12-24"
  std::string note;  // shown instead of the date when there is none
  float lastKm = 0;  // 0 = no latest activity
  int lastSeconds = 0;
  float lastSpeedKph = 0;
  std::vector<Point> route;

  std::string status;
  uint16_t statusColor = 0;
  bool lowBattery = false;
};

// Draws with the layout of that id. Only draws, so it can run once per page of the display buffer.
void dashboardDraw(Adafruit_GFX &gfx, const DashboardData &data, const std::string &layout);

#pragma once
#include <Adafruit_GFX.h>

#include <string>
#include <vector>

#include "dashboard_logic.h"
#include "draw_helpers.h"

// Everything a layout can show. Distances come with their unit, see Distances.
struct DashboardData : Distances {
  std::string title;  // the header
  std::string sport;  // Strava type: Run, Ride, Swim, Hike or Walk
  float target = -1;  // share of the goal due by today; -1 = clock unknown
  float hours = 0;
  int count = 0;

  std::string date;  // of the latest activity, ready to draw, see formatDate()
  std::string note;  // shown instead of the date when there is none
  int lastSeconds = 0;
  std::vector<Point> route;

  std::string status;
  uint16_t statusColor = 0;
  bool lowBattery = false;
};

// Draws with the layout of that id. Only draws, so it can run once per page of the display buffer.
void dashboardDraw(Adafruit_GFX &gfx, const DashboardData &data, const std::string &layout, Parts &parts);
void dashboardDraw(Adafruit_GFX &gfx, const DashboardData &data, const std::string &layout);

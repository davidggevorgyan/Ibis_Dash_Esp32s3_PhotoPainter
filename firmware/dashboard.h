#pragma once
#include <Adafruit_GFX.h>

#include <string>
#include <vector>

#include "draw_helpers.h"
#include "stat_logic.h"
#include "year_logic.h"

// Everything a layout can show. goalView(), shownPeriodStats() and shownLatestStats() give the
// goal and the numbers the user chose, ready to draw.
struct DashboardData : Numbers {
  std::string title;  // the header

  std::string date;  // of the latest activity, ready to draw, see formatDate()
  std::string note;  // shown instead of the date when there is none
  std::vector<Point> route;

  // For Ledger and Heatmap.
  std::string color;  // id from layout_logic.h; "" for the default
  std::vector<std::string> blocks = {"last", "totals"};  // ids from stat_logic.h; Heatmap has only the first
  YearLog log;
  int today = -1;  // day of that year, from 0; -1 = clock unknown
  std::string lastDate;  // of the latest activity, "2026-12-24"
  std::vector<Shoe> shoes;

  std::string status;
  uint16_t statusColor = 0;
  bool lowBattery = false;
};

// Draws with the layout of that id. Only draws, so it can run once per page of the display buffer.
void dashboardDraw(Adafruit_GFX &gfx, const DashboardData &data, const std::string &layout, Parts &parts);
void dashboardDraw(Adafruit_GFX &gfx, const DashboardData &data, const std::string &layout);

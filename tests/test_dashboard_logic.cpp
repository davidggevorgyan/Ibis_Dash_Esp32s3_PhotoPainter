#include <cassert>
#include <cstdio>

#include "dashboard_logic.h"
#include "layout_logic.h"

int main() {
  assert(formatTotalKm(0) == "0.0");
  assert(formatTotalKm(42.46f) == "42.4");
  assert(formatTotalKm(99.97f) == "99.9");
  assert(formatTotalKm(2099.6f) == "2,099");  // never rounds up to a goal not reached
  assert(formatTotalKm(12345.0f) == "12,345");

  GoalText goal = goalText(2100, 2400);
  assert(goal.done == "87.5% of 2,400 km" && goal.rest == "300 km to go");
  goal = goalText(2520, 2400);
  assert(goal.done == "105.0% of 2,400 km" && goal.rest == "120 km over");
  assert(goalText(2399.5f, 2400).rest == "0.5 km to go");
  assert(goalText(100, 0).done.empty());

  assert(formatHours(182.0f + 40.0f / 60) == "182:40");
  assert(formatDuration(2495) == "41:35");
  assert(formatDuration(3755) == "1:02:35");
  assert(formatPace(2495, 8.09f) == "5:08");
  assert(formatPace(100, 0) == "--");

  assert(formatActivityDate("2026-12-24") == "THU 24 DEC");
  assert(formatActivityDate("2028-02-29") == "TUE 29 FEB");
  assert(formatActivityDate("24 December") == "24 DECEMBER");  // saved by older firmware
  assert(formatActivityDate("").empty());

  assert(dashboardTitle("My year", 0, 2026, 12, 52) == "MY YEAR");
  assert(dashboardTitle("", 0, 2026, 12, 52) == "THE 2026 SEASON");
  assert(dashboardTitle("", 1, 2026, 12, 52) == "DECEMBER 2026");
  assert(dashboardTitle("", 2, 2026, 12, 52) == "WEEK 52 OF 2026");
  assert(dashboardTitle("", 0, 0, 0, 0) == "STRAVA STATS");  // no clock yet

  assert(classicTitle("My run", "Ann", 0, 2026, 12, 52) == "My run");
  assert(classicTitle("", "Ann", 0, 2026, 12, 52) == "Ann's Strava Stats 2026");
  assert(classicTitle("", "", 1, 2026, 2, 7) == "Strava Stats February");
  assert(classicTitle("", "", 2, 2026, 5, 21) == "Strava Stats Week 21");

  assert(targetShare(0, 2026, 12, 31, 364, 4) == 1.0f);
  assert(targetShare(0, 2028, 12, 30, 364, 6) < 1.0f);  // leap year
  assert(targetShare(1, 2028, 2, 29, 59, 2) == 1.0f);
  assert(targetShare(1, 2026, 4, 15, 104, 3) == 0.5f);
  assert(targetShare(2, 2026, 12, 21, 354, 1) == 1 / 7.0f);  // Monday
  assert(targetShare(2, 2026, 12, 27, 360, 0) == 1.0f);      // Sunday

  assert(overGoal(2520, 2400));
  assert(!overGoal(2400, 2400) && !overGoal(2399, 2400) && !overGoal(10, 0));

  assert(layoutIndex("classic") == 0);
  assert(layoutIndex("editorial") == 1);
  assert(layoutIndex("") == 0 && layoutIndex("bento") == 0);
  assert(validLayout("editorial") && !validLayout("") && !validLayout("Editorial"));

  std::vector<Point> points = decodePolyline("_p~iF~ps|U_ulLnnqC_mqNvxq`@");
  assert(points.size() == 3);
  assert(points[2].lat > 43.25f && points[2].lat < 43.26f);
  assert(decodePolyline("_p~iF~ps|U_ulL").size() == 1);  // cut short

  std::puts("dashboard logic tests passed");
}

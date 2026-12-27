#include <cassert>
#include <cstdio>

#include "dashboard_logic.h"
#include "layout_logic.h"

int main() {
  assert(formatTotal(0) == "0.0");
  assert(formatTotal(42.46f) == "42.4");
  assert(formatTotal(99.97f) == "99.9");
  assert(formatTotal(2099.6f) == "2,099");  // never rounds up to a goal not reached
  assert(formatTotal(12345.0f) == "12,345");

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

  assert(formatDate("2026-12-24", "dmy") == "THU 24 DEC");
  assert(formatDate("2026-12-24", "mdy") == "THU DEC 24");
  assert(formatDate("2026-12-24", "dmyn") == "24/12/2026");
  assert(formatDate("2026-12-24", "mdyn") == "12/24/2026");
  assert(formatDate("2026-12-24", "iso") == "2026-12-24");
  assert(formatDate("2026-12-24", "") == "THU 24 DEC");
  assert(formatDate("2028-02-29", "dmy") == "TUE 29 FEB");
  assert(formatDate("2026-01-05", "mdy") == "MON JAN 5" && formatDate("2026-01-05", "dmyn") == "05/01/2026");
  for (const char *format : DATE_FORMATS) {
    assert(validDateFormat(format));
    for (const char *other : {"", "Never", "24 December", "2026-13-24", "2026-12-24T10:00", "26-12-26"}) {
      assert(formatDate(other, format) == other);
    }
  }
  assert(!validDateFormat("") && !validDateFormat("DMY"));

  assert(savedDate("24-12-26") == "2026-12-24");  // saved by older firmware
  assert(savedDate("2026-12-24") == "2026-12-24");
  assert(savedDate("").empty() && savedDate("Never") == "Never");

  assert(dashboardTitle("My year", "Morning Run", 0, 2026, 12, 52) == "My year");
  assert(dashboardTitle("", "Morning Run", 0, 2026, 12, 52) == "Morning Run");
  // The fonts draw basic Latin only.
  assert(dashboardTitle("", "\xF0\x9F\x8F\x83 Lake  loop \xF0\x9F\x94\xA5", 0, 2026, 12, 52) == "Lake loop");
  assert(dashboardTitle("", "\xD5\x8E\xD5\xA1\xD5\xA6\xD6\x84 - !", 0, 2026, 12, 52) == "THE 2026 SEASON");
  assert(dashboardTitle("\xF0\x9F\x94\xA5", "Morning Run", 0, 2026, 12, 52) == "Morning Run");
  assert(dashboardTitle("", "", 0, 2026, 12, 52) == "THE 2026 SEASON");
  assert(dashboardTitle("", "", 1, 2026, 12, 52) == "DECEMBER 2026");
  assert(dashboardTitle("", "", 2, 2026, 12, 52) == "WEEK 52 OF 2026");
  assert(dashboardTitle("", "", 0, 0, 0, 0) == "STRAVA STATS");  // no clock yet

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
  assert(layoutIndex("") == 0 && layoutIndex("no-such-layout") == 0);
  assert(validLayout("editorial") && !validLayout("") && !validLayout("Editorial"));

  std::vector<Point> points = decodePolyline("_p~iF~ps|U_ulLnnqC_mqNvxq`@");
  assert(points.size() == 3);
  assert(points[2].lat > 43.25f && points[2].lat < 43.26f);
  assert(decodePolyline("_p~iF~ps|U_ulL").size() == 1);  // cut short

  assert(activitiesLabel("Run") == "RUNS" && activitiesLabel("Yoga") == "ACTIVITIES");
  assert(progressDone(1200, 2400) == 0.5f && progressDone(3000, 2400) == 1.0f && progressDone(10, 0) == 0.0f);
  assert(progressTick(100, 200, 0.75f) == 0.75f);
  assert(progressTick(400, 200, 0.75f) == 0.5f);  // past the goal the line marks the goal
  assert(progressTick(100, 200, -1) < 0 && progressTick(100, 0, 0.5f) < 0);

  std::vector<Pixel> pixels = fitRoute({{0, 0}, {0, 0.001f}, {0.001f, 0.001f}}, 10, 20, 100, 100);
  assert(pixels.size() == 3);
  assert(pixels[0].x == 10 && pixels[0].y == 120 && pixels[2].x == 110 && pixels[2].y == 20);
  assert(fitRoute({{0, 0}}, 0, 0, 10, 10).empty());

  Distances metric;
  metric.distance = 1609.344f;
  metric.goal = 1000 * 1.609344f;
  metric.lastDistance = 8.04672f;
  metric.lastSpeed = 32.18688f;
  assert(std::string(metric.unit()) == "km" && std::string(metric.unitWord()) == "KILOMETRES");
  assert(std::string(metric.speedUnit()) == "km/h");

  Distances imperial = metric;
  imperial.useMiles();
  assert(std::string(imperial.unit()) == "mi" && std::string(imperial.unitWord()) == "MILES");
  assert(std::string(imperial.speedUnit()) == "mph");
  assert(formatTotal(imperial.distance) == "1,000");
  assert(imperial.goal == 1000.0f);  // no 999.999 left over from the stored kilometres
  assert(formatTotal(imperial.lastDistance) == "5.0");
  assert(std::fabs(imperial.lastSpeed - 20.0f) < 0.001f);
  assert(formatPace(2400, imperial.lastDistance) == "8:00");  // per mile

  goal = goalText(500, 1000, "mi");
  assert(goal.done == "50.0% of 1,000 mi" && goal.rest == "500 mi to go");
  assert(goalText(999.5f, 1000, "mi").rest == "0.5 mi to go");

  std::puts("dashboard logic tests passed");
}

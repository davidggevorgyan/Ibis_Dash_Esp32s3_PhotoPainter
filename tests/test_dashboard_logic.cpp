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

  assert(formatDuration(2495) == "41:35");
  assert(formatDuration(3755) == "1:02:35");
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

  assert(periodDay(0, 2026, 12, 31, 364, 4).share() == 1.0f);
  assert(periodDay(0, 2028, 12, 30, 364, 6).share() < 1.0f);  // leap year
  assert(periodDay(1, 2028, 2, 29, 59, 2).share() == 1.0f);
  assert(periodDay(1, 2026, 4, 15, 104, 3).share() == 0.5f);
  assert(periodDay(2, 2026, 12, 21, 354, 1).share() == 1 / 7.0f);  // Monday
  assert(periodDay(2, 2026, 12, 27, 360, 0).share() == 1.0f);      // Sunday
  assert(periodDay(0, 2026, 12, 24, 357, 4).left() == 8);          // counting today
  assert(periodDay(1, 2028, 2, 1, 31, 2).left() == 29);
  assert(periodDay(2, 2026, 12, 27, 360, 0).left() == 1);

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

  std::vector<Pixel> pixels = fitRoute({{0, 0}, {0, 0.001f}, {0.001f, 0.001f}}, 10, 20, 100, 100);
  assert(pixels.size() == 3);
  assert(pixels[0].x == 10 && pixels[0].y == 120 && pixels[2].x == 110 && pixels[2].y == 20);
  assert(fitRoute({{0, 0}}, 0, 0, 10, 10).empty());

  std::puts("dashboard logic tests passed");
}

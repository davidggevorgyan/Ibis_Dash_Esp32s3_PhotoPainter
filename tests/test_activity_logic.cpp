#include <cassert>
#include <cstdio>
#include "activity_logic.h"

static Activity activity(const char *type, const char *name, float metres, int seconds) {
  Activity a;
  a.type = type;
  a.name = name;
  a.start = "2026-12-24T08:00:00Z";
  a.distance = metres;
  a.movingTime = seconds;
  return a;
}

int main() {
  assert(sportMatches("Ride", "VirtualRide") && sportMatches("Ride", "Velomobile"));
  assert(sportMatches("Run", "Run") && !sportMatches("Run", "Ride") && !sportMatches("Walk", "Hike"));

  // The first matching activity with sensible numbers is the latest one.
  PeriodSummary s;
  s.add(activity("Ride", "Commute", 5000, 900), "Run");
  s.add(activity("Run", "Broken", 0, 0), "Run");
  Activity good = activity("Run", "Morning", 10000, 3600);
  good.averageSpeed = 2.5f;
  good.elevation = 120;
  good.polyline = "abc";
  s.add(good, "Run");
  s.add(activity("Run", "Older", 5000, 1800), "Run");
  s.finish();
  assert(s.hasLatest && s.name == "Morning" && s.date == "2026-12-24" && s.polyline == "abc");
  assert(s.latest.distance == 10 && s.latest.seconds == 3600 && s.latest.speed == 9);
  assert(s.latest.maxSpeed == UNKNOWN && s.latest.elevation == 120);
  assert(s.totals.count == 2 && s.totals.distance == 15 && s.totals.hours == 1.5f && s.totals.elevation == 120);
  assert(s.totals.work == UNKNOWN);  // none of them reported any

  // Work is summed when any activity has it.
  PeriodSummary ride;
  Activity powered = activity("GravelRide", "", 20000, 3600);
  powered.kilojoules = 500;
  ride.add(powered, "Ride");
  ride.add(activity("Ride", "Easy", 10000, 3600), "Ride");
  ride.finish();
  assert(ride.totals.work == 500 && ride.name == "Untitled Ride");

  // Without sensible numbers there is a name, but no latest activity.
  PeriodSummary none;
  none.add(activity("Run", "Treadmill", 2000000, 60), "Run");
  none.finish();
  assert(!none.hasLatest && none.name == "Treadmill" && none.latest.distance == 0 && none.totals.count == 0);
  assert(none.totals.work == 0);

  std::puts("activity logic: all tests passed");
}

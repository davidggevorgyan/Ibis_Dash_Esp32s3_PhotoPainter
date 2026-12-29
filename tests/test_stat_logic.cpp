#include <cassert>
#include <cstdio>

#include "stat_logic.h"

static std::string text(const Stat &stat) {
  return stat.label + "|" + stat.value + (stat.unit.empty() ? "" : " " + stat.unit);
}

static bool is(const std::string &found, const std::string &expected) {
  if (found != expected) std::printf("found \"%s\", expected \"%s\"\n", found.c_str(), expected.c_str());
  return found == expected;
}

using Ids = std::vector<std::string>;

static Numbers typical() {
  Numbers n;
  n.goal = 2400;
  n.target = 0.75f;
  n.daysLeft = 56;
  n.totals.distance = 2100;
  n.totals.hours = 182.67f;
  n.totals.count = 196;
  n.totals.elevation = 18420;
  n.latest.distance = 8.09f;
  n.latest.seconds = 2495;
  n.latest.speed = 11.67f;
  return n;
}

static void goals() {
  Numbers n = typical();
  GoalView goal = goalView(n);
  assert(goal.label == "DISTANCE" && goal.total == "2,100" && goal.unit == "km");
  assert(goal.goal == "2,400 km" && goal.percent == "87.5%");
  assert(is(goal.done, "87.5% of 2,400 km") && is(goal.rest, "300 km to go"));
  assert(goal.share == 0.875f && goal.tick == 0.75f && !goal.over);
  assert(is(text(neededPerWeek(n)), "NEEDED / WEEK|37.5 km"));

  n.totals.distance = 2520;
  goal = goalView(n);
  assert(is(goal.done, "105.0% of 2,400 km") && is(goal.rest, "120 km over") && goal.over && goal.share == 1);
  assert(std::fabs(goal.tick - 2400 / 2520.0f) < 0.0001f);  // past the goal the line marks the goal
  assert(is(text(neededPerWeek(n)), "NEEDED / WEEK|0 km"));

  n.totals.distance = 2399.5f;  // not reached, so nothing says it is
  goal = goalView(n);
  assert(goal.total == "2,399" && is(goal.done, "99.9% of 2,400 km") && is(goal.rest, "0.5 km to go"));
  n.totals.distance = 2399.98f;
  goal = goalView(n);
  assert(is(goal.done, "99.9% of 2,400 km") && is(goal.rest, "0.1 km to go"));

  // A chosen number that becomes known has to redraw the screen, one that isn't shown doesn't.
  n = typical();
  n.latestStats = {"distance", "pace", "heart_rate"};
  n.latest.heartRate = UNKNOWN;
  std::string shown = shownNumbers(n);
  n.latest.heartRate = 152;
  assert(shownNumbers(n) != shown);
  shown = shownNumbers(n);
  n.latest.elevation += 100;
  assert(shownNumbers(n) == shown);

  n = typical();
  n.goal = 0;
  assert(goalView(n).done.empty() && goalView(n).tick < 0 && neededPerWeek(n).value == "--");
  n.goal = 1;
  assert(is(goalView(n).done, "210,000% of 1 km"));

  // Goals typed in miles and feet are kept in kilometres and metres and come back exactly.
  n = typical();
  n.miles = true;
  n.goal = 1000 * 1.609344f;
  n.totals.distance = 500 * 1.609344f;
  assert(is(goalView(n).done, "50.0% of 1,000 mi") && is(goalView(n).rest, "500 mi to go"));
  n.goal = 26.2f * 1.609344f;
  assert(is(goalView(n).done, "1,908% of 26.2 mi"));
  n.goalType = "elevation";
  n.goal = 100000 * 0.3048f;
  assert(is(goalView(n).total + " " + goalView(n).unit, "60,433 ft") && is(goalView(n).done, "60.4% of 100,000 ft"));

  n = typical();
  n.goalType = "elevation";
  n.goal = 20000;
  goal = goalView(n);
  assert(goal.label == "ELEVATION" && is(goal.rest, "1,580 m to go"));
  n.totals.elevation = UNKNOWN;
  goal = goalView(n);
  assert(goal.total == "--" && goal.rest.empty() && goal.share == 0 && neededPerWeek(n).value == "--");
  n.totals.elevation = 1000000;
  assert(goalView(n).total == "--");

  n = typical();
  n.goalType = "time";
  n.goal = 200;
  goal = goalView(n);
  assert(goal.label == "TIME" && goal.total == "182" && goal.unit == "h" && is(goal.rest, "17.4 h to go"));
  assert(is(text(neededPerWeek(n)), "NEEDED / WEEK|2h 10m"));
  n.totals.hours = 3.6f;
  assert(goalView(n).total == "3.6");

  n = typical();
  n.goalType = "count";
  n.goal = 197;
  goal = goalView(n);
  assert(goal.label == "ACTIVITIES" && goal.total == "196" && goal.unit == "runs");
  assert(is(goal.done, "99.4% of 197 runs") && is(goal.rest, "1 run to go"));
  n.totals.count = 180;
  assert(is(text(neededPerWeek(n)), "NEEDED / WEEK|3 runs"));  // rounded up, or the goal would be missed
  n.daysLeft = 3;
  assert(is(text(neededPerWeek(n)), "NEEDED / WEEK|17 runs"));  // the last week needs all of it
  n.daysLeft = 0;
  assert(neededPerWeek(n).value == "--");

  assert(goalTypeFor("elevation", "Run") == "elevation" && goalTypeFor("elevation", "Swim") == "distance");
  assert(goalTypeFor("steps", "Run") == "distance");
}

static void choices() {
  assert((parsePeriodStats("weekly,time") == Ids{"weekly", "time"}));
  for (const char *bad : {"", "time", "time,time", "time,pace", "time,", ",time", "time,count,distance", "Time,count"}) {
    assert(parsePeriodStats(bad).empty());
  }
  assert((parseLatestStats("cadence,pace,distance") == Ids{"cadence", "pace", "distance"}));
  assert(parseLatestStats("distance,pace,weekly").empty() && parseLatestStats("distance,pace").empty());

  // Blocks step in for each other like stats do, for sports without shoes or race times.
  assert((statsToShow(BLOCKS, {"shoes", "predict"}, "Run", "") == Ids{"shoes", "predict"}));
  assert((statsToShow(BLOCKS, {"shoes", "predict"}, "Walk", "") == Ids{"shoes", "last"}));
  assert((statsToShow(BLOCKS, {"shoes", "last"}, "Swim", "") == Ids{"totals", "last"}));
  assert((statsToShow(BLOCKS, {"predict", "shoes"}, "Ride", "") == Ids{"last", "totals"}));
  // A stat that does not apply makes room for the first one not shown yet.
  assert((statsToShow(PERIOD_STATS, {"count", "time"}, "Run", "count") == Ids{"distance", "time"}));
  assert((statsToShow(PERIOD_STATS, {"work", "elevation"}, "Swim", "distance") == Ids{"count", "time"}));
  assert((statsToShow(PERIOD_STATS, {"work", "elevation"}, "Ride", "distance") == Ids{"work", "elevation"}));
  assert((statsToShow(LATEST_STATS, {"max_power", "pace", "cadence"}, "Run", "") == Ids{"distance", "pace", "duration"}));
  assert((statsToShow(LATEST_STATS, {"elevation", "max_speed", "heart_rate"}, "Swim", "") ==
          Ids{"distance", "pace", "heart_rate"}));
}

static void periodStats() {
  Numbers n = typical();
  assert(is(text(periodStat("count", n)), "RUNS|196"));
  assert(is(text(periodStat("time", n)), "TIME|182h 40m"));
  assert(is(text(periodStat("distance", n)), "DISTANCE|2,100 km"));
  assert(is(text(periodStat("elevation", n)), "ELEVATION|18,420 m"));
  assert(is(text(periodStat("avg_distance", n)), "AVG DISTANCE|10.7 km"));
  assert(is(text(periodStat("avg_pace", n)), "AVG PACE|5:13 /km"));
  n.sport = "Ride";
  assert(is(text(periodStat("avg_pace", n)), "AVG SPEED|11.5 km/h"));
  n.totals.work = 412345;
  assert(is(text(periodStat("work", n)), "WORK|412,345 kJ"));
  n.miles = true;
  assert(is(text(periodStat("distance", n)), "DISTANCE|1,304 mi"));
  assert(is(text(periodStat("elevation", n)), "ELEVATION|60,433 ft"));
  assert(is(text(periodStat("avg_pace", n)), "AVG SPEED|7.1 mph"));

  n = Numbers();  // nothing done yet
  assert(is(text(periodStat("count", n)), "RUNS|0") && is(text(periodStat("time", n)), "TIME|0h 00m"));
  assert(is(text(periodStat("avg_distance", n)), "AVG DISTANCE|--") && is(text(periodStat("avg_pace", n)), "AVG PACE|--"));
  n.totals.elevation = n.totals.work = UNKNOWN;
  assert(periodStat("elevation", n).value == "--" && periodStat("work", n).value == "--");

  n = typical();
  n.totals = {99999.9f, 8784, 999999, 999999, 9999};
  assert(is(text(periodStat("count", n)), "RUNS|9,999") && is(text(periodStat("time", n)), "TIME|8,784h 00m"));
  assert(is(text(periodStat("distance", n)), "DISTANCE|99,999 km"));
  assert(is(text(periodStat("elevation", n)), "ELEVATION|999,999 m") && is(text(periodStat("work", n)), "WORK|999,999 kJ"));
  n.totals = {100000, 8785, 1000000, 1000000, 10000};
  for (const char *id : {"count", "time", "distance", "elevation", "work"}) assert(is(periodStat(id, n).value, "--"));
}

static void latestStats() {
  Numbers n = typical();
  assert(is(text(latestStat("distance", n)), "DISTANCE|8.09 km"));
  assert(is(text(latestStat("pace", n)), "PACE|5:08 /km"));
  assert(is(text(latestStat("duration", n)), "TIME|41:35"));
  for (const char *id : {"elevation", "max_speed", "heart_rate", "avg_power", "weighted_power", "max_power", "cadence"}) {
    assert(latestStat(id, n).value == "--" && latestStat(id, n).unit.empty());
  }
  n.latest.elevation = 64;
  n.latest.maxSpeed = 16.24f;
  n.latest.heartRate = 151.6f;
  n.latest.cadence = 88;
  assert(is(text(latestStat("elevation", n)), "ELEVATION|64 m"));
  assert(is(text(latestStat("max_speed", n)), "MAX SPEED|16.2 km/h"));
  assert(is(text(latestStat("heart_rate", n)), "AVG HR|152 bpm"));
  assert(is(text(latestStat("cadence", n)), "CADENCE|88 rpm"));

  n.sport = "Ride";
  n.latest.power = 184;
  n.latest.weightedPower = 201;
  n.latest.maxPower = 1050;
  assert(is(text(latestStat("avg_power", n)), "EST POWER|184 W"));
  assert(is(text(latestStat("max_power", n)), "MAX POWER|--") && latestStat("weighted_power", n).value == "--");
  n.latest.powerMeter = true;
  assert(is(text(latestStat("avg_power", n)), "AVG POWER|184 W"));
  assert(is(text(latestStat("max_power", n)), "MAX POWER|1,050 W"));
  assert(is(text(latestStat("weighted_power", n)), "WTD POWER|201 W"));
  assert(is(text(latestStat("pace", n)), "AVG SPEED|11.7 km/h"));
  n.miles = true;
  assert(is(text(latestStat("distance", n)), "DISTANCE|5.03 mi"));
  assert(is(text(latestStat("elevation", n)), "ELEVATION|209 ft"));
  assert(is(text(latestStat("max_speed", n)), "MAX SPEED|10.1 mph"));

  n = typical();
  n.sport = "Swim";
  n.latest.distance = 2;
  n.latest.seconds = 2400;
  assert(is(text(latestStat("pace", n)), "PACE|2:00 /100m"));
  n.miles = true;
  assert(is(text(latestStat("pace", n)), "PACE|1:49 /100yd"));
  n.latest.seconds = 12001;
  n.miles = false;
  assert(is(text(latestStat("pace", n)), "PACE|--"));  // past 9:59

  n = typical();
  n.latest.distance = 1;
  n.latest.seconds = 3599;
  assert(is(text(latestStat("pace", n)), "PACE|59:59 /km"));
  n.latest.seconds = 3600;
  assert(is(text(latestStat("pace", n)), "PACE|--"));
  n.latest.distance = 99.996f;
  n.latest.seconds = 359999;
  assert(is(text(latestStat("distance", n)), "DISTANCE|100.0 km") && is(text(latestStat("duration", n)), "TIME|99:59:59"));
  n.latest.distance = 0;  // no activity yet
  assert(latestStat("distance", n).value == "--" && latestStat("pace", n).value == "--" &&
         latestStat("duration", n).value == "--");
}

int main() {
  goals();
  choices();
  periodStats();
  latestStats();
  std::puts("stat logic tests passed");
}

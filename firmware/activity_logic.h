#pragma once
#include <string>

#include "stat_logic.h"
#include "year_logic.h"

// Which activities count and what they add up to, kept free of hardware for host tests.

struct Activity {
  std::string type, name, start, polyline;  // start is Strava's local date and time
  float distance = 0;                       // metres
  int movingTime = 0;                       // seconds
  float averageSpeed = 0, maxSpeed = 0;     // m/s
  float elevation = UNKNOWN;
  float heartRate = UNKNOWN;
  float power = UNKNOWN;
  float weightedPower = UNKNOWN;
  float maxPower = UNKNOWN;
  float cadence = UNKNOWN;
  float kilojoules = UNKNOWN;
  bool powerMeter = false;
};

// "Ride" also takes every other kind of cycling.
inline bool sportMatches(const std::string &filter, const std::string &type) {
  if (filter != "Ride") return type == filter;
  for (const char *cycling : {"Ride", "VirtualRide", "EBikeRide", "GravelRide", "MountainBikeRide", "Handcycle",
                              "Velomobile"}) {
    if (type == cycling) return true;
  }
  return false;
}

// Built from the activities of the goal's period, newest first.
struct PeriodSummary {
  Totals totals;
  Latest latest;
  bool hasLatest = false;
  bool hasWork = false;
  std::string name, date, polyline;
  YearLog days;  // filled when its year is set before the first activity

  void add(const Activity &a, const std::string &sport) {
    if (!sportMatches(sport, a.type)) return;
    const float km = a.distance / 1000.0f;
    const float hours = a.movingTime / 3600.0f;
    const bool sensible = km > 0 && km < 1000 && hours > 0 && hours < 100;

    if (!hasLatest) {
      name = a.name.empty() ? "Untitled " + sport : a.name;
      date = a.start.substr(0, 10);
      if (sensible) {
        hasLatest = true;
        latest.distance = km;
        latest.seconds = a.movingTime;
        latest.speed = a.averageSpeed * 3.6f;
        if (a.maxSpeed > 0) latest.maxSpeed = a.maxSpeed * 3.6f;
        latest.elevation = a.elevation;
        latest.heartRate = a.heartRate;
        latest.power = a.power;
        latest.weightedPower = a.weightedPower;
        latest.maxPower = a.maxPower;
        latest.cadence = a.cadence;
        latest.powerMeter = a.powerMeter;
        polyline = a.polyline;
      }
    }

    if (!sensible) return;
    totals.distance += km;
    totals.hours += hours;
    if (a.elevation != UNKNOWN) totals.elevation += a.elevation;
    if (a.kilojoules != UNKNOWN) {
      totals.work += a.kilojoules;
      hasWork = true;
    }
    totals.count++;
    days.add(a.start, km, a.movingTime, a.elevation == UNKNOWN ? 0 : a.elevation, sport == "Run");
  }

  // Call once after the last activity.
  void finish() {
    if (totals.count > 0 && !hasWork) totals.work = UNKNOWN;
  }
};

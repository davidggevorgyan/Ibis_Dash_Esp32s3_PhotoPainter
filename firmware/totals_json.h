#pragma once
#include <ArduinoJson.h>

#include "stat_logic.h"

// The numbers as they are saved between restarts.

inline void totalsToJson(JsonDocument &doc, const Totals &totals, const Latest &latest) {
  doc["km"] = totals.distance;
  doc["hours"] = totals.hours;
  doc["count"] = totals.count;
  doc["climb"] = totals.elevation;
  doc["work"] = totals.work;
  doc["distKm"] = latest.distance;
  doc["secs"] = latest.seconds;
  doc["speed"] = latest.speed;
  doc["lastClimb"] = latest.elevation;
  doc["maxSpeed"] = latest.maxSpeed;
  doc["heartRate"] = latest.heartRate;
  doc["power"] = latest.power;
  doc["wtdPower"] = latest.weightedPower;
  doc["maxPower"] = latest.maxPower;
  doc["cadence"] = latest.cadence;
  doc["powerMeter"] = latest.powerMeter;
}

// False when older firmware saved them: what it did not save is unknown until the next fetch.
inline bool totalsFromJson(const JsonDocument &doc, Totals &totals, Latest &latest) {
  totals.distance = doc["km"];
  totals.hours = doc["hours"];
  totals.count = doc["count"];
  totals.elevation = doc["climb"] | UNKNOWN;
  totals.work = doc["work"] | UNKNOWN;
  latest.distance = doc["distKm"];
  latest.seconds = doc["secs"];
  latest.speed = doc["speed"];
  latest.elevation = doc["lastClimb"] | UNKNOWN;
  latest.maxSpeed = doc["maxSpeed"] | UNKNOWN;
  latest.heartRate = doc["heartRate"] | UNKNOWN;
  latest.power = doc["power"] | UNKNOWN;
  latest.weightedPower = doc["wtdPower"] | UNKNOWN;
  latest.maxPower = doc["maxPower"] | UNKNOWN;
  latest.cadence = doc["cadence"] | UNKNOWN;
  latest.powerMeter = doc["powerMeter"] | false;
  return !doc["climb"].isNull();
}

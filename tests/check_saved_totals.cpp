#include <cassert>
#include <cstdio>

#include "totals_json.h"

int main() {
  Totals totals;
  Latest latest;
  JsonDocument old;
  deserializeJson(old, R"({"km":2100.5,"hours":182.7,"count":196,"distKm":8.09,"secs":2495,"speed":11.67})");
  assert(!totalsFromJson(old, totals, latest));
  assert(totals.distance == 2100.5f && totals.count == 196 && latest.distance == 8.09f && latest.seconds == 2495);
  assert(totals.elevation == UNKNOWN && totals.work == UNKNOWN && latest.heartRate == UNKNOWN && latest.cadence == UNKNOWN);

  totals.elevation = 0;  // known, and none
  latest.heartRate = 152;
  latest.powerMeter = true;
  JsonDocument saved, loaded;
  totalsToJson(saved, totals, latest);
  std::string text;
  serializeJson(saved, text);
  deserializeJson(loaded, text);
  Totals totals2;
  Latest latest2;
  assert(totalsFromJson(loaded, totals2, latest2));
  assert(totals2.elevation == 0 && totals2.work == UNKNOWN && latest2.heartRate == 152 && latest2.powerMeter);
  assert(latest2.distance == latest.distance && latest2.maxPower == UNKNOWN);

  std::puts("saved totals check passed");
}

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "timezone_logic.h"

static void use(const char *zone) {
  setenv("TZ", timezoneRule(zone), 1);
  tzset();
}

static int localHour(time_t at) {
  struct tm local;
  localtime_r(&at, &local);
  return local.tm_hour;
}

int main() {
  assert(validTimezone("") && validTimezone("UTC") && validTimezone("Asia/Yerevan"));
  assert(validTimezone("Asia/Calcutta"));  // some browsers still report the old names
  assert(!validTimezone("Mars/Olympus") && !validTimezone("asia/yerevan"));
  assert(!std::strcmp(timezoneRule(""), "UTC0") && !std::strcmp(timezoneRule("Mars/Olympus"), "UTC0"));

  // The ESP32 library does not read every form of the standard rules.
  for (const Timezone &zone : TIMEZONES) assert(!std::strchr(zone.rule, '<') && !std::strstr(zone.rule, "/-"));

  const time_t january = 1798761600;  // 2027-01-01 00:00 UTC
  const time_t july = 1814400000;     // 2027-07-01 00:00 UTC
  use("");
  assert(localHour(january) == 0);
  use("Asia/Yerevan");
  assert(localHour(january) == 4 && localHour(july) == 4);
  use("Europe/London");
  assert(localHour(january) == 0 && localHour(july) == 1);
  use("America/New_York");
  assert(localHour(january) == 19 && localHour(july) == 20);
  use("Asia/Kolkata");
  assert(localHour(january) == 5);

  // The day changes at local midnight.
  use("Asia/Yerevan");
  assert(localDay(january - 4 * 3600 - 1) != localDay(january - 4 * 3600));
  assert(localDay(january - 1) == localDay(january));

  std::puts("timezone logic: all tests passed");
}

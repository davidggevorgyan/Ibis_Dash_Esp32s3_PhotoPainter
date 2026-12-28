#pragma once
#include <string.h>
#include <time.h>
#include "timezones.h"

// An IANA name such as "Asia/Yerevan", or "" for a frame that has none and stays on UTC.
inline const Timezone *findTimezone(const char *name) {
  for (const Timezone &zone : TIMEZONES) {
    if (!strcmp(zone.name, name)) return &zone;
  }
  return nullptr;
}

inline bool validTimezone(const char *name) { return !*name || findTimezone(name); }

// The value of TZ for that zone.
inline const char *timezoneRule(const char *name) {
  const Timezone *zone = findTimezone(name);
  return zone ? zone->rule : "UTC0";
}

// A number that changes at local midnight.
inline long localDay(time_t at) {
  struct tm local;
  localtime_r(&at, &local);
  return local.tm_year * 1000L + local.tm_yday;
}

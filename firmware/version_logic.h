#pragma once
#include <ctype.h>
#include <stdio.h>
#include <string.h>

struct Version {
  unsigned major, minor, patch;
};

inline bool parseVersion(const char *s, Version &v) {
  if (*s == 'v') s++;
  if (!isdigit((unsigned char)*s)) return false;
  int end = 0;
  if (sscanf(s, "%u.%u.%u%n", &v.major, &v.minor, &v.patch, &end) != 3) return false;
  return s[end] == '\0';
}

inline bool isNewer(const char *candidate, const char *current) {
  Version a, b;
  if (!parseVersion(candidate, a) || !parseVersion(current, b)) return false;
  if (a.major != b.major) return a.major > b.major;
  if (a.minor != b.minor) return a.minor > b.minor;
  return a.patch > b.patch;
}

inline bool updateAllowed(const char *current, const char *latest, bool onUsb, int battery,
                          const char *triedTag, int attempts) {
  if (!isNewer(latest, current)) return false;
  if (attempts >= 2 && strcmp(triedTag, latest) == 0) return false;
  return onUsb || battery >= 40;
}

#pragma once
#include <cctype>
#include <string>

inline std::string keepOrReplace(const std::string &saved, const std::string &incoming) {
  return incoming.empty() ? saved : incoming;
}

inline bool passwordOk(const std::string &p) { return p.size() >= 8 && p.size() <= 64; }

// Seconds to refuse further tries after this many consecutive failures.
inline int lockoutSeconds(int failures) {
  if (failures < 3) return 0;
  if (failures > 9) return 300;
  int s = 5 << (failures - 3);
  return s > 300 ? 300 : s;
}

// Accepts the pasted redirect address or the bare code. Returns "" if unusable.
inline std::string extractStravaCode(const std::string &pasted) {
  size_t first = pasted.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) return "";
  std::string s = pasted.substr(first, pasted.find_last_not_of(" \t\r\n") - first + 1);
  size_t at = s.find("code=");
  if (at != std::string::npos) {
    s = s.substr(at + 5);
    s = s.substr(0, s.find('&'));
  }
  for (char c : s) {
    if (!std::isalnum((unsigned char)c)) return "";
  }
  return s;
}

inline bool validSport(const std::string &s) {
  return s == "Run" || s == "Ride" || s == "Swim" || s == "Hike" || s == "Walk";
}

inline bool validNumbers(float goal, int refreshHours, int trackPeriod) {
  return goal > 0 && goal <= 100000 && refreshHours >= 1 && refreshHours <= 168 && trackPeriod >= 0 && trackPeriod <= 2;
}

#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

// Text and route calculations for the dashboard, kept free of hardware for host tests.

struct Point {
  float lat;
  float lon;
};

// Google encoded polyline, as sent by Strava. Stops at a cut-off value.
inline std::vector<Point> decodePolyline(const std::string &encoded) {
  std::vector<Point> points;
  size_t index = 0;
  auto next = [&](int &total) {
    int shift = 0;
    uint32_t result = 0;
    while (index < encoded.size() && shift < 32) {
      int chunk = encoded[index++] - 63;
      result |= (uint32_t)(chunk & 0x1f) << shift;
      shift += 5;
      if (chunk < 0x20) {
        total += (result & 1) ? ~(int)(result >> 1) : (int)(result >> 1);
        return true;
      }
    }
    return false;
  };
  int lat = 0, lon = 0;
  while (next(lat) && next(lon)) points.push_back({lat * 1e-5f, lon * 1e-5f});
  return points;
}

inline std::string upperCase(std::string text) {
  for (char &c : text) {
    if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
  }
  return text;
}

inline std::string withThousands(long value) {
  std::string text = std::to_string(value);
  for (int i = (int)text.size() - 3; i > 0; i -= 3) text.insert(i, ",");
  return text;
}

constexpr float KM_PER_MILE = 1.609344f;

// The distances on the dashboard: kilometres as fetched and stored, or miles after useMiles().
struct Distances {
  float distance = 0;
  float goal = 0;
  float lastDistance = 0;  // 0 = no latest activity
  float lastSpeed = 0;     // per hour
  bool miles = false;

  void useMiles() {
    distance /= KM_PER_MILE;
    goal = std::round(goal / KM_PER_MILE * 10) / 10;  // a goal typed in miles comes back exact
    lastDistance /= KM_PER_MILE;
    lastSpeed /= KM_PER_MILE;
    miles = true;
  }

  const char *unit() const { return miles ? "mi" : "km"; }
  const char *unitWord() const { return miles ? "MILES" : "KILOMETRES"; }
  const char *speedUnit() const { return miles ? "mph" : "km/h"; }
};

// Whole numbers from 100 up, one decimal below. Always rounds down, so the
// screen never shows a goal that has not been reached.
inline std::string formatTotal(float distance) {
  if (distance >= 100) return withThousands((long)(distance + 0.001f));
  int tenths = (int)(distance * 10 + 0.001f);
  return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
}

struct GoalText {
  std::string done;  // "87.5% of 2,400 km"
  std::string rest;  // "300 km to go" or "120 km over"
};

inline GoalText goalText(float distance, float goal, const char *unit = "km") {
  if (goal <= 0) return {};
  float difference = std::fabs(goal - distance);
  char percent[16];
  snprintf(percent, sizeof(percent), "%.1f%%", distance / goal * 100);
  char rest[32];
  if (difference < 10) {
    snprintf(rest, sizeof(rest), "%.1f %s", difference, unit);
  } else {
    snprintf(rest, sizeof(rest), "%s %s", withThousands(std::lround(difference)).c_str(), unit);
  }
  return {std::string(percent) + " of " + withThousands(std::lround(goal)) + " " + unit,
          std::string(rest) + (distance > goal ? " over" : " to go")};
}

// "182:40" (hours:minutes)
inline std::string formatHours(float hours) {
  long minutes = std::lround(hours * 60);
  char text[24];
  snprintf(text, sizeof(text), "%ld:%02ld", minutes / 60, minutes % 60);
  return text;
}

// "41:35" or "1:02:35"
inline std::string formatDuration(int seconds) {
  char text[24];
  if (seconds >= 3600) {
    snprintf(text, sizeof(text), "%d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60);
  } else {
    snprintf(text, sizeof(text), "%d:%02d", seconds / 60, seconds % 60);
  }
  return text;
}

// Minutes and seconds per kilometre or mile, whichever the distance is in.
inline std::string formatPace(int seconds, float distance) {
  if (distance <= 0.01f) return "--";
  return formatDuration((int)(seconds / distance));
}

// The date formats to choose from. The first is the default.
static const char *const DATE_FORMATS[] = {"dmy", "mdy", "dmyn", "mdyn", "iso"};

inline bool validDateFormat(const std::string &format) {
  for (const char *known : DATE_FORMATS) {
    if (format == known) return true;
  }
  return false;
}

// Dates are kept as "2026-12-24" and become text for the frame here only:
// "THU 24 DEC", "THU DEC 24", "24/12/2026", "12/24/2026" or "2026-12-24".
// An unknown format counts as the default. Text that is not a date stays as it is.
inline std::string formatDate(const std::string &date, const std::string &format) {
  int year = 0, month = 0, day = 0, end = 0;
  if (sscanf(date.c_str(), "%4d-%2d-%2d%n", &year, &month, &day, &end) != 3 || end != 10 || date.size() != 10 ||
      month < 1 || month > 12 || day < 1 || day > 31) {
    return date;
  }
  if (format == "iso") return date;
  const std::string dd = date.substr(8, 2), mm = date.substr(5, 2), yyyy = date.substr(0, 4);
  if (format == "dmyn") return dd + "/" + mm + "/" + yyyy;
  if (format == "mdyn") return mm + "/" + dd + "/" + yyyy;

  static const char *const days[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  static const char *const months[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                       "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
  static const int offsets[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};  // Sakamoto's method
  const int y = month < 3 ? year - 1 : year;
  const std::string weekday = days[(y + y / 4 - y / 100 + y / 400 + offsets[month - 1] + day) % 7];
  const std::string number = std::to_string(day), name = months[month - 1];
  return weekday + " " + (format == "mdy" ? name + " " + number : number + " " + name);
}

// Older firmware saved the day of the last update as "24-12-26", day first with a short year.
inline std::string savedDate(const std::string &date) {
  int day = 0, month = 0, year = 0, end = 0;
  if (sscanf(date.c_str(), "%2d-%2d-%2d%n", &day, &month, &year, &end) != 3 || end != 8 || date.size() != 8) {
    return date;
  }
  return "20" + date.substr(6, 2) + "-" + date.substr(3, 2) + "-" + date.substr(0, 2);
}

// Past the goal by enough to show: the progress bar then stands for the distance done.
inline bool overGoal(float km, float goal) { return goal > 0 && km - goal >= 0.1f; }

inline bool knownSport(const std::string &sport) {
  return sport == "Run" || sport == "Ride" || sport == "Swim" || sport == "Hike" || sport == "Walk";
}

// "RUNS", or "ACTIVITIES" for a sport without its own word.
inline std::string activitiesLabel(const std::string &sport) {
  return knownSport(sport) ? upperCase(sport) + "S" : "ACTIVITIES";
}

// Share of the progress bar to fill, 0 to 1.
inline float progressDone(float km, float goal) {
  return goal > 0 ? std::min(std::max(km / goal, 0.0f), 1.0f) : 0;
}

// Where the line goes on the progress bar, 0 to 1; negative means no line. Before the goal
// it is where the bar should reach today, past the goal it marks the goal.
inline float progressTick(float km, float goal, float target) {
  if (goal <= 0) return -1;
  if (overGoal(km, goal)) return goal / km;
  return std::min(target, 1.0f);
}

struct Pixel {
  int x;
  int y;
};

// Fits a route into a box, keeping its shape. Empty when there is nothing to draw.
inline std::vector<Pixel> fitRoute(const std::vector<Point> &route, int left, int top, int width, int height) {
  if (route.size() < 2) return {};
  float minLat = route[0].lat, maxLat = minLat, minLon = route[0].lon, maxLon = minLon;
  for (const Point &p : route) {
    minLat = std::min(minLat, p.lat);
    maxLat = std::max(maxLat, p.lat);
    minLon = std::min(minLon, p.lon);
    maxLon = std::max(maxLon, p.lon);
  }
  // A degree of longitude is shorter than a degree of latitude away from the equator.
  float lonScale = cosf((minLat + maxLat) / 2 * 0.01745329f);
  float spanX = std::max((maxLon - minLon) * lonScale, 1e-6f);
  float spanY = std::max(maxLat - minLat, 1e-6f);
  float scale = std::min(width / spanX, height / spanY);
  float offsetX = left + (width - spanX * scale) / 2;
  float offsetY = top + (height - spanY * scale) / 2;
  std::vector<Pixel> pixels;
  for (const Point &p : route) {
    pixels.push_back({(int)lroundf(offsetX + (p.lon - minLon) * lonScale * scale),
                      (int)lroundf(offsetY + (maxLat - p.lat) * scale)});
  }
  return pixels;
}

// Share of the goal due by the end of today, at an even pace. period as below; month is 1-12,
// yearDay counts from 0 and weekDay from 0 = Sunday, as in struct tm.
inline float targetShare(int period, int year, int month, int day, int yearDay, int weekDay) {
  const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
  if (period == 2) return ((weekDay + 6) % 7 + 1) / 7.0f;  // weeks start on Monday
  if (period == 1) {
    static const int lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (float)day / (lengths[(month - 1) % 12] + (month == 2 && leap ? 1 : 0));
  }
  return (yearDay + 1) / (leap ? 366.0f : 365.0f);
}

// What the fonts can draw of a text, with single spaces; "" if no letter or digit is left.
inline std::string drawableText(const std::string &text) {
  std::string result;
  bool readable = false, space = false;
  for (const char c : text) {
    if (c == ' ') {
      space = !result.empty();
    } else if (c > ' ' && c <= '~') {
      if (space) result += ' ';
      result += c;
      space = false;
      readable = readable || isalnum((unsigned char)c);
    }
  }
  return readable ? result : std::string();
}

// The header of every layout: the user's title, else the latest activity's name, else the period.
// period: 0 = year, 1 = month, 2 = week. year is 0 before the clock is known.
inline std::string dashboardTitle(const std::string &custom, const std::string &latest, int period, int year, int month,
                                  int week) {
  std::string title = drawableText(custom);
  if (title.empty()) title = drawableText(latest);
  if (!title.empty()) return title;
  if (year <= 0) return "STRAVA STATS";
  if (period == 2) return "WEEK " + std::to_string(week) + " OF " + std::to_string(year);
  if (period == 1 && month >= 1 && month <= 12) {
    static const char *const months[] = {"JANUARY", "FEBRUARY", "MARCH",     "APRIL",   "MAY",      "JUNE",
                                         "JULY",    "AUGUST",   "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"};
    return std::string(months[month - 1]) + " " + std::to_string(year);
  }
  return "THE " + std::to_string(year) + " SEASON";
}

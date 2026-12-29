#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "stat_logic.h"

// A year day by day, for the charts of Ledger and Heatmap. Free of hardware for host tests.

struct DayTotal {
  uint16_t distance = 0;  // in 100 m
  uint16_t minutes = 0;
  uint16_t climb = 0;  // metres
  uint16_t count = 0;
};

constexpr int LOG_DAYS = 366;
constexpr float PREDICTION_LEAST_KM = 3;  // shorter runs say little about longer ones
constexpr float RIEGEL = 1.06f;

inline bool leapYear(int year) { return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0; }
inline int daysInYear(int year) { return leapYear(year) ? 366 : 365; }

// month is 0-11.
inline int daysInMonth(int year, int month) {
  static const int lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return lengths[month] + (month == 1 && leapYear(year) ? 1 : 0);
}

// Of 1 January, 0 = Monday.
inline int firstWeekday(int year) {
  const int y = year - 1;
  return (y + y / 4 - y / 100 + y / 400) % 7;
}

// The day of the year, from 0, of "2026-12-24" or a longer time stamp; -1 if it is not a date of that year.
inline int dayOfYear(const std::string &date, int year) {
  int y = 0, month = 0, day = 0;
  if (sscanf(date.c_str(), "%4d-%2d-%2d", &y, &month, &day) != 3 || y != year || month < 1 || month > 12 ||
      day < 1 || day > daysInMonth(year, month - 1)) {
    return -1;
  }
  for (int m = 0; m < month - 1; m++) day += daysInMonth(year, m);
  return day - 1;
}

struct YearLog {
  int year = 0;  // 0 = none
  std::vector<DayTotal> days;
  // The run that promises the fastest times, or zeros.
  float bestKm = 0;
  int bestSeconds = 0;

  bool empty() const { return days.empty(); }
  DayTotal day(int index) const { return index >= 0 && index < (int)days.size() ? days[index] : DayTotal(); }

  void add(const std::string &date, float km, int seconds, float climb, bool run) {
    const int index = dayOfYear(date, year);
    if (index < 0) return;
    if (days.empty()) days.resize(LOG_DAYS);
    DayTotal &total = days[index];
    auto plus = [](uint16_t &sum, float more) {
      sum = (uint16_t)std::min(sum + std::lround(std::max(more, 0.0f)), 65535L);
    };
    plus(total.distance, km * 10);
    plus(total.minutes, seconds / 60.0f);
    plus(total.climb, climb);
    plus(total.count, 1);
    if (run && km >= PREDICTION_LEAST_KM && seconds > 0 &&
        (bestKm <= 0 || seconds / powf(km, RIEGEL) < bestSeconds / powf(bestKm, RIEGEL))) {
      bestKm = km;
      bestSeconds = seconds;
    }
  }
};

// Riegel's formula from the best run of the year; -1 without one.
inline int predictedSeconds(const YearLog &log, float km) {
  if (log.bestKm <= 0) return -1;
  return (int)lroundf(log.bestSeconds * powf(km / log.bestKm, RIEGEL));
}

// What each day adds towards a goal of the chosen type, in the user's units.
inline std::vector<float> dayValues(const Numbers &n, const YearLog &log) {
  std::vector<float> values(LOG_DAYS, 0);
  for (int i = 0; i < LOG_DAYS; i++) {
    const DayTotal day = log.day(i);
    values[i] = n.goalType == "time" ? day.minutes / 60.0f
              : n.goalType == "count" ? (float)day.count
              : n.goalType == "elevation" ? shownClimb(n, day.climb)
                                          : shownDistance(n, day.distance / 10.0f);
  }
  return values;
}

// Sums of weeks that start on Monday; the first and last can be partial.
inline std::vector<float> weekSums(const std::vector<float> &values, int year) {
  const int offset = firstWeekday(year);
  std::vector<float> weeks((daysInYear(year) + offset + 6) / 7, 0);
  for (int i = 0; i < daysInYear(year) && i < (int)values.size(); i++) weeks[(i + offset) / 7] += values[i];
  return weeks;
}

inline std::vector<float> monthSums(const std::vector<float> &values, int year) {
  std::vector<float> months(12, 0);
  for (int month = 0, day = 0; month < 12; month++) {
    for (int i = 0; i < daysInMonth(year, month); i++, day++) months[month] += day < (int)values.size() ? values[day] : 0;
  }
  return months;
}

// Days in a row with an activity.
inline int longestStreak(const YearLog &log) {
  int streak = 0, best = 0;
  for (const DayTotal &day : log.days) best = std::max(best, streak = day.count ? streak + 1 : 0);
  return best;
}

// 0 for a rest day, then under 40 minutes, under 60, under 90, and 90 or more.
inline int heatLevel(const DayTotal &day) {
  if (!day.count) return 0;
  return day.minutes < 40 ? 1 : day.minutes < 60 ? 2 : day.minutes < 90 ? 3 : 4;
}

// The log as the bytes kept between restarts.
struct YearLogHeader {
  uint16_t version;
  uint16_t year;
  float bestKm;
  int32_t bestSeconds;
};
constexpr uint16_t YEAR_LOG_VERSION = 1;

inline std::string packYearLog(const YearLog &log) {
  const YearLogHeader header = {YEAR_LOG_VERSION, (uint16_t)log.year, log.bestKm, log.bestSeconds};
  std::string bytes((const char *)&header, sizeof(header));
  if (!log.empty()) bytes.append((const char *)log.days.data(), log.days.size() * sizeof(DayTotal));
  return bytes;
}

inline bool unpackYearLog(const std::string &bytes, YearLog &log) {
  YearLogHeader header;
  const size_t all = sizeof(header) + LOG_DAYS * sizeof(DayTotal);
  if (bytes.size() != sizeof(header) && bytes.size() != all) return false;
  memcpy(&header, bytes.data(), sizeof(header));
  if (header.version != YEAR_LOG_VERSION) return false;
  log = YearLog();
  log.year = header.year;
  log.bestKm = header.bestKm;
  log.bestSeconds = header.bestSeconds;
  if (bytes.size() == all) {
    log.days.resize(LOG_DAYS);
    memcpy(log.days.data(), bytes.data() + sizeof(header), LOG_DAYS * sizeof(DayTotal));
  }
  return true;
}

struct Shoe {
  std::string name;
  float km;
  float limit;  // when to replace them, in km
};

#include <cassert>
#include <cstdio>
#include "activity_logic.h"

int main() {
  assert(daysInYear(2026) == 365 && daysInYear(2028) == 366 && daysInYear(2100) == 365);
  assert(firstWeekday(2026) == 3 && firstWeekday(2024) == 0);  // Thursday, Monday
  assert(dayOfYear("2026-01-01", 2026) == 0 && dayOfYear("2026-12-31T23:59:59Z", 2026) == 364);
  assert(dayOfYear("2028-03-01", 2028) == 60);
  assert(dayOfYear("2025-12-31", 2026) == -1 && dayOfYear("2026-02-29", 2026) == -1 && dayOfYear("", 2026) == -1);

  YearLog log;
  log.year = 2026;
  log.add("2026-01-01", 10, 3000, 50, true);
  log.add("2026-01-01", 5.04f, 1200, -3, false);  // a fast ride promises nothing about running
  log.add("2026-01-02", 2, 300, 0, true);         // too short for predictions
  log.add("2025-06-01", 40, 100, 0, true);        // another year
  assert(log.day(0).distance == 150 && log.day(0).minutes == 70 && log.day(0).climb == 50 && log.day(0).count == 2);
  assert(log.day(1).count == 1 && log.day(-1).count == 0 && log.day(400).count == 0);
  assert(log.bestKm == 10 && log.bestSeconds == 3000);
  assert(predictedSeconds(log, 10) == 3000 && predictedSeconds(log, 5) == 1439);
  assert(predictedSeconds(YearLog(), 5) == -1);
  assert(longestStreak(log) == 2);

  // 40, 60 and 90 minutes start the next darker level.
  assert(heatLevel({0, 0, 0, 0}) == 0 && heatLevel({0, 39, 0, 1}) == 1 && heatLevel({0, 40, 0, 1}) == 2);
  assert(heatLevel({0, 60, 0, 1}) == 3 && heatLevel({0, 90, 0, 1}) == 4);

  Numbers numbers;
  numbers.goalType = "count";
  const std::vector<float> counts = dayValues(numbers, log);
  assert(counts[0] == 2 && counts[1] == 1);
  numbers.goalType = "time";
  assert(dayValues(numbers, log)[1] == 5 / 60.0f);
  // Weeks start on Monday, so 1 January 2026 is in a week of four days.
  assert(weekSums(counts, 2026).size() == 53 && weekSums(counts, 2026)[0] == 3);
  assert(monthSums(counts, 2026)[0] == 3 && monthSums(counts, 2026)[1] == 0);

  YearLog back;
  assert(unpackYearLog(packYearLog(log), back));
  assert(back.year == 2026 && back.day(0).distance == 150 && back.day(1).count == 1 && back.bestSeconds == 3000);
  YearLog none;
  none.year = 2027;
  assert(unpackYearLog(packYearLog(none), back) && back.empty() && back.year == 2027);
  assert(!unpackYearLog("", back) && !unpackYearLog(packYearLog(log).substr(0, 100), back));

  // The summary fills the log only when told the year.
  Activity run;
  run.type = "Run";
  run.start = "2026-03-01T07:00:00Z";
  run.distance = 8000;
  run.movingTime = 2400;
  PeriodSummary month, year;
  year.days.year = 2026;
  month.add(run, "Run");
  year.add(run, "Run");
  assert(month.days.empty() && year.days.day(59).distance == 80);

  std::puts("year logic: all tests passed");
}

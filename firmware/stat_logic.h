#pragma once
#include <string>
#include <vector>

#include "dashboard_logic.h"

// The goal and the numbers a user can choose, as text. Free of hardware for host tests.
// Everything is kept in kilometres, metres and hours; only the text is in the user's units.

constexpr float METRES_PER_FOOT = 0.3048f;
constexpr float METRES_PER_YARD = 0.9144f;
constexpr float UNKNOWN = -1;
constexpr int PERIOD_SLOTS = 2;
constexpr int LATEST_SLOTS = 3;

// Sums over the goal's period.
struct Totals {
  float distance = 0;
  float hours = 0;
  float elevation = 0;
  float work = 0;  // kJ
  int count = 0;
};

struct Latest {
  float distance = 0;  // 0 = no latest activity
  int seconds = 0;
  float speed = 0;  // km/h
  float maxSpeed = UNKNOWN;
  float elevation = UNKNOWN;
  float heartRate = UNKNOWN;
  float power = UNKNOWN;
  float weightedPower = UNKNOWN;
  float maxPower = UNKNOWN;
  float cadence = UNKNOWN;
  bool powerMeter = false;
};

struct Numbers {
  std::string sport = "Run";  // Strava type: Run, Ride, Swim, Hike or Walk
  bool miles = false;
  std::string goalType = "distance";
  float goal = 0;  // kilometres, hours, activities or metres climbed
  float target = -1;  // share of the goal due by today; -1 = clock unknown
  int daysLeft = 0;   // in the period, with today; 0 = clock unknown
  Totals totals;
  Latest latest;
  std::vector<std::string> periodStats = {"count", "time"};
  std::vector<std::string> latestStats = {"distance", "pace", "duration"};
};

// ----- What can be chosen -----

static const char *const GOAL_TYPES[] = {"distance", "time", "count", "elevation"};

inline bool validGoalType(const std::string &type) {
  for (const char *known : GOAL_TYPES) {
    if (type == known) return true;
  }
  return false;
}

// Strava has no climbing for swims.
inline std::string goalTypeFor(const std::string &type, const std::string &sport) {
  return validGoalType(type) && !(sport == "Swim" && type == "elevation") ? type : GOAL_TYPES[0];
}

enum StatSports { ALL_SPORTS, NOT_SWIM, RIDE_ONLY, RUN_ONLY, ON_FOOT };

struct StatInfo {
  const char *id;
  const char *name;  // for the settings page
  StatSports sports;
  const char *rideName;  // when rides call it something else, or nullptr
};

// In the order they step in for one that does not apply, so the defaults come first.
// A period stat with the id of a goal type is that goal's total.
static const StatInfo PERIOD_STATS[] = {
    {"count", "Activities", ALL_SPORTS},
    {"time", "Time", ALL_SPORTS},
    {"distance", "Distance", ALL_SPORTS},
    {"elevation", "Elevation gain", NOT_SWIM},
    {"avg_distance", "Average distance", ALL_SPORTS},
    {"avg_pace", "Average pace", ALL_SPORTS, "Average speed"},
    {"weekly", "Needed per week", ALL_SPORTS},
    {"work", "Work", RIDE_ONLY},
};
static const StatInfo LATEST_STATS[] = {
    {"distance", "Distance", ALL_SPORTS},
    {"pace", "Pace", ALL_SPORTS, "Average speed"},
    {"duration", "Time", ALL_SPORTS},
    {"elevation", "Elevation gain", NOT_SWIM},
    {"max_speed", "Max speed", NOT_SWIM},
    {"heart_rate", "Average heart rate", ALL_SPORTS},
    {"avg_power", "Average power", RIDE_ONLY},
    {"weighted_power", "Weighted power", RIDE_ONLY},
    {"max_power", "Max power", RIDE_ONLY},
    {"cadence", "Cadence", RIDE_ONLY},
};
// What Ledger and Heatmap have room for beside their charts.
static const StatInfo BLOCKS[] = {
    {"last", "Last activity", ALL_SPORTS},
    {"totals", "Year totals", ALL_SPORTS},
    {"predict", "Race predictions", RUN_ONLY},
    {"shoes", "Shoes", ON_FOOT},
};
static const size_t LEDGER_BLOCKS = 2, HEAT_BLOCKS = 1;

inline bool statApplies(const StatInfo &stat, const std::string &sport) {
  switch (stat.sports) {
    case NOT_SWIM: return sport != "Swim";
    case RIDE_ONLY: return sport == "Ride";
    case RUN_ONLY: return sport == "Run";
    case ON_FOOT: return sport == "Run" || sport == "Walk" || sport == "Hike";
    default: return true;
  }
}

// The ids in "count,time". Empty unless there are exactly slots of them, all known and different.
template <size_t N>
std::vector<std::string> parseStats(const StatInfo (&known)[N], size_t slots, const std::string &text) {
  std::vector<std::string> ids;
  for (size_t at = 0; at <= text.size();) {
    const size_t end = std::min(text.find(',', at), text.size());
    const std::string id = text.substr(at, end - at);
    const bool exists = std::any_of(known, known + N, [&](const StatInfo &stat) { return id == stat.id; });
    if (!exists || std::find(ids.begin(), ids.end(), id) != ids.end()) return {};
    ids.push_back(id);
    at = end + 1;
  }
  return ids.size() == slots ? ids : std::vector<std::string>();
}

inline std::vector<std::string> parsePeriodStats(const std::string &text) {
  return parseStats(PERIOD_STATS, PERIOD_SLOTS, text);
}
inline std::vector<std::string> parseLatestStats(const std::string &text) {
  return parseStats(LATEST_STATS, LATEST_SLOTS, text);
}

// The chosen stats, with each that does not apply replaced by the first one not shown yet.
template <size_t N>
std::vector<std::string> statsToShow(const StatInfo (&known)[N], std::vector<std::string> chosen,
                                     const std::string &sport, const std::string &excluded) {
  std::vector<std::string> usable;
  for (const StatInfo &stat : known) {
    if (statApplies(stat, sport) && excluded != stat.id) usable.push_back(stat.id);
  }
  auto has = [](const std::vector<std::string> &list, const std::string &id) {
    return std::find(list.begin(), list.end(), id) != list.end();
  };
  for (std::string &id : chosen) {
    if (has(usable, id)) continue;
    for (const std::string &other : usable) {
      if (!has(chosen, other)) {
        id = other;
        break;
      }
    }
  }
  return chosen;
}

// ----- Text -----

// "--" for an unknown value or one past the longest that every layout has room for.
inline std::string numberText(double value, int decimals, double longest) {
  if (!(value >= 0)) return "--";
  const long scale = decimals == 2 ? 100 : decimals == 1 ? 10 : 1;
  if (value > longest + 1) return "--";
  const long rounded = std::lround(value * scale);
  if (rounded > std::lround(longest * scale)) return "--";
  std::string text = withThousands(rounded / scale);
  if (decimals) {
    const std::string fraction = std::to_string(rounded % scale);
    text += "." + std::string(decimals - fraction.size(), '0') + fraction;
  }
  return text;
}

// "182h 40m"
inline std::string hoursText(float hours) {
  if (!(hours >= 0) || hours > 8784) return "--";
  const long minutes = (long)(hours * 60 + 0.05f);
  return withThousands(minutes / 60) + "h " + (minutes % 60 < 10 ? "0" : "") + std::to_string(minutes % 60) + "m";
}

// "runs", "run" for exactly one
inline std::string activitiesUnit(const std::string &sport, long count) {
  if (!knownSport(sport)) return count == 1 ? "activity" : "activities";
  std::string word = sport;
  word[0] += 'a' - 'A';
  return count == 1 ? word : word + "s";
}

struct Stat {
  std::string label;  // "PACE"
  std::string value;  // "5:13", or "--"
  std::string unit;   // "/km"; "" when there is none or the value is "--"
};

inline Stat makeStat(const std::string &label, const std::string &value, const std::string &unit = "") {
  return {label, value, value == "--" ? "" : unit};
}

inline float shownDistance(const Numbers &n, float km) { return n.miles ? km / KM_PER_MILE : km; }
inline float shownClimb(const Numbers &n, float metres) { return n.miles ? metres / METRES_PER_FOOT : metres; }

inline std::string climbText(const Numbers &n, float metres, long longest) {
  // Rounded down like every total; an unknown value stays below zero.
  return numberText(std::floor(shownClimb(n, metres) + 0.01f), 0, longest);
}

// Speed for rides, minutes per kilometre or mile, or per 100 metres or yards for swims.
inline Stat paceStat(const Numbers &n, const std::string &prefix, float km, float seconds, float speed) {
  if (n.sport == "Ride") {
    const bool known = speed > 0.1f;
    return makeStat("AVG SPEED", numberText(known ? shownDistance(n, speed) : UNKNOWN, 1, 99.9), n.miles ? "mph" : "km/h");
  }
  const bool swim = n.sport == "Swim";
  const float pieces = swim ? km * 10 / (n.miles ? METRES_PER_YARD : 1) : shownDistance(n, km);
  const float pace = km > 0.01f && seconds > 0 ? seconds / pieces : 1e9f;
  const std::string unit = swim ? (n.miles ? "/100yd" : "/100m") : (n.miles ? "/mi" : "/km");
  return makeStat(prefix + "PACE", pace < (swim ? 600 : 3600) ? formatDuration((int)pace) : "--", unit);
}

// ----- The goal -----

struct GoalView {
  std::string label;  // "DISTANCE"
  std::string total;  // "2,100"
  std::string unit;   // "km"
  std::string goal;   // "2,400 km"; this and the next three are "" without a goal
  std::string percent;  // "87.5%"
  std::string done;   // "87.5% of 2,400 km"
  std::string rest;   // "300 km to go" or "120 km over"
  bool over = false;  // past the goal by enough to show
  float share = 0;    // of the progress bar to fill, 0 to 1
  // Where its line goes, 0 to 1; negative means no line. Before the goal it is where the bar should
  // reach today, past the goal it marks the goal.
  float tick = -1;
};

// One goal type in the user's units.
struct GoalNumbers {
  bool decimals;  // one below 100; the others are always whole
  float total;    // below zero = unknown
  float goal;
};

inline GoalNumbers goalNumbers(const Numbers &n) {
  if (n.goalType == "time") return {true, n.totals.hours, n.goal};
  if (n.goalType == "count") return {false, (float)n.totals.count, n.goal};
  if (n.goalType == "elevation") return {false, shownClimb(n, n.totals.elevation), std::round(shownClimb(n, n.goal))};
  // A goal typed in miles comes back exact.
  const float goal = n.miles ? std::round(shownDistance(n, n.goal) * 10) / 10 : n.goal;
  return {true, shownDistance(n, n.totals.distance), goal};
}

inline std::string goalUnit(const Numbers &n, long count) {
  if (n.goalType == "time") return "h";
  if (n.goalType == "count") return activitiesUnit(n.sport, count);
  if (n.goalType == "elevation") return n.miles ? "ft" : "m";
  return n.miles ? "mi" : "km";
}

// "27.3 h". Rounded up for what is still to do, so doing it is enough, and down for what is done.
inline std::string goalAmount(const Numbers &n, float amount, bool up) {
  const bool tenths = goalNumbers(n).decimals && amount < 100;
  const float scale = tenths ? 10 : 1;
  const long value = (long)(up ? std::ceil(amount * scale - 0.01f) : std::floor(amount * scale + 0.01f));
  const std::string text = tenths ? std::to_string(value / 10) + "." + std::to_string(value % 10) : withThousands(value);
  return text + " " + goalUnit(n, tenths ? 0 : value);
}

inline GoalView goalView(const Numbers &n) {
  const GoalNumbers g = goalNumbers(n);
  GoalView view;
  view.label = n.goalType == "time" ? "TIME" : n.goalType == "count" ? "ACTIVITIES"
             : n.goalType == "elevation" ? "ELEVATION" : "DISTANCE";
  // Seven digits do not fit the giant fonts.
  const bool known = g.total >= 0;
  view.total = !known || g.total >= 1000000 ? "--" : g.decimals ? formatTotal(g.total) : withThousands((long)(g.total + 0.01f));
  view.unit = goalUnit(n, n.totals.count);
  if (g.goal <= 0) return view;

  const bool wholeGoal = !g.decimals || g.goal >= 100 || std::fabs(g.goal - std::round(g.goal)) < 0.05f;
  view.goal =
      (wholeGoal ? withThousands(std::lround(g.goal)) : numberText(g.goal, 1, 100)) + " " + goalUnit(n, std::lround(g.goal));
  if (!known) {
    view.percent = "--";
    view.done = "-- of " + view.goal;
    return view;
  }
  float percent = std::floor(g.total / g.goal * 1000 + 0.01f) / 10;
  if (g.goal - g.total > 0.001f) percent = std::min(percent, 99.9f);  // 100% only once reached
  view.percent = numberText(percent, percent < 1000 ? 1 : 0, 1e9) + "%";
  view.done = view.percent + " of " + view.goal;
  view.over = g.decimals ? overGoal(g.total, g.goal) : g.total - g.goal >= 1;
  view.rest = goalAmount(n, view.over ? g.total - g.goal : std::max(g.goal - g.total, 0.0f), !view.over) +
              (view.over ? " over" : " to go");
  view.share = progressDone(g.total, g.goal);
  view.tick = view.over ? g.goal / g.total : std::min(n.target, 1.0f);
  return view;
}

// What is left of the goal per week, or all of it in the last week.
inline Stat neededPerWeek(const Numbers &n) {
  const char *label = "NEEDED / WEEK";
  const GoalNumbers g = goalNumbers(n);
  if (g.goal <= 0 || g.total < 0 || n.daysLeft <= 0) return {label, "--", ""};
  const float left = (g.goal - g.total) / std::max(n.daysLeft / 7.0f, 1.0f);
  if (left <= 0) return {label, "0", goalUnit(n, 0)};
  if (n.goalType == "time") return {label, hoursText(std::ceil(left * 60 - 0.01f) / 60), ""};
  const std::string amount = goalAmount(n, left, true);
  const size_t space = amount.find(' ');
  return {label, amount.substr(0, space), amount.substr(space + 1)};
}

// ----- The chosen stats -----

inline Stat periodStat(const std::string &id, const Numbers &n) {
  const Totals &t = n.totals;
  const std::string unit = n.miles ? "mi" : "km";
  if (id == "count") return makeStat(activitiesLabel(n.sport), numberText(t.count, 0, 9999));
  if (id == "time") return makeStat("TIME", hoursText(t.hours));
  if (id == "distance") {
    const float distance = shownDistance(n, t.distance);
    return makeStat("DISTANCE", distance >= 0 && distance < 100000 ? formatTotal(distance) : "--", unit);
  }
  if (id == "elevation") return makeStat("ELEVATION", climbText(n, t.elevation, 999999), n.miles ? "ft" : "m");
  if (id == "avg_distance") {
    return makeStat("AVG DISTANCE", numberText(t.count > 0 ? shownDistance(n, t.distance / t.count) : UNKNOWN, 1, 999.9), unit);
  }
  if (id == "avg_pace") return paceStat(n, "AVG ", t.distance, t.hours * 3600, t.hours > 0 ? t.distance / t.hours : 0);
  if (id == "weekly") return neededPerWeek(n);
  if (id == "work") return makeStat("WORK", numberText(t.work, 0, 999999), "kJ");
  return {};
}

inline Stat latestStat(const std::string &id, const Numbers &n) {
  Latest l = n.latest;
  if (l.distance <= 0) l = Latest();
  const bool any = l.distance > 0;
  if (id == "distance") {
    const float distance = any ? shownDistance(n, l.distance) : UNKNOWN;
    return makeStat("DISTANCE", numberText(distance, distance < 99.995f ? 2 : 1, 999.9), n.miles ? "mi" : "km");
  }
  if (id == "pace") return paceStat(n, "", l.distance, l.seconds, l.speed);
  if (id == "duration") return makeStat("TIME", any && l.seconds < 360000 ? formatDuration(l.seconds) : "--");
  if (id == "elevation") return makeStat("ELEVATION", climbText(n, l.elevation, 99999), n.miles ? "ft" : "m");
  if (id == "max_speed") {
    return makeStat("MAX SPEED", numberText(shownDistance(n, l.maxSpeed), 1, 199.9), n.miles ? "mph" : "km/h");
  }
  if (id == "heart_rate") return makeStat("AVG HR", numberText(l.heartRate, 0, 250), "bpm");
  if (id == "avg_power") {
    return makeStat(l.powerMeter || l.power < 0 ? "AVG POWER" : "EST POWER", numberText(l.power, 0, 2500), "W");
  }
  // Without a power meter Strava only estimates the average.
  if (id == "weighted_power") return makeStat("WTD POWER", numberText(l.powerMeter ? l.weightedPower : UNKNOWN, 0, 2500), "W");
  if (id == "max_power") return makeStat("MAX POWER", numberText(l.powerMeter ? l.maxPower : UNKNOWN, 0, 2500), "W");
  if (id == "cadence") return makeStat("CADENCE", numberText(l.cadence, 0, 250), "rpm");
  return {};
}

// In the order chosen. A layout draws as many as it has room for.
inline std::vector<Stat> shownPeriodStats(const Numbers &n) {
  std::vector<Stat> stats;
  for (const std::string &id : statsToShow(PERIOD_STATS, n.periodStats, n.sport, n.goalType)) {
    stats.push_back(periodStat(id, n));
  }
  return stats;
}

inline std::vector<Stat> shownLatestStats(const Numbers &n) {
  std::vector<Stat> stats;
  for (const std::string &id : statsToShow(LATEST_STATS, n.latestStats, n.sport, "")) {
    stats.push_back(latestStat(id, n));
  }
  return stats;
}

// Every number on the screen as text, to tell whether any of them changed.
inline std::string shownNumbers(const Numbers &n) {
  const GoalView goal = goalView(n);
  std::string all = goal.total + "|" + goal.done + "|" + goal.rest;
  for (const auto &stats : {shownPeriodStats(n), shownLatestStats(n)}) {
    for (const Stat &stat : stats) all += "|" + stat.label + " " + stat.value + " " + stat.unit;
  }
  return all;
}

#include "settings_store.h"
#include <Preferences.h>
#include "dashboard_logic.h"
#include "layout_logic.h"
#include "settings_logic.h"
#include "stat_logic.h"
#include "timezone_logic.h"

static String merged(const String &saved, const String &incoming) {
  return keepOrReplace(saved.c_str(), incoming.c_str()).c_str();
}

// putString returns 0 both on failure and for an empty value.
static bool put(Preferences &prefs, const char *key, const String &value) {
  return prefs.putString(key, value) == value.length();
}

static float loadGoal(Preferences &prefs, const char *key, const char *type, float fallback) {
  const float goal = prefs.getFloat(key, fallback);
  return validGoal(type, goal) ? goal : fallback;
}

Settings settingsLoad() {
  Preferences prefs;
  prefs.begin("config", true);
  Settings s;
  s.ssid         = prefs.getString("ssid", "");
  s.wifiPassword = prefs.getString("password", "");
  s.clientId     = prefs.getString("clientID", "");
  s.clientSecret = prefs.getString("clientSecret", "");
  s.refreshToken = prefs.getString("refreshToken", "");
  s.sport        = prefs.getString("sport", "Run");
  s.title        = prefs.getString("title", "");
  s.goalType     = prefs.getString("goalType", "");
  if (!validGoalType(s.goalType.c_str())) s.goalType = GOAL_TYPES[0];
  s.goal         = prefs.getFloat("goal", 1000.0);  // as it is: older firmware allowed less than 1
  if (!(s.goal > 0 && s.goal <= 100000)) s.goal = 1000.0;
  s.goalTime     = loadGoal(prefs, "goalTime", "time", 100);
  s.goalCount    = loadGoal(prefs, "goalCount", "count", 100);
  s.goalElev     = loadGoal(prefs, "goalElev", "elevation", 10000);
  s.periodStats  = prefs.getString("periodStats", "");
  if (parsePeriodStats(s.periodStats.c_str()).empty()) s.periodStats = "count,time";
  s.latestStats  = prefs.getString("latestStats", "");
  if (parseLatestStats(s.latestStats.c_str()).empty()) s.latestStats = "distance,pace,duration";
  s.units        = prefs.getString("units", "km");
  s.refreshHours = prefs.getInt("refreshHours", 12);
  s.trackPeriod  = prefs.getInt("trackPeriod", 0);
  s.layout       = LAYOUTS[layoutIndex(prefs.getString("layout", "").c_str())].id;
  s.dateFormat   = prefs.getString("dateFormat", "");
  if (!validDateFormat(s.dateFormat.c_str())) s.dateFormat = DATE_FORMATS[0];
  s.timezone     = prefs.getString("timezone", "");
  if (!validTimezone(s.timezone.c_str())) s.timezone = "";
  prefs.end();
  return s;
}

String settingsProblem(const Settings &incoming, const Settings &saved) {
  if (!validSport(incoming.sport.c_str())) return "Sport must be Run, Ride, Swim, Hike or Walk";
  if (!validNumbers(incoming.refreshHours, incoming.trackPeriod)) return "Refresh must be 1-168 hours, period 0-2";
  if (!validGoalType(incoming.goalType.c_str())) return "Unknown goal type";
  // A goal below 1 from older firmware must not block saving the other settings.
  if (!validGoal("distance", incoming.goal) && incoming.goal != saved.goal) return "The distance goal must be 1-100000 km";
  if (!validGoal("time", incoming.goalTime)) return "The time goal must be 1-8784 hours";
  if (!validGoal("count", incoming.goalCount)) return "The activities goal must be a whole number, 1-10000";
  if (!validGoal("elevation", incoming.goalElev)) return "The elevation goal must be 1-300000 m";
  if (parsePeriodStats(incoming.periodStats.c_str()).empty() || parseLatestStats(incoming.latestStats.c_str()).empty()) {
    return "Choose two different numbers for the period and three for the latest activity";
  }
  if (!validLayout(incoming.layout.c_str())) return "Unknown layout";
  if (!validUnits(incoming.units.c_str())) return "Units must be km or mi";
  if (!validDateFormat(incoming.dateFormat.c_str())) return "Unknown date format";
  if (!validTimezone(incoming.timezone.c_str())) return "Unknown time zone";
  return "";
}

bool settingsChangeScreen(const Settings &incoming, const Settings &saved) {
  // A blank secret keeps the saved one; the refresh interval is not shown.
  return incoming.clientSecret.length() > 0 || incoming.refreshToken.length() > 0 ||
         incoming.clientId != saved.clientId || incoming.title != saved.title || incoming.sport != saved.sport ||
         incoming.goalType != saved.goalType || incoming.goal != saved.goal || incoming.goalTime != saved.goalTime ||
         incoming.goalCount != saved.goalCount || incoming.goalElev != saved.goalElev ||
         incoming.periodStats != saved.periodStats || incoming.latestStats != saved.latestStats ||
         incoming.units != saved.units || incoming.trackPeriod != saved.trackPeriod ||
         incoming.layout != saved.layout || incoming.dateFormat != saved.dateFormat ||
         incoming.timezone != saved.timezone;
}

String settingsSave(const Settings &incoming) {
  const Settings saved = settingsLoad();
  const String problem = settingsProblem(incoming, saved);
  if (problem.length() > 0) return problem;

  Preferences prefs;
  if (!prefs.begin("config", false)) return "Could not open settings storage";
  bool ok = put(prefs, "ssid", incoming.ssid);
  ok &= put(prefs, "password", merged(saved.wifiPassword, incoming.wifiPassword));
  ok &= put(prefs, "clientID", incoming.clientId);
  ok &= put(prefs, "clientSecret", merged(saved.clientSecret, incoming.clientSecret));
  ok &= put(prefs, "refreshToken", merged(saved.refreshToken, incoming.refreshToken));
  ok &= put(prefs, "sport", incoming.sport);
  ok &= put(prefs, "title", incoming.title);
  ok &= put(prefs, "goalType", incoming.goalType);
  ok &= prefs.putFloat("goal", incoming.goal) > 0;
  ok &= prefs.putFloat("goalTime", incoming.goalTime) > 0;
  ok &= prefs.putFloat("goalCount", incoming.goalCount) > 0;
  ok &= prefs.putFloat("goalElev", incoming.goalElev) > 0;
  ok &= put(prefs, "periodStats", incoming.periodStats);
  ok &= put(prefs, "latestStats", incoming.latestStats);
  ok &= put(prefs, "units", incoming.units);
  ok &= prefs.putInt("refreshHours", incoming.refreshHours) > 0;
  ok &= prefs.putInt("trackPeriod", incoming.trackPeriod) > 0;
  ok &= put(prefs, "layout", incoming.layout);
  ok &= put(prefs, "dateFormat", incoming.dateFormat);
  ok &= put(prefs, "timezone", incoming.timezone);
  prefs.end();
  return ok ? "" : "Could not write settings";
}

bool settingsSaveWifi(const String &ssid, const String &password) {
  Preferences prefs;
  if (!prefs.begin("config", false)) return false;
  bool ok = put(prefs, "ssid", ssid) && put(prefs, "password", password);
  prefs.end();
  return ok;
}

bool settingsForgetSecrets() {
  Preferences prefs;
  if (!prefs.begin("config", false)) return false;
  bool ok = true;
  for (const char *key : {"password", "clientSecret", "refreshToken"}) {
    // remove() also returns false for a key that was never there.
    prefs.remove(key);
    ok &= !prefs.isKey(key);
  }
  prefs.end();
  return ok;
}

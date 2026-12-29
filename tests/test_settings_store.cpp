#include <cassert>
#include <cmath>
#include <cstdio>
#include <Preferences.h>

#include "settings_store.h"

std::map<std::string, String> Preferences::strings;
std::map<std::string, float> Preferences::floats;
std::map<std::string, int> Preferences::ints;
bool Preferences::unavailable;
bool Preferences::stuck;

int main() {
  // As firmware without goal types, stats and date formats saved them.
  Preferences::strings = {{"ssid", "Home"}, {"password", "secret"}, {"sport", "Ride"}, {"title", "My year"},
                          {"units", "mi"}, {"layout", "filled"}};
  Preferences::floats = {{"goal", 2414.02f}};
  Preferences::ints = {{"refreshHours", 6}, {"trackPeriod", 1}};
  Settings s = settingsLoad();
  assert(s.sport == "Ride" && s.title == "My year" && s.units == "mi" && s.layout == "filled");
  assert(s.goal == 2414.02f && s.refreshHours == 6 && s.trackPeriod == 1);
  assert(s.goalType == "distance" && s.periodStats == "count,time" && s.latestStats == "distance,pace,duration");
  assert(s.dateFormat == "dmy" && s.timezone == "");

  s.timezone = "Asia/Yerevan";
  assert(settingsSave(s) == "" && settingsLoad().timezone == "Asia/Yerevan");
  s.timezone = "Mars/Olympus";
  assert(settingsSave(s) != "" && settingsLoad().timezone == "Asia/Yerevan");
  s = settingsLoad();

  // Each goal type keeps its own goal.
  s.goalType = "elevation";
  s.goalElev = 25000;
  s.periodStats = "weekly,distance";
  s.wifiPassword = "";
  assert(settingsSave(s) == "");
  s = settingsLoad();
  assert(s.goalType == "elevation" && s.goalElev == 25000 && s.goal == 2414.02f && s.periodStats == "weekly,distance");
  assert(s.wifiPassword == "secret");  // blank keeps the saved one

  // A refused setting changes nothing.
  Settings bad = s;
  bad.title = "Other";
  bad.latestStats = "distance,distance,pace";
  assert(settingsSave(bad) != "");
  bad.latestStats = "distance,pace,weekly";  // of the other group
  assert(settingsSave(bad) != "");
  assert(settingsLoad().title == "My year");

  // A goal below 1 km from older firmware does not block other changes, but can't be newly set.
  Preferences::floats["goal"] = 0.5f;
  s = settingsLoad();
  s.layout = "classic";
  assert(settingsSave(s) == "" && settingsLoad().layout == "classic" && settingsLoad().goal == 0.5f);
  s.goal = 0.6f;
  assert(settingsSave(s) != "" && settingsLoad().goal == 0.5f);

  // The preview checks unsaved settings without saving them.
  const Settings saved = settingsLoad();
  Settings unsaved = saved;
  unsaved.sport = "Swim";
  unsaved.goalCount = 250;
  assert(settingsProblem(unsaved, saved) == "");
  unsaved.goalCount = 2.5f;
  assert(settingsProblem(unsaved, saved) != "");
  unsaved = saved;
  unsaved.goal = 0.6f;
  assert(settingsProblem(unsaved, saved) != "");
  assert(settingsLoad().sport == "Ride" && settingsLoad().goalCount == saved.goalCount);

  // Only a change the screen can show redraws it. The page sends blank secrets to keep them.
  Settings page = saved;
  page.clientSecret = "";
  page.refreshToken = "";
  assert(!settingsChangeScreen(page, saved));
  page.refreshHours = saved.refreshHours + 1;
  assert(!settingsChangeScreen(page, saved));
  for (String Settings::*field : {&Settings::title, &Settings::sport, &Settings::clientId, &Settings::clientSecret,
                                  &Settings::refreshToken, &Settings::goalType, &Settings::periodStats,
                                  &Settings::latestStats, &Settings::units, &Settings::layout, &Settings::dateFormat,
                                  &Settings::timezone, &Settings::ledgerColor, &Settings::heatColor,
                                  &Settings::ledgerBlocks, &Settings::heatBlock, &Settings::shoeLimits}) {
    Settings edited = page;
    edited.*field = "new";
    assert(settingsChangeScreen(edited, saved));
  }
  for (float Settings::*field : {&Settings::goal, &Settings::goalTime, &Settings::goalCount, &Settings::goalElev}) {
    Settings edited = page;
    edited.*field += 1;
    assert(settingsChangeScreen(edited, saved));
  }
  page.trackPeriod = saved.trackPeriod + 1;
  assert(settingsChangeScreen(page, saved));

  // Ledger and Heatmap show a whole year, whatever period was saved before them.
  Settings yearly = settingsLoad();
  assert(yearly.ledgerColor == "red" && yearly.heatColor == "ember");
  assert(yearly.ledgerBlocks == "last,totals" && yearly.heatBlock == "last" && yearly.shoeLimits == "");
  yearly.layout = "ledger";
  yearly.trackPeriod = 1;
  assert(settingsSave(yearly) != "");
  yearly.trackPeriod = 0;
  yearly.ledgerColor = "lagoon";
  yearly.ledgerBlocks = "shoes,predict";
  yearly.heatColor = "forest";
  yearly.heatBlock = "totals";
  yearly.shoeLimits = "g12=650";
  yearly.shoes = "[]";
  assert(settingsSave(yearly) == "");
  Preferences::ints["trackPeriod"] = 2;
  yearly = settingsLoad();
  assert(yearly.trackPeriod == 0 && yearly.ledgerColor == "lagoon" && yearly.ledgerBlocks == "shoes,predict");
  assert(yearly.heatColor == "forest" && yearly.heatBlock == "totals" && yearly.shoeLimits == "g12=650");
  assert(yearly.shoes == "[]");
  for (auto [field, value] : {std::pair{&Settings::ledgerColor, "forest"}, {&Settings::heatColor, "lagoon"},
                              {&Settings::ledgerBlocks, "shoes"}, {&Settings::ledgerBlocks, "last,last"},
                              {&Settings::heatBlock, "count"}, {&Settings::shoeLimits, "g12=5"}}) {
    Settings refused = yearly;
    refused.*field = value;
    assert(settingsSave(refused) != "");
    Preferences::strings[field == &Settings::ledgerColor ? "ledgerColor" : field == &Settings::heatColor ? "heatColor"
                         : field == &Settings::ledgerBlocks ? "ledgerBlocks" : field == &Settings::heatBlock ? "heatBlock"
                         : "shoeLimits"] = value;
  }
  yearly = settingsLoad();
  assert(yearly.ledgerColor == "red" && yearly.heatColor == "ember");
  assert(yearly.ledgerBlocks == "last,totals" && yearly.heatBlock == "last" && yearly.shoeLimits == "");
  Preferences::strings["layout"] = "classic";
  assert(settingsLoad().trackPeriod == 2);

  // Damaged values load as their defaults.
  Preferences::strings["goalType"] = "steps";
  Preferences::strings["periodStats"] = "count";
  Preferences::strings["latestStats"] = "pace,pace,pace";
  Preferences::floats["goal"] = NAN;
  Preferences::floats["goalCount"] = 0.5f;
  s = settingsLoad();
  assert(s.goalType == "distance" && s.periodStats == "count,time" && s.latestStats == "distance,pace,duration");
  assert(s.goal == 1000 && s.goalCount == 100);

  // Forgetting only reports success when the values are really gone.
  Preferences::strings = {{"ssid", "Home"}, {"password", "p"}, {"clientSecret", "s"}, {"refreshToken", "t"},
                          {"shoes", "[]"}};
  Preferences::stuck = true;
  assert(!settingsForgetSecrets());
  Preferences::stuck = false;
  Preferences::unavailable = true;
  assert(!settingsForgetSecrets());
  Preferences::unavailable = false;
  assert(settingsForgetSecrets());
  assert(Preferences::strings.size() == 1 && Preferences::strings.count("ssid") == 1);
  assert(settingsForgetSecrets());  // nothing left to remove

  std::puts("settings store tests passed");
}

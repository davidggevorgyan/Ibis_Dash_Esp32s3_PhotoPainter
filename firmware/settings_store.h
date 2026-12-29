#pragma once
#include <Arduino.h>

struct Settings {
  String ssid, wifiPassword, clientId, clientSecret, refreshToken, sport, title;
  String goalType;  // id from stat_logic.h
  // Each goal type keeps its own goal.
  float goal;       // kilometres
  float goalTime;   // hours
  float goalCount;  // activities
  float goalElev;   // metres climbed
  String periodStats;  // ids from stat_logic.h, like "count,time"
  String latestStats;
  String units;  // "km" or "mi", for what is shown
  int refreshHours;
  int trackPeriod;
  String layout;         // id from layout_logic.h
  String dateFormat;     // id from dashboard_logic.h
  String timezone;       // name from timezones.h, or "" for UTC
  String ledgerColor;    // ids from layout_logic.h
  String heatColor;
  String ledgerBlocks;   // ids from stat_logic.h, like "last,totals"
  String heatBlock;
  String shoeLimits;     // see validShoeLimits()
  String shoes;          // from Strava, as JSON: [{"id", "name", "distance"}], or "" without the permission
};

Settings settingsLoad();
// Whether saving these from the page would change what the screen shows.
bool settingsChangeScreen(const Settings &incoming, const Settings &saved);
// Why these can't be saved over the saved ones, as a message for the user, or "".
String settingsProblem(const Settings &incoming, const Settings &saved);
// A blank secret keeps the saved one. Returns "" or a message for the user.
String settingsSave(const Settings &incoming);
// Only the shoes, which each fetch reads again from Strava.
bool settingsSaveShoes(const String &shoes);
// Writes both exactly as given: an empty password is an open network.
bool settingsSaveWifi(const String &ssid, const String &password);
// Returns false if a secret may still be saved.
bool settingsForgetSecrets();

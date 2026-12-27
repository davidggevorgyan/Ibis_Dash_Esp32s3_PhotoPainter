#pragma once
#include <Arduino.h>

struct Settings {
  String ssid, wifiPassword, clientId, clientSecret, refreshToken, sport, title;
  float goal;    // kilometres
  String units;  // "km" or "mi", for what is shown
  int refreshHours;
  int trackPeriod;
  String layout;      // id from layout_logic.h
  String dateFormat;  // id from dashboard_logic.h
};

Settings settingsLoad();
// A blank secret keeps the saved one. Returns "" or a message for the user.
String settingsSave(const Settings &incoming);
// Writes both exactly as given: an empty password is an open network.
bool settingsSaveWifi(const String &ssid, const String &password);
void settingsForgetSecrets();

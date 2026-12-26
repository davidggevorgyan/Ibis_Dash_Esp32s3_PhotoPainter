#pragma once
#include <Arduino.h>

struct Settings {
  String ssid, wifiPassword, clientId, clientSecret, refreshToken, name, sport, title;
  float goal;
  int refreshHours;
  int trackPeriod;
};

Settings settingsLoad();
// A blank secret keeps the saved one. Returns "" or a message for the user.
String settingsSave(const Settings &incoming);
void settingsForgetSecrets();

#pragma once
#include <Arduino.h>

void hotspotStart();  // no-op if already running; drops any station connection
void hotspotLoop();
void hotspotStop();
bool hotspotRunning();
String hotspotSsid();
String hotspotPassword();  // for the screen only: never log or serve it

// Tries the network for 20 s and saves it if it connects. On false the saved
// settings are unchanged and the station is off. A running hotspot stays up.
bool wifiTryAndSave(const String &ssid, const String &password);

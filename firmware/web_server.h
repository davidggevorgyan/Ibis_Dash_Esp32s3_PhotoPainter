#pragma once
#include <Arduino.h>
#include "settings_store.h"

void webStart();   // STA must be connected, or the hotspot running
void webLoop();
void webStop();
bool webRunning();
// True once, a few seconds after the page saved something the dashboard shows.
bool webTakeRefreshRequest();
// True once per network sent from the page, after the reply has had time to leave.
bool webTakeWifiRequest(String &ssid, String &password);
void webSetWifiResult(bool ok);

struct DashboardData;

// Provided by the sketch.
DashboardData dashboardData(const Settings &settings);  // what the screen would show now with these
// False while the numbers are still those of another sport or period, until the next fetch.
bool totalsMatch(const Settings &settings);
void applySavedSettings(bool credentialsChanged);
bool updatePowerOk();  // on USB power, or the battery is full enough to install firmware
String latestActivityName();  // as the header would show it, or ""
extern bool otaCheckRequested;

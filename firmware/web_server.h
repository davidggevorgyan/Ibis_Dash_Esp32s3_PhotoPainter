#pragma once
#include <Arduino.h>

void webStart();   // STA must be connected, or the hotspot running
void webLoop();
void webStop();
bool webRunning();
// True once, a few seconds after the page saved something the dashboard shows.
bool webTakeRefreshRequest();

// Provided by the sketch.
void applySavedSettings(bool credentialsChanged);
extern bool otaCheckRequested;

#pragma once
#include <Arduino.h>

#define OTA_REPO "davidggevorgyan/Ibis_Dash_Esp32s3_PhotoPainter"

const uint8_t *otaCaBundle();        // for other HTTPS clients; one copy in flash
bool otaEnabled();
bool otaIsOnTrial();
bool otaReachGitHub();               // Wi-Fi must be connected
void otaFinishTrial(bool healthy);   // restarts into the old version if unhealthy
void otaCheck(bool onUsb, int batteryPercent);  // Wi-Fi must be connected; restarts after installing
void otaPrintStatus(Print &out);

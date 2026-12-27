#include "wifi_setup.h"

#include <DNSServer.h>
#include <WiFi.h>
#include <esp_system.h>
#include <esp_task_wdt.h>

#include "USBCDC.h"
#include "settings_store.h"
#include "web_server.h"

extern USBCDC USBSerial;

static const unsigned long CONNECT_MS = 20000;
static const size_t PASSWORD_LENGTH = 10;

static DNSServer dns;
static bool running = false;
static char ssidName[sizeof("stravaframe-XXXX")] = "";
static char password[PASSWORD_LENGTH + 1] = "";

void hotspotStart() {
  if (running) return;
  WiFi.disconnect(true);
  // The radio goes on first: esp_random() is only truly random with it running.
  if (!WiFi.mode(WIFI_AP)) return;

  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);
  snprintf(ssidName, sizeof(ssidName), "stravaframe-%02X%02X", mac[4], mac[5]);
  // No look-alikes or wide letters; nothing that needs escaping in a Wi-Fi QR code.
  static const char ALPHABET[] = "abcdefghjknpqrstuvxyz23456789";
  for (size_t i = 0; i < PASSWORD_LENGTH; i++) password[i] = ALPHABET[esp_random() % (sizeof(ALPHABET) - 1)];

  if (!WiFi.softAP(ssidName, password)) {
    USBSerial.println("[wifi] hotspot failed to start");
    WiFi.mode(WIFI_OFF);
    return;
  }
  WiFi.setTxPower(WIFI_POWER_11dBm);
  dns.start(53, "*", WiFi.softAPIP());
  running = true;
  USBSerial.printf("[wifi] hotspot %s started\n", ssidName);
}

void hotspotLoop() {
  if (running) dns.processNextRequest();
}

void hotspotStop() {
  if (!running) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  running = false;
  USBSerial.println("[wifi] hotspot stopped");
}

bool hotspotRunning() { return running; }

String hotspotSsid() { return ssidName; }

String hotspotPassword() { return password; }

bool wifiTryAndSave(const String &ssid, const String &newPassword) {
  // A connection still up would make the test pass without trying.
  WiFi.disconnect(true);
  for (unsigned long start = millis(); WiFi.status() == WL_CONNECTED && millis() - start < 3000;) delay(10);
  delay(200);

  WiFi.mode(running ? WIFI_AP_STA : WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_11dBm);
  WiFi.begin(ssid.c_str(), newPassword.c_str());
  for (unsigned long start = millis(); WiFi.status() != WL_CONNECTED && millis() - start < CONNECT_MS;) {
    esp_task_wdt_reset();
    hotspotLoop();
    webLoop();
    delay(10);
  }

  const bool connected = WiFi.status() == WL_CONNECTED;
  const bool saved = connected && settingsSaveWifi(ssid, newPassword);
  if (saved) {
    WiFi.setTxPower(WIFI_POWER_19_5dBm);
  } else {
    WiFi.disconnect(true);
  }
  USBSerial.println(saved ? "[wifi] new network saved" : "[wifi] new network failed, old one kept");
  return saved;
}

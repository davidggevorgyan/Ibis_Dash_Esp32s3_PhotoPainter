#include "ota_update.h"  // not "update.h": it would shadow <Update.h> on macOS

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <Update.h>
#include <WiFiClientSecure.h>
#include <esp_ota_ops.h>
#include <esp_task_wdt.h>
#include <mbedtls/sha256.h>

#include "USBCDC.h"
#include "ca_bundle.h"
#include "firmware_version.h"
#include "version_logic.h"

extern USBCDC USBSerial;

// Stop the Arduino core from marking a new image valid before we have tested it.
extern "C" bool verifyRollbackLater() { return true; }

static const char *LATEST_URL = "https://api.github.com/repos/" OTA_REPO "/releases/latest";
static int bootState = -1;
static const unsigned long DOWNLOAD_LIMIT_MS = 5UL * 60 * 1000;

// Cached: keeps reporting the state seen at boot, even after the trial marks the
// app valid. The on-device test relies on that.
static int readBootState() {
  if (bootState < 0) {
    esp_ota_img_states_t state = ESP_OTA_IMG_UNDEFINED;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) != ESP_OK) {
      state = ESP_OTA_IMG_UNDEFINED;
    }
    bootState = (int)state;
  }
  return bootState;
}

static const char *stateName(int state) {
  switch (state) {
    case ESP_OTA_IMG_NEW: return "NEW";
    case ESP_OTA_IMG_PENDING_VERIFY: return "PENDING_VERIFY";
    case ESP_OTA_IMG_VALID: return "VALID";
    default: return "UNDEFINED";
  }
}

static int httpGet(HTTPClient &http, WiFiClientSecure &client, const String &url) {
  client.setCACertBundle(CA_BUNDLE);
  client.setHandshakeTimeout(20);
  http.useHTTP10(true);
  http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  http.setUserAgent("stravaframe");
  http.setConnectTimeout(10000);
  http.setTimeout(15000);
  if (!http.begin(client, url)) return -1;
  esp_task_wdt_reset();
  int code = http.GET();
  esp_task_wdt_reset();
  if (code < 0) {
    char reason[100] = "";
    int tls = client.lastError(reason, sizeof(reason));
    if (tls >= 0) {  // after a successful connect, core 2.0.17 returns the socket number here
      tls = 0;
      reason[0] = '\0';
    }
    USBSerial.printf("[OTA] request error %d, TLS %d %s, free heap %u, largest block %u\n", code, tls,
                     reason, ESP.getFreeHeap(), ESP.getMaxAllocHeap());
  }
  return code;
}

static bool fetchLatestTag(String &tag) {
  WiFiClientSecure client;
  HTTPClient http;
  int code = httpGet(http, client, LATEST_URL);
  if (code != 200) {
    USBSerial.printf("[OTA] release check failed: %d\n", code);
    return false;
  }
  JsonDocument filter;
  filter["tag_name"] = true;
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  if (error) {
    USBSerial.printf("[OTA] release JSON is invalid: %s\n", error.c_str());
    return false;
  }
  tag = doc["tag_name"] | "";
  if (tag.length() == 0) {
    USBSerial.println("[OTA] release has no tag_name");
    return false;
  }
  return true;
}

static bool download(const String &tag, int attempt) {
  const String base = "https://github.com/" OTA_REPO "/releases/download/" + tag;

  String expected;
  {
    WiFiClientSecure client;
    HTTPClient http;
    int code = httpGet(http, client, base + "/stravaframe.bin.sha256");
    if (code != 200) {
      USBSerial.printf("[OTA] checksum request failed: %d\n", code);
      return false;
    }
    expected = http.getString().substring(0, 64);
    expected.toLowerCase();
  }
  if (expected.length() != 64) {
    USBSerial.println("[OTA] checksum file is invalid");
    return false;
  }

  WiFiClientSecure client;
  HTTPClient http;
  int code = httpGet(http, client, base + "/stravaframe.bin");
  if (code != 200) {
    USBSerial.printf("[OTA] firmware request failed: %d\n", code);
    return false;
  }
  int remaining = http.getSize();
  if (remaining <= 0 || !Update.begin(remaining)) {
    USBSerial.printf("[OTA] cannot start update: size=%d %s\n", remaining, Update.errorString());
    return false;
  }

  mbedtls_sha256_context sha;
  mbedtls_sha256_init(&sha);
  mbedtls_sha256_starts_ret(&sha, 0);

  static uint8_t buffer[4096];
  WiFiClient *stream = http.getStreamPtr();  // null if the connection already dropped
  const unsigned long started = millis();
  unsigned long lastData = started;
  // The overall limit stops a trickle from feeding the watchdog forever.
  while (stream && remaining > 0 && millis() - started < DOWNLOAD_LIMIT_MS) {
    esp_task_wdt_reset();
    int available = stream->available();
    if (available <= 0) {
      if (!http.connected() || millis() - lastData > 15000) break;
      delay(10);
      continue;
    }
    int wanted = min(min(available, remaining), (int)sizeof(buffer));
    int got = stream->readBytes(buffer, wanted);
    if (got <= 0 || Update.write(buffer, got) != (size_t)got) break;
    mbedtls_sha256_update_ret(&sha, buffer, got);
    remaining -= got;
    lastData = millis();
  }

  uint8_t digest[32];
  mbedtls_sha256_finish_ret(&sha, digest);
  mbedtls_sha256_free(&sha);
  char actual[65];
  for (int i = 0; i < 32; i++) sprintf(actual + i * 2, "%02x", digest[i]);

  if (remaining != 0 || expected != actual) {
    USBSerial.println("[OTA] download incomplete or checksum mismatch");
    Update.abort();
    return false;
  }

  // Counted before the boot slot switches, so a power cut in between still counts.
  Preferences prefs;
  prefs.begin("ota", false);
  prefs.putString("tag", tag);
  prefs.putInt("attempts", attempt);
  prefs.end();

  if (!Update.end()) {  // also selects the new slot
    USBSerial.printf("[OTA] cannot finish update: %s\n", Update.errorString());
    return false;
  }
  return true;
}

const uint8_t *otaCaBundle() { return CA_BUNDLE; }

bool otaEnabled() {
  Version v;
  return parseVersion(FIRMWARE_VERSION, v);
}

bool otaIsOnTrial() { return readBootState() == ESP_OTA_IMG_PENDING_VERIFY; }

bool otaReachGitHub() {
  WiFiClientSecure client;
  HTTPClient http;
  // Any HTTP answer counts, so a GitHub rate limit cannot roll back a good build.
  return httpGet(http, client, LATEST_URL) > 0;
}

void otaFinishTrial(bool healthy) {
  if (!healthy) {
    USBSerial.println("[OTA] trial failed, rolling back");
    delay(200);
    esp_ota_mark_app_invalid_rollback_and_reboot();
    // Only returns if there is no other valid app to boot.
    USBSerial.println("[OTA] rollback not possible, keeping this version");
    esp_ota_mark_app_valid_cancel_rollback();
    return;
  }
  esp_ota_mark_app_valid_cancel_rollback();
  Preferences prefs;
  prefs.begin("ota", false);
  // A release whose binary reports an older version keeps its attempt count,
  // otherwise it would be reinstalled forever.
  if (!isNewer(prefs.getString("tag", "").c_str(), FIRMWARE_VERSION)) prefs.clear();
  prefs.end();
  USBSerial.println("[OTA] new version confirmed");
}

void otaCheck(bool onUsb, int batteryPercent) {
  String tag;
  if (!otaEnabled() || !fetchLatestTag(tag)) return;

  Preferences prefs;
  prefs.begin("ota", false);
  String tried = prefs.getString("tag", "");
  int attempts = prefs.getInt("attempts", 0);
  prefs.end();

  if (!updateAllowed(FIRMWARE_VERSION, tag.c_str(), onUsb, batteryPercent, tried.c_str(), attempts)) {
    USBSerial.println("[OTA] nothing to install");
    return;
  }

  USBSerial.println("[OTA] installing " + tag);
  if (!download(tag, tried == tag ? attempts + 1 : 1)) {
    USBSerial.println("[OTA] install failed");
    return;
  }

  delay(500);
  ESP.restart();
}

void otaPrintStatus(Print &out) {
  Preferences prefs;
  prefs.begin("ota", false);
  out.printf("version=%s partition=%s boot_state=%s tried=%s attempts=%d\n", FIRMWARE_VERSION,
             esp_ota_get_running_partition()->label, stateName(readBootState()),
             prefs.getString("tag", "-").c_str(), prefs.getInt("attempts", 0));
  prefs.end();
}

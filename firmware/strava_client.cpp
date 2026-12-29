#include "strava_client.h"

#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <esp_task_wdt.h>

#include "USBCDC.h"
#include "ota_update.h"
#include "settings_logic.h"
#include "token_logic.h"

extern USBCDC USBSerial;

// Verifies the server certificate. The client must outlive the HTTPClient.
static bool beginStrava(HTTPClient &http, WiFiClientSecure &client, const String &url) {
  client.setCACertBundle(otaCaBundle());
  client.setHandshakeTimeout(20);
  http.setConnectTimeout(10000);
  http.setTimeout(15000);
  return http.begin(client, url);
}

bool stravaRefreshToken(const String &clientId, const String &clientSecret, const String &refreshToken,
                        size_t maxSize, String &accessToken, long &expiresIn) {
  WiFiClientSecure client;
  HTTPClient http;
  int code = -1;
  if (beginStrava(http, client, "https://www.strava.com/oauth/token")) {
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    const String body = String("grant_type=refresh_token&client_id=") + urlEncode(clientId.c_str()).c_str() +
                        "&client_secret=" + urlEncode(clientSecret.c_str()).c_str() +
                        "&refresh_token=" + urlEncode(refreshToken.c_str()).c_str();
    code = http.POST(body);
    esp_task_wdt_reset();
  }

  if (code != 200) {
    USBSerial.print("[FAIL] Token refresh: ");
    USBSerial.println(code);
    http.end();
    return false;
  }

  JsonDocument doc;
  const bool parsed = deserializeJson(doc, http.getString()) == DeserializationError::Ok;
  http.end();
  const char *token = doc["access_token"] | "";
  if (!usableAccessToken(parsed, token, maxSize)) {
    USBSerial.println("[FAIL] Token refresh: no usable token in the reply");
    return false;
  }
  accessToken = token;
  expiresIn = doc["expires_in"] | 21600;
  return true;
}

int stravaReadActivities(const String &accessToken, long after, long before, int perPage, int page,
                         JsonDocument &doc) {
  String url = "https://www.strava.com/api/v3/athlete/activities?";
  url += "after=" + String(after) + "&before=" + String(before);
  url += "&per_page=" + String(perPage) + "&page=" + String(page);

  WiFiClientSecure client;
  HTTPClient http;

  if (!beginStrava(http, client, url)) return -1;
  http.useHTTP10(true);  // no chunked replies, so the body can be parsed as it arrives
  http.addHeader("Authorization", "Bearer " + accessToken);

  int code = http.GET();
  esp_task_wdt_reset();

  if (code != 200) {
    USBSerial.print("API error: ");
    USBSerial.println(code);
    http.end();
    return code;
  }

  JsonDocument filter;
  filter[0]["type"] = true;
  filter[0]["name"] = true;
  filter[0]["start_date_local"] = true;
  filter[0]["distance"] = true;
  filter[0]["moving_time"] = true;
  for (const char *field : {"average_speed", "max_speed", "total_elevation_gain", "average_heartrate", "average_watts",
                            "weighted_average_watts", "max_watts", "device_watts", "kilojoules", "average_cadence"}) {
    filter[0][field] = true;
  }
  filter[0]["map"]["summary_polyline"] = true;

  DeserializationError error = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  esp_task_wdt_reset();
  http.end();
  if (error) {
    USBSerial.print("JSON parse error: ");
    USBSerial.println(error.c_str());
    return -1;
  }

  if (!doc.is<JsonArray>()) {
    USBSerial.println("Response is not an array");
    return -1;
  }
  return 200;
}

String stravaReadShoes(const String &accessToken) {
  WiFiClientSecure client;
  HTTPClient http;
  if (!beginStrava(http, client, "https://www.strava.com/api/v3/athlete")) return "";
  http.useHTTP10(true);
  http.addHeader("Authorization", "Bearer " + accessToken);
  const int code = http.GET();
  esp_task_wdt_reset();

  JsonDocument filter, doc;
  for (const char *field : {"id", "name", "distance", "retired"}) filter["shoes"][0][field] = true;
  const bool parsed =
      code == 200 && !deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  esp_task_wdt_reset();
  http.end();
  if (!parsed) USBSerial.printf("[FAIL] Reading shoes: %d\n", code);
  if (!parsed || !doc["shoes"].is<JsonArray>()) return "";

  static const size_t MOST = 20;  // so that they fit in one saved setting
  JsonDocument kept;
  JsonArray shoes = kept.to<JsonArray>();
  for (JsonObject shoe : doc["shoes"].as<JsonArray>()) {
    if ((shoe["retired"] | false) || shoes.size() == MOST) continue;
    JsonObject entry = shoes.add<JsonObject>();
    entry["id"] = shoe["id"];
    entry["name"] = String(shoe["name"] | "Shoes").substring(0, 60);
    entry["distance"] = shoe["distance"].as<long>();
  }
  String text;
  serializeJson(shoes, text);
  return text;
}

Activity activityFrom(JsonObject json) {
  Activity a;
  a.type = json["type"].as<String>().c_str();
  a.name = json["name"].as<String>().c_str();
  a.start = json["start_date_local"].as<String>().c_str();
  if (!json["map"]["summary_polyline"].isNull()) a.polyline = json["map"]["summary_polyline"].as<String>().c_str();
  a.distance = json["distance"].as<float>();
  a.movingTime = json["moving_time"].as<int>();
  a.averageSpeed = json["average_speed"].as<float>();
  a.maxSpeed = json["max_speed"].as<float>();
  a.elevation = json["total_elevation_gain"] | UNKNOWN;
  a.heartRate = json["average_heartrate"] | UNKNOWN;
  a.power = json["average_watts"] | UNKNOWN;
  a.weightedPower = json["weighted_average_watts"] | UNKNOWN;
  a.maxPower = json["max_watts"] | UNKNOWN;
  a.cadence = json["average_cadence"] | UNKNOWN;
  a.kilojoules = json["kilojoules"] | UNKNOWN;
  a.powerMeter = json["device_watts"] | false;
  return a;
}

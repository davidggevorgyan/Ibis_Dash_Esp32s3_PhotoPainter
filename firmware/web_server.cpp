#include "web_server.h"

#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_task_wdt.h>

#include "USBCDC.h"
#include "dashboard.h"
#include "firmware_version.h"
#include "ota_update.h"
#include "layout_logic.h"
#include "layout_previews.h"
#include "preview_image.h"
#include "settings_logic.h"
#include "settings_store.h"
#include "stat_logic.h"
#include "strava_client.h"
#include "timezone_logic.h"
#include "web_auth.h"
#include "web_pages.h"
#include "wifi_setup.h"

extern USBCDC USBSerial;

static const unsigned long REQUEST_WAIT_MS = 5000;
static const unsigned long REFRESH_DELAY_MS = 5000;
static const unsigned long WIFI_DELAY_MS = 1000;
static const unsigned long UPLOAD_STALL_MS = 10000;
static const unsigned long UPLOAD_LIMIT_MS = 3UL * 60 * 1000;
static const unsigned long PREVIEW_LIMIT_MS = 15000;
static const size_t PREVIEW_PIECE = 4096;

// Why an upload cannot be accepted now, or null.
static const char *uploadProblem() {
  // A new version is only kept if it can join Wi-Fi and reach GitHub.
  if (hotspotRunning()) return "Connect the frame to Wi-Fi first";
  if (!updatePowerOk()) return "Charge the battery to 40% or plug in USB first";
  return nullptr;
}

// Writes the body into the other app slot and selects it; the running firmware is kept on
// any error. `buffer` already holds the first `have` bytes. A refused file is still read to
// the end, so that the answer is not lost. Returns null or a message for the user.
// Nothing else in the loop runs meanwhile, so the frame cannot go to sleep half way.
static const char *receiveFirmware(WiFiClient &client, uint8_t *buffer, size_t capacity, size_t have, size_t size) {
  const char *problem = nullptr;
  size_t received = 0;
  const unsigned long started = millis();
  unsigned long lastData = started;
  while (received < size && millis() - started < UPLOAD_LIMIT_MS) {
    esp_task_wdt_reset();
    if (have == 0) {
      const int waiting = client.available();
      const int got = waiting > 0 ? client.read(buffer, min((size_t)waiting, capacity)) : 0;
      if (got <= 0) {
        if (!client.connected() || millis() - lastData > UPLOAD_STALL_MS) break;
        delay(10);
        continue;
      }
      have = got;
    }
    const size_t count = min(have, size - received);
    if (received == 0) {
      if (buffer[0] != 0xE9) {
        problem = "That is not a firmware file";
      } else if (!Update.begin(size)) {
        problem = "The frame cannot take this file";
      }
    }
    if (!problem && Update.write(buffer, count) != count) problem = "Could not write the firmware";
    received += count;
    have = 0;
    lastData = millis();
  }
  if (received < size) problem = "The upload was interrupted";
  // end() verifies the whole image before it switches slots.
  if (!problem && !Update.end()) problem = "The firmware file is damaged";
  if (problem) Update.abort();
  return problem;
}

// Hands the library a request that has already been received and checked.
class BufferedRequest : public WiFiClient {
public:
  char data[MAX_REQUEST_HEAD + MAX_REQUEST_BODY];
  size_t length = 0;
  size_t at = 0;

  int available() override { return length - at; }
  int read() override { return at < length ? (uint8_t)data[at++] : -1; }
  int read(uint8_t *buffer, size_t size) override {
    size_t count = min(size, length - at);
    memcpy(buffer, data + at, count);
    at += count;
    return count;
  }
  int peek() override { return at < length ? (uint8_t)data[at] : -1; }
  void flush() override {}
};

// WebServer reads requests of any size and blocks while they arrive. This collects
// each one without blocking and with fixed limits, then lets WebServer parse it.
class FrameServer : public WebServer {
public:
  FrameServer() : WebServer(80) {}

  void handleClient() override {
    if (!busy) {
      _currentClient = _server.available();
      if (!_currentClient) return;
      busy = true;
      started = millis();
      request.length = request.at = 0;
    }

    int waiting = _currentClient.available();
    size_t space = sizeof(request.data) - request.length;
    if (waiting > 0 && space > 0) {
      int got = _currentClient.read((uint8_t *)request.data + request.length, min((size_t)waiting, space));
      if (got > 0) request.length += got;
    }

    RequestSize size;
    switch (requestState(request.data, request.length, &size)) {
      case REQUEST_INCOMPLETE: {
        // Browsers open spare connections; an idle one must not hold up a real one.
        bool idle = request.length == 0 && millis() - started > 200 && _server.hasClient();
        if (idle || millis() - started > REQUEST_WAIT_MS || (!_currentClient.connected() && waiting <= 0)) drop();
        return;
      }
      case REQUEST_TOO_LARGE: refuse("413 Payload Too Large"); return;
      case REQUEST_BAD: refuse("400 Bad Request"); return;
      case REQUEST_UPLOAD: upload(size); return;
      case REQUEST_READY: break;
    }

    if (_parseRequest(request)) {
      _currentClient.setTimeout(HTTP_MAX_SEND_WAIT / 1000);
      _contentLength = CONTENT_LENGTH_NOT_SET;
      _handleRequest();
    }
    drop();
  }

  void drop() {
    _currentClient.stop();
    _currentClient = WiFiClient();
    busy = false;
  }

private:
  void answer(const char *status, const char *json) {
    _currentClient.printf("HTTP/1.1 %s\r\nContent-Type: application/json\r\nCache-Control: no-store\r\n"
                          "Content-Length: %u\r\nConnection: close\r\n\r\n%s",
                          status, strlen(json), json);
  }

  // The route's checks happen here, before any of the body is taken. WebServer never
  // sees this request: its multipart reader has no size or time limits.
  void upload(const RequestSize &size) {
    const std::string head(request.data, size.head);
    const std::string host = headerValue(head, "host");
    if (!hostAllowed(host, WiFi.localIP().toString().c_str()) ||
        !originAllowed(headerValue(head, "origin"), host)) {
      return refuse("403 Forbidden", "{\"error\":\"Forbidden\"}");
    }
    if (!authSessionValid(cookieValue(headerValue(head, "cookie"), "stravaframe").c_str())) {
      return refuse("401 Unauthorized", "{\"error\":\"Not logged in\"}");
    }
    char json[100];
    const char *problem = uploadProblem();
    if (problem) {
      snprintf(json, sizeof(json), "{\"error\":\"%s\"}", problem);
      return refuse("409 Conflict", json);
    }

    USBSerial.printf("[web] firmware upload, %u bytes\n", size.body);
    const size_t have = request.length - size.head;
    memmove(request.data, request.data + size.head, have);
    _currentClient.setTimeout(HTTP_MAX_SEND_WAIT / 1000);
    problem = receiveFirmware(_currentClient, (uint8_t *)request.data, sizeof(request.data), have, size.body);
    if (problem) {
      USBSerial.printf("[web] upload refused: %s (%s)\n", problem, Update.errorString());
      snprintf(json, sizeof(json), "{\"error\":\"%s\"}", problem);
      answer("400 Bad Request", json);
      return drop();
    }
    USBSerial.println("[web] upload complete, restarting into it");
    answer("200 OK", "{\"ok\":true}");
    drop();
    delay(1000);
    ESP.restart();
  }

  void refuse(const char *status, const char *json = "") {
    answer(status, json);
    // Closing with unread data resets the connection and can lose the answer.
    uint8_t unread[256];
    for (int i = 0; i < 64 && _currentClient.available() > 0; i++) _currentClient.read(unread, sizeof(unread));
    drop();
  }

  BufferedRequest request;
  bool busy = false;
  unsigned long started = 0;
};

static FrameServer server;
static bool running = false;
static bool routesAdded = false;
static bool refreshPending = false;
static unsigned long refreshAskedAt = 0;
// After the client ID changes: the refresh token and client it replaced. No redraw
// until the token changes or the old client ID is put back.
static String staleToken;
static String staleClientId;
static String stravaState;

enum WifiResult { WIFI_NONE, WIFI_PENDING, WIFI_OK, WIFI_FAILED };
static WifiResult wifiResult = WIFI_NONE;
static bool wifiRequested = false;
static unsigned long wifiAskedAt = 0;
static String requestedSsid;
static String requestedPassword;

static void reply(int code, const JsonDocument &doc) {
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", out);
}

static void replyOk() {
  JsonDocument doc;
  doc["ok"] = true;
  reply(200, doc);
}

static void fail(int code, const String &message) {
  JsonDocument doc;
  doc["error"] = message;
  reply(code, doc);
}

// Applied to every route: refuses other host names and requests from other websites.
static bool allowed() {
  const String host = server.header("Host");
  const bool ownName = hostAllowed(host.c_str(), WiFi.localIP().toString().c_str());
  // Captive portal: every name leads here on the hotspot.
  if (!ownName && hotspotRunning()) {
    server.sendHeader("Location", "http://192.168.4.1/");
    server.send(302, "text/plain", "");
    return false;
  }
  if (!ownName ||
      (server.method() == HTTP_POST && !originAllowed(server.header("Origin").c_str(), host.c_str()))) {
    fail(403, "Forbidden");
    return false;
  }
  return true;
}

static bool loggedIn() {
  return authSessionValid(cookieValue(server.header("Cookie").c_str(), "stravaframe").c_str());
}

static bool lockedOut() {
  int seconds = authLockedFor();
  if (seconds == 0) return false;
  server.sendHeader("Retry-After", String(seconds));
  fail(429, "Too many tries. Wait " + String(seconds) + " seconds.");
  return true;
}

static void startSession() {
  server.sendHeader("Set-Cookie", "stravaframe=" + authStartSession() + "; HttpOnly; SameSite=Strict; Path=/");
  replyOk();
}

static void getPage() {
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Content-Security-Policy",
                    "default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; "
                    "img-src 'self' data:; connect-src 'self'; base-uri 'none'; form-action 'none'; "
                    "frame-ancestors 'none'");
  server.sendHeader("Referrer-Policy", "no-referrer");
  server.send_P(200, "text/html; charset=utf-8", SETTINGS_PAGE);
}

static void getPreview() {
  for (const LayoutPreview &preview : LAYOUT_PREVIEWS) {
    if (server.uri() == preview.path) {
      return server.send_P(200, "image/png", reinterpret_cast<PGM_P>(preview.png), preview.size);
    }
  }
}

// The settings with those the request sends, except for Wi-Fi and Strava.
static Settings withArguments(Settings s) {
  if (server.hasArg("title")) s.title = server.arg("title");
  if (server.hasArg("sport")) s.sport = server.arg("sport");
  if (server.hasArg("goalType")) s.goalType = server.arg("goalType");
  if (server.hasArg("goal")) s.goal = server.arg("goal").toFloat();
  if (server.hasArg("goalTime")) s.goalTime = server.arg("goalTime").toFloat();
  if (server.hasArg("goalCount")) s.goalCount = server.arg("goalCount").toFloat();
  if (server.hasArg("goalElev")) s.goalElev = server.arg("goalElev").toFloat();
  if (server.hasArg("periodStats")) s.periodStats = server.arg("periodStats");
  if (server.hasArg("latestStats")) s.latestStats = server.arg("latestStats");
  if (server.hasArg("units")) s.units = server.arg("units");
  if (server.hasArg("refreshHours")) s.refreshHours = server.arg("refreshHours").toInt();
  if (server.hasArg("trackPeriod")) s.trackPeriod = server.arg("trackPeriod").toInt();
  if (server.hasArg("layout")) s.layout = server.arg("layout");
  if (server.hasArg("dateFormat")) s.dateFormat = server.arg("dateFormat");
  if (server.hasArg("timezone")) s.timezone = server.arg("timezone");
  if (server.hasArg("ledgerColor")) s.ledgerColor = server.arg("ledgerColor");
  if (server.hasArg("heatColor")) s.heatColor = server.arg("heatColor");
  if (server.hasArg("ledgerBlocks")) s.ledgerBlocks = server.arg("ledgerBlocks");
  if (server.hasArg("heatBlock")) s.heatBlock = server.arg("heatBlock");
  if (server.hasArg("shoeLimits")) s.shoeLimits = server.arg("shoeLimits");
  return s;
}

// The settings to preview, or false after answering that they can't be used.
static bool previewSettings(Settings &settings) {
  const Settings saved = settingsLoad();
  settings = withArguments(saved);
  const String problem = settingsProblem(settings, saved);
  if (problem.length() > 0) fail(400, problem);
  return problem.length() == 0;
}

// The screen as it would be drawn now, with the settings the request sends.
static void getPreviewImage() {
  Settings settings;
  if (!previewSettings(settings)) return;
  uint8_t *buffer = static_cast<uint8_t *>(ps_malloc(PreviewImage::SIZE));
  if (!buffer) return fail(503, "Not enough memory for the preview");

  const unsigned long started = millis();
  PreviewImage image(buffer);
  dashboardDraw(image, dashboardData(settings), settings.layout.c_str());
  const unsigned long drawn = millis();
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(PreviewImage::SIZE);
  server.send(200, "image/bmp", "");

  // In pieces, so that a slow connection cannot outlast the watchdog. FrameServer closes it afterwards.
  WiFiClient client = server.client();
  size_t sent = 0;
  while (sent < PreviewImage::SIZE && client.connected() && millis() - drawn < PREVIEW_LIMIT_MS) {
    esp_task_wdt_reset();
    const size_t count = min(PREVIEW_PIECE, PreviewImage::SIZE - sent);
    const size_t written = client.write(buffer + sent, count);
    sent += written;
    if (written < count) break;
  }
  free(buffer);
  USBSerial.printf("[web] preview %s: drawn in %lu ms, %s %lu ms\n", settings.layout.c_str(), drawn - started,
                   sent == PreviewImage::SIZE ? "sent in" : "stopped after", millis() - drawn);
}

class NoPicture : public Adafruit_GFX {
public:
  NoPicture() : Adafruit_GFX(PreviewImage::WIDTH_PX, PreviewImage::HEIGHT_PX) {}
  void drawPixel(int16_t, int16_t, uint16_t) override {}
  void fillScreen(uint16_t) override {}
};

class PartList : public Parts {
public:
  explicit PartList(JsonArray list) : list(list) {}
  void begin(const Part &part) override {
    JsonObject entry = list.add<JsonObject>();
    entry["name"] = part.name;
    entry["x"] = part.x;
    entry["y"] = part.y;
    entry["width"] = part.width;
    entry["height"] = part.height;
  }

private:
  JsonArray list;
};

// Where each part of that picture is.
static void getPreviewParts() {
  Settings settings;
  if (!previewSettings(settings)) return;
  JsonDocument doc;
  doc["loaded"] = totalsMatch(settings);
  NoPicture nowhere;
  PartList parts(doc["parts"].to<JsonArray>());
  dashboardDraw(nowhere, dashboardData(settings), settings.layout.c_str(), parts);
  reply(200, doc);
}

static void getState() {
  JsonDocument doc;
  doc["mode"] = !authHasPassword() ? "setup" : loggedIn() ? "ready" : "login";
  reply(200, doc);
}

static void postSetup() {
  if (authHasPassword()) return fail(403, "A password is already set");
  if (lockedOut()) return;
  const String password = server.arg("password");
  if (!passwordOk(password.c_str())) return fail(400, "The password needs 8 to 64 characters");
  if (!authCheckSetupCode(server.arg("code"))) return fail(401, "Wrong or expired code");
  if (!authSetPassword(password)) return fail(500, "Could not save the password");
  startSession();
}

static void postLogin() {
  if (!authHasPassword()) return fail(409, "No password is set yet");
  if (lockedOut()) return;
  if (!authCheckPassword(server.arg("password"))) return fail(401, "Wrong password");
  startSession();
}

static void postLogout() {
  authEndSession();
  server.sendHeader("Set-Cookie", "stravaframe=; HttpOnly; SameSite=Strict; Path=/; Max-Age=0");
  replyOk();
}

// "sports" is left out for a stat that every sport has.
template <size_t N>
static void addStats(JsonArray list, const StatInfo (&stats)[N]) {
  for (const StatInfo &stat : stats) {
    JsonObject entry = list.add<JsonObject>();
    entry["id"] = stat.id;
    entry["name"] = stat.name;
    if (stat.rideName) entry["rideName"] = stat.rideName;
    if (stat.sports == ALL_SPORTS) continue;
    JsonArray sports = entry["sports"].to<JsonArray>();
    for (const char *sport : {"Run", "Ride", "Swim", "Hike", "Walk"}) {
      if (statApplies(stat, sport)) sports.add(sport);
    }
  }
}

template <size_t N>
static void addColors(JsonArray list, const LayoutColor (&colors)[N]) {
  for (const LayoutColor &color : colors) {
    JsonObject entry = list.add<JsonObject>();
    entry["id"] = color.id;
    entry["name"] = color.name;
    entry["inks"] = color.inks;
  }
}

static void getSettings() {
  const Settings s = settingsLoad();
  JsonDocument doc;
  doc["ssid"] = s.ssid;
  doc["sport"] = s.sport;
  doc["title"] = s.title;
  doc["latestActivity"] = latestActivityName();
  doc["goalType"] = s.goalType;
  doc["goal"] = s.goal;
  doc["goalTime"] = s.goalTime;
  doc["goalCount"] = s.goalCount;
  doc["goalElev"] = s.goalElev;
  doc["periodStats"] = s.periodStats;
  doc["latestStats"] = s.latestStats;
  addStats(doc["periodStatNames"].to<JsonArray>(), PERIOD_STATS);
  addStats(doc["latestStatNames"].to<JsonArray>(), LATEST_STATS);
  doc["units"] = s.units;
  doc["refreshHours"] = s.refreshHours;
  doc["trackPeriod"] = s.trackPeriod;
  doc["layout"] = s.layout;
  JsonArray layouts = doc["layouts"].to<JsonArray>();
  for (const LayoutInfo &layout : LAYOUTS) {
    JsonObject entry = layouts.add<JsonObject>();
    entry["id"] = layout.id;
    entry["name"] = layout.name;
    if (yearlyLayout(layout.id)) entry["yearly"] = true;
  }
  doc["ledgerColor"] = s.ledgerColor;
  doc["heatColor"] = s.heatColor;
  addColors(doc["ledgerColors"].to<JsonArray>(), LEDGER_COLORS);
  addColors(doc["heatColors"].to<JsonArray>(), HEAT_COLORS);
  doc["ledgerBlocks"] = s.ledgerBlocks;
  doc["heatBlock"] = s.heatBlock;
  addStats(doc["blockNames"].to<JsonArray>(), BLOCKS);
  doc["shoeLimits"] = s.shoeLimits;
  if (s.shoes.length() > 0) doc["shoes"] = serialized(s.shoes);  // left out without the permission to read them
  doc["dateFormat"] = s.dateFormat;
  JsonArray dateFormats = doc["dateFormats"].to<JsonArray>();
  for (const char *format : DATE_FORMATS) {
    JsonObject entry = dateFormats.add<JsonObject>();
    entry["id"] = format;
    entry["name"] = formatDate("2026-12-24", format);
  }
  doc["timezone"] = s.timezone;
  JsonArray timezones = doc["timezones"].to<JsonArray>();
  for (const Timezone &zone : TIMEZONES) timezones.add(zone.name);
  doc["clientID"] = s.clientId;
  doc["passwordSet"] = s.wifiPassword.length() > 0;
  doc["clientSecretSet"] = s.clientSecret.length() > 0;
  doc["refreshTokenSet"] = s.refreshToken.length() > 0;
  doc["version"] = FIRMWARE_VERSION;
  reply(200, doc);
}

static void savedFromPage(bool credentialsChanged, bool screenChanged) {
  applySavedSettings(credentialsChanged);
  const Settings now = settingsLoad();
  if (now.refreshToken != staleToken || now.clientId == staleClientId) staleToken = "";
  // An earlier change may still be waiting for its redraw.
  refreshPending = (refreshPending || screenChanged) && staleToken.length() == 0;
  refreshAskedAt = millis();
}

static void postSettings() {
  const Settings saved = settingsLoad();
  Settings s = withArguments(saved);
  const String clientId = trimmed(server.arg("clientID").c_str()).c_str();
  if (server.hasArg("clientID")) s.clientId = clientId;
  // Blank keeps the saved secret; the Wi-Fi fields are never taken from here.
  s.clientSecret = trimmed(server.arg("clientSecret").c_str()).c_str();
  s.refreshToken = trimmed(server.arg("refreshToken").c_str()).c_str();
  s.wifiPassword = "";
  if (s.refreshToken.length() > 0) s.shoes = "";  // perhaps another account
  if (!validCredentials(clientId.c_str(), s.clientSecret.c_str(), s.refreshToken.c_str())) {
    return fail(400, "The client ID is a number; the client secret and refresh token are letters and digits");
  }

  bool credentialsChanged = s.clientId != saved.clientId || s.clientSecret.length() > 0 || s.refreshToken.length() > 0;
  const bool screenChanged = settingsChangeScreen(s, saved);
  bool redraws = false;
  if (screenChanged || s.refreshHours != saved.refreshHours) {
    const String problem = settingsSave(s);
    if (problem.length() > 0) return fail(400, problem);
    if (s.clientId != saved.clientId && staleToken.length() == 0) {
      staleToken = saved.refreshToken;
      staleClientId = saved.clientId;
    }
    savedFromPage(credentialsChanged, screenChanged);
    // The same conditions loop() checks before it redraws.
    const Settings now = settingsLoad();
    redraws = refreshPending && !hotspotRunning() && now.ssid.length() > 0 && now.clientId.length() > 0 &&
              now.clientSecret.length() > 0 && now.refreshToken.length() > 0;
  }
  JsonDocument doc;
  doc["ok"] = true;
  doc["redraws"] = redraws;
  reply(200, doc);
}

static void postWifi() {
  if (wifiResult == WIFI_PENDING) return fail(409, "Already trying a network");
  const Settings saved = settingsLoad();
  const String ssid = server.arg("ssid");
  const String password = wifiPasswordToUse(saved.ssid.c_str(), saved.wifiPassword.c_str(), ssid.c_str(),
                                            server.arg("password").c_str()).c_str();
  if (!validWifi(ssid.c_str(), password.c_str())) {
    return fail(400, "The network name needs 1 to 32 characters; the password 8 to 63, or blank for an open network");
  }
  requestedSsid = ssid;
  requestedPassword = password;
  wifiResult = WIFI_PENDING;
  wifiRequested = true;
  wifiAskedAt = millis();
  JsonDocument doc;
  doc["ok"] = true;
  reply(202, doc);
}

static void getWifiResult() {
  if (wifiResult == WIFI_NONE) return fail(404, "No network change was made");
  JsonDocument doc;
  doc["result"] = wifiResult == WIFI_PENDING ? "pending" : wifiResult == WIFI_OK ? "ok" : "failed";
  reply(200, doc);
}

// With "shoes", it also asks for the permission that Strava needs to tell about those.
static void getStravaUrl() {
  const String clientId = settingsLoad().clientId;
  if (!isNumber(clientId.c_str())) return fail(400, "Save your Strava client ID first");
  stravaState = String(esp_random(), HEX) + String(esp_random(), HEX);
  JsonDocument doc;
  doc["url"] = "https://www.strava.com/oauth/authorize?client_id=" + clientId +
               "&response_type=code&redirect_uri=http://stravaframe.local&state=" + stravaState +
               "&approval_prompt=force&scope=read,activity:read_all" + (server.arg("shoes") == "1" ? ",profile:read_all" : "");
  reply(200, doc);
}

static void postStravaCode() {
  const String code = extractStravaCode(server.arg("code").c_str()).c_str();
  if (code.length() == 0) return fail(400, "That is not a Strava address or code");
  // Sent when the page was opened by a redirect, so a link from someone else cannot connect their account.
  if (server.hasArg("state") && (stravaState.length() == 0 || server.arg("state") != stravaState)) {
    return fail(400, "That approval is out of date. Tap Connect Strava again.");
  }
  if (hotspotRunning()) return fail(409, "Connect the frame to Wi-Fi first");
  Settings s = settingsLoad();
  if (s.clientId.length() == 0 || s.clientSecret.length() == 0) {
    return fail(400, "Save your Strava client ID and client secret first");
  }

  String token, accessToken;
  int status;
  {
    WiFiClientSecure client;
    client.setCACertBundle(otaCaBundle());
    client.setHandshakeTimeout(20);
    HTTPClient http;
    http.useHTTP10(true);
    http.setConnectTimeout(10000);
    http.setTimeout(15000);
    if (!http.begin(client, "https://www.strava.com/oauth/token")) return fail(502, "Could not reach Strava");
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    const String body = String("grant_type=authorization_code&client_id=") + urlEncode(s.clientId.c_str()).c_str() +
                        "&client_secret=" + urlEncode(s.clientSecret.c_str()).c_str() + "&code=" + code;
    esp_task_wdt_reset();
    status = http.POST(body);
    esp_task_wdt_reset();
    if (status == 200) {
      JsonDocument filter;
      filter["refresh_token"] = true;
      filter["access_token"] = true;
      JsonDocument doc;
      if (!deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter))) {
        token = doc["refresh_token"] | "";
        accessToken = doc["access_token"] | "";
      }
    }
    http.end();
  }
  if (token.length() == 0) {
    USBSerial.printf("[web] Strava code exchange failed: %d\n", status);
    return fail(502, "Strava refused the code (" + String(status) + "). Approve again and paste the new address.");
  }

  s.refreshToken = token;
  s.shoes = stravaReadShoes(accessToken);
  const String problem = settingsSave(s);
  if (problem.length() > 0) return fail(400, problem);
  savedFromPage(true, true);
  replyOk();
}

static void postUpdateCheck() {
  if (!otaEnabled()) return fail(409, "This build does not update itself");
  if (hotspotRunning()) return fail(409, "Connect the frame to Wi-Fi first");
  otaCheckRequested = true;
  replyOk();
}

// The page asks this first: a refusal sent while the file is still arriving can get lost.
static void getUpload() {
  const char *problem = uploadProblem();
  if (problem) return fail(409, problem);
  replyOk();
}

static void postPassword() {
  if (lockedOut()) return;
  const String password = server.arg("password");
  if (!passwordOk(password.c_str())) return fail(400, "The password needs 8 to 64 characters");
  if (!authCheckPassword(server.arg("current"))) return fail(403, "Wrong current password");
  if (!authSetPassword(password)) return fail(500, "Could not save the password");
  startSession();
}

static void route(const char *path, HTTPMethod method, void (*handler)(), bool needsSession) {
  server.on(path, method, [handler, needsSession]() {
    if (!allowed()) return;
    if (needsSession && !loggedIn()) return fail(401, "Not logged in");
    handler();
  });
}

static void addRoutes() {
  static const char *headers[] = {"Cookie", "Host", "Origin"};
  server.collectHeaders(headers, 3);
  route("/", HTTP_GET, getPage, false);
  for (const LayoutPreview &preview : LAYOUT_PREVIEWS) route(preview.path, HTTP_GET, getPreview, true);
  route("/api/state", HTTP_GET, getState, false);
  route("/api/setup", HTTP_POST, postSetup, false);
  route("/api/login", HTTP_POST, postLogin, false);
  route("/api/logout", HTTP_POST, postLogout, true);
  route("/api/preview", HTTP_GET, getPreviewParts, true);
  route("/api/preview.bmp", HTTP_GET, getPreviewImage, true);
  route("/api/settings", HTTP_GET, getSettings, true);
  route("/api/settings", HTTP_POST, postSettings, true);
  route("/api/wifi", HTTP_POST, postWifi, true);
  route("/api/wifi/result", HTTP_GET, getWifiResult, true);
  route("/api/strava/url", HTTP_GET, getStravaUrl, true);
  route("/api/strava/code", HTTP_POST, postStravaCode, true);
  route("/api/update/check", HTTP_POST, postUpdateCheck, true);
  route("/api/update/upload", HTTP_GET, getUpload, true);  // the POST is FrameServer::upload
  route("/api/password", HTTP_POST, postPassword, true);
  server.onNotFound([]() {
    if (allowed()) fail(404, "Not found");
  });
}

void webStart() {
  if (running) return;
  if (!routesAdded) {
    addRoutes();
    routesAdded = true;
  }
  server.begin();
  if (MDNS.begin("stravaframe")) MDNS.addService("http", "tcp", 80);
  running = true;
  const IPAddress ip = hotspotRunning() ? WiFi.softAPIP() : WiFi.localIP();
  USBSerial.printf("[web] settings page at http://stravaframe.local and http://%s, free heap %u\n",
                   ip.toString().c_str(), ESP.getFreeHeap());
}

void webLoop() {
  if (running) server.handleClient();
}

void webStop() {
  if (!running) return;
  server.drop();
  server.close();
  MDNS.end();
  running = false;
  if (wifiRequested) {
    wifiRequested = false;
    wifiResult = WIFI_FAILED;
  }
}

bool webTakeWifiRequest(String &ssid, String &password) {
  if (!wifiRequested || millis() - wifiAskedAt < WIFI_DELAY_MS) return false;
  wifiRequested = false;
  ssid = requestedSsid;
  password = requestedPassword;
  requestedPassword = "";
  return true;
}

void webSetWifiResult(bool ok) { wifiResult = ok ? WIFI_OK : WIFI_FAILED; }

bool webRunning() { return running; }

bool webTakeRefreshRequest() {
  if (!refreshPending || millis() - refreshAskedAt < REFRESH_DELAY_MS) return false;
  refreshPending = false;
  return true;
}

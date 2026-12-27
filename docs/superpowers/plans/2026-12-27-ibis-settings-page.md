# Ibis Dash Settings Page Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Every setting is edited on a web page served by the frame, saved secrets can be replaced but never read, and a new frame can be set up from a phone.

**Architecture:** Pure rules (merging, validation, lockout, code extraction) go in a header tested on the Mac. NVS access, password handling, the web server, Wi-Fi setup and the QR screens each get their own file. The main sketch only decides when the server runs.

**Tech Stack:** Arduino-ESP32 2.0.17 (`WebServer`, `DNSServer`, `ESPmDNS`, `Update`, `Preferences`), mbedTLS PBKDF2, ESP-IDF `qrcode.h`, GxEPD2.

**Spec:** `docs/superpowers/specs/2026-12-26-ibis-ota-settings-editorial-design.md` (section "Settings page" and "Manual upload").

## Global Constraints

- Secrets (`password`, `clientSecret`, `refreshToken`, settings password) are never returned by any web or USB response, never logged, and never placed in HTML. They show only **Set** or **Not set**.
- A blank or missing secret field keeps the saved value.
- Settings stay in NVS namespace `config` with the existing keys: `ssid`, `password`, `clientID`, `clientSecret`, `refreshToken`, `name`, `sport`, `title`, `goal` (float), `refreshHours` (int), `trackPeriod` (int 0 yearly, 1 monthly, 2 weekly).
- Settings password: at least 8 characters. First-setup code: 6 digits, shown only on the frame's screen.
- KEY is GPIO 4. Short press: page for 10 minutes. Held 10 seconds: remove settings password, Wi-Fi password, client secret and refresh token.
- Address `http://ibis.local`, IP as fallback. Hotspot page `http://192.168.4.1`, random hotspot password.
- Strava scope `read,activity:read_all`.
- New Wi-Fi details are tested before saving; if the test fails the old ones stay.
- Plain HTTP, no cloud, no new third-party library.
- While an update is on trial the server does not start.
- Never write the bootloader or partition table, never erase flash, never `setInsecure()`.
- The watchdog (120 s) is fed in every loop that can block.

## File structure

| File | Job |
|---|---|
| `firmware/settings_logic.h` | Pure rules, no Arduino headers |
| `tests/test_settings_logic.cpp` | Host tests for those rules |
| `firmware/settings_store.{h,cpp}` | Read, merge and write NVS |
| `firmware/web_auth.{h,cpp}` | Password hash, setup code, session, lockout |
| `firmware/web_pages.h` | HTML, CSS and JavaScript (PROGMEM) |
| `firmware/web_server.{h,cpp}` | Routes |
| `firmware/wifi_setup.{h,cpp}` | Hotspot, captive DNS, test-before-save |
| `firmware/qr_screen.{h,cpp}` | QR code and text screens |

---

### Task 1: Free internal RAM

Static RAM is at 77%. The display buffer is 192 KB of it, and the web server and HTTPS need that room.

**Files:** Modify `firmware/IBIS_V40.ino` (display declaration, about line 190).

- [ ] **Step 1:** Change the template height to a quarter page:

```cpp
GxEPD2_7C<GxEPD2_730c_GDEP073E01, GxEPD2_730c_GDEP073E01::HEIGHT / 4> display(
  GxEPD2_730c_GDEP073E01(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY)
);
```

- [ ] **Step 2:** Read every `firstPage()` / `nextPage()` loop. Each body now runs four times: move anything with side effects (network, counters, NVS) out of the loop. Feed the watchdog inside each loop body.
- [ ] **Step 3:** `tools/build.sh 1.1.0`. Expected: global variables drop by about 144 KB (below 40%).
- [ ] **Step 4:** Flash, send `FETCH_STRAVA`, then ask the user to compare the screen with the previous one. No missing bands or shifted content.
- [ ] **Step 5:** Commit `perf: draw the display in four pages to free RAM`.

---

### Task 2: Settings rules (test first)

**Files:** Create `firmware/settings_logic.h`, `tests/test_settings_logic.cpp`. Modify `tests/run.sh`.

**Interfaces — Produces:** `keepOrReplace`, `passwordOk`, `lockoutSeconds`, `extractStravaCode`, `validSport`, `validNumbers`.

- [ ] **Step 1: Write the failing test** `tests/test_settings_logic.cpp`:

```cpp
#include <cassert>
#include <cstdio>
#include "settings_logic.h"

int main() {
  assert(keepOrReplace("old", "") == "old");
  assert(keepOrReplace("old", "new") == "new");
  assert(keepOrReplace("", "") == "");

  assert(!passwordOk("1234567"));
  assert(passwordOk("12345678"));
  assert(!passwordOk(std::string(65, 'a')));

  assert(lockoutSeconds(0) == 0);
  assert(lockoutSeconds(2) == 0);
  assert(lockoutSeconds(3) == 5);
  assert(lockoutSeconds(4) == 10);
  assert(lockoutSeconds(100) == 300);

  assert(extractStravaCode("http://localhost/?state=&code=abc123&scope=read") == "abc123");
  assert(extractStravaCode("  abc123  ") == "abc123");
  assert(extractStravaCode("http://localhost/?error=access_denied") == "");
  assert(extractStravaCode("http://localhost/?code=ab%26cd") == "");
  assert(extractStravaCode("") == "");

  assert(validSport("Run") && validSport("Walk") && !validSport("run"));
  assert(validNumbers(1000, 12, 0));
  assert(!validNumbers(0, 12, 0));
  assert(!validNumbers(1000, 0, 0));
  assert(!validNumbers(1000, 169, 0));
  assert(!validNumbers(1000, 12, 3));
  puts("settings logic: OK");
}
```

- [ ] **Step 2:** Add to `tests/run.sh`, then run it. Expected: FAIL, `settings_logic.h` not found.

```bash
c++ -std=c++17 -Wall -Werror -Ifirmware tests/test_settings_logic.cpp -o build/test_settings_logic
build/test_settings_logic
```

- [ ] **Step 3: Write** `firmware/settings_logic.h`:

```cpp
#pragma once
#include <cctype>
#include <string>

inline std::string keepOrReplace(const std::string &saved, const std::string &incoming) {
  return incoming.empty() ? saved : incoming;
}

inline bool passwordOk(const std::string &p) { return p.size() >= 8 && p.size() <= 64; }

// Seconds to refuse further tries after this many consecutive failures.
inline int lockoutSeconds(int failures) {
  if (failures < 3) return 0;
  if (failures > 9) return 300;
  int s = 5 << (failures - 3);
  return s > 300 ? 300 : s;
}

// Accepts the pasted redirect address or the bare code. Returns "" if unusable.
inline std::string extractStravaCode(const std::string &pasted) {
  size_t first = pasted.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) return "";
  std::string s = pasted.substr(first, pasted.find_last_not_of(" \t\r\n") - first + 1);
  size_t at = s.find("code=");
  if (at != std::string::npos) {
    s = s.substr(at + 5);
    s = s.substr(0, s.find('&'));
  }
  for (char c : s) {
    if (!std::isalnum((unsigned char)c)) return "";
  }
  return s;
}

inline bool validSport(const std::string &s) {
  return s == "Run" || s == "Ride" || s == "Swim" || s == "Hike" || s == "Walk";
}

inline bool validNumbers(float goal, int refreshHours, int trackPeriod) {
  return goal > 0 && goal <= 100000 && refreshHours >= 1 && refreshHours <= 168 && trackPeriod >= 0 && trackPeriod <= 2;
}
```

- [ ] **Step 4:** `tests/run.sh`. Expected: both tests print OK.
- [ ] **Step 5:** Commit `feat: settings rules with host tests`.

---

### Task 3: Settings store and USB secret changes

**Files:** Create `firmware/settings_store.{h,cpp}`. Modify `firmware/IBIS_V40.ino` (`sendCurrentConfig`, `saveConfigFromSerial`), `app/Ibis.py` (about lines 892-911 and 1247).

**Interfaces — Consumes:** Task 2 rules. **Produces:**

```cpp
struct Settings {
  String ssid, wifiPassword, clientId, clientSecret, refreshToken, name, sport, title;
  float goal; int refreshHours; int trackPeriod;
};
Settings settingsLoad();
// Merges secrets with keepOrReplace, validates, writes. Returns "" or a message for the user.
String settingsSave(const Settings &incoming);
void settingsForgetSecrets();   // password, clientSecret, refreshToken
```

- [ ] **Step 1:** Implement with `Preferences` namespace `config`. Defaults as in `loadConfiguration()`. `settingsSave` writes nothing when `validSport` or `validNumbers` fails.
- [ ] **Step 2:** `GET_CONFIG` returns `passwordSet`, `clientSecretSet`, `refreshTokenSet` (booleans) instead of the three values. All other fields unchanged.
- [ ] **Step 3:** `SET_CONFIG` starts from `settingsLoad()`, overwrites only the keys present, and saves through `settingsSave`. Reply `ERROR` with the message if it fails. Keep the existing cache and redraw resets.
- [ ] **Step 4:** In `app/Ibis.py` leave the three secret entries blank after loading and label each "(saved)" when its `...Set` flag is true. Treat Strava as configured when `clientID` and both `...Set` flags are true.
- [ ] **Step 5:** `tools/serial_cmd.py` refuses `GET_CONFIG` on purpose. Add a `--keys` mode to it that sends `GET_CONFIG`, parses the JSON line and prints only the key names, never the raw reply.
- [ ] **Step 6:** `python3 -m py_compile app/Ibis.py tools/serial_cmd.py`, build, flash, `python3 tools/serial_cmd.py --keys`. Expected: the three `...Set` keys, and no `password`, `clientSecret` or `refreshToken`.
- [ ] **Step 7:** Commit `feat: secrets are write-only over USB`.

---

### Task 4: Password, web server and settings page

**Files:** Create `firmware/web_auth.{h,cpp}`, `firmware/web_pages.h`, `firmware/web_server.{h,cpp}`, `firmware/qr_screen.{h,cpp}`. Modify `firmware/IBIS_V40.ino` (`loop`, serial commands).

**Interfaces — Consumes:** Tasks 2-3. **Produces:**

```cpp
// web_auth.h
bool authHasPassword();
bool authSetPassword(const String &password);       // false if passwordOk fails
bool authCheckPassword(const String &password);
String authNewSetupCode();                          // 6 digits, kept in RAM
bool authCheckSetupCode(const String &code);
String authStartSession();                          // 32 hex chars, one session, 30 min idle
bool authSessionValid(const String &token);
void authEndSession();
int authLockedFor();                                // seconds, 0 if a try is allowed
void authForget();
// web_server.h
void webStart();   // STA must be connected, or the hotspot running
void webLoop();
void webStop();
bool webRunning();
// qr_screen.h
void qrScreenShow(const String &qrText, const String &line1, const String &line2, const String &line3);
```

Password storage: NVS namespace `auth`, 16 random bytes of salt (`esp_fill_random`) and PBKDF2-HMAC-SHA256, 10000 iterations, via `mbedtls_pkcs5_pbkdf2_hmac`. Compare hashes, codes and tokens in constant time. Failures feed `lockoutSeconds`; while locked, refuse without checking.

Routes (all others 404):

| Route | Auth | Does |
|---|---|---|
| `GET /` | none | The page (static HTML, no values in it) |
| `GET /api/state` | none | `{"mode":"setup"\|"login"\|"ready"}` |
| `POST /api/setup` | setup code | `code`, `password`: sets password, starts session |
| `POST /api/login` | password | Starts session |
| `POST /api/logout` | session | Ends session |
| `GET /api/settings` | session | Non-secret fields, `passwordSet`, `clientSecretSet`, `refreshTokenSet`, `version` |
| `POST /api/settings` | session | Saves all fields except `ssid` and `wifiPassword` (Task 6) |
| `GET /api/strava/url` | session | Authorize URL, `redirect_uri=http://localhost`, scope `read,activity:read_all` |
| `POST /api/strava/code` | session | `extractStravaCode`, exchange at `/oauth/token` by POST body, save refresh token. Uses the CA bundle |
| `POST /api/update/check` | session | Sets `otaCheckRequested` |
| `POST /api/password` | session + current password | Changes it |

Request rules, applied to every route: the `Host` header is `ibis.local`, the current IP or `192.168.4.1` (else 403). On POST, an `Origin` header that does not match `Host` is 403. The session cookie is `HttpOnly; SameSite=Strict; Path=/`. Call `server.collectHeaders` for `Cookie`, `Host`, `Origin`. Request bodies over 2 KB are refused.

Page: one column, works on a phone, no external files. Views: setup, login, settings. Secret inputs are `type="password"`, empty, with "Set" or "Not set" beside them. Values are filled with `.value` / `.textContent`, never `innerHTML`.

- [ ] **Step 1:** Write `web_auth` and `web_server` to the interfaces and table above.
- [ ] **Step 2:** `qrScreenShow` draws with `esp_qrcode_generate` (`<qrcode.h>`, `display_func` draws each module as a filled square) and three lines of text.
- [ ] **Step 3:** In `loop()` (USB power): keep Wi-Fi connected and the server running; reconnect after any call that disconnects Wi-Fi; `MDNS.begin("ibis")`; call `webLoop()` each pass. Do not start while `updateTrialRunning`.
- [ ] **Step 4:** Temporary serial command `SHOW_CODE` draws the code screen (Task 5 replaces it with KEY).
- [ ] **Step 5:** Build, flash, and test with `curl` against `ibis.local`. Expected: `/api/settings` without a cookie is 401; `POST` with `Origin: http://evil.example` is 403; wrong `Host` is 403; four wrong passwords give 429; no response body contains a secret. Record free heap after a Strava fetch with the server running.
- [ ] **Step 6:** Commit `feat: password-protected settings page`.

---

### Task 5: KEY button

**Files:** Modify `firmware/IBIS_V40.ino` (`go_to_deep_sleep`, `print_wakeup_reason`, `setup`, `loop`).

- [ ] **Step 1:** Wake on BOOT or KEY:

```cpp
const uint64_t button_mask = (1ULL << GPIO_NUM_0) | (1ULL << GPIO_NUM_4);
rtc_gpio_pullup_en(GPIO_NUM_4);
rtc_gpio_pulldown_dis(GPIO_NUM_4);
esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
esp_sleep_enable_ext1_wakeup(button_mask, ESP_EXT1_WAKEUP_ANY_LOW);
```

Tell the buttons apart with `esp_sleep_get_ext1_wakeup_status()`.

- [ ] **Step 2:** KEY short press (from sleep or while awake): connect Wi-Fi, start the server, show the QR screen with `http://<ip>`, `ibis.local` and, if no password is set, the code. After 10 minutes (on battery) stop the server, redraw the dashboard and sleep. On USB only the dashboard is redrawn; the server stays.
- [ ] **Step 3:** KEY held 10 seconds: `authForget()`, `settingsForgetSecrets()`, blink the LED, restart. A shorter hold is a short press.
- [ ] **Step 4:** Remove `SHOW_CODE`. Build, flash, and ask the user to check: KEY on battery, KEY on USB, the 10-second hold (on a frame whose secrets they can re-enter), BOOT refresh and USB wake.
- [ ] **Step 5:** Commit `feat: KEY button opens the settings page`.

---

### Task 6: Wi-Fi changes and first setup

**Files:** Create `firmware/wifi_setup.{h,cpp}`. Modify `web_server.cpp`, `web_pages.h`, `IBIS_V40.ino`.

**Produces:**

```cpp
void hotspotStart();    // SSID "ibis-XXXX", 10-char random password, DNSServer on all names
void hotspotLoop();
void hotspotStop();
bool wifiTryAndSave(const String &ssid, const String &password);  // false leaves NVS unchanged
```

- [ ] **Step 1:** `POST /api/wifi` (session) stores the request, replies 202, then from the main loop tries the new network for 20 s. Success saves it. Failure reconnects to the old one. `GET /api/wifi/result` returns `pending`, `ok` or `failed`.
- [ ] **Step 2:** Start the hotspot when no network is saved, or when KEY is pressed and the saved one cannot be joined. The screen shows a QR with `WIFI:T:WPA;S:<ssid>;P:<password>;;` and the page address. Unknown hosts are redirected to `http://192.168.4.1/`.
- [ ] **Step 3:** Replace the "Run ibis.exe" setup screen with the hotspot screen.
- [ ] **Step 4:** Build, flash. Ask the user to check from a phone: a wrong password keeps the old network; the right one switches. Then, using a temporary wrong saved network, KEY opens the hotspot and the page fixes it.
- [ ] **Step 5:** Commit `feat: change Wi-Fi and set up from a phone`.

---

### Task 7: Manual firmware upload

**Files:** Modify `web_server.cpp`, `web_pages.h`.

- [ ] **Step 1:** `POST /api/update/upload` (multipart). Check session, Host and Origin at `UPLOAD_FILE_START`, before `Update.begin`. Refuse on battery below 40%. Feed the watchdog per chunk. `Update.end(true)` then restart; `Update.abort()` on any error or aborted upload. The first byte must be `0xE9`.
- [ ] **Step 2:** Build, flash. Upload a good build: `OTA_STATUS` shows `boot_state=PENDING_VERIFY`. Upload a text file: refused, nothing changes. Upload without a session: 401.
- [ ] **Step 3:** Commit `feat: upload firmware from the settings page`.

---

### Task 8: Rename to Stravaframe

The name is **Stravaframe** (`stravaframe` in URLs and file names). "Ibis" stays only in the README credit and in the original copyright line in `LICENSE`, which MIT requires.

- [ ] **Step 1:** Rename files: `firmware/IBIS_V40.ino` (and its sketch folder if Arduino needs it), `ibis_fonts.h`, `ibis_logos.h`, `app/Ibis.py`, `app/icoon_ibis.ico`. Delete `app/Ibis.exe` (it can't be rebuilt here).
- [ ] **Step 2:** Rename identifiers, screen text, serial and USB names (change `app/Ibis.py` and the firmware together), and the address to `stravaframe.local` (mDNS, Host check, QR screen, tests). Remove the ibis bird artwork from the screen. Keep the NVS namespaces (`config`, `auth`, `ota`) so saved settings survive.
- [ ] **Step 3:** Build output becomes `stravaframe.bin`; update `tools/`, `release.yml` and the OTA URL. Release v1.1.0 also uploads copies named `ibis.bin` and `ibis.bin.sha256`, so frames on older firmware can still update.
- [ ] **Step 4:** Rename the GitHub repo to `Stravaframe` (ask first). GitHub redirects the old address; confirm the frame's OTA check follows it.
- [ ] **Step 5:** `tests/run.sh`, build, flash, check `http://stravaframe.local` and that settings survived. Commit `refactor: rename to Stravaframe`.

---

### Task 9: Verify, document and release

- [ ] **Step 1:** Scripted check of every GET route and USB reply for the real secret values (the script reads them from a local file the user fills in and deletes; it prints only pass or fail).
- [ ] **Step 2:** Confirm settings survived, a Strava fetch and an OTA check work with the server running, and sleep and wake behave as before.
- [ ] **Step 3:** README: setup from a phone replaces the setup app steps; KEY in the buttons table. Update `docs/QUICKSTART.md` the same way.
- [ ] **Step 4:** Release `v1.1.0` on the fork and confirm the frame installs it.

### Task 10: Test with the user what has not been tried (end of the phase)

- [ ] **Step 1:** First-time firmware install: follow the written instructions exactly as a new owner would, and fix whatever is unclear or wrong.
- [ ] **Step 2:** Brand new setup from a phone: hold KEY 10 seconds, then set up again. This removes the saved passwords and Strava secrets, so have them at hand first. It keeps the Wi-Fi name, so also check what a frame with no saved network shows.
- [ ] **Step 3:** Network setup over the hotspot: router off, join the hotspot, open the page, then change Wi-Fi.

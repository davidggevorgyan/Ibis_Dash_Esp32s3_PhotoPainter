# Ibis Dash: build, USB install and automatic updates

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The frame runs firmware built from the fork and installs newer GitHub releases by itself, rolling back a bad one.

**Architecture:** Shell scripts pin the toolchain and build the same way locally and in GitHub Actions. A new `update` module in the sketch checks the latest release after each refresh, downloads it into the spare app slot, verifies SHA-256 and restarts. The new version stays on trial until it joins Wi-Fi and reaches GitHub.

**Tech Stack:** Arduino ESP32 core 2.0.17 (ESP-IDF 4.4.7), arduino-cli 1.6.1, esptool 5.7.0, C++, bash, GitHub Actions.

**Spec:** `docs/superpowers/specs/2026-12-26-ibis-ota-settings-editorial-design.md` (build steps 1 and 2)

## Global Constraints

- Repository for code and releases: `davidggevorgyan/Ibis_Dash_Esp32s3_PhotoPainter`. Never push to `ibisette`.
- Release tags are `vX.Y.Z`. Assets are `ibis.bin` and `ibis.bin.sha256`.
- Install only if the version is higher, not marked bad (two failed attempts), and on USB or battery at least 40%.
- Drafts and pre-releases are ignored. A failed check changes nothing. The dashboard never waits for an update.
- HTTPS with certificate checking. Never `setInsecure()` in update code.
- A trial version is marked valid only after it boots, joins Wi-Fi and reaches GitHub. No deep sleep while on trial.
- Release binaries contain no Maison Neue fonts.
- USB flashing writes only `0xe000` (boot selection) and `0x10000` (app). Never erase the whole flash.
- Keep the current USB mode (TinyUSB, CDC On Boot disabled). `PING` keeps replying `PONG`.
- Never send `GET_CONFIG`; it prints secrets. Never commit anything from `~/ibis-backup/`.
- The Mac is Apple Silicon without Rosetta. Every tool run on it must be arm64.
- Every commit ends with `Co-authored-by: Copilot App <223556219+Copilot@users.noreply.github.com>` (add it with a second `-m`).

Not in this plan: manual firmware upload (it lives on the settings page, plan 2), settings page and Wi-Fi setup (plan 2), Editorial screen and Strava fix (plan 3).

## File structure

| File | Responsibility |
|---|---|
| `tools/env.sh` | Shared paths and versions |
| `tools/setup.sh` | Install pinned tools into `~/.ibis-tools` |
| `tools/build.sh` | Build `build/ibis.bin` for a given version |
| `tools/flash.sh` | Write the app to the frame over USB |
| `tools/serial_cmd.py` | Send one serial command and print the reply |
| `firmware/ibis_fonts.h` | Free fonts under the names the drawing code uses |
| `firmware/version_logic.h` | Pure version comparison and eligibility |
| `firmware/update.h`, `firmware/update.cpp` | Check, download, verify, trial, rollback |
| `firmware/firmware_version.h` | Version string, replaced at build time |
| `tests/run.sh`, `tests/test_version_logic.cpp` | Host tests |
| `.github/workflows/release.yml` | Build and attach release files |

Run all commands from the repository root.

---

### Task 1: Point the clone at the fork

**Files:**
- Create: `.gitignore` (append if it exists)
- Commit: `docs/superpowers/`, `design/`

**Interfaces:**
- Produces: git remote `fork`.

- [ ] **Step 1: Add the remote, identity and credentials (repo-local only)**

```bash
git remote add fork https://davidggevorgyan@github.com/davidggevorgyan/Ibis_Dash_Esp32s3_PhotoPainter.git
git config --local user.name davidggevorgyan
git config --local user.email 46099506+davidggevorgyan@users.noreply.github.com
git config --local --add 'credential.https://davidggevorgyan@github.com.helper' ''
git config --local --add 'credential.https://davidggevorgyan@github.com.helper' \
  '!f() { test "$1" = get && echo username=davidggevorgyan && echo "password=$(env -u GH_TOKEN -u GITHUB_TOKEN gh auth token --user davidggevorgyan)"; }; f'
git fetch fork
```

Expected: fetch succeeds.

- [ ] **Step 2: Ignore build output**

Add to `.gitignore`:

```
/build/
```

- [ ] **Step 3: Check the files to be published hold nothing private**

```bash
grep -rniE 'client_?secret|refresh_?token|password|ssid' design
```

Expected: no real credential values. Also look at the mockups for personal data (name, routes) and ask the user before publishing any, because the fork is public.

- [ ] **Step 4: Commit, push and enable Actions**

```bash
git add .gitignore docs/superpowers design
git commit -m "docs: add OTA design, plan and dashboard mockups" -m "Co-authored-by: Copilot App <223556219+Copilot@users.noreply.github.com>"
git push fork main
GH_TOKEN=$(env -u GH_TOKEN gh auth token --user davidggevorgyan) gh api -X PUT \
  repos/davidggevorgyan/Ibis_Dash_Esp32s3_PhotoPainter/actions/permissions -F enabled=true -f allowed_actions=all
```

Expected: push succeeds; the API call prints nothing.

---

### Task 2: Build the current firmware unchanged

**Files:**
- Create: `tools/env.sh`, `tools/setup.sh`, `tools/build.sh`

**Interfaces:**
- Produces: `tools/build.sh` writing `build/ibis.bin`, `build/ibis.bin.sha256`, `build/boot_app0.bin`; variables `ROOT`, `TOOLS`, `CLI`, `ESPTOOL_DIR`, `CORE_DIR`, `FQBN`.

- [ ] **Step 1: Write `tools/env.sh`**

```bash
# Sourced by the other scripts.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TOOLS="${IBIS_TOOLS:-$HOME/.ibis-tools}"
CLI="$TOOLS/arduino-cli"
ESPTOOL_DIR="$TOOLS/esptool-macos-arm64"
CORE_DIR="$TOOLS/data/packages/esp32/hardware/esp32/2.0.17"
CORE_URL="https://espressif.github.io/arduino-esp32/package_esp32_index.json"
FQBN="esp32:esp32:esp32s3:USBMode=default,CDCOnBoot=default,FlashMode=dio,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
export ARDUINO_DIRECTORIES_DATA="$TOOLS/data"
export ARDUINO_DIRECTORIES_DOWNLOADS="$TOOLS/downloads"
export ARDUINO_DIRECTORIES_USER="$TOOLS/user"
```

- [ ] **Step 2: Write `tools/setup.sh`**

```bash
#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"
mkdir -p "$TOOLS"

case "$(uname -s)-$(uname -m)" in
  Darwin-arm64) asset=macOS_ARM64 ;;
  Linux-x86_64) asset=Linux_64bit ;;
  *) echo "unsupported machine" >&2; exit 1 ;;
esac

curl -fsSL "https://github.com/arduino/arduino-cli/releases/download/v1.6.1/arduino-cli_1.6.1_${asset}.tar.gz" | tar -xz -C "$TOOLS" arduino-cli
"$CLI" core update-index --additional-urls "$CORE_URL"
"$CLI" core install esp32:esp32@2.0.17 --additional-urls "$CORE_URL"
"$CLI" lib update-index
"$CLI" lib install "GxEPD2@1.6.9" "Adafruit GFX Library@1.12.6" "Adafruit BusIO@1.17.4" "ArduinoJson@6.21.6" "XPowersLib@0.3.3"

# The esptool bundled with core 2.0.17 is Intel-only on macOS.
if [ "$(uname -s)" = Darwin ]; then
  curl -fsSL https://github.com/espressif/esptool/releases/download/v5.7.0/esptool-v5.7.0-macos-arm64.tar.gz | tar -xz -C "$TOOLS"
fi
```

- [ ] **Step 3: Write `tools/build.sh`**

```bash
#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

OUT="$ROOT/build"
SKETCH="$OUT/IBIS_V40"   # Arduino needs the folder name to match the .ino
rm -rf "$SKETCH" "$OUT/out"
mkdir -p "$SKETCH" "$OUT/out"
cp -R "$ROOT/firmware/." "$SKETCH/"

props=(--build-property "compiler.cpp.extra_flags=-I$SKETCH")
if [ "$(uname -s)" = Darwin ]; then
  props+=(--build-property "tools.esptool_py.path=$ESPTOOL_DIR")
fi

"$CLI" compile --fqbn "$FQBN" "${props[@]}" --build-path "$OUT/obj" --output-dir "$OUT/out" "$SKETCH"

cp "$OUT/out/IBIS_V40.ino.bin" "$OUT/ibis.bin"
cp "$CORE_DIR/tools/partitions/boot_app0.bin" "$OUT/boot_app0.bin"
(cd "$OUT" && shasum -a 256 ibis.bin > ibis.bin.sha256)
ls -l "$OUT/ibis.bin"
```

- [ ] **Step 4: Run setup and build**

```bash
chmod +x tools/setup.sh tools/build.sh && tools/setup.sh && tools/build.sh
```

Expected: compile succeeds; `build/ibis.bin` is about 1.1 MB (installed image is 1,127,936 bytes) and below 3,145,728. A "Bad CPU type" error means an Intel tool slipped in: override its `tools.<name>.path` the same way as esptool. If a library is missing, add it to `setup.sh` with a pinned version.

- [ ] **Step 5: Commit**

```bash
git add tools
git commit -m "build: add pinned toolchain and build scripts" -m "Co-authored-by: Copilot App <223556219+Copilot@users.noreply.github.com>"
```

---

### Task 3: Install it over USB

**Files:**
- Create: `tools/flash.sh`, `tools/serial_cmd.py`

**Interfaces:**
- Consumes: `build/ibis.bin`, `build/boot_app0.bin`, `ESPTOOL_DIR`.
- Produces: `tools/flash.sh`; `python3 tools/serial_cmd.py COMMAND [SECONDS]`.

- [ ] **Step 1: Write `tools/flash.sh`**

```bash
#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"
ESPTOOL="$ESPTOOL_DIR/esptool"

port() {
  local ports=(/dev/cu.usbmodem*)
  if [ ${#ports[@]} -ne 1 ] || [ ! -e "${ports[0]}" ]; then
    echo "expected exactly one /dev/cu.usbmodem* port" >&2
    return 1
  fi
  echo "${ports[0]}"
}

# Reset into the ROM bootloader. This reports an error because the port changes name.
p="$(port)"
"$ESPTOOL" --port "$p" --after no-reset flash-id >/dev/null 2>&1 || true
sleep 3
p="$(port)"
"$ESPTOOL" --chip esp32s3 --port "$p" --before no-reset --after watchdog-reset \
  write-flash 0xe000 "$ROOT/build/boot_app0.bin" 0x10000 "$ROOT/build/ibis.bin"
```

- [ ] **Step 2: Write `tools/serial_cmd.py`**

```python
#!/usr/bin/env python3
"""Send one command to the frame and print what comes back (standard library only)."""
import glob
import os
import sys
import termios
import time
import tty


def main():
    if len(sys.argv) < 2:
        sys.exit("usage: serial_cmd.py COMMAND [SECONDS]")
    command = sys.argv[1]
    if command == "GET_CONFIG":
        sys.exit("refusing GET_CONFIG: it prints secrets")
    seconds = float(sys.argv[2]) if len(sys.argv) > 2 else 3
    ports = glob.glob("/dev/cu.usbmodem*")
    if len(ports) != 1:
        sys.exit(f"expected one serial port, found {ports}")

    fd = os.open(ports[0], os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    try:
        tty.setraw(fd)
        attrs = termios.tcgetattr(fd)
        attrs[4] = attrs[5] = termios.B115200
        termios.tcsetattr(fd, termios.TCSANOW, attrs)
        time.sleep(0.5)
        os.write(fd, (command + "\n").encode())
        end = time.time() + seconds
        while time.time() < end:
            try:
                sys.stdout.write(os.read(fd, 4096).decode(errors="replace"))
                sys.stdout.flush()
            except BlockingIOError:
                time.sleep(0.1)
    finally:
        os.close(fd)


if __name__ == "__main__":
    main()
```

- [ ] **Step 3: Flash**

Confirm `~/ibis-backup/ibis-v51-full-2026-12-26.bin` exists, then:

```bash
chmod +x tools/flash.sh && tools/flash.sh
```

Expected: `Hash of data verified.` twice.

- [ ] **Step 4: Check the frame**

```bash
sleep 60 && python3 tools/serial_cmd.py PING
```

Expected: `PONG` and `IBIS_DASH_V51`. Ask the user to confirm the dashboard drew with their data (settings survived).

If the frame does not come back, restore the full backup: hold BOOT while plugging in, then
`~/.ibis-tools/esptool-macos-arm64/esptool --chip esp32s3 --port <port> write-flash 0x0 ~/ibis-backup/ibis-v51-full-2026-12-26.bin`.

- [ ] **Step 5: Commit**

```bash
git add tools
git commit -m "build: add USB flash and serial helpers" -m "Co-authored-by: Copilot App <223556219+Copilot@users.noreply.github.com>"
```

---

### Task 4: Replace the commercial fonts

**Files:**
- Create: `firmware/ibis_fonts.h`
- Modify: `firmware/IBIS_V40.ino:59-65`
- Delete: `firmware/Fonts/`

**Interfaces:**
- Produces: a build with no Maison Neue glyphs. Required before any release.

- [ ] **Step 1: Write `firmware/ibis_fonts.h`**

```cpp
#pragma once
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSans18pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>

// Old names kept until the Editorial screen replaces these layouts.
#define fonnts_com_Maison_Neue_Bold9pt7b   FreeSansBold9pt7b
#define fonnts_com_Maison_Neue_Bold18pt7b  FreeSansBold18pt7b
#define fonnts_com_Maison_Neue_Bold24pt7b  FreeSansBold24pt7b
#define fonnts_com_Maison_Neue_Light9pt7b  FreeSans9pt7b
#define fonnts_com_Maison_Neue_Light15pt7b FreeSans12pt7b
#define fonnts_com_Maison_Neue_Light18pt7b FreeSans18pt7b
```

- [ ] **Step 2: In `IBIS_V40.ino`, replace the comment `// Custom fonts` and its six `#include <Fonts/fonnts_com_…>` lines**

```cpp
#include "ibis_fonts.h"
```

- [ ] **Step 3: Delete the font files and build**

```bash
git rm -rq firmware/Fonts && tools/build.sh
grep -rn "Maison\|firmware/Fonts" README.md firmware
```

Expected: build succeeds. The only matches left are the aliases and the drawing code using them; remove any README instructions about copying fonts.

- [ ] **Step 4: Flash and check the screen**

Run `tools/flash.sh`. Ask the user to confirm no text is clipped or overlapping. If it is, adjust that line's cursor position in the drawing code and repeat.

- [ ] **Step 5: Commit**

```bash
git add -A firmware README.md
git commit -m "feat: use free fonts instead of Maison Neue" -m "Co-authored-by: Copilot App <223556219+Copilot@users.noreply.github.com>"
```

---

### Task 5: Version and eligibility logic

**Files:**
- Create: `firmware/version_logic.h`, `tests/test_version_logic.cpp`, `tests/run.sh`

**Interfaces:**
- Produces:
  - `bool parseVersion(const char *s, Version &v)`
  - `bool isNewer(const char *candidate, const char *current)`
  - `bool updateAllowed(const char *current, const char *latest, bool onUsb, int battery, const char *triedTag, int attempts)`

- [ ] **Step 1: Write the failing test `tests/test_version_logic.cpp`**

```cpp
#include <cassert>
#include <cstdio>
#include "version_logic.h"

int main() {
  Version v;
  assert(parseVersion("v1.2.3", v) && v.major == 1 && v.minor == 2 && v.patch == 3);
  assert(parseVersion("1.2.3", v));
  assert(!parseVersion("dev", v));
  assert(!parseVersion("1.2", v));
  assert(!parseVersion("v1.2.3-rc1", v));
  assert(!parseVersion("", v));

  assert(isNewer("v1.0.10", "1.0.9"));
  assert(isNewer("v2.0.0", "1.9.9"));
  assert(!isNewer("v1.0.0", "1.0.0"));
  assert(!isNewer("v0.9.0", "1.0.0"));
  assert(!isNewer("v1.0.1", "dev"));

  assert(updateAllowed("1.0.0", "v1.0.1", true, -1, "", 0));
  assert(updateAllowed("1.0.0", "v1.0.1", false, 40, "", 0));
  assert(!updateAllowed("1.0.0", "v1.0.1", false, 39, "", 0));
  assert(updateAllowed("1.0.0", "v1.0.1", true, 90, "v1.0.1", 1));
  assert(!updateAllowed("1.0.0", "v1.0.1", true, 90, "v1.0.1", 2));
  assert(updateAllowed("1.0.0", "v1.0.2", true, 90, "v1.0.1", 2));

  std::puts("version logic: all tests passed");
  return 0;
}
```

- [ ] **Step 2: Write `tests/run.sh` and watch it fail**

```bash
#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
c++ -std=c++17 -Wall -Werror -Ifirmware tests/test_version_logic.cpp -o build/test_version_logic
build/test_version_logic
```

Run: `chmod +x tests/run.sh && tests/run.sh`
Expected: FAIL, `'version_logic.h' file not found`.

- [ ] **Step 3: Write `firmware/version_logic.h`**

```cpp
#pragma once
#include <ctype.h>
#include <stdio.h>
#include <string.h>

struct Version {
  unsigned major, minor, patch;
};

inline bool parseVersion(const char *s, Version &v) {
  if (*s == 'v') s++;
  if (!isdigit((unsigned char)*s)) return false;
  int end = 0;
  if (sscanf(s, "%u.%u.%u%n", &v.major, &v.minor, &v.patch, &end) != 3) return false;
  return s[end] == '\0';
}

inline bool isNewer(const char *candidate, const char *current) {
  Version a, b;
  if (!parseVersion(candidate, a) || !parseVersion(current, b)) return false;
  if (a.major != b.major) return a.major > b.major;
  if (a.minor != b.minor) return a.minor > b.minor;
  return a.patch > b.patch;
}

inline bool updateAllowed(const char *current, const char *latest, bool onUsb, int battery,
                          const char *triedTag, int attempts) {
  if (!isNewer(latest, current)) return false;
  if (attempts >= 2 && strcmp(triedTag, latest) == 0) return false;
  return onUsb || battery >= 40;
}
```

- [ ] **Step 4: Run the tests**

Run: `tests/run.sh`
Expected: `version logic: all tests passed`

- [ ] **Step 5: Commit**

```bash
git add tests firmware/version_logic.h
git commit -m "feat: add version comparison and update eligibility" -m "Co-authored-by: Copilot App <223556219+Copilot@users.noreply.github.com>"
```

---

### Task 6: Update module

**Files:**
- Create: `firmware/update.h`, `firmware/update.cpp`, `firmware/firmware_version.h`
- Modify: `firmware/IBIS_V40.ino` (includes, `updateStravaAndDisplay`, `handleSerialCommands`, `setup`, `loop`)
- Modify: `tools/setup.sh`, `tools/build.sh`

**Interfaces:**
- Consumes: `updateAllowed`, `parseVersion`; sketch functions `connectWiFi()`, `disconnectWiFi()`, `initTime()`, `feedWatchdog()`; `USBSerial`.
- Produces: `tools/build.sh [VERSION]`; `otaEnabled()`, `otaIsOnTrial()`, `otaReachGitHub()`, `otaFinishTrial(bool)`, `otaCheck(bool, int)`, `otaPrintStatus(Print&)`; serial commands `OTA_STATUS`, `OTA_CHECK`.

- [ ] **Step 1: Write `firmware/firmware_version.h`** (builds without a version never update)

```cpp
#pragma once
#define FIRMWARE_VERSION "dev"
```

- [ ] **Step 2: Generate the version and certificate bundle at build time**

Append to `tools/setup.sh`:

```bash
curl -fsSL -o "$TOOLS/gen_crt_bundle.py" https://raw.githubusercontent.com/espressif/esp-idf/v4.4.7/components/mbedtls/esp_crt_bundle/gen_crt_bundle.py
python3 -m venv "$TOOLS/venv"
"$TOOLS/venv/bin/pip" install -q cryptography==42.0.8
```

In `tools/build.sh`, insert after the `cp -R "$ROOT/firmware/." "$SKETCH/"` line:

```bash
VERSION="${1:-dev}"
printf '#pragma once\n#define FIRMWARE_VERSION "%s"\n' "$VERSION" > "$SKETCH/firmware_version.h"

curl -fsSL -o "$OUT/cacert.pem" https://curl.se/ca/cacert.pem
(cd "$OUT" && "$TOOLS/venv/bin/python" "$TOOLS/gen_crt_bundle.py" -q --input cacert.pem)
{
  echo 'static const unsigned char CA_BUNDLE[] = {'
  xxd -i < "$OUT/x509_crt_bundle"
  echo '};'
} > "$SKETCH/ca_bundle.h"
```

- [ ] **Step 3: Write `firmware/update.h`**

```cpp
#pragma once
#include <Arduino.h>

#define OTA_REPO "davidggevorgyan/Ibis_Dash_Esp32s3_PhotoPainter"

bool otaEnabled();
bool otaIsOnTrial();
bool otaReachGitHub();               // Wi-Fi must be connected
void otaFinishTrial(bool healthy);   // restarts into the old version if unhealthy
void otaCheck(bool onUsb, int batteryPercent);  // Wi-Fi must be connected; restarts after installing
void otaPrintStatus(Print &out);
```

- [ ] **Step 4: Write `firmware/update.cpp`**

```cpp
#include "update.h"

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
  http.setUserAgent("ibis-dash");
  http.setConnectTimeout(10000);
  http.setTimeout(15000);
  if (!http.begin(client, url)) return -1;
  esp_task_wdt_reset();
  int code = http.GET();
  esp_task_wdt_reset();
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
  StaticJsonDocument<32> filter;
  filter["tag_name"] = true;
  StaticJsonDocument<256> doc;
  if (deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter))) return false;
  tag = doc["tag_name"] | "";
  return tag.length() > 0;
}

static bool download(const String &tag) {
  const String base = "https://github.com/" OTA_REPO "/releases/download/" + tag;

  String expected;
  {
    WiFiClientSecure client;
    HTTPClient http;
    if (httpGet(http, client, base + "/ibis.bin.sha256") != 200) return false;
    expected = http.getString().substring(0, 64);
    expected.toLowerCase();
  }
  if (expected.length() != 64) return false;

  WiFiClientSecure client;
  HTTPClient http;
  if (httpGet(http, client, base + "/ibis.bin") != 200) return false;
  int remaining = http.getSize();
  if (remaining <= 0 || !Update.begin(remaining)) return false;

  mbedtls_sha256_context sha;
  mbedtls_sha256_init(&sha);
  mbedtls_sha256_starts_ret(&sha, 0);

  static uint8_t buffer[4096];
  WiFiClient *stream = http.getStreamPtr();
  unsigned long lastData = millis();
  while (remaining > 0) {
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
  return Update.end();  // also selects the new slot
}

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
    return;
  }
  esp_ota_mark_app_valid_cancel_rollback();
  Preferences prefs;
  prefs.begin("ota", false);
  prefs.clear();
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
  if (!download(tag)) {
    USBSerial.println("[OTA] install failed");
    return;
  }

  // Counted before the restart so a crash during the trial still counts.
  prefs.begin("ota", false);
  prefs.putString("tag", tag);
  prefs.putInt("attempts", tried == tag ? attempts + 1 : 1);
  prefs.end();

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
```

- [ ] **Step 5: Wire it into `IBIS_V40.ino`**

After `#include "ibis_logos.h"`:

```cpp
#include "update.h"

bool otaCheckRequested = false;
```

Immediately before the comment `// ── Change #1: forceRedraw bypasses the change-detection check`:

```cpp
void checkForUpdate() {
  if (!otaEnabled()) return;
  connectWiFi();
  if (WiFi.status() == WL_CONNECTED) {
    otaCheck(PMU.isVbusIn(), PMU.getBatteryPercent());
  }
  disconnectWiFi();
}

void runUpdateTrial() {
  if (!otaIsOnTrial()) return;
  bool healthy = false;
  connectWiFi();
  if (WiFi.status() == WL_CONNECTED) {
    initTime();
    for (int i = 0; i < 3 && !healthy; i++) {
      feedWatchdog();
      healthy = otaReachGitHub();
    }
  }
  disconnectWiFi();
  otaFinishTrial(healthy);
}
```

In `updateStravaAndDisplay`, replace everything from the comment `// ── Change #1: skip draw if nothing changed` to the end of the function with:

```cpp
  // ── Change #1: skip draw if nothing changed (unless forced) ──────────────
  if (forceRedraw || dataHasChangedSinceLastDraw()) {
    USBSerial.println("Drawing dashboard...");
    delay(500);
    feedWatchdog();
    drawDashboard();
    resetCrashCounter();
  } else {
    USBSerial.println(">>> No new data - skipping screen redraw <<<");
  }
  
  checkForUpdate();
  
  USBSerial.println("========== UPDATE COMPLETE ==========\n");
}
```

In `handleSerialCommands`, immediately before `else if (command == "PING") {`:

```cpp
  else if (command == "OTA_STATUS") {
    otaPrintStatus(USBSerial);
  }
  else if (command == "OTA_CHECK") {
    otaCheckRequested = true;  // handled in loop(); connectWiFi() reads serial too
  }
```

In `setup()`, immediately after `initWatchdog();`:

```cpp
  runUpdateTrial();
```

In `loop()`, immediately after `handleSerialCommands();`:

```cpp
  if (otaCheckRequested) {
    otaCheckRequested = false;
    checkForUpdate();
  }
```

- [ ] **Step 6: Build, flash, check**

```bash
tools/setup.sh && tools/build.sh 1.0.0 && tests/run.sh && tools/flash.sh
sleep 90 && python3 tools/serial_cmd.py OTA_STATUS
```

Expected: `version=1.0.0 partition=app0 boot_state=UNDEFINED tried=- attempts=0`.
`python3 tools/serial_cmd.py OTA_CHECK 45` prints `[OTA] release check failed: 404` (no release yet). A negative code means TLS or network trouble: fix before going on.

- [ ] **Step 7: Commit**

```bash
git add firmware tools
git commit -m "feat: install GitHub releases over Wi-Fi with rollback" -m "Co-authored-by: Copilot App <223556219+Copilot@users.noreply.github.com>"
```

---

### Task 7: Release workflow and README

**Files:**
- Create: `.github/workflows/release.yml`
- Modify: `README.md`

**Interfaces:**
- Consumes: `tools/setup.sh`, `tools/build.sh VERSION`, `tests/run.sh`.
- Produces: publishing release `vX.Y.Z` attaches `ibis.bin` and `ibis.bin.sha256`.

- [ ] **Step 1: Write `.github/workflows/release.yml`**

```yaml
name: Release firmware

on:
  release:
    types: [published]

permissions:
  contents: write

jobs:
  build:
    runs-on: ubuntu-24.04
    env:
      TAG: ${{ github.event.release.tag_name }}
    steps:
      - uses: actions/checkout@v4
      - uses: actions/setup-python@v5
        with:
          python-version: "3.12"
      - name: Check tag
        run: '[[ "$TAG" =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]]'
      - run: pip install pyserial==3.5   # needed by the core's esptool.py
      - run: tests/run.sh
      - run: tools/setup.sh
      - run: tools/build.sh "${TAG#v}"
      - name: Attach files
        env:
          GH_TOKEN: ${{ github.token }}
        run: gh release upload "$TAG" build/ibis.bin build/ibis.bin.sha256 --clobber
```

- [ ] **Step 2: Add to `README.md`**

```markdown
## Building and updating

    tools/setup.sh          # once: pinned tools into ~/.ibis-tools
    tools/build.sh 1.0.0    # build/ibis.bin
    tools/flash.sh          # install over USB (keeps your settings)

Publishing a release tagged `vX.Y.Z` builds the firmware and attaches it. After each
refresh the frame installs a newer release if it is on USB power or the battery is at
least 40%. A version that fails to start or reach GitHub is rolled back, and skipped
after two failures. A build made without a version number never updates itself.
While plugged in, the frame checks when it refreshes (BOOT button) or on the serial
command `OTA_CHECK`.
```

- [ ] **Step 3: Commit and push**

```bash
git add .github README.md
git commit -m "ci: build and attach firmware on release" -m "Co-authored-by: Copilot App <223556219+Copilot@users.noreply.github.com>"
git push fork main
```

---

### Task 8: Prove update and rollback on the frame

**Files:** none kept (one throwaway branch).

**Interfaces:**
- Consumes: everything above. The frame runs 1.0.0 and is on USB.

In this task run `export P=$(env -u GH_TOKEN gh auth token --user davidggevorgyan) R=davidggevorgyan/Ibis_Dash_Esp32s3_PhotoPainter` in the same shell as each `gh` command.

- [ ] **Step 1: Publish a good release**

```bash
GH_TOKEN=$P gh release create v1.0.1 -R $R --target main --title v1.0.1 --notes "First automatic update"
sleep 20; GH_TOKEN=$P gh run watch -R $R "$(GH_TOKEN=$P gh run list -R $R -L1 --json databaseId -q '.[0].databaseId')" --exit-status
GH_TOKEN=$P gh release view v1.0.1 -R $R --json assets -q '.assets[].name'
```

Expected: the run succeeds; assets `ibis.bin`, `ibis.bin.sha256`.

- [ ] **Step 2: Update the frame and prove the bootloader supports rollback**

```bash
python3 tools/serial_cmd.py OTA_CHECK 60
sleep 120 && python3 tools/serial_cmd.py OTA_STATUS
```

Expected: `version=1.0.1 partition=app1 boot_state=PENDING_VERIFY tried=- attempts=0`.
(`boot_state` is the state at boot; the image is confirmed by now.)

**STOP if `boot_state=NEW`.** The bootloader has no rollback. Do not run the next steps; return to the Rollback section of the spec with the user.

- [ ] **Step 3: Publish a deliberately broken release**

```bash
git switch -c broken-test
```

Add `abort();` as the first line of `setup()` in `firmware/IBIS_V40.ino`, then:

```bash
git commit -am "test: crash on boot"
git push fork broken-test
git switch main
GH_TOKEN=$P gh release create v1.0.2 -R $R --target broken-test --title v1.0.2 --notes "Broken on purpose"
```

Wait for the run and assets as in Step 1.

- [ ] **Step 4: Watch it roll back and give up**

```bash
python3 tools/serial_cmd.py OTA_CHECK 60
sleep 300 && python3 tools/serial_cmd.py OTA_STATUS
```

Expected: `version=1.0.1 partition=app1 … tried=v1.0.2 attempts=2`. The second attempt happens by itself on the reboot after the first rollback. Another `OTA_CHECK` prints `[OTA] nothing to install`.

- [ ] **Step 5: Remove the broken release and confirm recovery**

```bash
GH_TOKEN=$P gh release delete v1.0.2 -R $R --yes --cleanup-tag
git push fork --delete broken-test && git branch -D broken-test
GH_TOKEN=$P gh release create v1.0.3 -R $R --target main --title v1.0.3 --notes "Recovery check"
```

Wait for assets, then repeat the Step 2 commands. Expected: `version=1.0.3 partition=app0 boot_state=PENDING_VERIFY tried=- attempts=0`.

- [ ] **Step 6: Check behaviour on battery**

Ask the user to unplug the frame, press BOOT, confirm the dashboard refreshes with the usual `Updated:` line and the frame sleeps, then plug it back in and confirm the `Charging` / `Battery` line. Settings must be unchanged.

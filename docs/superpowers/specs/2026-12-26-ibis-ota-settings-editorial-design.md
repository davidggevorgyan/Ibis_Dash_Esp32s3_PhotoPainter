# Ibis Dash: automatic updates, web settings and Editorial screen

Date: 26 December 2026
Status: approved
Target repository: `davidggevorgyan/Ibis_Dash_Esp32s3_PhotoPainter` (fork)

## Goal

- The frame installs new firmware over Wi-Fi by itself.
- All settings are edited on a web page served by the frame, opened from the same Wi-Fi.
- Saved secrets can be replaced but never read back.
- The dashboard uses the Editorial design.

## Out of scope

- Access from outside the home network, and any cloud service.
- Other dashboard designs or a design picker.
- A companion phone app, Bluetooth setup and SD card setup.
- HTTPS on the frame, flash encryption and firmware signing.
- Rebuilding `app/Ibis.exe`.

## Hardware and current state

- Waveshare ESP32-S3-PhotoPainter: ESP32-S3, 16 MB flash, 8 MB PSRAM, 800 x 480 six-colour e-ink.
- Installed firmware reports `IBIS_DASH_V51`.
- Flash already has two 3 MB app slots (`app0` at `0x10000`, `app1` at `0x310000`), so no repartitioning is needed.
- Settings live in NVS (`config` namespace) at `0x9000`.
- A verified full backup is in `~/ibis-backup/` on the owner's Mac. It contains secrets and must never be committed.
- This Mac can enter the bootloader and read flash over USB. Writing is not yet tested.

## Automatic updates

### Releasing

Publishing a release tagged `vX.Y.Z` in the fork runs a GitHub Actions workflow. It builds the firmware and attaches `ibis.bin` and `ibis.bin.sha256`. The version is compiled into the firmware.

### Checking

After each Strava fetch and screen redraw, whether or not the fetch succeeded, the frame asks GitHub for the latest release. Drafts and pre-releases are ignored. It installs when all of these are true:

- the release version is higher than the running one;
- the version has not been marked bad;
- the frame is on USB power, or the battery reads at least 40%.

A failed check changes nothing and is retried at the next refresh. The dashboard never waits for an update.

### Installing

Download over HTTPS with certificate checking into the inactive slot, verify the SHA-256, switch slots and restart.

### Rollback

A new version is on trial until it has booted, joined Wi-Fi and reached GitHub. Only then is it marked valid. Otherwise the frame returns to the previous slot. The frame must not enter deep sleep while a version is on trial. A version that fails twice is marked bad.

Whether the bootloader on this board supports rollback must be proved in build step 2. If it does not, stop and revisit this section.

### Manual upload

The settings page accepts a firmware file, with the same slot, restart and rollback behaviour.

## Settings page

### Access

- **USB power:** the frame stays awake and the page is available.
- **KEY button (GPIO 4):** wakes the frame for 10 minutes and shows a QR code, the address and, during first setup, a code. The dashboard is redrawn afterwards. KEY must be added to the deep sleep wake sources.
- The address is `http://ibis.local`, with the IP address shown as a fallback.

### First setup and Wi-Fi

- With no saved network, or when KEY is pressed and the saved network cannot be joined, the frame starts a hotspot with a random password and shows a QR code. The page is at `http://192.168.4.1`.
- New Wi-Fi details are tested before saving. If the test fails, the old ones stay.

### Settings password

- The page requires a password, at least 8 characters.
- While none is set, the page asks for a 6-digit code shown on the frame's screen, then makes the user choose a password.
- Holding KEY for 10 seconds removes the settings password, Wi-Fi password, Strava client secret and refresh token.
- Repeated wrong passwords or codes are slowed down. Changes are protected against requests from other websites.

### Fields

Wi-Fi name and password, name, title, sport, goal, tracking period (year, month, week), refresh interval, Strava client ID, client secret and refresh token, settings password, firmware version, "Check for update now" and firmware upload.

Secrets show only **Set** or **Not set**. A blank field keeps the saved value. No endpoint returns a secret.

### Connecting Strava

The user enters the client ID and secret, then presses **Connect Strava**. After approving, they paste the resulting `localhost` address back into the page, and the frame exchanges the code for a refresh token. It asks for the same permissions as the desktop app (`read,activity:read_all`). Pasting a refresh token directly also works. An automatic redirect to `ibis.local` can replace pasting if Strava accepts it.

### USB

`GET_CONFIG` returns `passwordSet`, `clientSecretSet` and `refreshTokenSet` in place of the values. `SET_CONFIG` keeps a saved secret when its field is empty or missing. `app/Ibis.py` is updated to match. The existing `Ibis.exe` will show these fields as empty.

## Dashboard

Based on `design/mockups/modern/4-editorial.html`, drawn by the firmware in solid e-ink colours.

- **Header:** the saved title, or a label for the tracking period, for example "The 2026 season".
- **Left:** total distance in large digits, progress bar, percentage of goal and distance to go, number of activities and hours. The activity label follows the sport.
- **Right, orange panel:** latest activity date, route from its Strava polyline, distance, pace and time.
- **Fonts:** Barlow Condensed (SIL Open Font License), converted to GFX fonts. All Maison Neue fonts are removed from the build, including the setup screens, because they are commercial and release files are public.

### Status line

Bottom-right, on a small white tag. The rules are unchanged from today.

| Situation | Text | Colour |
|---|---|---|
| Battery, below 15% | `Battery: X%` | red |
| USB, 100% | `I-MUUT! 100%` | green |
| USB, charging | `Charging: X%` | black |
| USB, otherwise | `Battery: X%` | black |
| Battery, 15% or more | `Updated: <time>` | black |

The header has no separate date or time.

### Edge cases

- No activities: show `--` for the latest activity.
- No route (for example a treadmill run): leave the route area blank.
- Goal passed: full bar, and show the distance over the goal.

## Strava totals

Today an error part-way through can show partial totals, and fetching stops after 10 pages of 30. The frame will read every page and retry a page that fails. If it still fails, it keeps the last complete totals, which are stored in NVS so they survive sleep.

## Code structure

`IBIS_V40.ino` is one 2,600-line file. New code goes in separate files with one job each: update, settings storage, web server and pages, Wi-Fi setup, dashboard drawing. Only code touched by this work moves out of the main file.

## Testing

- Host tests for logic without hardware: version comparison, update eligibility, merging settings so that blank secrets are kept, and Strava page handling.
- On the frame, after each step:
  - settings survive the upgrade;
  - a good release installs, and a deliberately broken one rolls back;
  - no web or USB response contains a secret;
  - wrong Wi-Fi details leave the old ones in place;
  - charging states and sleep and wake behave as before.

## Build order

1. Build the current firmware unchanged, install it from this Mac and confirm it works. Only the app and boot-selection areas are written, so settings stay. Keep the current USB mode so the serial connection keeps working.
2. Automatic updates and rollback.
3. Settings page, Wi-Fi setup and USB secret changes.
4. Editorial screen and Strava fix.

## Risks

- Anyone who gains access to the GitHub account can publish firmware the frame will install. Use two-factor sign-in.
- Anyone holding the frame with suitable tools can read its memory, including secrets.
- The page uses plain HTTP, so use it only on a trusted Wi-Fi network.
- If a bad build breaks both Wi-Fi and USB, recovery needs the BOOT button and a USB flash.

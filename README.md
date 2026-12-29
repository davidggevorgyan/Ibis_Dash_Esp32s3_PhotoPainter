<img src="docs/images/stravaframe-banner.svg" width="1120" alt="Stravaframe - Your activities. Framed.">

# Stravaframe

A Strava dashboard for the Waveshare ESP32-S3-PhotoPainter colour e-paper frame, with
automatic firmware updates from GitHub releases. Based on
[Ibis Dash](https://github.com/ibisette/Ibis_Dash_Esp32s3_PhotoPainter).

It shows distance, time, activity count, your latest route and progress toward a yearly
goal, and runs from the battery between refreshes.

<img src="docs/images/stravaframe-editorial.jpg" width="900" alt="Rendered Editorial dashboard in a wooden frame, with season distance and a red latest-run panel">

*Editorial layout preview with sample data, composited into a photograph of the frame.*

<details>
<summary>Dashboard views</summary>

### Classic

The default layout, with a red header, goal progress and the latest activity.

<img src="docs/images/stravaframe-classic.jpg" width="800" alt="Classic dashboard in a wooden frame against a green wall, with goal progress, activity count, time and the latest route">

### Editorial

Your goal total in large digits beside a red panel for the latest activity.

<img src="docs/images/stravaframe-editorial.jpg" width="800" alt="Rendered Editorial dashboard in a wooden frame, with large season distance and a red latest-activity panel">

### Filled number

Your goal total is its own progress bar: the digits fill from left to right as you
get closer to your goal, from blue through red to yellow.

<img src="docs/images/stravaframe-filled.jpg" width="800" alt="Filled number dashboard in a wooden frame on a desk, with a giant season distance filled from blue through red to yellow and a dashed line marking the goal">

### Neon track

Your season goal is one lap of a running track that lights up as you get closer,
on a black screen.

<img src="docs/images/stravaframe-neon.jpg" width="800" alt="Neon track dashboard in a wooden frame on a dark wall beside a neon bicycle sign, with a running track around the season distance, route and ride numbers">

### Aurora ridge

Your season goal is a summit under a sunrise sky, and the trail up to it lights up
as you get closer.

<img src="docs/images/stravaframe-aurora.jpg" width="800" alt="Aurora ridge dashboard in a wooden frame on a desk by a window at sunset, with the season distance in a sunrise sky over a mountain trail, the latest run and its route">

### Ledger

A running year: your total against the pace you need, a bar for each week, and two blocks
you choose. Five colour sets.

<img src="docs/images/stravaframe-ledger.jpg" width="800" alt="Ledger dashboard in a wooden frame on a grey wall beside trekking poles, with an elevation goal, a filled line chart against the target pace, weekly climb bars, the latest run and shoe mileage">

### Heatmap

Every day of the year as a square, darker the longer you were active: under 40 minutes,
40 to 60, 60 to 90, and 90 or more. Below are monthly bars and one block you choose. Five
colour sets.

<img src="docs/images/stravaframe-heatmap.jpg" width="800" alt="Heatmap dashboard in a wooden frame on a dark wall above a medal rack, with year totals, a square for every day, monthly bars and the latest run">

*Choose a layout with Change layout on the settings page.*

</details>

## Hardware and accounts

- Waveshare ESP32-S3-PhotoPainter (7.3" colour e-paper) with a LiPo battery and USB-C cable
- A Strava account with a Strava subscription (Strava requires it to create an API app)
- A Mac with Apple Silicon or a 64-bit Windows PC for installing over USB (no Arduino IDE
  or Rosetta needed)
- A 2.4 GHz Wi-Fi network

## Privacy and security

- **Stored on the frame:** your Wi-Fi details, Strava app credentials and tokens, and your
  settings. The Wi-Fi and Strava secrets aren't encrypted, so treat someone with physical
  access to the frame as able to read them.
- **Strava access:** read-only, including your private activities. If you choose a Shoes
  block, also your profile, for your shoes' names and distances.
- **Connects to:** Strava, GitHub (updates) and internet time servers (`pool.ntp.org`,
  `time.nist.gov`). The project runs no server of its own.
- **Automatic updates:** the frame installs new releases from this repository on its own,
  so you're trusting its maintainer.
- **Settings page:** it uses plain HTTP on your local network, so only use it on a network
  you trust.
- **Install scripts:** they need no administrator rights. They download build tools from
  Arduino, Espressif, GitHub, PyPI and curl.se, and don't yet verify all of them with
  checksums. You can read them in [`tools/`](tools).

Holding **KEY** for 10 seconds makes the frame forget your passwords and Strava secrets.

## Setting up a new frame

1. [Install the firmware](#first-install) over USB.
2. [Create your Strava API app](#create-your-strava-api-app).
3. [Set up the frame](#set-up-the-frame) from a phone.

## First install

A new frame comes with Waveshare's own firmware. You don't need to prepare or erase it:
these steps replace it.

1. Plug the frame into your Mac with a USB-C data cable and turn it on.
2. In Terminal, get the code. If macOS offers to install the command line developer tools,
   accept, then run the command again.

       git clone https://github.com/davidggevorgyan/Stravaframe.git
       cd Stravaframe

3. Download the build tools (once, a large download):

       tools/setup.sh

4. Build the firmware, using the number of the
   [latest release](https://github.com/davidggevorgyan/Stravaframe/releases/latest)
   without the `v`:

       tools/build.sh 1.1.2

5. Install it. `--full` also writes the startup files, so use it for the first install:

       tools/flash.sh --full

6. Wait for the screen to say **Stravaframe setup** (the e-paper keeps the old picture until
   it redraws), then continue below.

If the script can't find the frame or can't connect, unplug it, hold **BOOT** while you
plug it back in, release, and run `tools/flash.sh --full` again.

### From Windows

**Not tested:** nobody has installed a frame from a real Windows PC with this script yet.
Only the build step is checked automatically. Please
[report](https://github.com/davidggevorgyan/Stravaframe/issues) how it goes.

It needs 64-bit Windows 10 or 11 and nothing installed beforehand.

1. Plug the frame into your PC with a USB-C data cable and turn it on.
2. In PowerShell, download the install script and run it. It downloads the latest release
   and the build tools into `C:\stravaframe`, builds the firmware and installs it. The first
   run is large and slow.

       curl.exe -fsSLO https://raw.githubusercontent.com/davidggevorgyan/Stravaframe/main/tools/install.ps1
       powershell -ExecutionPolicy Bypass -File install.ps1

3. Wait for the screen to say **Stravaframe setup**, then continue below.

If the script can't find the frame or can't connect, unplug it, hold **BOOT** while you
plug it back in, release, and run the script again.

To go back to Waveshare's firmware, write the image from the `03_Firmware` folder of
[waveshareteam/ESP32-S3-PhotoPainter](https://github.com/waveshareteam/ESP32-S3-PhotoPainter)
at address `0x0`. This erases your Stravaframe settings.

## Create your Strava API app

The frame reads your activities through your own Strava API app. Each owner needs their
own: a new app only lets its owner connect.

1. Go to [strava.com/settings/api](https://www.strava.com/settings/api) and create an
   application. Strava may also ask you to accept its API agreement or add an app icon
   (any image will do).

   <details>
   <summary>Show application form</summary>

   <img src="docs/images/strava-app-form.png" width="420" alt="Strava application form with Authorization Callback Domain set to stravaframe.local">

   </details>

   | Field | What to enter |
   |-------|---------------|
   | Application Name | Any name, for example `Frame` |
   | Category | Any category |
   | Club | Leave empty |
   | Website | Any web address |
   | Application Description | Any text, for example `Frame board` |
   | Authorization Callback Domain | **`stravaframe.local`**, exactly, without `http://` |

2. From the application page, copy the **Client ID** and the **Client Secret** (tap **Show**).

   <details>
   <summary>Show where to find Client ID and Client Secret</summary>

   <img src="docs/images/strava-client-id.png" width="600" alt="Strava application page showing Client ID and Client Secret">

   </details>

You don't need the access token or refresh token on that page, and they don't work here:
they can't read your activities. The frame gets its own when you tap **Connect Strava**.
Keep the Client Secret private.

## Set up the frame

### From a phone

The frame's hotspot has no internet, so save your Wi-Fi first and connect Strava after.
Plug in USB if you can: on battery the page closes after 10 minutes (KEY opens it again).
Saving a change the screen can show redraws the frame, on battery too. The QR code then
makes way for the dashboard, and the page stays open for the rest of the 10 minutes.

1. Press KEY and join the `stravaframe-XXXX` hotspot shown on the screen (scan the QR code).
   Open `http://192.168.4.1`, enter the 6-digit code from the screen and choose a password
   (at least 8 characters). Under **Wi-Fi**, enter your home network and tap **Change Wi-Fi**.
2. Put the phone back on your home Wi-Fi.
3. Press KEY. Open `http://stravaframe.local` or the address on the screen, and log in with
   your password.
4. Choose your goal and numbers (see [Settings](#settings)) and tap **Save**.
5. Under **Strava**, enter the Client ID and Client secret. Tap **Connect Strava**, then
   **Approve on Strava**, and approve. Leave the activity permission ticked.
6. Strava returns you to the frame's page, which says **Strava connected** (log in again if
   it asks). If that page does not open, copy its whole address, go back to the frame's page,
   paste it into **Pasted address** and tap **Finish connecting**.

### Settings

<img src="docs/images/stravaframe-web-ui.png" width="760" alt="Stravaframe settings page with a live picture of the frame, outlined numbers to change, the goal, more options, and Strava, Wi-Fi, password and firmware rows">

*The web settings page, shown with sample data and no credentials.*

| Setting | What it does |
|---------|--------------|
| Title | The header of every layout. Leave blank to show your latest activity's name (basic Latin characters only) |
| Layout | **Classic** (default): red header, goal bar and latest activity. **Editorial**: your goal total in large digits beside a red panel for the latest activity. **Filled number**: a giant goal total that fills with colour as you near your goal. **Neon track**: a running track that lights up as you near your goal. **Aurora ridge**: a trail to a summit that lights up as you near your goal. **Ledger** and **Heatmap** show a whole year, with blocks and colours you choose. On the other five, the black line on the progress bar (or number) is where you need to be today to finish on target. Past your goal, the bar or number stands for the distance done and the line marks the goal; on Classic and Editorial the extra changes colour. On Neon track the line is white and the lap is the goal. On Aurora ridge a flag takes the place of the line |
| Colours | Ledger and Heatmap only: five colour sets each |
| Blocks | Two on Ledger, one on Heatmap: last activity, year totals, race predictions (Run only; estimated from your fastest run of the year of 3 km or more) or shoes (Run, Walk and Hike). Click or tap an outlined block on the picture |
| Shoes | Shown while a Shoes block is chosen: the distance at which to replace each pair, 800 km unless you change it. Strava asks for one more permission, to read your profile; tap **Reconnect Strava** when the page offers it |
| Sport | Run, Ride, Swim, Hike or Walk. Ride counts all cycling types |
| Goal | Your target: distance, hours, number of activities, or climbing (not for Swim) |
| Every | How long the goal runs: year, month or week. Ledger and Heatmap: year only |
| Numbers | On the other layouts: two next to your goal and three for the last activity. Click or tap an outlined number on the picture and pick a value. If you pick one that is already shown, the two swap places |
| Units | Kilometres (default) or miles, on every layout. Climbing is in metres or feet. Swim pace is per 100 m or 100 yd |
| Date format | THU 24 DEC (default), THU DEC 24, 24/12/2026, 12/24/2026 or 2026-12-24. Applies to every date on the frame |
| Time zone | Your local zone, so dates, the target line and new weeks, months and years change at your midnight. The page offers the browser's zone until you save one; a frame without one uses UTC. Summer time rules come with the firmware |
| Refresh every (hours) | 1 to 168, default 12. Longer saves battery |

The same page also changes the Wi-Fi network and the settings password, checks for a new
version and accepts a firmware file.

After **Save**, the frame doesn't answer while it updates its screen. The page shows a spinner
with the likely step (estimated from the time passed), then says when the frame is connected
again.

The frame draws the picture from its own data, so you see your changes before you save them.
For a sport or period the frame hasn't fetched yet, the numbers appear after you save. If the
picture can't load, the page shows a sample one and you can still change everything.

The frame serves the whole page itself, so it also works on the setup hotspot without
internet. Colours and surfaces use shared CSS variables in `firmware/web_pages.h`.
Password and client-secret fields have a **Show / Hide** button to inspect exactly what
you typed, including spaces. Saved secrets are never sent back to the page.

### Settings page while charging

While the frame is plugged in (computer or charger) it stays awake, so you can open
`http://stravaframe.local` at any time without pressing KEY. It may not answer for a minute
while the screen redraws. On battery the frame sleeps: press KEY to open the page.

## Building and updating

    tools/setup.sh          # once: pinned tools into ~/.stravaframe-tools
    tools/build.sh 1.0.0    # build/stravaframe.bin
    tools/flash.sh          # update over USB
    tools/preview.sh        # draw every layout with sample data in build/preview/

To add a layout, follow [CONTRIBUTING.md](CONTRIBUTING.md).

The scripts run on macOS (Apple Silicon); `setup.sh`, `build.sh` and `preview.sh` also run
on x86-64 Linux. On Linux, the build also needs pyserial installed for the system `python3`
(`pip install pyserial==3.5`), because core 2.0.17 runs `esptool.py` with it.
`flash.sh` is macOS only; on Windows use `tools/install.ps1`. The Arduino IDE can't build this firmware, because `build.sh`
generates a file it needs.

Publishing a release tagged `vX.Y.Z` builds the firmware and attaches it. After each
refresh the frame installs a newer release if it is on USB power or the battery is at
least 40%. A version that fails to start or reach GitHub is rolled back, and skipped
after two failures. A build made without a version number never updates itself.
While plugged in, the frame checks when it refreshes (BOOT button) or on the serial
command `OTA_CHECK`.

You can also upload a `stravaframe.bin` on the settings page, while the frame is on your Wi-Fi
and on USB power or at least 40% battery. It is tried and rolled back in the same way. Only
upload firmware built from this project.

The frame updates from the repository set in `firmware/ota_update.h` (`OTA_REPO`). If you
fork this project, change it to your fork.

## Buttons

| Button | What it does |
|--------|--------------|
| BOOT | Fetch data and refresh the screen |
| KEY | Short press: open the settings page for 10 minutes and show its QR code. Hold 10 seconds until the light blinks, then let go: forget the settings password, Wi-Fi password, Strava client secret and refresh token |
| PWR | Power on and off |

See the [quick start guide](docs/QUICKSTART.md) for battery life and the battery indicator.

## Layout

    firmware/   Arduino sketch and the update module
    tools/      setup, build, flash and serial scripts
    tests/      host tests
    docs/       quick start guide and design documents

See the [long-term code quality and maintainability plan](docs/superpowers/plans/2026-12-27-code-quality-and-maintainability.md)
for improvement priorities, dependencies and completion criteria.

## Credits

- Based on Ibis Dash, [ibisette/Ibis_Dash_Esp32s3_PhotoPainter](https://github.com/ibisette/Ibis_Dash_Esp32s3_PhotoPainter),
  the source of the dashboard.
- Inspired by [aitjcize/esp32-photoframe](https://github.com/aitjcize/esp32-photoframe)
  (web-based settings) and [falconphysics/MessageBoard](https://github.com/falconphysics/MessageBoard)
  (same board). No code is copied from either.
- Libraries: [GxEPD2](https://github.com/ZinggJM/GxEPD2),
  [ArduinoJson](https://arduinojson.org/),
  [XPowersLib](https://github.com/lewisxhe/XPowersLib). Data from the Strava API.
- Dashboard font: [Barlow Condensed](https://github.com/jpt/barlow), SIL Open Font License
  (`tools/fonts/OFL.txt`). Regenerate the bitmaps on macOS with `swift tools/make_fonts.swift`.

## License

[MIT](LICENSE).

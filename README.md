# Stravaframe

A Strava dashboard for the Waveshare ESP32-S3-PhotoPainter colour e-paper frame, with
automatic firmware updates from GitHub releases. Based on
[Ibis Dash](https://github.com/ibisette/Ibis_Dash_Esp32s3_PhotoPainter).

It shows distance, time, activity count, your latest route and progress toward a yearly
goal, and runs from the battery between refreshes.

## Hardware and accounts

- Waveshare ESP32-S3-PhotoPainter (7.3" colour e-paper) with a LiPo battery and USB-C cable
- A Strava account with an API application
- A Mac with Apple Silicon for installing over USB (no Arduino IDE or Rosetta needed)

## First install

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

6. Set up [from a phone](#from-a-phone) or [with the setup app](#with-the-setup-app).

If the script can't find the frame or can't connect, unplug it, hold **BOOT** while you
plug it back in, release, and run `tools/flash.sh --full` again.

## Building and updating

    tools/setup.sh          # once: pinned tools into ~/.stravaframe-tools
    tools/build.sh 1.0.0    # build/stravaframe.bin
    tools/flash.sh          # update over USB

The scripts run on macOS (Apple Silicon); `setup.sh` and `build.sh` also run on x86-64
Linux. On Linux, the build also needs pyserial installed for the system `python3`
(`pip install pyserial==3.5`), because core 2.0.17 runs `esptool.py` with it.
`flash.sh` is macOS only. The Arduino IDE can't build this firmware, because `build.sh`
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

## Strava API access

1. Go to [strava.com/settings/api](https://www.strava.com/settings/api).
2. Create an application and set **Authorization Callback Domain** to `stravaframe.local`.
   (The setup app's `localhost` address works with this too.)
3. Keep its Client ID and Client Secret for the steps below.

### From a phone

The frame's hotspot has no internet, so save your Wi-Fi first and connect Strava after.
Plug in USB if you can: on battery the page closes after 10 minutes (KEY opens it again).

1. Press KEY and join the `stravaframe-XXXX` hotspot shown on the screen (scan the QR code).
   Open `http://192.168.4.1`, enter the code from the screen and choose a password. Under
   **Wi-Fi**, enter your home network (2.4 GHz) and tap **Change Wi-Fi**.
2. Put the phone back on your home Wi-Fi.
3. Press KEY. Open `http://stravaframe.local` or the address on the screen, and log in with
   your password.
4. Under **Strava**, enter the Client ID and Client secret. Tap **Connect Strava**, then
   **Approve on Strava**, and approve.
5. Strava returns you to the frame's page, which says **Strava connected** (log in again if
   it asks). If that page does not open, copy its whole address, go back to the frame's page,
   paste it into **Pasted address** and tap **Finish connecting**.

### With the setup app

On a computer, connect over USB and run `python3 app/stravaframe.py` (needs `pyserial`).
Enter your Wi-Fi and Strava details, click **Let Stravaframe In!**, approve in the browser,
then finish the remaining steps in the app.

## Settings page while charging

While the frame is plugged in (computer or charger) it stays awake, so you can open
`http://stravaframe.local` at any time without pressing KEY. It may not answer for a minute
while the screen redraws. On battery the frame sleeps: press KEY to open the page.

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
    app/        setup app
    docs/       quick start guide and design documents

## Credits

- Based on Ibis Dash, [ibisette/Ibis_Dash_Esp32s3_PhotoPainter](https://github.com/ibisette/Ibis_Dash_Esp32s3_PhotoPainter),
  the source of the dashboard and setup app.
- Inspired by [aitjcize/esp32-photoframe](https://github.com/aitjcize/esp32-photoframe)
  (web-based settings) and [falconphysics/MessageBoard](https://github.com/falconphysics/MessageBoard)
  (same board). No code is copied from either.
- Libraries: [GxEPD2](https://github.com/ZinggJM/GxEPD2),
  [ArduinoJson](https://arduinojson.org/),
  [XPowersLib](https://github.com/lewisxhe/XPowersLib). Data from the Strava API.

## License

[MIT](LICENSE).

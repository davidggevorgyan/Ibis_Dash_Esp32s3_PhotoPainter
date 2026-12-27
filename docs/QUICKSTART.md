# Stravaframe Quick Start Guide

## Setup

1. **Flash the firmware** to your ESP32-S3-PhotoPainter: do the one-time Arduino IDE upload (steps 1-3 of the README [first install](../README.md#first-install)), then follow [Building and updating](../README.md#building-and-updating) (flashing needs macOS)
2. **Create a Strava API app** at [strava.com/settings/api](https://www.strava.com/settings/api). Set **Authorization Callback Domain** to `stravaframe.local`
3. **Set up** from your phone (below), or on a computer with the [setup app](../README.md#with-the-setup-app)

### From your phone

The frame's hotspot has no internet, so save your WiFi first and connect Strava after. **Plug in USB** if you can: on battery the page closes after 10 minutes (KEY opens it again).

1. **On the frame's hotspot:** press KEY and join the `stravaframe-XXXX` network on the screen (scan the QR code). Open http://192.168.4.1, enter the 6-digit code and choose a password. Under **Wi-Fi**, enter your home network (2.4 GHz) and tap **Change Wi-Fi**
2. **Switch your phone back** to your home WiFi
3. **Press KEY**, open http://stravaframe.local (or the address on the screen) and log in with your password
4. Under **Dashboard**, enter your name and goal. Under **Strava**, enter the Client ID and Client secret. Tap **Connect Strava**, then **Approve on Strava**, and approve
5. Strava returns you to the frame's page, which says **Strava connected**. If that page does not open, copy its whole address, go back to the frame's page, paste it into **Pasted address** and tap **Finish connecting**

Your Strava stats will appear on the display.

---

## Buttons

| Button | What it does |
|--------|--------------|
| **BOOT** | Refresh - fetches new data from Strava |
| **KEY** | Short press: settings page for 10 minutes, with a QR code on screen. Hold 10 seconds until the light blinks, then release: forgets the settings password, WiFi password and Strava secrets |
| **PWR** | Hold 4 seconds to power off |

---

## Battery Life

| Refresh Rate | Battery Life |
|--------------|--------------|
| Hourly | 3-5 days |
| Every 6 hours | 2-3 weeks |
| Every 12 hours | ~1 month |
| Daily | ~2 months |
| Every 2 days | 3-4 months |
| Weekly | 6+ months |

---

## Battery Indicator

- **Blue headers** = Low battery (charge soon!)
- **Red "Battery: X%"** = Battery percentage when low
- **"Charged: 100%"** = Fully charged on USB

---

## Need to Change Settings?

1. On battery, press KEY. While plugged in (computer or charger) the page is always on, so you can skip this
2. Open http://stravaframe.local (or the address on the screen) from a device on the same WiFi
3. Update your preferences and save

The page may not answer for a minute while the screen redraws. The setup app over USB works too.

---

## Need to Wipe Everything?

**Option 1:** In the setup app → Options tab → "Delete Data"

**Option 2:** Hold BOOT button for 5 seconds during startup

---

## Questions?

Check the full README.md for detailed troubleshooting and setup instructions.

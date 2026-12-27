# Stravaframe Quick Start Guide

## Setup

1. **Flash the firmware** to your ESP32-S3-PhotoPainter: do the one-time Arduino IDE upload (steps 1-3 of the README [first install](../README.md#first-install)), then follow [Building and updating](../README.md#building-and-updating) (flashing needs macOS)
2. **Press KEY** and follow the screen with your phone: join the frame's `stravaframe-XXXX` hotspot and open the page it shows (http://192.168.4.1), then enter the 6-digit code and choose a password. Or, on a computer, connect over USB and run `python3 app/stravaframe.py` (needs `pyserial`)
3. **Enter your details** - WiFi, Strava credentials, your name, and goal
4. **Done!** Your Strava stats will appear on the display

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

1. Press KEY
2. Open http://stravaframe.local (or the address on the screen) from a device on the same WiFi
3. Update your preferences and save

The setup app over USB works too.

---

## Need to Wipe Everything?

**Option 1:** In the setup app → Options tab → "Delete Data"

**Option 2:** Hold BOOT button for 5 seconds during startup

---

## Questions?

Check the full README.md for detailed troubleshooting and setup instructions.

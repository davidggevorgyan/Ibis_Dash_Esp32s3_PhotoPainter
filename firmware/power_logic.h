#pragma once

// Decisions about when to fetch, redraw and sleep. No hardware, so tests can run them.

#include <cstdint>

enum class Wake { Usb, Timer, Boot, Key, PowerOn, Other };

struct UpdatePlan {
  bool update;
  bool redraw;      // draw even if nothing changed
  bool forceFetch;  // fetch even if the last fetch is recent
};

// What a set-up frame does right after it starts.
inline UpdatePlan planWakeUpdate(Wake wake, int bootCount, bool manualWake) {
  const bool forceFetch = bootCount == 1 || manualWake || wake == Wake::Timer;
  if (wake == Wake::Usb) return {false, false, false};  // the dashboard is already current
  if (wake == Wake::Boot) return {true, true, forceFetch};
  if (wake == Wake::Timer) return {true, false, forceFetch};
  return {true, wake == Wake::PowerOn || bootCount == 1, forceFetch};
}

inline bool intervalElapsed(long long since, long long now, int hours) {
  return now - since >= (long long)hours * 3600;
}

inline uint64_t sleepMicros(bool configured, int refreshHours) {
  const uint64_t hours = configured ? refreshHours : 7 * 24;
  return hours * 3600ULL * 1000000ULL;
}

const int BATTERY_UNKNOWN = -1;

// A rough level from the voltage, which reads a little higher on USB.
// The PMU gives 0 V when it misses the battery for a moment.
inline int batteryPercent(float volts, bool onUsb) {
  if (volts < 2.5f) return BATTERY_UNKNOWN;
  if (onUsb) {
    if (volts >= 4.05f) return 100;
    if (volts >= 3.95f) return 90;
    if (volts >= 3.85f) return 75;
    if (volts >= 3.75f) return 55;
    if (volts >= 3.65f) return 35;
    if (volts >= 3.55f) return 20;
    if (volts >= 3.45f) return 10;
    return 5;
  }
  if (volts >= 4.10f) return 100;
  if (volts >= 4.00f) return 90;
  if (volts >= 3.90f) return 75;
  if (volts >= 3.80f) return 55;
  if (volts >= 3.70f) return 40;
  if (volts >= 3.60f) return 25;
  if (volts >= 3.50f) return 15;
  return 5;
}

// Asks for one redraw per plug-in when the charger finishes and the screen does not say so.
struct ChargeMonitor {
  bool reported = false;

  bool check(bool chargeDone, bool screenSaysCharged) {
    if (!chargeDone || screenSaysCharged || reported) return false;
    return reported = true;
  }
};

// Counts the checks without USB, so that one glitch does not put the frame to sleep.
struct UsbMonitor {
  static const int LIMIT = 10;
  int misses = 0;

  // True once the cable counts as pulled. The settings page has its own timeout.
  bool check(bool usbPresent, bool settingsPageOpen) {
    if (usbPresent || settingsPageOpen) {
      misses = 0;
      return false;
    }
    return ++misses >= LIMIT;
  }
};

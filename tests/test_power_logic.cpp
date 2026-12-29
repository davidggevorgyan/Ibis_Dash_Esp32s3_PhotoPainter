#include <cassert>
#include <cstdio>
#include "power_logic.h"

static void expect(Wake wake, int bootCount, bool manual, bool update, bool redraw, bool fetch) {
  const UpdatePlan plan = planWakeUpdate(wake, bootCount, manual);
  assert(plan.update == update && plan.redraw == redraw && (!update || plan.forceFetch == fetch));
}

int main() {
  expect(Wake::Usb, 1, false, false, false, false);
  expect(Wake::Boot, 5, false, true, true, false);
  expect(Wake::Timer, 5, false, true, false, true);
  expect(Wake::PowerOn, 0, false, true, true, false);
  expect(Wake::Other, 5, false, true, false, false);
  expect(Wake::Other, 1, false, true, true, true);
  expect(Wake::Other, 5, true, true, false, true);

  assert(!intervalElapsed(0, 100, 24));
  assert(!intervalElapsed(1000, 1000 + 24 * 3600 - 1, 24));
  assert(intervalElapsed(1000, 1000 + 24 * 3600, 24));

  assert(sleepMicros(true, 24) == 24ULL * 3600 * 1000000);
  assert(sleepMicros(false, 24) == 7ULL * 24 * 3600 * 1000000);

  // The cable counts as pulled only after ten checks in a row.
  UsbMonitor usb;
  for (int i = 0; i < 9; i++) assert(!usb.check(false, false));
  assert(usb.misses == 9 && usb.check(false, false));
  assert(!usb.check(true, false) && usb.misses == 0);
  usb.check(false, false);
  assert(!usb.check(false, true) && usb.misses == 0);  // the settings page has its own timeout

  // One redraw when the charger finishes, unless the screen already says so.
  ChargeMonitor charge;
  assert(!charge.check(false, false));
  assert(!charge.check(true, true));
  assert(charge.check(true, false));
  assert(!charge.check(true, false));  // a failed draw or a top-up must not redraw again

  // The PMU reads 0 V when it misses the battery: that is no reading, not a level.
  assert(batteryPercent(0, true) == BATTERY_UNKNOWN && batteryPercent(0, false) == BATTERY_UNKNOWN);
  assert(batteryPercent(3.5f, true) == 10);  // a real low level on USB is shown as it is
  assert(batteryPercent(3.4f, false) == 5);
  assert(batteryPercent(4.05f, true) == 100 && batteryPercent(4.05f, false) == 90);

  std::puts("power logic: all tests passed");
}

// Draws every layout with sample data into <out dir>/<id>.ppm and cases/<id>-<case>.ppm.
#include <GxEPD2.h>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "dashboard.h"
#include "layout_logic.h"

class Canvas : public Adafruit_GFX {
 public:
  Canvas() : Adafruit_GFX(800, 480) {}

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x >= 0 && x < 800 && y >= 0 && y < 480) pixels[y * 800 + x] = color;
  }

  void save(const std::string &path) {
    FILE *f = fopen(path.c_str(), "wb");
    fprintf(f, "P6\n800 480\n255\n");
    for (uint16_t p : pixels) {
      unsigned char rgb[3] = {(unsigned char)((p >> 11) * 255 / 31), (unsigned char)(((p >> 5) & 63) * 255 / 63),
                              (unsigned char)((p & 31) * 255 / 31)};
      fwrite(rgb, 1, 3, f);
    }
    fclose(f);
  }

 private:
  uint16_t pixels[800 * 480];
};

static DashboardData typical() {
  DashboardData data;
  data.title = dashboardTitle("", 0, 2026, 12, 52);
  data.classicHeader = classicTitle("", "Alex", 0, 2026, 12, 52);
  data.sport = "Run";
  data.distance = 2100;
  data.goal = 2400;
  data.target = targetShare(0, 2026, 12, 24, 357, 4);
  data.hours = 182.67f;
  data.count = 196;
  data.date = "2026-12-24";
  data.lastDistance = 8.09f;
  data.lastSeconds = 2495;
  data.status = "Updated: 26-12-26";
  for (int i = 0; i <= 120; i++) {
    float a = i * 6.2831853f / 120, r = 1 + 0.18f * sinf(5 * a);
    data.route.push_back({52.0f + 0.01f * r * sinf(a), 4.0f + 0.016f * r * cosf(a)});
  }
  return data;
}

struct Case {
  const char *suffix;  // "" is the typical screen, also used as the settings thumbnail
  DashboardData data;
};

static std::vector<Case> cases() {
  DashboardData passed = typical();
  passed.distance = 2520;

  DashboardData empty = typical();
  empty.title = dashboardTitle("", 0, 0, 0, 0);
  empty.distance = empty.hours = empty.lastDistance = 0;
  empty.count = empty.lastSeconds = 0;
  empty.target = -1;
  empty.date = "";
  empty.note = "No activities yet";
  empty.route.clear();

  DashboardData longText = typical();
  const char *title = "Sunday long rides around the whole lake and back again";
  longText.title = dashboardTitle(title, 0, 2026, 12, 52);
  longText.classicHeader = title;
  longText.sport = "Ride";
  longText.distance = 12345.6f;
  longText.goal = 10000;
  longText.hours = 1234.5f;
  longText.count = 999;
  longText.lastDistance = 212.4f;
  longText.lastSeconds = 38000;
  longText.lastSpeed = 20.1f;

  DashboardData low = typical();
  low.lowBattery = true;
  low.status = "Battery: 12%";
  low.statusColor = GxEPD_RED;

  DashboardData miles = typical();
  miles.useMiles();
  DashboardData milesPassed = passed;
  milesPassed.useMiles();
  DashboardData milesRide = longText;
  milesRide.useMiles();

  return {{"", typical()},       {"goal_passed", passed},        {"empty", empty},
          {"long_text", longText}, {"low_battery", low},         {"miles", miles},
          {"miles_passed", milesPassed}, {"miles_ride", milesRide}};
}

int main(int argc, char **argv) {
  if (argc != 2) return 1;
  const std::string out = argv[1];
  static Canvas canvas;
  for (const Case &c : cases()) {
    for (const LayoutInfo &layout : LAYOUTS) {
      dashboardDraw(canvas, c.data, layout.id);
      const std::string suffix = c.suffix;
      canvas.save(suffix.empty() ? out + "/" + layout.id + ".ppm" : out + "/cases/" + layout.id + "-" + suffix + ".ppm");
    }
  }
}

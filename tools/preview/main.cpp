// Draws every layout with sample data into <out dir>/<id>.ppm.
#include <cmath>
#include <cstdio>
#include <string>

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

int main(int argc, char **argv) {
  if (argc != 2) return 1;
  DashboardData data;
  data.title = dashboardTitle("", 0, 2026, 12, 52);
  data.classicHeader = classicTitle("", "Alex", 0, 2026, 12, 52);
  data.sport = "Run";
  data.km = 2100;
  data.goalKm = 2400;
  data.target = targetShare(0, 2026, 12, 24, 357, 4);
  data.hours = 182.67f;
  data.count = 196;
  data.date = "2026-12-24";
  data.lastKm = 8.09f;
  data.lastSeconds = 2495;
  data.status = "Updated: 26-12-26";
  for (int i = 0; i <= 120; i++) {
    float a = i * 6.2831853f / 120, r = 1 + 0.18f * sinf(5 * a);
    data.route.push_back({52.0f + 0.01f * r * sinf(a), 4.0f + 0.016f * r * cosf(a)});
  }

  for (const LayoutInfo &layout : LAYOUTS) {
    static Canvas canvas;
    dashboardDraw(canvas, data, layout.id);
    canvas.save(std::string(argv[1]) + "/" + layout.id + ".ppm");
  }
}

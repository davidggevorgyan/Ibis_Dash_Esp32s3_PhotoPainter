// The settings page's preview must show exactly what the layouts draw. Run with tests/check_layouts.sh.
#include <cstdio>
#include <vector>

#include "canvas.h"
#include "layout_logic.h"
#include "preview_image.h"
#include "samples.h"

static uint32_t read32(const std::vector<uint8_t> &image, size_t at) {
  return image[at] | image[at + 1] << 8 | image[at + 2] << 16 | (uint32_t)image[at + 3] << 24;
}

static bool fail(const char *what) {
  std::printf("preview image: %s\n", what);
  return false;
}

static bool check() {
  static Canvas expected;
  for (const LayoutInfo &layout : LAYOUTS) {
    std::vector<uint8_t> image(PreviewImage::SIZE + 1, 0xAB);
    PreviewImage preview(image.data());
    // Off the screen: must not touch the memory around the picture.
    preview.drawPixel(-1, 0, GxEPD_RED);
    preview.drawPixel(800, 479, GxEPD_RED);
    preview.drawPixel(0, 480, GxEPD_RED);
    const DashboardData data = cases()[1].data;  // goal passed: uses the most colours
    dashboardDraw(preview, data, layout.id);
    dashboardDraw(expected, data, layout.id);

    if (image.back() != 0xAB) return fail("wrote past the end");
    if (image[0] != 'B' || image[1] != 'M' || read32(image, 2) != 192118 || read32(image, 10) != 118 ||
        read32(image, 18) != 800 || (int32_t)read32(image, 22) != -480 || image[28] != 4) {
      return fail("wrong header");
    }
    for (int y = 0; y < 480; y++) {
      for (int x = 0; x < 800; x++) {
        const uint8_t pair = image[118 + y * 400 + x / 2];
        const int index = x % 2 ? pair & 15 : pair >> 4;
        if (read32(image, 54 + 4 * index) != expected.rgb(x, y)) return fail("a pixel differs from the screen");
      }
    }
  }
  return true;
}

int main() {
  if (!check()) return 1;
  std::puts("preview image check passed");
}

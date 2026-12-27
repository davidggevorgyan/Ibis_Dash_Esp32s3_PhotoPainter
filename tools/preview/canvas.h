// The 800x480 screen in memory, for drawing layouts on a computer.
#pragma once
#include <Adafruit_GFX.h>

#include <cstdio>
#include <string>

class Canvas : public Adafruit_GFX {
 public:
  Canvas() : Adafruit_GFX(800, 480) {}

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x >= 0 && x < 800 && y >= 0 && y < 480) pixels[y * 800 + x] = color;
  }

  // 0xRRGGBB
  uint32_t rgb(int x, int y) const {
    const uint16_t p = pixels[y * 800 + x];
    return (uint32_t)((p >> 11) * 255 / 31) << 16 | (uint32_t)(((p >> 5) & 63) * 255 / 63) << 8 | (p & 31) * 255 / 31;
  }

  void save(const std::string &path) {
    FILE *f = fopen(path.c_str(), "wb");
    fprintf(f, "P6\n800 480\n255\n");
    for (int i = 0; i < 800 * 480; i++) {
      const uint32_t color = rgb(i % 800, i / 800);
      const unsigned char bytes[3] = {(unsigned char)(color >> 16), (unsigned char)(color >> 8), (unsigned char)color};
      fwrite(bytes, 1, 3, f);
    }
    fclose(f);
  }

 protected:
  uint16_t pixels[800 * 480];
};

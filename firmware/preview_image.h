#pragma once
#include <Adafruit_GFX.h>
#include <GxEPD2.h>

#include <cstring>

// Draws the screen as a 16-colour BMP in memory the caller provides.
class PreviewImage : public Adafruit_GFX {
 public:
  static const int WIDTH_PX = 800;
  static const int HEIGHT_PX = 480;
  static const size_t HEADER_SIZE = 118;
  static const size_t SIZE = HEADER_SIZE + WIDTH_PX / 2 * HEIGHT_PX;

  // buffer holds SIZE bytes.
  explicit PreviewImage(uint8_t *buffer) : Adafruit_GFX(WIDTH_PX, HEIGHT_PX), image(buffer) {
    memset(image, 0, HEADER_SIZE);
    image[0] = 'B';
    image[1] = 'M';
    put32(2, SIZE);
    put32(10, HEADER_SIZE);
    put32(14, 40);
    put32(18, WIDTH_PX);
    put32(22, -HEIGHT_PX);  // negative: the top row comes first
    image[26] = 1;          // planes
    image[28] = 4;          // bits per pixel
    for (int i = 0; i < COLORS; i++) put32(54 + 4 * i, palette()[i].rgb);
    fillScreen(GxEPD_WHITE);
  }

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x < 0 || y < 0 || x >= WIDTH_PX || y >= HEIGHT_PX) return;
    uint8_t &pair = image[HEADER_SIZE + y * (WIDTH_PX / 2) + x / 2];
    pair = x % 2 ? (pair & 0xF0) | index(color) : (pair & 0x0F) | index(color) << 4;
  }

  void fillScreen(uint16_t color) override {
    memset(image + HEADER_SIZE, index(color) * 0x11, SIZE - HEADER_SIZE);
  }

 private:
  struct Ink {
    uint16_t color;
    uint32_t rgb;
  };
  static const int COLORS = 6;

  uint8_t *image;

  // The colours of the pictures made by tools/preview.sh.
  static const Ink *palette() {
    static const Ink INKS[COLORS] = {
        {GxEPD_BLACK, 0x000000}, {GxEPD_WHITE, 0xFFFFFF}, {GxEPD_RED, 0xFF0000},
        {GxEPD_GREEN, 0x00FF00}, {GxEPD_BLUE, 0x0000FF},  {GxEPD_YELLOW, 0xFFFF00},
    };
    return INKS;
  }

  static uint8_t index(uint16_t color) {
    for (int i = 0; i < COLORS; i++) {
      if (palette()[i].color == color) return i;
    }
    return 0;
  }

  void put32(size_t at, uint32_t value) {
    for (int i = 0; i < 4; i++) image[at + i] = value >> (8 * i);
  }
};

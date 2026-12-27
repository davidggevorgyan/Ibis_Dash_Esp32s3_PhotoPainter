#include "draw_helpers.h"

#include <algorithm>
#include <cstdlib>

int textWidth(const GFXfont &font, const std::string &text, int spacing) {
  if (text.empty()) return 0;
  int width = 0;
  for (char c : text) {
    if (c < (char)font.first || c > (char)font.last) continue;
    width += font.glyph[c - font.first].xAdvance + spacing;
  }
  return width - spacing;
}

int drawText(Adafruit_GFX &gfx, const GFXfont &font, int x, int y, const std::string &text, uint16_t color,
             int spacing) {
  gfx.setFont(&font);
  gfx.setTextColor(color);
  gfx.setCursor(x, y);
  for (char c : text) {
    gfx.write(c);
    if (spacing) gfx.setCursor(gfx.getCursorX() + spacing, y);
  }
  return gfx.getCursorX();
}

std::string fittedText(const GFXfont &font, std::string text, int width, int spacing) {
  if (textWidth(font, text, spacing) <= width) return text;
  while (!text.empty() && textWidth(font, text + "...", spacing) > width) text.pop_back();
  return text + "...";
}

void drawThickLine(Adafruit_GFX &gfx, int x0, int y0, int x1, int y1, uint16_t color) {
  int steps = std::max(std::max(std::abs(x1 - x0), std::abs(y1 - y0)), 1);
  for (int i = 0; i <= steps; i++) {
    gfx.fillCircle(x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps, 3, color);
  }
}

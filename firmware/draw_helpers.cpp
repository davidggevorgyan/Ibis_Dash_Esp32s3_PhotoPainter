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

const GFXfont &fittingFont(std::initializer_list<const GFXfont *> fonts, const std::string &text, int width,
                           int spacing) {
  for (const GFXfont *font : fonts) {
    if (textWidth(*font, text, spacing) <= width) return *font;
  }
  return **(fonts.end() - 1);
}

static int valueWidth(const ValueFonts &fonts, const std::string &value, const std::string &unit) {
  return textWidth(*fonts.value, value) + (unit.empty() ? 0 : fonts.gap + textWidth(*fonts.unit, unit));
}

void drawValue(Adafruit_GFX &gfx, std::initializer_list<ValueFonts> fonts, int x, int y, int width,
               const std::string &value, const std::string &unit, uint16_t color) {
  const ValueFonts *choice = fonts.begin();
  while (choice != fonts.end() - 1 && valueWidth(*choice, value, unit) > width) choice++;
  x = drawText(gfx, *choice->value, x, y, value, color);
  if (!unit.empty()) drawText(gfx, *choice->unit, x + choice->gap, y, unit, color);
}

void drawStatRow(Adafruit_GFX &gfx, Parts &parts, const StatRow &row, std::initializer_list<ValueFonts> fonts,
                 const GFXfont &labelFont, const std::vector<const char *> &names, const std::vector<Stat> &stats) {
  static const int GAP = 8;
  const int count = names.size();
  const int room = row.width - GAP * (count - 1);
  std::vector<int> widths(count);
  const ValueFonts *choice = fonts.begin();
  for (;; choice++) {
    int needed = 0, widest = 0;
    for (int i = 0; i < count; i++) {
      // At least 52 px, so that the settings page can give every number its own picker.
      widths[i] = std::max({52, textWidth(labelFont, stats[i].label), valueWidth(*choice, stats[i].value, stats[i].unit)});
      needed += widths[i];
      widest = std::max(widest, widths[i]);
    }
    const bool equal = widest <= room / count;
    if (!equal && needed > room && choice != fonts.end() - 1) continue;
    for (int &width : widths) width = equal ? room / count : width + std::max(room - needed, 0) / count;
    break;
  }
  int x = row.x;
  for (int i = 0; i < count; i++) {
    parts.begin({names[i], x, row.y, widths[i], row.height});
    drawText(gfx, labelFont, x, row.labelY, stats[i].label, row.color);
    drawValue(gfx, {*choice}, x, row.valueY, widths[i], stats[i].value, stats[i].unit, row.color);
    x += widths[i] + GAP;
  }
}

bool dithered(float amount, int x, int y) {
  static const uint8_t BAYER[8][8] = {  // 8x8 ordered dithering
      {0, 32, 8, 40, 2, 34, 10, 42},  {48, 16, 56, 24, 50, 18, 58, 26}, {12, 44, 4, 36, 14, 46, 6, 38},
      {60, 28, 52, 20, 62, 30, 54, 22}, {3, 35, 11, 43, 1, 33, 9, 41},  {51, 19, 59, 27, 49, 17, 57, 25},
      {15, 47, 7, 39, 13, 45, 5, 37}, {63, 31, 55, 23, 61, 29, 53, 21},
  };
  return amount > (BAYER[y & 7][x & 7] + 0.5f) / 64;
}

void drawThickLine(Adafruit_GFX &gfx, int x0, int y0, int x1, int y1, uint16_t color) {
  int steps = std::max(std::max(std::abs(x1 - x0), std::abs(y1 - y0)), 1);
  for (int i = 0; i <= steps; i++) {
    gfx.fillCircle(x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps, 3, color);
  }
}

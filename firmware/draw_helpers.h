#pragma once
#include <Adafruit_GFX.h>

#include <initializer_list>
#include <string>
#include <vector>

#include "stat_logic.h"

// A named rectangle of the screen. Everything a layout draws for it stays inside, and no two parts
// of a screen may overlap. tests/check_layouts.sh checks both.
struct Part {
  const char *name;
  int x;
  int y;
  int width;
  int height;
};

// Told about each part just before it is drawn. The default ignores them.
class Parts {
 public:
  virtual ~Parts() {}
  virtual void begin(const Part &) {}
  virtual void end() {}  // back to backgrounds and dividers
  virtual void text(const GFXfont &font, const std::string &text) {}  // for text drawn without drawText()
};

// Drawing shared by the layouts. spacing is extra pixels between letters.

// Width of the text as drawText() draws it.
int textWidth(const GFXfont &font, const std::string &text, int spacing = 0);

// Draws with its baseline at y and returns the x position after the text.
int drawText(Adafruit_GFX &gfx, const GFXfont &font, int x, int y, const std::string &text, uint16_t color,
             int spacing = 0);

// The text, cut and ended with "..." if it is wider than width.
std::string fittedText(const GFXfont &font, std::string text, int width, int spacing = 0);

// The first of the fonts, from large to small, in which the text fits. The last one if none does.
const GFXfont &fittingFont(std::initializer_list<const GFXfont *> fonts, const std::string &text, int width,
                           int spacing = 0);

// A number with its unit after it, on one baseline.
struct ValueFonts {
  const GFXfont *value;
  const GFXfont *unit;
  int gap;  // between the two
};

// Draws with the first of the fonts, from large to small, in which value and unit fit.
void drawValue(Adafruit_GFX &gfx, std::initializer_list<ValueFonts> fonts, int x, int y, int width,
               const std::string &value, const std::string &unit, uint16_t color);

// Where a row of numbers with their labels goes.
struct StatRow {
  int x, y, width, height;
  int labelY, valueY;  // baselines
  uint16_t color;
};

// Draws each stat as a part of its own, all in the first of the fonts, from large to small, in which
// the row fits. The columns are equally wide unless one needs more.
void drawStatRow(Adafruit_GFX &gfx, Parts &parts, const StatRow &row, std::initializer_list<ValueFonts> fonts,
                 const GFXfont &labelFont, const std::vector<const char *> &names, const std::vector<Stat> &stats);

// Mixes two inks in an even dot pattern: true where the second one goes, for amount 0 to 1 of it.
bool dithered(float amount, int x, int y);

// A line 7 pixels thick with round ends.
void drawThickLine(Adafruit_GFX &gfx, int x0, int y0, int x1, int y1, uint16_t color);

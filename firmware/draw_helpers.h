#pragma once
#include <Adafruit_GFX.h>

#include <string>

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

// A line 7 pixels thick with round ends.
void drawThickLine(Adafruit_GFX &gfx, int x0, int y0, int x1, int y1, uint16_t color);

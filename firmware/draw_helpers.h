#pragma once
#include <Adafruit_GFX.h>

#include <string>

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

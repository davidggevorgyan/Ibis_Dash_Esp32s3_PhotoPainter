#pragma once
#include <Adafruit_GFX.h>

#include <initializer_list>
#include <string>
#include <vector>

#include "dashboard.h"

// What Ledger and Heatmap share: their colour themes, the header and the blocks.

// One or two inks, or a run through several, mixed with dots.
struct Paint {
  // FIXED uses the same mix everywhere, the others change it across the screen, from the top to the
  // bottom of a shape, or along the monthly bars.
  enum Run { FIXED, ACROSS, SLANTED, DOWN, BARS };
  struct Stop {
    float at;
    uint16_t ink;
  };
  Run run;
  float fixed;
  int count;
  Stop stops[4];

  uint16_t ink(int x, int y, int top, int bottom) const;
};

// From how worn a pair of shoes is to the colour of its bar.
enum Wear { TRAFFIC, EMBER_WEAR, PLAIN };

struct YearTheme {
  uint16_t head;  // headings
  Paint rule, banner, strip, area, bars;
  uint16_t line, dot, dotCentre;
  Wear wear;
  uint16_t wearInk;  // for PLAIN
  Paint shades[5];   // of a day, see heatLevel()
};

YearTheme ledgerTheme(const std::string &color);
YearTheme heatTheme(const std::string &color);

void fillPaint(Adafruit_GFX &gfx, const Paint &paint, int x, int y, int width, int height, int top, int bottom);
inline void fillPaint(Adafruit_GFX &gfx, const Paint &paint, int x, int y, int width, int height) {
  fillPaint(gfx, paint, x, y, width, height, y, y + height);
}

// Text ending at, or centred on, x.
void drawRight(Adafruit_GFX &gfx, const GFXfont &font, int x, int y, const std::string &text, uint16_t color);
void drawCentred(Adafruit_GFX &gfx, const GFXfont &font, int x, int y, const std::string &text, uint16_t color);

// Draws the first of the texts, in the first of the fonts, that fits; else the last in the last.
void drawFirstFitting(Adafruit_GFX &gfx, std::initializer_list<const GFXfont *> fonts,
                      const std::vector<std::string> &texts, int x, int y, int width, uint16_t color, int spacing = 0);

// The title on the left and the status on the right, black on white or white on a banner.
void drawYearHeader(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts, bool onBanner);

// The day of the year the charts run up to.
int chartDay(const DashboardData &data);

// A column of 228 pixels from its heading's baseline y, gap apart for three rows.
void drawBlock(Adafruit_GFX &gfx, const DashboardData &data, const YearTheme &theme, const std::string &id, int y,
               int gap);

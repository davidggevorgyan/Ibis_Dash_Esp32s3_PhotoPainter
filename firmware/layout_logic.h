#pragma once
#include <string>

// One line per layout: id, name on the settings page, draw function.
// The first is the default.
#define LAYOUT_LIST(X)                 \
  X("classic", "Classic", drawClassic) \
  X("editorial", "Editorial", drawEditorial) \
  X("filled", "Filled number", drawFilled)   \
  X("neon", "Neon track", drawNeon)          \
  X("aurora", "Aurora ridge", drawAurora)    \
  X("ledger", "Ledger", drawLedger)          \
  X("heatmap", "Heatmap", drawHeatmap)

struct LayoutInfo {
  const char *id;
  const char *name;
};

#define LAYOUT_INFO(id, name, draw) {id, name},
static const LayoutInfo LAYOUTS[] = {LAYOUT_LIST(LAYOUT_INFO)};
#undef LAYOUT_INFO
static const int LAYOUT_COUNT = sizeof(LAYOUTS) / sizeof(LAYOUTS[0]);

inline bool validLayout(const std::string &id) {
  for (const LayoutInfo &layout : LAYOUTS) {
    if (id == layout.id) return true;
  }
  return false;
}

inline int layoutIndex(const std::string &id) {
  for (int i = 0; i < LAYOUT_COUNT; i++) {
    if (id == LAYOUTS[i].id) return i;
  }
  return 0;
}

// These show a whole year, so their goal is a yearly one.
inline bool yearlyLayout(const std::string &id) { return id == "ledger" || id == "heatmap"; }

struct LayoutColor {
  const char *id;
  const char *name;  // for the settings page
  const char *inks;  // from light to dark: White, Yellow, Red, Green, Blue, blacK
};

// The first is the default.
static const LayoutColor LEDGER_COLORS[] = {
    {"red", "Race red", "RK"}, {"lagoon", "Lagoon", "YGB"}, {"ember", "Ember", "YRK"},
    {"coast", "Coast", "B"},   {"sun", "Sun", "YK"},
};
static const LayoutColor HEAT_COLORS[] = {
    {"ember", "Ember", "YRK"}, {"spectrum", "Spectrum", "GYRK"}, {"red", "Race red", "WRK"},
    {"coast", "Coast", "WBK"}, {"forest", "Forest", "YGK"},
};

template <size_t N>
bool validColor(const LayoutColor (&colors)[N], const std::string &id) {
  for (const LayoutColor &color : colors) {
    if (id == color.id) return true;
  }
  return false;
}

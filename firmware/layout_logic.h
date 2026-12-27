#pragma once
#include <string>

// One line per layout: id, name on the settings page, draw function.
// The first is the default.
#define LAYOUT_LIST(X)                 \
  X("classic", "Classic", drawClassic) \
  X("editorial", "Editorial", drawEditorial) \
  X("filled", "Filled number", drawFilled)   \
  X("neon", "Neon track", drawNeon)          \
  X("aurora", "Aurora ridge", drawAurora)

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

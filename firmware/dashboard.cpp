#include "dashboard.h"
#include "layout_logic.h"
#include "layouts.h"

#define LAYOUT_DRAW(id, name, draw) draw,
static void (*const DRAW[])(Adafruit_GFX &, const DashboardData &) = {LAYOUT_LIST(LAYOUT_DRAW)};
#undef LAYOUT_DRAW

void dashboardDraw(Adafruit_GFX &gfx, const DashboardData &data, const std::string &layout) {
  DRAW[layoutIndex(layout)](gfx, data);
}

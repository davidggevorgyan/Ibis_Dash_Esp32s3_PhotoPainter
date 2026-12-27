#pragma once
#include "dashboard.h"
#include "layout_logic.h"

// Each layout only draws, so it can run once per page of the display buffer.
#define LAYOUT_DECLARE(id, name, draw) void draw(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts);
LAYOUT_LIST(LAYOUT_DECLARE)
#undef LAYOUT_DECLARE

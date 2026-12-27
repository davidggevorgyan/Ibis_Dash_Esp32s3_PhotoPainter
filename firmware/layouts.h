#pragma once
#include "dashboard.h"

// Each layout only draws, so it can run once per page of the display buffer.
void drawClassic(Adafruit_GFX &gfx, const DashboardData &data);
void drawEditorial(Adafruit_GFX &gfx, const DashboardData &data);

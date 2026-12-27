#!/usr/bin/env python3
"""Creates a new dashboard layout: tools/new_layout.py <id> "<Name>"."""
import re
import sys
from pathlib import Path

TEMPLATE = """\
// {name}: describe the idea here.
#include <GxEPD2.h>

#include "dashboard_fonts.h"
#include "draw_helpers.h"
#include "layouts.h"

// The screen is 800x480. DashboardData in dashboard.h lists everything you can show.
void {draw}(Adafruit_GFX &gfx, const DashboardData &data) {{
  gfx.setTextWrap(false);
  gfx.fillScreen(GxEPD_WHITE);
  drawText(gfx, fontLabel, 32, 40, fittedText(fontLabel, upperCase(data.title), 736, 3), GxEPD_BLACK, 3);
  drawText(gfx, fontHuge, 28, 260 - FONT_HUGE_SHIFT, formatTotal(data.distance), GxEPD_BLACK);
  drawText(gfx, fontUnit, 32, 320, data.unitWord(), GxEPD_BLACK, 10);
  drawText(gfx, fontText, 32, 380, goalText(data.distance, data.goal, data.unit()).done, GxEPD_BLACK);
  drawText(gfx, fontLabel, 32, 460, data.status, data.statusColor);
  gfx.setTextWrap(true);
}}
"""


def add(root, ident, name):
    logic = root / "firmware/layout_logic.h"
    source = root / f"firmware/layout_{ident}.cpp"
    text = logic.read_text()
    if not re.fullmatch(r"[a-z][a-z0-9]{0,15}", ident):
        raise ValueError("the id must be up to 16 lower-case letters and digits, starting with a letter")
    if not name or '"' in name or "\\" in name:
        raise ValueError("the name must not be empty or contain quotes or backslashes")
    if source.exists() or f'X("{ident}",' in text:
        raise ValueError(f"layout {ident} already exists")

    draw = "draw" + ident.capitalize()
    pattern = r"(#define LAYOUT_LIST\(X\)[^\n]*\\\n(?:[^\n]*\\\n)*)([^\n]*)\n"
    updated, count = re.subn(
        pattern, lambda m: f'{m[1]}{m[2]} \\\n  X("{ident}", "{name}", {draw})\n', text, count=1)
    if count != 1:
        raise ValueError("LAYOUT_LIST not found in layout_logic.h")

    source.write_text(TEMPLATE.format(name=name, draw=draw))
    logic.write_text(updated)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    try:
        add(Path(__file__).resolve().parent.parent, sys.argv[1], sys.argv[2])
    except ValueError as error:
        sys.exit(str(error))
    print(f"Created firmware/layout_{sys.argv[1]}.cpp. Edit it, then run tools/preview.sh")

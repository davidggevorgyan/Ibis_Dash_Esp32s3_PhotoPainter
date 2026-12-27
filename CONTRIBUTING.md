# Contributing

## Add a layout

A layout is one C++ function that draws the 800x480 screen. You don't need a frame.
You need Apple Silicon macOS or x86-64 Linux.

    tools/setup.sh                      # once
    tools/new_layout.py bento "Bento"   # id and the name shown in settings
    # edit firmware/layout_bento.cpp
    tools/preview.sh                    # build/preview/ and build/preview/cases/
    tests/run.sh

Open a pull request with the new file, the changed `layout_logic.h` and
`layout_previews.h`, and a picture from `build/preview/`. If `layout_previews.h`
conflicts, run `tools/preview.sh` again instead of merging it by hand.

### What you get

- `DashboardData` in `firmware/dashboard.h`: everything that can be shown.
- `firmware/draw_helpers.h`: text, shortening with "..." and thick lines.
- `firmware/dashboard_logic.h`: number and date formats, the progress bar share and
  target line, and `fitRoute()` to place a route in a box.
- `firmware/dashboard_fonts.h`: Barlow Condensed. `fontGiant`, `fontJumbo`, `fontHuge`
  and `fontLarge` have only digits, commas and full stops; `fontDistance` also has spaces and dashes.

### Rules

- Only draw. The function runs once for each part of the screen, so no network,
  storage or changing state.
- Six colours: black, white, red, yellow, blue and green (`GxEPD_*`). No greys or smooth
  edges; avoid one-pixel details.
- Check every picture in `build/preview/cases/`: goal passed, no activities, long text
  and low battery.
- Show `data.status` in `data.statusColor`; it warns about a low battery.
- Reuse the fonts above. A new font takes flash space and can only be generated on macOS.
- Don't change the other layouts' screens in the same pull request.

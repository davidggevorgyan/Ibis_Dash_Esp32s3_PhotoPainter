# Contributing

## Add a layout

A layout is one C++ function that draws the 800x480 screen. You don't need a frame.
You need Apple Silicon macOS or x86-64 Linux.

    tools/setup.sh                      # once
    tools/new_layout.py bento "Bento"   # id and the name shown in settings
    # edit firmware/layout_bento.cpp
    tools/preview.sh                    # build/preview/ and build/preview/cases/
    tests/check_layouts.sh              # finds overlaps, cut-off text and missing parts
    tests/check_screens.py --approve    # saves your pictures in tests/screens/
    tests/run.sh

Open a pull request with the new file, the changed `layout_logic.h` and
`layout_previews.h`, the new pictures in `tests/screens/`, and a picture from `build/preview/`. If `layout_previews.h`
conflicts, run `tools/preview.sh` again instead of merging it by hand.

### What you get

- `DashboardData` in `firmware/dashboard.h`: everything that can be shown.
- `firmware/stat_logic.h`: the goal and the numbers the user chose, as finished text in their
  units. `goalView(data)` gives the total, its unit and label, and the progress texts;
  `shownPeriodStats(data)` and `shownLatestStats(data)` give each number's label, value and unit.
- `firmware/draw_helpers.h`: parts, text, shortening with "...", thick lines, and
  `drawStatRow()`, which fits a row of the chosen numbers whatever their length.
- `firmware/dashboard_logic.h`: number and date formats, the progress bar share and
  target line, and `fitRoute()` to place a route in a box.
- `firmware/dashboard_fonts.h`: Barlow Condensed. `fontGiant`, `fontJumbo`, `fontHuge`
  and `fontLarge` have only digits, commas, dashes and full stops;
  `fontDistance` and `fontMedium` also have spaces and colons.

### Rules

- Only draw. The function runs once for each part of the screen, so no network,
  storage or changing state.
- Call `parts.begin()` before drawing each title, number, bar or route, and stay inside
  its rectangle. Parts never overlap, and those side by side are at least 8 pixels apart.
  Call `parts.end()` before drawing backgrounds and dividers, and draw them before the
  parts they touch.
- Inside a part, draw shapes first and never draw over text. Only the part named `title`
  may shorten its text with "...".
- Don't assume what the numbers are: the goal can be distance, time, activities or climbing, and
  the user picks the others. Draw them in the order given, as many as you have room for.
- Draw at least the parts `total` and `status`. Every part must be visible when there is
  data for it, and use only characters its font has. Don't begin a part that has nothing
  to show. Pass text drawn without `drawText()` to `parts.text()`.
- The same data must always give the same picture.
- Six colours: black, white, red, yellow, blue and green (`GxEPD_*`). No greys or smooth
  edges; avoid one-pixel details.
- Check every picture in `build/preview/cases/`: goal passed, no activities, long text
  and low battery.
- Show `data.status` in `data.statusColor`; it warns about a low battery.
- Reuse the fonts above. A new font takes flash space and can only be generated on macOS.
- Don't change the other layouts' screens in the same pull request. `git status` must show
  no changed pictures in `tests/screens/`, only new ones.

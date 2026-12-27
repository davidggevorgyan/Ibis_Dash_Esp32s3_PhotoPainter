# Customizable frame

## Goal

Choose what the frame counts and shows from the settings page, without making the
page harder to use and without breaking the three existing layouts.

- The goal can be distance, time, activities or elevation gain.
- Five of the numbers can be swapped for others. One set of choices serves every
  layout.
- One date format, chosen by the user, everywhere.
- A simpler settings page that still works with about 10 layouts.
- **No text overlaps, is cut off or loses characters in Classic, Editorial or
  Filled number, for any combination of settings.** An automated check proves it.

Out of scope: moving or resizing fields, choices per layout, new layouts, kudos,
calories, training load and W/kg. Activities without a distance stay excluded from
all totals, as today.

## Goal types

| Type | Big number | Goal line | Not for |
|---|---|---|---|
| Distance (default) | `2,100` km | `87.5% of 2,400 km`, `300 km to go` | |
| Time | `182` h | `87.0% of 210 h`, `27.3 h to go` | |
| Activities | `196` runs | `87.1% of 225 runs`, `29 runs to go` | |
| Elevation gain | `26,000` m | `86.7% of 30,000 m`, `4,000 m to go` | Swim |

- The big number, bar, percentage, today's line and "needed per week" all follow
  the goal type.
- Distance and time: whole numbers from 100 up, one decimal below. Activities and
  elevation are always whole. The big number rounds down, as today.
- An elevation total past 999,999 shows as `--`: seven digits do not fit the giant
  fonts. The goal can be at most 300,000 m (984,252 ft).
- Big time is decimal hours (`3.6 h`), because the giant fonts have no letters.
  Small time totals are `3h 36m`.
- Each type remembers its own goal, so switching back restores it.
- Swim with an elevation goal uses distance.

## Stats

Two slots describe the goal's period and three the latest activity. `*` marks the
defaults, which are the five stats shown today.

| Group | ID | Label | Longest value | Offered for |
|---|---|---|---|---|
| Period | `count` * | `RUNS` | `9,999` | all |
| Period | `time` * | `TIME` | `8,784h 00m` | all |
| Period | `distance` | `DISTANCE` | `99,999 km` | all |
| Period | `elevation` | `ELEVATION` | `999,999 ft` | not Swim |
| Period | `avg_distance` | `AVG DISTANCE` | `999.9 km` | all |
| Period | `avg_pace` | `AVG PACE`, rides `AVG SPEED` | `59:59 /km`, `99.9 km/h` | all |
| Period | `weekly` | `NEEDED / WEEK` | as the goal type | all |
| Period | `work` | `WORK` | `999,999 kJ` | Ride |
| Latest | `distance` * | `DISTANCE` | `999.9 km` | all |
| Latest | `pace` * | `PACE`, rides `AVG SPEED` | `59:59 /km`, `99.9 km/h` | all |
| Latest | `duration` * | `TIME` | `99:59:59` | all |
| Latest | `elevation` | `ELEVATION` | `99,999 ft` | not Swim |
| Latest | `max_speed` | `MAX SPEED` | `199.9 km/h` | not Swim |
| Latest | `heart_rate` | `AVG HR` | `250 bpm` | all |
| Latest | `avg_power` | `AVG POWER`, or `EST POWER` without a power meter | `2,500 W` | Ride |
| Latest | `weighted_power` | `WTD POWER` | `2,500 W` | Ride |
| Latest | `max_power` | `MAX POWER` | `2,500 W` | Ride |
| Latest | `cadence` | `CADENCE` | `250 rpm` | Ride |

- A value past the longest shows `--`, so nothing can outgrow its place. So does an
  unknown value, such as heart rate without a sensor. Weighted and maximum power
  are only known with a power meter.
- Swim pace is per 100 m, or per 100 yd in miles. Its longest value is `9:59`.
- Average pace is total time divided by total distance.
- The stat used as the goal is not offered in the period slots.
- There is no "Nothing" choice and no stat appears twice in a group. Picking one
  that is already shown swaps the two.
- A saved stat that no longer applies (after a change of sport or goal type) is
  replaced on screen by the first default or stat not yet shown. The saved choice
  is kept.
- Every layout shows the same label, value and unit. Font, place and colour are up
  to the layout.

### Needed per week

What is left of the goal divided by the weeks left in the period, counting today.
With less than a week left it is all that is left. `0` once the goal is reached,
`--` when the clock is not set.

## Units

Kilometres or miles, independent of layout and stats. Miles also turn metres
climbed into feet, km/h into mph and swim pace into 100 yards. Goals are saved in
kilometres and metres; a goal typed in miles or feet comes back exactly.

## Dates

| ID | Example |
|---|---|
| `dmy` (default) | `THU 24 DEC` |
| `mdy` | `THU DEC 24` |
| `dmyn` | `24/12/2026` |
| `mdyn` | `12/24/2026` |
| `iso` | `2026-12-24` |

- `formatDate(date, format)` in `dashboard_logic.h` is the only code that turns a
  date into text for the frame. `DashboardData` carries finished text, so a layout
  cannot format a date itself.
- It replaces three formats in use today: Classic's raw `2026-12-24`, the other
  layouts' `THU 24 DEC` and the `26-12-26` after "Updated:".
- Dates are saved as `YYYY-MM-DD`. Changing the format needs no new fetch.
- An "Updated" date saved by older firmware (`26-12-26`, day first) is converted
  when it is loaded. Text that is not a date is shown as it is.
- Titles such as `DECEMBER 2026` and `WEEK 52 OF 2026` name a period, not a day, and
  do not change.

## No overlaps

### How a layout draws

Each layout divides the screen into named **parts**: title, total, progress, each
stat, latest heading, date, route and status. A part is a rectangle and everything
in it is drawn inside that rectangle. Backgrounds and dividers are not parts. Parts side
by side are at least 8 px apart, so two numbers never read as one.

The draw function reports its parts as it draws. The same rectangles are used for
two things, so they cannot disagree: the check below, and the clickable spots on
the settings page.

Text is fitted to its part by one shared helper: it takes the largest of the
layout's fonts in which the text fits. Values are never cut. Only the title may end
in `...`, as today.

### Problems already found

Measured with the frame's own fonts:

| Problem | Fix |
|---|---|
| `AVG DISTANCE` (265 px) and `NEEDED / WEEK` (280 px) are wider than Classic's 236 px columns, and its next smaller bold font is half the size | Add FreeSansBold 12pt, which ships with the graphics library |
| Editorial's large latest number uses a font without `:`. A pace of `5:13` would show as `513` | Add `:` to that font |
| `1,234h 30m` is wider than the period columns of Editorial (180 px) and Filled (158 px) | The helper picks the 34 px font |
| Filled's latest columns are 78 px wide next to a route. `1:02:35` needs 88 px | The helper picks the 22 px font, or 18 px for the longest values |
| Those columns would end 3 px from the route | Columns at x = 394, 480 and 566, and the route about 14 px narrower |
| Today, Editorial's speed and time nearly touch on a ride of 100 hours | The time takes the next smaller font |
| Classic lets long text wrap onto the next line | Turn wrapping off, as the other layouts do |

### The check

A new `tests/check_layouts.sh` draws the real layouts on a computer, using the
stand-in screen from `tools/preview`, and fails when:

1. a part leaves the 800x480 screen,
2. two parts intersect, or are less than 8 px apart side by side,
3. anything is drawn outside its part, or
4. a font lacks a character of the text it is given.

For each of the three layouts it covers:

- every stat in every slot, with its typical, longest and unknown value,
- every sport, both units and all four goal types,
- all five date formats, using the widest day and month,
- progress at 0%, normal, 100% and far past the goal, and no clock,
- every status text, including low battery and charging,
- a long title, no activities, and with and without a route.

Slots do not affect each other because their parts cannot intersect, so each slot
is tested on its own rather than in every combination.

The check runs in GitHub Actions on every pull request, after `tools/setup.sh`: it
needs the graphics library, which `tests/run.sh` does not. It covers every layout in
`LAYOUT_LIST`, so a new layout is included without extra work. It is itself tested
with a deliberate overlap, off-screen text and a missing character.

### No regressions

- An updated frame keeps its layout, sport, goal, period, units and title, and
  shows the same five stats. Host tests load settings and totals as older
  firmware saved them.
- Today's screens are rendered before any layout changes. The intended differences
  are the ones in this design: labels and units that match across layouts, the date
  format, and slightly moved columns. The before and after pictures of all three
  layouts are shown to the owner for approval.
- The approved pictures are kept in `tests/screens/`. `tests/check_screens.py` compares
  against them and fails on a single changed pixel, so later changes to a layout are always
  deliberate. macOS and Linux draw identical pictures.
- All existing tests keep passing.

## Settings page

- **Your frame**: a large preview. Each stat on it is a dropdown. Below it are the
  layout's name and **Change layout**, which opens a gallery with three columns, or
  two on phones.
- **Goal**: sport; amount with its unit (km, hours, runs or m climbed); every year,
  month or week.
- **More options**, closed: title, units, date format, refresh interval.
- One **Save** button for all of the above.
- Closed rows for Strava, Wi-Fi, settings password and firmware. The large banner
  is removed.
- Each spot is at least 44 px where there is room. On a small picture,
  neighbouring spots are cut back so they don't cover each other. The dropdowns
  stay on the picture at every size; they are listed below it only when the
  picture can't report where the numbers are.
- Every dropdown has a label for screen readers and works with the keyboard.

### Live preview

The frame draws the preview itself with the real layout code, including unsaved
choices, so preview and screen cannot differ.

- The picture is drawn into memory (about 192 KB of the 8 MB PSRAM) and sent as a
  16-colour BMP. The page asks once per change.
- **The first step of the build is a speed test on the real frame.** The goal is a
  new picture within 2 seconds of a change. If it is slower, the page shows the
  layout's ready-made picture and the list of dropdowns instead. Nothing else in
  this design depends on it.
- **Result: the preview is live.** On the real frame, over home Wi-Fi, 60 pictures
  in a row (20 of each layout) all arrived complete. The slowest took 1.46 s in the
  browser: Classic 1.12 s, Editorial 1.46 s, Filled 1.45 s. A typical one took
  0.8 to 1.1 s. Drawing takes 0.07 to 0.34 s; the rest is sending.
- If a picture cannot be loaded, the page shows that same fallback.

Gallery pictures stay ready-made PNGs with the default stats.

### Storage

| | Now | Expected |
|---|---|---|
| Firmware (3 MB slot) | 1.54 MB | about 1.6 MB |
| Page | 25 KB | about 30 KB |
| Gallery pictures | 21 KB for 3 | about 70 KB for 10 |

## Structure

| File | Change |
|---|---|
| `firmware/stat_logic.h` | New, no Arduino code: stat list, defaults, which stats apply, label and value text |
| `firmware/dashboard_logic.h` | Goal types, `formatDate()`, feet, days left in the period |
| `firmware/dashboard.h` | New values, goal type, chosen stats, finished date text |
| `firmware/draw_helpers.*` | Parts and the shared text fitting |
| `firmware/layout_*.cpp`, `layouts.h` | Draw in parts from the stat list; report the parts |
| `firmware/Stravaframe.ino` | Fetch, save and pass on the new values |
| `firmware/settings_store.*`, `settings_logic.h` | New settings and their limits |
| `firmware/web_server.cpp`, `web_pages.h` | New page, preview request |
| `tools/make_fonts.swift`, `dashboard_fonts.*` | `:` in the 100 px font |
| `tools/preview/`, `tools/new_layout.py` | New sample cases; the template draws in parts |
| `tests/` | The check, approved pictures, logic tests |
| `README.md`, `CONTRIBUTING.md` | New options, new pictures, the rule about parts |

The stat list is ordered and a layout uses as many as it has room for, so future
layouts may show fewer or more. The three current layouts all show two and three.

## Strava data

The activity list the frame already downloads contains everything needed. The
filter also keeps `total_elevation_gain`, `average_heartrate`, `max_speed`,
`average_watts`, `weighted_average_watts`, `max_watts`, `kilojoules`,
`device_watts` and `average_cadence`. There are no new requests or permissions.

- New values are saved with the other totals. Totals saved by older firmware lack
  them; they load as unknown, not 0, until the next fetch. An update therefore
  starts with one fetch.
- Changing sport or period clears the new values along with the old.
- The redraw check also compares the goal and the chosen numbers as shown. A changed setting always
  redraws.

## Settings API

New values in `GET` and `POST /api/settings`, saved in Preferences:

| Name | Values |
|---|---|
| `goalType` | `distance`, `time`, `count`, `elevation` |
| `goal` | Existing key: distance in km, 1 to 100,000 |
| `goalTime` | Hours, 1 to 8,784 |
| `goalCount` | Whole number, 1 to 10,000 |
| `goalElev` | Metres, 1 to 300,000 |
| `periodStats` | Two period IDs, `count,time` |
| `latestStats` | Three latest IDs, `distance,pace,duration` |
| `dateFormat` | An ID from Dates |

- `POST` rejects unknown values, a stat from the other group and repeated stats.
  Values that are not sent do not change, so older clients keep working.
- A missing or damaged saved value loads as its default.
- `GET` also returns the names of the stats, date formats and layouts, so the page
  has no list of its own to keep in step.
- `GET /api/preview.bmp` takes the same values and returns the picture without
  saving. `GET /api/preview` returns the stat rectangles. Both need the login.

## Build order

1. Preview speed test on the frame.
2. Before-pictures, parts and the check, on today's screens.
3. One date function and the date format.
4. Goal types and stats in the firmware and the three layouts.
5. The settings page.

Each step leaves a working frame with all checks passing.

## Final checks

- `tests/run.sh`, `tests/check_layouts.sh`, `tests/check_screens.py`,
  `tools/preview.sh` and `tools/build.sh` pass.
- The owner approves the before and after pictures.
- The page is tried in a phone-sized and a desktop-sized browser.
- The build is flashed to the real frame: settings survive, a stat, goal type and
  date can be changed, and the screen matches the preview.

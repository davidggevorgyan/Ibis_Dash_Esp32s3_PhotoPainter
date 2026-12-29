// Draws every layout with difficult data and fails when anything overlaps, leaves its part or the
// screen, is cut off, missing or invisible, or changes when drawn again. Run with tests/check_layouts.sh.
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <functional>
#include <memory>
#include <set>
#include <thread>

#include "canvas.h"
#include "dashboard_fonts.h"
#include "layout_logic.h"
#include "samples.h"

static const int GAP = 8;  // least space between parts side by side
static const int MIN_SPACING = -2, MAX_SPACING = 20;  // between the letters of one string

// Whether the data has anything to show in the part.
static bool hasData(const std::string &part, const DashboardData &data) {
  if (part == "status") return !data.status.empty();
  if (part == "progress") return data.goal > 0;
  if (part == "route") return data.route.size() > 1;
  return true;
}

class CheckCanvas : public Canvas, public Parts {
 public:
  std::set<std::string> problems;

  // Draws twice, because the display draws a screen in several passes.
  template <typename Draw>
  void check(const DashboardData &data, const std::vector<std::string> &expected, Draw draw) {
    problems.clear();
    shown = &data;
    std::vector<uint16_t> first;
    for (int pass = 0; pass < 2; pass++) {
      start();
      draw();
      end();
      const std::vector<uint16_t> picture = area({"", 0, 0, 800, 480});
      if (pass && picture != first) problems.insert("the picture changes when drawn again");
      first = picture;
      for (const std::string &name : expected) {
        const bool drawn = std::any_of(parts.begin(), parts.end(), [&](const Part &part) { return part.name == name; });
        if (!drawn && hasData(name, data)) problems.insert(name + " is missing");
      }
    }
  }

  void begin(const Part &part) override {
    end();
    if (part.x < 0 || part.y < 0 || part.width <= 0 || part.height <= 0 || part.x + part.width > 800 ||
        part.y + part.height > 480) {
      problems.insert(std::string(part.name) + " leaves the screen");
    }
    for (const Part &other : parts) {
      if (!strcmp(other.name, part.name)) problems.insert(std::string(part.name) + " is drawn twice");
      if (part.x < other.x + other.width + GAP && other.x < part.x + part.width + GAP &&
          part.y < other.y + other.height && other.y < part.y + part.height) {
        problems.insert(std::string(other.name) + " and " + part.name + " overlap or are too close");
      }
    }
    parts.push_back(part);
    inPart = true;
    written.clear();
    before = area(part);
  }

  void end() override {
    if (inPart && area(parts.back()) == before && hasData(where(), *shown)) problems.insert(where() + " is invisible");
    inPart = false;
  }

  void text(const GFXfont &font, const std::string &text) override { checkText(&font, text); }

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x < 0 || y < 0 || x >= 800 || y >= 480) {
      problems.insert(where() + " draws off the screen");
      return;
    }
    if (inPart) {
      if (!inside(parts.back(), x, y)) problems.insert(where() + " draws outside its part");
    } else {
      for (const Part &part : parts) {
        if (inside(part, x, y)) problems.insert("the background draws over " + std::string(part.name));
      }
    }
    int &owner = owners[y * 800 + x];
    if (owner && owner != ink) problems.insert(where() + " draws over text");
    owner = ink;
    Canvas::drawPixel(x, y, color);
  }

  size_t write(uint8_t c) override {
    if (!inPart) problems.insert("text is drawn outside any part");
    // A string goes on while the font, baseline and letter spacing stay the same.
    const int gap = cursor_x - endX;
    const bool goesOn = !written.empty() && gfxFont == font && cursor_y == baseline && gap >= MIN_SPACING &&
                        gap <= MAX_SPACING && (written.size() == 1 || gap == spacing);
    if (!goesOn) {
      written.clear();
      strings++;
    }
    spacing = gap;
    written += (char)c;
    checkText(gfxFont, written);

    ink = strings;
    const size_t count = Adafruit_GFX::write(c);
    ink = 0;
    font = gfxFont;
    baseline = cursor_y;
    endX = cursor_x;
    return count;
  }

 private:
  const DashboardData *shown = nullptr;
  std::vector<Part> parts;
  bool inPart = false;
  std::vector<uint16_t> before;  // the pixels of the part when it began

  int owners[800 * 480] = {};  // the string each pixel belongs to, 0 for none
  int ink = 0;                 // the string being drawn, 0 for shapes
  int strings = 0;
  std::string written;  // the current string so far
  const GFXfont *font = nullptr;
  int baseline = 0, endX = 0, spacing = 0;

  void start() {
    std::fill(pixels, pixels + 800 * 480, GxEPD_WHITE);
    std::fill(owners, owners + 800 * 480, 0);
    parts.clear();
    inPart = false;
    written.clear();
  }

  static bool inside(const Part &part, int x, int y) {
    return x >= part.x && y >= part.y && x < part.x + part.width && y < part.y + part.height;
  }

  std::vector<uint16_t> area(const Part &part) const {
    std::vector<uint16_t> result;
    for (int y = std::max(part.y, 0); y < std::min(part.y + part.height, 480); y++) {
      for (int x = std::max(part.x, 0); x < std::min(part.x + part.width, 800); x++) {
        result.push_back(pixels[y * 800 + x]);
      }
    }
    return result;
  }

  void checkText(const GFXfont *font, const std::string &text) {
    for (const char c : text) {
      if (!font || (uint8_t)c < font->first || (uint8_t)c > font->last) {
        problems.insert(where() + " uses a font without '" + std::string(1, c) + "'");
      }
    }
    // Shoe names are the only other text a user writes.
    if (where() != "title" && where().compare(0, 5, "block") && text.find("...") != std::string::npos) {
      problems.insert(where() + " is shortened with \"...\"");
    }
  }

  std::string where() const { return inPart ? parts.back().name : "the background"; }
};

// The widest text of any day in this format. The year only changes the weekdays.
static std::string widestDate(const char *format, const GFXfont &font) {
  std::string widest;
  for (int year = 2026; year < 2033; year++) {
    for (int day = 0; day < 12 * 31; day++) {
      char date[16];
      snprintf(date, sizeof(date), "%d-%02d-%02d", year, day / 31 + 1, day % 31 + 1);
      const std::string text = formatDate(date, format);
      if (textWidth(font, text) > textWidth(font, widest)) widest = text;
    }
  }
  return widest;
}

// The largest numbers that are still shown, whatever the units.
static void setLongest(DashboardData &data) {
  const float km = data.miles ? KM_PER_MILE : 1, metre = data.miles ? METRES_PER_FOOT : 1;
  data.goal = data.goalType == "time" ? 8784 : data.goalType == "count" ? 10000 : data.goalType == "elevation" ? 300000 : 100000;
  data.totals = {88888 * km, 8784, 888888 * metre, 888888, 8888};
  data.latest = {888.8f * km, 99 * 3600 + 59 * 60 + 59, 88.8f * km, 188.8f * km, 88888 * metre, 250, 2488, 2488, 2488, 250, true};
  // Every day as full as the log goes.
  data.log.days.assign(LOG_DAYS, {65535, 65535, 65535, 65535});
  data.log.bestKm = 3;
  data.log.bestSeconds = 3 * 3599;
  data.shoes.assign(3, {"WWWWWWWWWWWWWWWWWWWWWWWWWWWWWW", 88888 * km, 5000});
}

// Ledger and Heatmap: every block in every place and every colour, for all sports, units and goals.
static void addYearCases(const std::function<void(const std::string &, const DashboardData &)> &add) {
  int number = 0;
  for (const char *sport : {"Run", "Ride", "Swim", "Hike", "Walk"}) {
    std::vector<std::string> usable;
    for (const StatInfo &block : BLOCKS) {
      if (statApplies(block, sport)) usable.push_back(block.id);
    }
    for (const char *goalType : GOAL_TYPES) {
      if (goalTypeFor(goalType, sport) != goalType) continue;
      for (bool miles : {false, true}) {
        for (const char *kind : {"typical", "longest", "empty", "new year"}) {
          for (const std::string &first : usable) {
            for (const std::string &second : usable) {
              if (first == second) continue;
              DashboardData data = typical();
              data.sport = sport;
              data.goalType = goalType;
              data.miles = miles;
              data.goal = data.goalType == "time" ? 200 : data.goalType == "count" ? 220
                        : data.goalType == "elevation" ? 20000 : 2400;
              data.blocks = {first, second};
              if (!strcmp(kind, "longest")) setLongest(data);
              if (!strcmp(kind, "empty")) {
                data.totals = Totals();
                data.latest = Latest();
                data.lastDate = "";
                data.shoes.clear();
                data.target = -1;
                data.today = -1;
                data.log = sampleLog(data);
              }
              // A leap year with a week more than others, on its first and last day.
              if (!strcmp(kind, "new year")) {
                data.log = YearLog();
                data.log.year = 2040;
                data.today = number % 2 ? 0 : 365;
                data.log.add(number % 2 ? "2040-01-01" : "2040-12-31", 10, 3600, 100, true);
              }
              static const char *const LEDGER[] = {"red", "lagoon", "ember", "coast", "sun"};
              static const char *const HEAT[] = {"ember", "spectrum", "red", "coast", "forest"};
              data.color = (number / 5 % 2 ? HEAT : LEDGER)[number % 5];
              number++;
              add(std::string("year ") + kind + " " + sport + " " + goalType + (miles ? " mi " : " km ") + first + " " +
                      second,
                  data);
            }
          }
        }
      }
    }
  }
}

// Every stat in every place, for all sports, units and goals, with all kinds of numbers.
static void addStatCases(const std::function<void(const std::string &, const DashboardData &)> &add) {
  using Change = std::function<void(DashboardData &)>;
  const std::pair<const char *, Change> kinds[] = {
      {"typical", [](DashboardData &) {}},
      {"longest", setLongest},
      {"unknown", [](DashboardData &data) {
         data.totals.elevation = data.totals.work = UNKNOWN;
         data.latest = Latest();
         data.daysLeft = 0;
         data.target = -1;
       }},
      {"zero", [](DashboardData &data) {
         data.totals = Totals();
         data.latest.elevation = data.latest.power = data.latest.maxSpeed = data.latest.cadence = 0;
       }},
      // The longest paces: 59:59 per kilometre and 9:59 per 100 metres.
      {"slow", [](DashboardData &data) {
         const bool swim = data.sport == "Swim";
         const float km = data.miles ? (swim ? METRES_PER_YARD : KM_PER_MILE) : 1;
         data.totals.distance = 88 * km;
         data.totals.hours = 88 * (swim ? 5999 : 3599) / 3600.0f;
         data.latest.distance = km;
         data.latest.seconds = swim ? 5999 : 3599;
       }},
      {"estimated power", [](DashboardData &data) {
         data.latest.power = 2488;
         data.latest.powerMeter = false;
       }},
      // No kilometres done, so what is needed per week is as long as it gets.
      {"last week", [](DashboardData &data) {
         setLongest(data);
         data.totals = Totals();
         data.daysLeft = 1;
       }},
  };
  auto rotations = [](const auto &known, int slots, const std::string &sport, const std::string &excluded) {
    std::vector<std::string> usable;
    for (const StatInfo &stat : known) {
      if (statApplies(stat, sport) && excluded != stat.id) usable.push_back(stat.id);
    }
    // Pairs of every two stats beside each other, in both orders.
    std::vector<std::vector<std::string>> sets;
    for (size_t step = 1; step < usable.size(); step++) {
      for (size_t i = 0; i < usable.size(); i++) {
        std::vector<std::string> ids;
        for (size_t at = i; (int)ids.size() < slots; at = (at + step) % usable.size()) {
          while (std::find(ids.begin(), ids.end(), usable[at]) != ids.end()) at = (at + 1) % usable.size();
          ids.push_back(usable[at]);
        }
        sets.push_back(ids);
      }
    }
    return sets;
  };
  for (const char *sport : {"Run", "Ride", "Swim", "Hike", "Walk"}) {
    for (const char *goalType : GOAL_TYPES) {
      if (goalTypeFor(goalType, sport) != goalType) continue;
      const auto period = rotations(PERIOD_STATS, PERIOD_SLOTS, sport, goalType);
      const auto latest = rotations(LATEST_STATS, LATEST_SLOTS, sport, "");
      for (bool miles : {false, true}) {
        for (const auto &kind : kinds) {
          // Hikes and walks have the same numbers as runs, so a few are enough.
          const bool likeRun = !strcmp(sport, "Hike") || !strcmp(sport, "Walk");
          for (size_t i = 0; i < (likeRun ? 8 : std::max(period.size(), latest.size())); i++) {
            DashboardData data = typical();
            data.sport = sport;
            data.goalType = goalType;
            data.miles = miles;
            data.latest.power = 184;
            data.latest.weightedPower = 201;
            data.latest.maxPower = 1050;
            data.latest.powerMeter = true;
            data.periodStats = period[i % period.size()];
            data.latestStats = latest[i % latest.size()];
            if (i % 2) data.route.clear();
            kind.second(data);
            std::string name = std::string(kind.first) + " " + sport + " " + goalType + (miles ? " mi" : " km") +
                               (i % 2 ? " no route" : " route");
            for (const auto &ids : {data.periodStats, data.latestStats}) {
              for (const std::string &id : ids) name += " " + id;
            }
            add(name, data);
          }
        }
      }
    }
  }
}

static std::vector<Case> hardCases() {
  std::vector<Case> all = cases();
  auto add = [&](const std::string &name, const DashboardData &data) { all.push_back({name, data}); };

  std::set<std::string> dates;
  for (const char *format : DATE_FORMATS) {
    for (const GFXfont *font : {&fontValue, &fontLabel, &FreeSans12pt7b, &FreeSans9pt7b}) dates.insert(widestDate(format, *font));
  }
  for (const std::string &date : dates) {
    for (const char *sport : {"Run", "Ride", "Swim", "Hike", "Walk"}) {
      for (bool miles : {false, true}) {
        for (bool route : {true, false}) {
          DashboardData data = typical();
          data.sport = sport;
          data.status = "Updated: " + date;
          data.title = "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW";
          data.miles = miles;
          data.date = date;
          setLongest(data);
          if (!route) data.route.clear();
          add(std::string("longest ") + sport + (miles ? " mi" : " km") + (route ? " route" : " no route") + " " + date, data);
        }
      }
    }
  }
  addStatCases(add);
  addYearCases(add);
  for (const char *note : {"No activities yet", "Strava not connected", "Strava error"}) {
    for (const char *sport : {"Run", "Swim"}) {
      DashboardData data = typical();
      data.sport = sport;
      data.date = "";
      data.note = note;
      data.latest = Latest();
      data.route.clear();
      add(std::string("note ") + note, data);
    }
  }
  for (float share : {0.0f, 0.001f, 0.5f, 0.9999f, 1.0f, 1.001f, 5.0f, 40.0f}) {
    for (float target : {-1.0f, 0.003f, 1.0f}) {
      DashboardData data = typical();
      data.totals.distance = data.goal * share;
      data.target = target;
      add("share " + std::to_string(share) + " target " + std::to_string(target), data);
    }
  }
  for (const char *status : {"", "Updated: Never", "Battery: 100%", "Battery: 5%", "Charging: 100%", "Charged: 100%"}) {
    DashboardData data = typical();
    data.status = status;
    data.lowBattery = !strcmp(status, "Battery: 5%");
    data.statusColor = data.lowBattery ? GxEPD_RED : strstr(status, "Charged") ? GxEPD_GREEN : GxEPD_BLACK;
    add(std::string("status ") + status, data);
  }
  DashboardData noGoal = typical();
  noGoal.goal = 0;
  add("no goal", noGoal);
  DashboardData tinyGoal = typical();
  tinyGoal.goal = 1;
  add("tiny goal", tinyGoal);
  // Routes much wider or taller than their place.
  for (bool wide : {true, false}) {
    DashboardData data = typical();
    data.route = {{52, 4}, {wide ? 52.0f : 53.0f, wide ? 5.0f : 4.0f}};
    add(wide ? "wide route" : "tall route", data);
  }
  return all;
}

// What a layout has to draw when the data has it.
static std::vector<std::string> expectedParts(const std::string &layout) {
  std::vector<std::string> parts = {"total", "status"};
  if (layout == "classic" || layout == "editorial" || layout == "filled" || layout == "neon" ||
      layout == "aurora") {
    parts.insert(parts.end(), {"title", "progress", "period1", "period2", "heading", "latest1", "latest2", "latest3",
                               "route"});
  }
  if (layout == "classic" || layout == "editorial") parts.push_back("date");
  if (layout == "ledger" || layout == "heatmap") parts.insert(parts.end(), {"title", "progress", "block1"});
  if (layout == "ledger") parts.push_back("block2");
  return parts;
}

// The check has to notice mistakes, so it is given some.
static bool noticesMistakes() {
  static CheckCanvas canvas;
  const DashboardData data = typical();
  bool all = true;
  auto notices = [&](const char *problem, auto draw, const std::vector<std::string> &expected = {}) {
    canvas.check(data, expected, draw);
    for (const std::string &found : canvas.problems) {
      if (found.find(problem) != std::string::npos) return;
    }
    std::printf("the layout check does not notice: %s\n", problem);
    all = false;
  };
  canvas.setTextWrap(false);
  notices("a and b overlap", [&] {
    canvas.begin({"a", 10, 10, 100, 40});
    canvas.begin({"b", 100, 40, 100, 40});
  });
  notices("too close", [&] {
    canvas.begin({"a", 10, 10, 100, 40});
    canvas.begin({"b", 113, 10, 100, 40});
  });
  notices("leaves the screen", [&] { canvas.begin({"a", 760, 10, 100, 40}); });
  notices("outside its part", [&] {
    canvas.begin({"a", 10, 10, 20, 40});
    drawText(canvas, fontText, 10, 40, "too long", GxEPD_BLACK);
  });
  notices("off the screen", [&] { canvas.fillRect(790, 0, 20, 5, GxEPD_BLACK); });
  notices("without 'k'", [&] {
    canvas.begin({"a", 0, 0, 800, 480});
    drawText(canvas, fontHuge, 10, 200, "5:13 km", GxEPD_BLACK);
  });
  notices("without ':'", [&] {
    canvas.begin({"a", 0, 0, 800, 480});
    canvas.text(fontHuge, "5:13");
  });
  notices("a draws over text", [&] {
    canvas.begin({"a", 0, 0, 800, 480});
    drawText(canvas, fontText, 10, 200, "5:13", GxEPD_BLACK);
    drawText(canvas, fontText, 12, 200, "5:13", GxEPD_BLACK);
  });
  notices("a draws over text", [&] {
    canvas.begin({"a", 0, 0, 800, 480});
    drawText(canvas, fontText, 10, 200, "5:13", GxEPD_BLACK);
    canvas.fillRect(10, 190, 20, 2, GxEPD_BLACK);
  });
  notices("a is shortened", [&] {
    canvas.begin({"a", 0, 0, 800, 480});
    drawText(canvas, fontText, 10, 200, fittedText(fontText, "too long", 40), GxEPD_BLACK);
  });
  notices("the background draws over a", [&] {
    canvas.begin({"a", 10, 10, 100, 40});
    canvas.end();
    canvas.fillRect(0, 49, 800, 2, GxEPD_BLACK);
  });
  notices("a is invisible", [&] {
    canvas.begin({"a", 10, 10, 100, 40});
    canvas.fillRect(10, 10, 100, 40, GxEPD_WHITE);
  });
  notices("status is missing", [] {}, {"status"});
  int x = 0;
  notices("changes when drawn again", [&] { canvas.fillRect(x += 10, 0, 5, 5, GxEPD_BLACK); });

  canvas.check(data, {"title", "a"}, [&] {
    canvas.begin({"title", 0, 0, 800, 40});
    canvas.fillRect(0, 0, 800, 40, GxEPD_GREEN);
    drawText(canvas, fontLabel, 10, 30, fittedText(fontLabel, "too long", 40, 10), GxEPD_WHITE, 10);
    canvas.end();
    canvas.fillRect(0, 40, 800, 2, GxEPD_BLACK);
    canvas.begin({"a", 0, 42, 800, 400});
    drawText(canvas, fontHuge, 10, 200, "12,345", GxEPD_BLACK, -2);
    drawText(canvas, fontText, 10, 400, "5:13", GxEPD_BLACK);
  });
  for (const std::string &problem : canvas.problems) {
    std::printf("false alarm of the layout check: %s\n", problem.c_str());
    all = false;
  }
  return all;
}

int main() {
  if (!noticesMistakes()) return 1;
  const std::vector<Case> all = hardCases();
  const size_t layouts = std::size(LAYOUTS), screens = all.size() * layouts;

  // Each thread draws on its own canvas. The problems are kept per screen to be printed in order.
  std::vector<std::set<std::string>> problems(screens);
  std::atomic<size_t> next{0};
  auto work = [&] {
    const auto canvas = std::make_unique<CheckCanvas>();
    for (size_t i; (i = next++) < screens;) {
      const Case &c = all[i / layouts];
      const char *layout = LAYOUTS[i % layouts].id;
      canvas->check(c.data, expectedParts(layout), [&] { dashboardDraw(*canvas, c.data, layout, *canvas); });
      problems[i] = canvas->problems;
    }
  };
  std::vector<std::thread> threads;
  // At most 4 threads: all that CI has, without taking over a bigger computer.
  for (unsigned n = std::clamp(std::thread::hardware_concurrency(), 1u, 4u); n; n--) threads.emplace_back(work);
  for (std::thread &thread : threads) thread.join();

  int failed = 0;
  for (size_t i = 0; i < screens; i++) {
    const std::string &suffix = all[i / layouts].suffix;
    for (const std::string &problem : problems[i]) {
      std::printf("%s, %s: %s\n", LAYOUTS[i % layouts].id, suffix.empty() ? "typical" : suffix.c_str(), problem.c_str());
      failed++;
    }
  }
  if (failed) return 1;
  std::printf("layout check passed: %zu screens\n", screens);
}

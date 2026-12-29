#include "layout_year.h"

#include <GxEPD2.h>

#include <algorithm>

#include "dashboard_fonts.h"

// ----- Paint -----

uint16_t Paint::ink(int x, int y, int top, int bottom) const {
  const float position = run == ACROSS    ? x / 800.0f
                         : run == SLANTED ? (x + y * 4) / 800.0f
                         : run == DOWN    ? (y - top) / (float)std::max(bottom - top, 1)
                         : run == BARS    ? x / 520.0f
                                          : fixed;
  int next = 0;
  while (next < count && position > stops[next].at) next++;
  if (next == 0) return stops[0].ink;
  if (next == count) return stops[count - 1].ink;
  const float amount = (position - stops[next - 1].at) / (stops[next].at - stops[next - 1].at);
  return dithered(amount, x, y) ? stops[next].ink : stops[next - 1].ink;
}

void fillPaint(Adafruit_GFX &gfx, const Paint &paint, int x, int y, int width, int height, int top, int bottom) {
  if (width <= 0 || height <= 0) return;
  if (paint.count == 1) return gfx.fillRect(x, y, width, height, paint.stops[0].ink);
  for (int row = y; row < y + height; row++) {
    for (int column = x; column < x + width; column++) gfx.drawPixel(column, row, paint.ink(column, row, top, bottom));
  }
}

static Paint solid(uint16_t ink) { return {Paint::FIXED, 0, 1, {{0, ink}}}; }
static Paint mix(float amount, uint16_t first, uint16_t second) {
  return {Paint::FIXED, amount, 2, {{0, first}, {1, second}}};
}
static Paint tint(float amount, uint16_t ink) { return mix(amount, GxEPD_WHITE, ink); }

// ----- Themes, as in design/mockups/strava -----

static const uint16_t K = GxEPD_BLACK, W = GxEPD_WHITE, R = GxEPD_RED, Y = GxEPD_YELLOW, G = GxEPD_GREEN,
                      B = GxEPD_BLUE;

YearTheme ledgerTheme(const std::string &color) {
  if (color == "lagoon") {
    const Paint down = {Paint::DOWN, 0, 4, {{0, Y}, {0.45f, G}, {0.55f, G}, {1, B}}};
    return {B, solid(B), {Paint::SLANTED, 0, 3, {{0, B}, {0.35f, B}, {1, G}}}, solid(Y), down, down, B, R, Y, TRAFFIC, K};
  }
  if (color == "ember") {
    const Paint down = {Paint::DOWN, 0, 2, {{0, Y}, {1, R}}};
    return {R, solid(K), {Paint::SLANTED, 0, 3, {{0, R}, {0.4f, R}, {1, K}}}, solid(Y), down, down, R, K, Y,
            EMBER_WEAR, K};
  }
  if (color == "coast") {
    return {B, solid(B), solid(B), solid(B), {Paint::DOWN, 0, 2, {{0, B}, {1, W}}}, solid(B), B, R, W, PLAIN, B};
  }
  if (color == "sun") return {K, solid(K), solid(K), solid(Y), solid(Y), solid(K), K, R, W, PLAIN, K};
  return {R, solid(K), solid(R), solid(K), solid(R), solid(R), K, K, W, PLAIN, K};
}

static YearTheme heat(uint16_t head, const Paint &strip, const Paint &bars, Wear wear, uint16_t wearInk,
                      const Paint &light, const Paint &middle, const Paint &strong) {
  return {head,    tint(0.4f, K), solid(W), strip, solid(W), bars, K, K, W, wear, wearInk,
          {tint(0.12f, K), light, middle, strong, solid(K)}};
}

YearTheme heatTheme(const std::string &color) {
  if (color == "spectrum") {
    return heat(G, {Paint::ACROSS, 0, 3, {{0, G}, {0.5f, Y}, {1, R}}}, {Paint::BARS, 0, 3, {{0, G}, {0.5f, Y}, {1, R}}},
                TRAFFIC, K, solid(G), solid(Y), solid(R));
  }
  if (color == "red") return heat(R, solid(R), solid(R), PLAIN, K, tint(0.35f, R), tint(0.68f, R), solid(R));
  if (color == "coast") return heat(B, solid(B), solid(B), PLAIN, B, tint(0.35f, B), tint(0.68f, B), solid(B));
  if (color == "forest") return heat(G, solid(G), solid(G), PLAIN, G, solid(Y), mix(0.5f, Y, G), solid(G));
  return heat(R, {Paint::ACROSS, 0, 3, {{0, Y}, {0.6f, R}, {1, K}}}, {Paint::DOWN, 0, 2, {{0, R}, {1, Y}}}, EMBER_WEAR,
              K, solid(Y), mix(0.5f, Y, R), solid(R));
}

// ----- Text -----

void drawRight(Adafruit_GFX &gfx, const GFXfont &font, int x, int y, const std::string &text, uint16_t color) {
  drawText(gfx, font, x - textWidth(font, text), y, text, color);
}

void drawCentred(Adafruit_GFX &gfx, const GFXfont &font, int x, int y, const std::string &text, uint16_t color) {
  drawText(gfx, font, x - textWidth(font, text) / 2, y, text, color);
}

void drawFirstFitting(Adafruit_GFX &gfx, std::initializer_list<const GFXfont *> fonts,
                      const std::vector<std::string> &texts, int x, int y, int width, uint16_t color, int spacing) {
  for (const std::string &text : texts) {
    const GFXfont &font = fittingFont(fonts, text, width, spacing);
    if (textWidth(font, text, spacing) <= width) {
      drawText(gfx, font, x, y, text, color, spacing);
      return;
    }
  }
  drawText(gfx, **(fonts.end() - 1), x, y, texts.back(), color);
}

// ----- Header -----

void drawYearHeader(Adafruit_GFX &gfx, const DashboardData &data, Parts &parts, bool onBanner) {
  const uint16_t ink = onBanner ? W : K;
  const int width = textWidth(fontText, data.status);
  const int left = 776 - width;
  const int room = data.status.empty() ? 752 : left - 40;

  parts.begin({"title", 20, 8, room + 4, 44});
  const std::string title = upperCase(data.title);
  const GFXfont &font = fittingFont({&fontUnit, &fontText}, title, room, 2);
  drawText(gfx, font, 24, 40, fittedText(font, title, room, 2), ink, 2);

  if (!data.status.empty()) {
    parts.begin({"status", left - 8, 8, 792 - left, 44});
    uint16_t color = onBanner ? W : data.statusColor;
    if (onBanner && data.lowBattery) {
      gfx.fillRect(left - 6, 16, width + 12, 28, W);
      color = R;
    }
    drawText(gfx, fontText, left, 36, data.status, color);
  }
  parts.end();
}

// ----- Blocks -----

int chartDay(const DashboardData &data) {
  if (data.today >= 0) return std::min(data.today, LOG_DAYS - 1);
  for (int i = LOG_DAYS - 1; i > 0; i--) {
    if (data.log.day(i).count) return i;
  }
  return 0;
}

static const int X = 548, WIDTH = 228, RIGHT = X + WIDTH;

static void drawHeading(Adafruit_GFX &gfx, const YearTheme &theme, int y, const std::string &text) {
  drawText(gfx, fontLabel, X, y, text, theme.head, textWidth(fontLabel, text, 2) <= WIDTH ? 2 : 0);
}

struct Row {
  std::string name, value;
};

static void drawRows(Adafruit_GFX &gfx, const YearTheme &theme, const std::string &title, const std::vector<Row> &rows,
                     int y, int gap) {
  drawHeading(gfx, theme, y, title);
  const int count = rows.size();
  const float step = gap * 2.0f / std::max(count - 1, 2);
  const GFXfont *font = step < 32 ? &fontText : &fontUnit;
  for (const Row &row : rows) {
    if (textWidth(fontText, row.name) + 10 + textWidth(*font, row.value) > WIDTH) font = &fontText;
  }
  for (int i = 0; i < count; i++) {
    const int baseline = y + 34 + (int)(i * step);
    drawText(gfx, fontText, X, baseline, rows[i].name, K);
    drawRight(gfx, *font, RIGHT, baseline, rows[i].value, K);
  }
}

static std::string withUnit(const Stat &stat) { return stat.unit.empty() ? stat.value : stat.value + " " + stat.unit; }

static void drawLastActivity(Adafruit_GFX &gfx, const DashboardData &data, const YearTheme &theme, int y, int gap) {
  std::string title = "LAST " + (knownSport(data.sport) ? upperCase(data.sport) : std::string("ACTIVITY"));
  if (data.lastDate.size() == 10) {
    // "THU 24 DEC" without the weekday.
    const std::string date = formatDate(data.lastDate, "dmy");
    if (date.size() > 4) title += " - " + date.substr(4);
  }
  if (data.latest.distance <= 0) {
    drawHeading(gfx, theme, y, title);
    drawText(gfx, fontText, X, y + 34, "No activity to show", K);
    return;
  }
  const Stat pace = latestStat("pace", data);
  const std::string paceName = data.sport == "Ride" ? "Speed" : "Pace";
  drawRows(gfx, theme, title,
           {{"Distance", withUnit(latestStat("distance", data))},
            {"Time", latestStat("duration", data).value},
            {pace.unit.empty() ? paceName : paceName + " " + pace.unit, pace.value}},
           y, gap);
}

// The other totals of the year: the goal's own is already the big number.
static void drawYearTotals(Adafruit_GFX &gfx, const DashboardData &data, const YearTheme &theme, int y, int gap) {
  std::vector<Row> rows;
  auto add = [&](const char *type, const std::string &name, const std::string &value) {
    if (data.goalType != type && goalTypeFor(type, data.sport) == type) rows.push_back({name, value});
  };
  const Stat climb = periodStat("elevation", data), distance = periodStat("distance", data);
  const std::string hours = data.totals.hours >= 0 && data.totals.hours <= 8784 ? formatTotal(data.totals.hours) + " h" : "--";
  add("count", knownSport(data.sport) ? data.sport + "s" : "Activities", numberText(data.totals.count, 0, 999999));
  add("time", "Time", hours);
  add("distance", "Distance", withUnit(distance));
  add("elevation", "Climbed", withUnit(climb));
  drawRows(gfx, theme, "YEAR TOTALS", rows, y, gap);
}

static void drawPredictions(Adafruit_GFX &gfx, const DashboardData &data, const YearTheme &theme, int y, int gap) {
  static const std::pair<const char *, float> DISTANCES[] = {
      {"5K", 5}, {"10K", 10}, {"Half marathon", 21.0975f}, {"Marathon", 42.195f}};
  std::vector<Row> rows;
  for (const auto &distance : DISTANCES) {
    const int seconds = predictedSeconds(data.log, distance.second);
    rows.push_back({distance.first, seconds > 0 && seconds < 360000 ? formatDuration(seconds) : "--"});
  }
  drawRows(gfx, theme, "PREDICTED TIMES", rows, y, gap);
}

static void drawShoes(Adafruit_GFX &gfx, const DashboardData &data, const YearTheme &theme, int y, int gap) {
  drawHeading(gfx, theme, y, "SHOES");
  if (data.shoes.empty()) {
    drawText(gfx, fontText, X, y + 34, "No shoes to show", K);
    return;
  }
  // The most worn first.
  std::vector<Shoe> shoes = data.shoes;
  std::stable_sort(shoes.begin(), shoes.end(),
                   [](const Shoe &a, const Shoe &b) { return a.km * b.limit > b.km * a.limit; });
  for (size_t i = 0; i < std::min<size_t>(shoes.size(), 3); i++) {
    const Shoe &shoe = shoes[i];
    const int baseline = y + 28 + i * gap;
    const std::string amount = numberText(shownDistance(data, shoe.km), 0, 99999) + " / " +
                               numberText(shownDistance(data, shoe.limit), 0, 99999) + (data.miles ? " mi" : " km");
    const std::string name = drawableText(shoe.name);
    drawText(gfx, fontText, X, baseline,
             fittedText(fontText, name.empty() ? "Shoes" : name, WIDTH - textWidth(fontText, amount) - 10), K);
    drawRight(gfx, fontText, RIGHT, baseline, amount, K);

    const float share = shoe.limit > 0 ? shoe.km / shoe.limit : 0;
    Paint wear = solid(theme.wearInk);
    if (theme.wear == TRAFFIC) wear = solid(share < 0.6f ? G : share < 0.85f ? Y : R);
    else if (theme.wear == EMBER_WEAR) wear = share < 0.6f ? solid(Y) : share < 0.85f ? mix(0.5f, Y, R) : solid(R);
    else if (share >= 0.85f) wear = solid(R);
    fillPaint(gfx, tint(0.2f, K), X, baseline + 6, WIDTH, 8);
    fillPaint(gfx, wear, X, baseline + 6, (int)(WIDTH * std::min(std::max(share, 0.0f), 1.0f)), 8);
  }
}

void drawBlock(Adafruit_GFX &gfx, const DashboardData &data, const YearTheme &theme, const std::string &id, int y,
               int gap) {
  if (id == "last") drawLastActivity(gfx, data, theme, y, gap);
  if (id == "totals") drawYearTotals(gfx, data, theme, y, gap);
  if (id == "predict") drawPredictions(gfx, data, theme, y, gap);
  if (id == "shoes") drawShoes(gfx, data, theme, y, gap);
}

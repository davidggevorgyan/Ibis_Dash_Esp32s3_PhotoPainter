// Shared by the Strava-style mocks: firmware fonts only, red standing in for orange, sample data.
const FONTS = { // size, weight, characters: as in tools/make_fonts.swift
  distance: [100, 800, /^[ -:]*$/],
  value: [46, 700, /^[ -~]*$/],
  unit: [34, 700, /^[ -~]*$/],
  text: [22, 600, /^[ -~]*$/],
  label: [18, 600, /^[ -~]*$/],
};
function write(font, value, x, y, paint, o = {}) {
  const [size, weight, glyphs] = FONTS[font];
  if (!glyphs.test(value)) throw new Error(`font ${font} cannot draw "${value}"`);
  return text(value, x, y, size, paint, {weight, ...o});
}
const measure = (font, value, o = {}) => textWidth(value, FONTS[font][0], {weight: FONTS[font][1], ...o});
// The first of the fonts that fits, or the last.
const fit = (value, width, fonts) => fonts.find(font => measure(font, value) <= width) || fonts.at(-1);

const mix = (amount, a, b) => (x, y) => amount > fine(x, y) ? b : a;

const PARAMS = new URLSearchParams(location.search);
const pickFrom = (key, options, fallback) => Object.hasOwn(options, PARAMS.get(key)) ? PARAMS.get(key) : fallback;

const HEAT = location.pathname.endsWith('heat.html');
const tint = (amount, ink) => mix(amount, W, ink);
const GREY = tint(.4, K), REST = tint(.12, K);
const across = stops => gradient(stops, x => x / 800);
const slanted = stops => gradient(stops, (x, y) => (x + y * 4) / 800);
const down = stops => (top, bottom) => gradient(stops, (x, y) => (y - top) / (bottom - top));
const flat = paint => () => paint;
// Bars and fills that only turn red when a shoe is nearly worn out.
const plain = ink => share => share < .85 ? ink : R;
const traffic = share => share < .6 ? G : share < .85 ? Y : R;

// area and bars take their top and bottom; dot is the ring and centre of today's marker.
const LEDGER_THEMES = {
  lagoon: {name: 'Lagoon (current)', head: B, rule: B, banner: slanted([[0, B], [.35, B], [1, G]]), strip: Y,
    area: down([[0, Y], [.45, G], [.55, G], [1, B]]), bars: down([[0, Y], [.45, G], [.55, G], [1, B]]),
    line: B, dot: [R, Y], wear: traffic},
  ember: {name: 'Ember', head: R, rule: K, banner: slanted([[0, R], [.4, R], [1, K]]), strip: Y,
    area: down([[0, Y], [1, R]]), bars: down([[0, Y], [1, R]]), line: R, dot: [K, Y],
    wear: share => share < .6 ? Y : share < .85 ? mix(.5, Y, R) : R},
  red: {name: 'Race red', head: R, rule: K, banner: R, strip: K,
    area: flat(R), bars: flat(R), line: K, dot: [K, W], wear: plain(K)},
  coast: {name: 'Coast', head: B, rule: B, banner: B, strip: B,
    area: down([[0, B], [1, W]]), bars: flat(B), line: B, dot: [R, W], wear: plain(B)},
  sun: {name: 'Sun', head: K, rule: K, banner: K, strip: Y,
    area: flat(Y), bars: flat(K), line: K, dot: [R, W], wear: plain(K)},
};
// shades run from a rest day to 90 minutes and more.
const HEAT_THEMES = {
  spectrum: {name: 'Spectrum (current)', head: G, strip: across([[0, G], [.5, Y], [1, R]]),
    shades: [REST, G, Y, R, K], bars: flat(gradient([[0, G], [.5, Y], [1, R]], x => x / 520)), wear: traffic},
  ember: {name: 'Ember', head: R, strip: across([[0, Y], [.6, R], [1, K]]),
    shades: [REST, Y, mix(.5, Y, R), R, K], bars: down([[0, R], [1, Y]]),
    wear: share => share < .6 ? Y : share < .85 ? mix(.5, Y, R) : R},
  red: {name: 'Race red', head: R, strip: R,
    shades: [REST, tint(.35, R), tint(.68, R), R, K], bars: flat(R), wear: plain(K)},
  coast: {name: 'Coast', head: B, strip: B,
    shades: [REST, tint(.35, B), tint(.68, B), B, K], bars: flat(B), wear: plain(B)},
  forest: {name: 'Forest', head: G, strip: G,
    shades: [REST, Y, mix(.5, Y, G), G, K], bars: flat(G), wear: plain(G)},
};
const THEMES = HEAT ? HEAT_THEMES : LEDGER_THEMES;
const THEME = pickFrom('theme', THEMES, Object.keys(THEMES)[0]);
const T = {ink: K, track: tint(.2, K), rule: GREY, ...THEMES[THEME]};
const heading = (value, x, y, o = {}) => write('label', value, x, y, T.head, {spacing: 2, ...o});

// Sample year for each sport: total km, minutes and metres climbed per km, and a goal of each type.
const SPORTS = {
  Run: {name: 'Run', title: 'RUNNING', one: 'run', km: 1985, pace: 5.2, climb: 9,
    goals: {distance: 2026, time: 180, count: 220, elevation: 20000}},
  Ride: {name: 'Ride', title: 'CYCLING', one: 'ride', km: 6200, pace: 2.2, climb: 10,
    goals: {distance: 6500, time: 220, count: 230, elevation: 70000}},
  Swim: {name: 'Swim', title: 'SWIMMING', one: 'swim', km: 150, pace: 22, climb: 0,
    goals: {distance: 160, time: 60, count: 220}},
  Hike: {name: 'Hike', title: 'HIKING', one: 'hike', km: 620, pace: 13, climb: 35,
    goals: {distance: 700, time: 150, count: 200, elevation: 25000}},
  Walk: {name: 'Walk', title: 'WALKING', one: 'walk', km: 900, pace: 11, climb: 6,
    goals: {distance: 950, time: 180, count: 220, elevation: 6000}},
};
const SPORT = pickFrom('sport', SPORTS, 'Run');
const sport = SPORTS[SPORT];

// As in firmware/stat_logic.h: Strava has no climbing for swims.
const GOAL_TYPES = {distance: 'Distance', time: 'Time', count: 'Count',
  ...(SPORT !== 'Swim' && {elevation: 'Elevation'})};
const TYPE = pickFrom('goalType', GOAL_TYPES, 'distance');

const MONTHS = ['Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', 'Jul', 'Aug', 'Sep', 'Oct', 'Nov', 'Dec'];
const DAYS_IN = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31];
const TODAY = 362; // 29 Dec
const FIRST_WEEKDAY = 3; // 1 Jan 2026 is a Thursday; 0 = Monday

const sum = values => values.reduce((a, b) => a + b, 0);

const YEAR = (() => {
  let seed = 2026;
  const random = () => (seed = (seed * 1664525 + 1013904223) % 4294967296) / 4294967296;
  const habit = [.2, .9, .6, .9, .15, .75, 1];
  const picked = [...Array(TODAY + 1).keys()]
    .map(i => ({i, score: i >= 250 && i < 273 ? 9 : habit[(i + FIRST_WEEKDAY) % 7] + random() * .7}))
    .sort((a, b) => b.score - a.score).slice(0, 212);
  const km = Array(365).fill(0);
  for (const {i} of picked) {
    const long = (i + FIRST_WEEKDAY) % 7 === 6;
    km[i] = (long ? 13 + random() * 11 : 4.5 + random() * 7) * (1 + .2 * Math.sin((i / 365 - .2) * 2 * Math.PI));
  }
  const scale = sport.km / sum(km);
  km.forEach((v, i) => km[i] = v * scale);
  const minutes = km.map(v => v * sport.pace);
  const climb = km.map(v => v * sport.climb * (.4 + random() * 1.2));
  let streak = 0, best = 0;
  km.forEach(v => best = Math.max(best, streak = v ? streak + 1 : 0));
  // What each day adds towards a goal of each type.
  const days = {distance: km, time: minutes.map(v => v / 60), count: km.map(v => v ? 1 : 0), elevation: climb};
  let day = 0;
  const daily = days[TYPE];
  const months = DAYS_IN.map(n => sum(daily.slice(day, day += n)));
  const weeks = Array(53).fill(0);
  daily.forEach((v, i) => weeks[Math.floor((i + FIRST_WEEKDAY) / 7)] += v);
  const totals = Object.fromEntries(Object.entries(days).map(([type, values]) => [type, sum(values)]));
  return {km, minutes, daily, months, weeks, totals, streak: best};
})();

const clock = s => {
  const two = n => String(n).padStart(2, '0');
  return (s >= 3600 ? `${Math.floor(s / 3600)}:${two(Math.floor(s / 60) % 60)}` : Math.floor(s / 60)) + `:${two(s % 60)}`;
};

const commas = n => n.toLocaleString('en-US');
// Distance and time get one decimal below 100, the others are whole.
const number = (type, value) => (type === 'distance' || type === 'time') && value < 100 && !Number.isInteger(value)
  ? value.toFixed(1) : commas(Math.round(value));
// Totals are rounded down.
const total = type => number(type, YEAR.totals[type] < 100
  ? Math.floor(YEAR.totals[type] * 10 + .01) / 10 : Math.floor(YEAR.totals[type] + .01));
const unit = (type, value) => ({distance: 'km', time: 'h', elevation: 'm',
  count: value === '1' ? sport.one : `${sport.one}s`})[type];
const amount = (type, value) => {
  const shown = number(type, value);
  return `${shown} ${unit(type, shown)}`;
};

const LAST = (() => {
  const day = YEAR.km.findLastIndex(v => v > 0), km = YEAR.km[day], seconds = Math.round(YEAR.minutes[day] * 60);
  let date = day, month = 0;
  while (date >= DAYS_IN[month]) date -= DAYS_IN[month++];
  const pace = SPORT === 'Ride' ? ['Speed', `${(km / seconds * 3600).toFixed(1)} km/h`]
    : SPORT === 'Swim' ? ['Pace /100m', clock(Math.round(seconds / km / 10))]
    : ['Pace /km', clock(Math.round(seconds / km))];
  return {title: `LAST ${SPORT.toUpperCase()} - ${date + 1} ${MONTHS[month].toUpperCase()}`,
    rows: [['Distance', `${km.toFixed(km < 10 ? 2 : 1)} km`], ['Time', clock(seconds)], pace]};
})();

// ?goal=1900 previews another goal, for instance to see the colours of someone who is ahead.
const GOAL = Number(PARAMS.get('goal')) || sport.goals[TYPE];
const PROGRESS = (() => {
  const done = YEAR.totals[TYPE], gap = done - GOAL * (TODAY + 1) / 365, rest = GOAL - done;
  const count = value => TYPE === 'count' ? Math.round(value) : value;
  return {total: total(TYPE), goal: amount(TYPE, GOAL), percent: Math.floor(done / GOAL * 100),
    rest: `${amount(TYPE, Math.abs(count(rest)))} ${rest < 0 ? 'over' : 'to go'}`,
    ahead: gap >= 0, gap: amount(TYPE, Math.abs(count(gap))), pace: gap >= 0 ? 'ahead of pace' : 'behind pace'};
})();

// gap is the spacing for three rows; a fourth is squeezed into the same height.
function rows(title, items, y, gap, x, w) {
  const step = gap * 2 / Math.max(items.length - 1, 2), font = step < 32 ? 'text' : 'unit';
  heading(title, x, y);
  items.forEach(([name, value], i) => {
    write('text', name, x, y + 34 + i * step, T.ink);
    write(font, value, x + w, y + 34 + i * step, T.ink, {align: 'right'});
  });
}

const DISTANCES = [['5K', 5], ['10K', 10], ['Half marathon', 21.0975], ['Marathon', 42.195]];
// A distance never raced is left out, as the marathon would be.
const PBS = [['5K', 5, '18:37', 1117], ['10K', 10, '39:29', 2369], ['Half marathon', 21.0975, '1:26', 5160],
  ['Marathon', 42.195, '3:05', 11100]];
// Riegel's formula, from whichever best gives the fastest estimate.
const predict = km => clock(Math.round(Math.min(...PBS.map(([, best, , seconds]) => seconds * (km / best) ** 1.06))));

const TOTAL_NAMES = {count: `${sport.name}s`, time: 'Time', distance: 'Distance', elevation: 'Climbed'};
// The other totals of the year: the goal's own is already the big number.
const otherTotals = () => Object.keys(TOTAL_NAMES).filter(type => type !== TYPE && Object.hasOwn(GOAL_TYPES, type));

// Each block fills a column of width w from its heading baseline y, for the sports it makes sense for.
const BLOCKS = {
  pb: {name: 'Personal bests', sports: ['Run'], draw: (y, gap, x = 548, w = 228) =>
    rows('PERSONAL BESTS', PBS.map(([name, , time]) => [name, time]), y, gap, x, w)},
  predict: {name: 'Predictions', sports: ['Run'], draw: (y, gap, x = 548, w = 228) =>
    rows('PREDICTED TIMES', DISTANCES.map(([name, km]) => [name, predict(km)]), y, gap, x, w)},
  shoes: {name: 'Shoes', sports: ['Run', 'Walk', 'Hike'], draw: (y, gap, x = 548, w = 228) => {
    heading('SHOES', x, y);
    [['Daily trainer A', 612, 800], ['Tempo racer', 455, 500], ['Daily trainer B', 97, 800]].forEach(([name, km, limit], i) => {
      const row = y + 28 + i * gap;
      write('text', name, x, row, T.ink);
      write('text', `${km} / ${limit} km`, x + w, row, T.ink, {align: 'right'});
      rect(x, row + 6, w, 8, T.track);
      rect(x, row + 6, w * Math.min(km / limit, 1), 8, T.wear(km / limit));
    });
  }},
  totals: {name: 'Year totals', sports: Object.keys(SPORTS), draw: (y, gap, x = 548, w = 228) =>
    rows('YEAR TOTALS', otherTotals().map(type => [TOTAL_NAMES[type],
      type === 'count' ? total(type) : `${total(type)} ${unit(type)}`]), y, gap, x, w)},
  last: {name: 'Last activity', sports: Object.keys(SPORTS), draw: (y, gap, x = 548, w = 228) =>
    rows(LAST.title, LAST.rows, y, gap, x, w)},
};
const FITTING = Object.fromEntries(Object.entries(BLOCKS)
  .filter(([, block]) => block.sports.includes(SPORT)).map(([id, block]) => [id, block.name]));

const chosen = (key, fallback) => pickFrom(key, FITTING, fallback);

// Stands in for the web settings page; it is not part of the e-paper screen.
function picker(slots) {
  const bar = document.body.appendChild(document.createElement('div'));
  bar.style.cssText = 'padding:12px;font:14px system-ui';
  const all = [
    ['theme', 'Colours', THEME, Object.fromEntries(Object.entries(THEMES).map(([id, t]) => [id, t.name]))],
    ['sport', 'Sport', SPORT, Object.fromEntries(Object.entries(SPORTS).map(([id, s]) => [id, s.name]))],
    ['goalType', 'Goal', TYPE, GOAL_TYPES],
    ...slots.map(slot => [...slot, FITTING]),
  ];
  const selects = all.map(([key, title, value, options]) => {
    const tag = bar.appendChild(document.createElement('label'));
    tag.style.marginRight = '16px';
    const select = document.createElement('select');
    for (const [id, name] of Object.entries(options)) select.add(new Option(name, id, false, id === value));
    tag.append(`${title} `, select);
    select.onchange = () => {
      const query = new URLSearchParams(location.search);
      // Picking the other slot's block swaps the two.
      all.forEach(([other], i) => query.set(other,
        other !== key && selects[i].value === select.value ? value : selects[i].value));
      // A typed goal belongs to the sport and type it was typed for.
      if (key === 'sport' || key === 'goalType') query.delete('goal');
      location.search = query;
    };
    return select;
  });
}

// Green ahead, red behind.
const paceTag = (font, value, x, y, o) => write(font, value, x, y, PROGRESS.ahead ? G : R, o);

function header(title) {
  if (HEAT) rect(0, 52, 800, 6, T.strip);
  else {
    rect(0, 0, 800, 56, T.banner);
    rect(0, 56, 800, 4, T.strip);
  }
  const ink = HEAT ? K : W;
  // ?title= is the Title setting, or the latest activity's name when that is blank.
  const own = (PARAMS.get('title') || '').replace(/[^ -~]/g, '').toUpperCase();
  write('unit', own || title, 24, 40, ink, {spacing: 2, max: 590});
  write('text', 'Updated 29 Dec', 776, 36, ink, {align: 'right'});
}

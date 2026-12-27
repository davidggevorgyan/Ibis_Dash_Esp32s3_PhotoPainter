// Draws an 800x480 mock using only the six e-paper inks. Every shape is cut to hard
// edges, and gradients are two-ink dot patterns, so nothing here needs real blending.
const K = 0, W = 1, R = 2, Y = 3, B = 4, G = 5;
const INKS = [[25, 30, 33], [232, 232, 232], [178, 19, 24], [239, 222, 68], [33, 87, 186], [18, 95, 32]];
const WIDTH = 800, HEIGHT = 480;

const pixels = new Uint8Array(WIDTH * HEIGHT).fill(W);
const pen = Object.assign(document.createElement('canvas'), {width: WIDTH, height: HEIGHT})
  .getContext('2d', {willReadFrequently: true});
const textBoxes = [];

// paint is an ink, or a function (x, y) => ink.
function draw(shape, paint) {
  pen.save();
  pen.clearRect(0, 0, WIDTH, HEIGHT);
  pen.lineJoin = pen.lineCap = 'round';
  shape(pen);
  pen.restore();
  const alpha = pen.getImageData(0, 0, WIDTH, HEIGHT).data;
  for (let i = 0; i < pixels.length; i++) {
    if (alpha[i * 4 + 3] < 128) continue;
    const ink = typeof paint === 'function' ? paint(i % WIDTH, Math.floor(i / WIDTH)) : paint;
    if (ink >= 0) pixels[i] = ink;  // -1 leaves what is underneath
  }
}

const BAYER = [[0, 32, 8, 40, 2, 34, 10, 42], [48, 16, 56, 24, 50, 18, 58, 26], [12, 44, 4, 36, 14, 46, 6, 38],
  [60, 28, 52, 20, 62, 30, 54, 22], [3, 35, 11, 43, 1, 33, 9, 41], [51, 19, 59, 27, 49, 17, 57, 25],
  [15, 47, 7, 39, 13, 45, 5, 37], [63, 31, 55, 23, 61, 29, 53, 21]];
const fine = (x, y) => (BAYER[y & 7][x & 7] + 0.5) / 64;
// Round printed dots on a 45 degree screen.
const dots = (x, y) => {
  const a = (x + y) * Math.PI / 8, b = (x - y) * Math.PI / 8;
  return 0.5 + (Math.cos(a) + Math.cos(b)) / 4.04;
};

// stops: [[0, ink], ..., [1, ink]]; at(x, y) gives the position along them.
function gradient(stops, at, screen = fine) {
  return (x, y) => {
    const t = Math.min(Math.max(at(x, y), 0), 1);
    let i = 1;
    while (i < stops.length - 1 && t > stops[i][0]) i++;
    const [t0, from] = stops[i - 1], [t1, to] = stops[i];
    return (t - t0) / (t1 - t0) > screen(x, y) ? to : from;
  };
}

const rect = (x, y, w, h, paint) => draw(c => c.fillRect(x, y, w, h), paint);
const round = (x, y, w, h, r, paint) => draw(c => { c.beginPath(); c.roundRect(x, y, w, h, r); c.fill(); }, paint);
const disc = (x, y, r, paint) => draw(c => { c.beginPath(); c.arc(x, y, r, 0, 7); c.fill(); }, paint);
const poly = (points, paint) => draw(c => { c.beginPath(); points.forEach(p => c.lineTo(...p)); c.fill(); }, paint);
const line = (points, width, paint, dash = [], offset = 0) => draw(c => {
  c.lineWidth = width;
  if (dash.length) { c.lineCap = 'butt'; c.setLineDash(dash); c.lineDashOffset = offset; }
  c.beginPath(); points.forEach(p => c.lineTo(...p)); c.stroke();
}, paint);

function setFont(c, size, o) {
  c.font = `${o.weight || 700} ${size}px Barlow`;
  c.letterSpacing = `${o.spacing || 0}px`;
}
function textWidth(text, size, o = {}) {
  pen.save(); setFont(pen, size, o);
  const width = pen.measureText(text).width - (o.spacing || 0);
  pen.restore();
  return width;
}
// The largest of the sizes that fits; a layout needs one font per size on the device.
const pick = (text, sizes, width, o) => sizes.find(s => textWidth(text, s, o) <= width) || sizes[sizes.length - 1];
function cut(text, size, width, o) {
  if (textWidth(text, size, o) <= width) return text;
  while (text && textWidth(text.trimEnd() + '...', size, o) > width) text = text.slice(0, -1);
  return text.trimEnd() + '...';
}
// y is the baseline. o: weight, spacing, align, max (shorten to), rotate (up), outline.
function text(value, x, y, size, paint, o = {}) {
  if (!value) return 0;
  if (o.max) value = cut(value, size, o.max, o);
  const width = textWidth(value, size, o);
  const shift = o.align === 'center' ? -width / 2 : o.align === 'right' ? -width : 0;
  draw(c => {
    c.translate(x, y);
    if (o.rotate) c.rotate(-Math.PI / 2);
    setFont(c, size, o);
    if (o.outline) { c.lineWidth = o.outline; c.lineJoin = 'round'; c.strokeText(value, shift, 0); }
    else c.fillText(value, shift, 0);
  }, paint);
  const top = size * 0.7;
  textBoxes.push(o.rotate ? {value, l: x - top, t: y - shift - width, r: x, b: y - shift}
    : {value, l: x + shift, t: y - top, r: x + shift + width, b: y});
  // Commas hang below the baseline.
  const at = value.indexOf(',');
  if (at > 0) {
    const l = shift + textWidth(value.slice(0, at), size, o), w = textWidth(',', size, o), drop = size * .15;
    textBoxes.push(o.rotate ? {value, l: x, t: y - l - w, r: x + drop, b: y - l} : {value, l: x + l, t: y, r: x + l + w, b: y + drop});
  }
  return x + shift + width;
}
const label = (value, x, y, paint, o = {}) => text(value, x, y, o.size || 19, paint, {spacing: 2, ...o});

function status(x, y, paint, align = 'left') {
  if (!D.low) return text(D.status, x, y, 18, paint, {align, weight: 600});
  const width = textWidth(D.status, 20);
  const left = align === 'right' ? x - width : align === 'center' ? x - width / 2 : x;
  rect(left - 9, y - 22, width + 18, 30, W);
  text(D.status, left, y, 20, R);
}

function fitRoute(x, y, w, h) {
  if (!D.route.length) return [];
  const xs = D.route.map(p => p[0]), ys = D.route.map(p => p[1]);
  const x0 = Math.min(...xs), y0 = Math.min(...ys), sx = Math.max(...xs) - x0, sy = Math.max(...ys) - y0;
  const s = Math.min(w / sx, h / sy);
  return D.route.map(p => [x + (w - sx * s) / 2 + (p[0] - x0) * s, y + (h - sy * s) / 2 + (p[1] - y0) * s]);
}
function route(x, y, w, h, width, paint, dot, dotRing) {
  const points = fitRoute(x, y, w, h);
  if (!points.length) return points;
  line(points, width, paint);
  const xs = points.map(p => p[0]), ys = points.map(p => p[1]), pad = width / 2;
  textBoxes.push({value: 'route', l: Math.min(...xs) - pad, t: Math.min(...ys) - pad, r: Math.max(...xs) + pad, b: Math.max(...ys) + pad});
  if (dotRing !== undefined) disc(...points[0], width * 1.5 + 4, dotRing);
  disc(...points[0], width * 1.5, dot);
  return points;
}

// ---- Sample data: the same cases as tools/preview/main.cpp ----
const LOOP = [];
for (let i = 0; i <= 160; i++) {
  const a = i / 160 * 2 * Math.PI + 2.6;
  const r = 1 + .16 * Math.sin(3 * a + .6) + .10 * Math.sin(5 * a + 2) + .045 * Math.sin(11 * a) + .02 * Math.sin(23 * a);
  LOOP.push([1.45 * r * Math.cos(a), r * Math.sin(a)]);
}
const TYPICAL = {title: 'THE 2026 SEASON', sport: 'RUN', km: 2100, goal: 2400, target: 358 / 365, hours: 182.67,
  count: 196, date: 'THU 24 DEC', lastKm: 8.09, lastSeconds: 2495, status: 'Updated: 26-12-26', route: LOOP};
const CASES = {
  typical: {},
  goal_passed: {km: 2520},
  empty: {title: 'STRAVA STATS', km: 0, hours: 0, count: 0, target: -1, date: 'NO ACTIVITIES YET', lastKm: 0,
    lastSeconds: 0, route: []},
  long_text: {title: 'SUNDAY LONG RIDES AROUND THE WHOLE LAKE AND BACK AGAIN', sport: 'RIDE', km: 12345.6,
    goal: 10000, hours: 1234.5, count: 999, lastKm: 212.4, lastSeconds: 38000, speed: 20.1},
  low_battery: {low: true, status: 'Battery: 12%'},
};
const caseName = new URLSearchParams(location.search).get('case') || 'typical';
const D = {...TYPICAL, ...CASES[caseName]};
{
  const commas = n => String(n).replace(/\B(?=(\d{3})+$)/g, ',');
  const two = n => String(n).padStart(2, '0');
  const clock = s => s >= 3600 ? `${Math.floor(s / 3600)}:${two(Math.floor(s / 60) % 60)}:${two(s % 60)}`
    : `${Math.floor(s / 60)}:${two(s % 60)}`;
  const minutes = Math.round(D.hours * 60), over = D.km > D.goal;
  Object.assign(D, {
    over,
    total: D.km >= 100 ? commas(Math.floor(D.km)) : D.km.toFixed(1),
    percent: (D.km / D.goal * 100).toFixed(1) + '%',
    goalKm: commas(D.goal) + ' km',
    rest: `${commas(Math.round(Math.abs(D.goal - D.km)))} km ${over ? 'over' : 'to go'}`,
    done: Math.min(D.km / D.goal, 1),
    tick: over ? D.goal / D.km : D.target,  // where to be today, or the goal once passed
    time: `${Math.floor(minutes / 60)}:${two(minutes % 60)}`,
    counts: D.sport + 'S',
    has: D.lastKm > 0,
    last: D.lastKm >= 100 ? D.lastKm.toFixed(1) : D.lastKm.toFixed(2),
    lastTime: clock(D.lastSeconds),
    effort: D.speed ? D.speed.toFixed(1) : D.lastKm ? clock(Math.floor(D.lastSeconds / D.lastKm)) : '',
    effortLabel: D.speed ? 'KM/H' : 'PACE /KM',
  });
  D.goalLine = `${D.percent} of ${D.goalKm}`;
}

async function mock(layout) {
  document.documentElement.style.cssText = document.body.style.cssText = 'margin:0;overflow:hidden';
  const dir = '../../../tools/fonts/BarlowCondensed-';
  for (const [weight, name] of [[600, 'SemiBold'], [700, 'Bold'], [800, 'ExtraBold']]) {
    document.fonts.add(await new FontFace('Barlow', `url(${dir}${name}.ttf)`, {weight}).load());
  }
  layout();
  const screen = Object.assign(document.createElement('canvas'), {width: WIDTH, height: HEIGHT});
  screen.style.display = 'block';
  const c = screen.getContext('2d'), image = c.createImageData(WIDTH, HEIGHT);
  pixels.forEach((ink, i) => image.data.set([...INKS[ink], 255], i * 4));
  c.putImageData(image, 0, 0);
  document.body.append(screen);

  const problems = [];
  textBoxes.forEach((a, i) => {
    if (a.l < 12 || a.t < 12 || a.r > WIDTH - 12 || a.b > HEIGHT - 12) problems.push(`edge: ${a.value}`);
    textBoxes.slice(i + 1).forEach(b => {
      if (a.value !== b.value && a.l < b.r + 3 && b.l < a.r + 3 && a.t < b.b + 3 && b.t < a.b + 3) problems.push(`overlap: ${a.value} / ${b.value}`);
    });
  });
  document.body.dataset.problems = problems.join('; ') || 'none';
}

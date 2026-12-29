#pragma once
#include <pgmspace.h>

// Static page: values are filled in by script with .value and .textContent only.
static const char SETTINGS_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Stravaframe</title>
<style>
:root{color-scheme:light;--bg:#f6f5f2;--surface:#fff;--ink:#242722;--muted:#666a63;--border:#e3e4de;--accent:#c83d00;--accent-hover:#a93200;--accent-soft:#fff0e7;--spot:#1f5fbf;--primary:linear-gradient(115deg,#c83d00,#b83416);--shadow:0 8px 28px #24272206}
*{box-sizing:border-box}
[hidden]{display:none!important}
body{font:16px/1.5 system-ui,-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;margin:0;color:var(--ink);background:var(--bg)}
a{color:var(--accent);text-underline-offset:3px}
a:hover{color:var(--accent-hover)}
button,input,select{font:inherit;-webkit-tap-highlight-color:transparent}
:focus-visible{outline:3px solid var(--accent);outline-offset:2px}
main{max-width:728px;margin:auto;padding:24px 24px 40px}
.brand{display:flex;align-items:center;gap:10px;margin:0 0 18px;font-size:23px;line-height:1.4;font-weight:850;letter-spacing:-1px}
.brand svg{width:32px;height:32px;color:var(--accent)}
.brand span{color:var(--accent)}
#msg{position:sticky;top:12px;z-index:5;margin:0 0 18px;background:var(--accent-soft);border:1px solid #efc2a6;border-left:4px solid var(--accent);padding:14px 18px;border-radius:12px;box-shadow:var(--shadow);overflow-wrap:anywhere}
.card{min-width:0;background:var(--surface);border:1px solid var(--border);border-radius:18px;padding:22px;box-shadow:var(--shadow);margin:0 0 16px}
.rows{padding:4px 22px}
h2{font-size:19px;line-height:1.3;letter-spacing:-.4px;margin:0}
.help{font-size:13px;color:var(--muted);margin:4px 0 0}
label{display:block;margin:14px 0 5px;font-size:13px;font-weight:650}
input,select{width:100%;min-width:0;height:46px;padding:8px 12px;border:1px solid var(--border);border-radius:10px;background:var(--surface);color:var(--ink)}
select{appearance:none;-webkit-appearance:none;padding-right:34px;background-image:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='16' height='16' viewBox='0 0 16 16'%3E%3Cpath d='m4 6 4 4 4-4' fill='none' stroke='%23666a63' stroke-width='1.8' stroke-linecap='round' stroke-linejoin='round'/%3E%3C/svg%3E");background-repeat:no-repeat;background-position:right 11px center;background-size:16px}
input:hover,select:hover{border-color:#a5a99f}
input::placeholder{color:var(--muted);opacity:1;font-size:14px}
input[type=file]{font-size:13px;overflow:hidden}
input::file-selector-button{font:inherit;background:var(--bg);color:var(--ink);border:1px solid var(--border);border-radius:6px;padding:4px 10px;margin-right:10px;cursor:pointer}
button,.action-link{display:block;width:100%;border:1px solid transparent;border-radius:10px;padding:11px 16px;min-height:46px;margin-top:18px;background:var(--primary);color:#fff;font-size:14px;font-weight:700;text-align:center;cursor:pointer;text-decoration:none}
button:hover,.action-link:hover{background:var(--accent-hover);color:#fff}
button:disabled{opacity:.55;cursor:wait}
.secondary{background:var(--surface);color:var(--ink);border-color:var(--border)}
.secondary:hover{background:var(--bg);color:var(--ink)}
.small{width:auto;margin:0;padding:8px 16px;min-height:44px}
.secret-field{position:relative}
.secret-field input{padding-right:76px}
.secret-field input[type=text]{font-family:ui-monospace,monospace;white-space:pre}
.secret-toggle{position:absolute;right:3px;top:3px;width:64px;min-height:40px;margin:0;padding:8px 4px;background:var(--surface);color:var(--accent);font-size:12px}
.secret-toggle:hover{background:var(--accent-soft);color:var(--accent-hover)}
.badge{display:inline-block;font-size:11px;font-weight:650;color:var(--muted);background:var(--bg);border:1px solid var(--border);border-radius:20px;padding:1px 9px}
.auth-card{max-width:480px;margin:0 auto}
.frame{position:relative;border:10px solid #2b2b2b;border-radius:5px;margin-top:14px}
.frame canvas{display:block;width:100%;height:auto;transition:opacity .15s}
.frame canvas[aria-busy=true]{opacity:.45}
.spot{position:absolute;height:auto;margin:0;padding:0;border:0;background:none;color:transparent;cursor:pointer}
.spot option{color:var(--ink);background:var(--surface)}
.spot:focus-visible{outline:0}
.spot[hidden]+.mark{display:none}
.mark{position:absolute;border:2px dashed var(--spot);border-radius:8px;background:#1f5fbf12;pointer-events:none}
.spot:hover+.mark,.spot:focus-visible+.mark{border-style:solid;background:#1f5fbf2e}
.mark.light{border-color:#fff;background:#ffffff1f}
.spot:hover+.mark.light,.spot:focus-visible+.mark.light{background:#ffffff47}
@media(max-width:600px){.mark{border-width:1px;border-radius:4px}.spot:focus-visible+.mark{border-width:2px}}
.between{display:flex;align-items:center;justify-content:space-between;gap:14px}
.frame~.between{margin-top:14px}
.two,.goal{display:grid;grid-template-columns:1fr 1fr;gap:0 14px}
.goal{grid-template-columns:1fr 1.7fr 1fr}
.two>*,.goal>*{min-width:0}
.wide{grid-column:1/-1}
.group{margin:16px 0 0;font-size:13px;color:var(--muted)}
.pair{display:flex}
.pair input{border-radius:10px 0 0 10px;border-right:0}
.pair select{border-radius:0 10px 10px 0;width:auto;flex-shrink:0}
details+details{border-top:1px solid var(--border)}
summary{display:flex;gap:10px;align-items:center;min-height:52px;cursor:pointer;list-style:none}
summary::-webkit-details-marker{display:none}
summary h2{flex-shrink:0;font-size:16px;letter-spacing:-.2px}
summary span{margin-left:auto;min-width:0;color:var(--muted);font-size:13px;text-align:right;overflow-wrap:anywhere}
summary::after{content:"";width:8px;height:8px;border:solid var(--muted);border-width:0 2px 2px 0;transform:rotate(45deg);margin:-4px 4px 0 0;flex-shrink:0}
summary>:only-child{margin-right:auto}
details[open]>summary::after{transform:rotate(225deg);margin-top:4px}
.body{padding:0 0 22px}
.body>.help:first-child{margin-top:0}
.step{margin-top:20px;padding-top:18px;border-top:1px solid var(--border)}
.step .action-link{margin-top:0}
dialog{border:0;border-radius:18px;padding:0;width:min(860px,calc(100vw - 28px));max-height:calc(100dvh - 28px);overflow:auto;color:var(--ink)}
dialog::backdrop{background:#14161280}
dialog>div{padding:22px}
.colors{display:flex;flex-wrap:wrap;gap:8px;margin-top:8px}
.colors button{flex:1 1 90px;width:auto;margin:0;padding:7px;background:var(--surface);color:var(--ink);border:2px solid var(--border);font-size:13px}
.colors button:hover{border-color:#a5a99f}
.colors button[aria-pressed=true]{border-color:var(--accent);background:var(--accent-soft)}
.colors span{display:block;height:14px;margin-bottom:5px;border:1px solid var(--border);border-radius:4px}
.notice{margin-top:14px;padding:12px 14px;border-radius:10px;background:var(--accent-soft);font-size:14px}
.notice p{margin:0}
.notice button{margin-top:10px}
.thumbs{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin-top:14px}
.thumbs button{margin:0;padding:6px;background:var(--surface);color:var(--ink);border:2px solid var(--border);font-size:13px}
.thumbs button[aria-pressed=true]{border-color:var(--accent);background:var(--accent-soft)}
.thumbs img{display:block;width:100%;height:auto;margin-bottom:5px;border:1px solid var(--border);border-radius:5px}
.save{margin:0 0 30px}
.progress{display:flex;gap:14px;align-items:center;margin-top:12px;padding:14px;border:1px solid #efc2a6;border-radius:12px;background:var(--accent-soft)}
.progress b{display:block;font-size:15px}
.progress>span{flex:0 0 40px;height:40px;display:grid;place-items:center;border:4px solid #f1d3c2;border-top-color:var(--accent);border-radius:50%;color:#fff;font-size:20px;font-weight:700;animation:spin .8s linear infinite}
.progress[data-state=done]{border-color:#b4d9bf;background:#eaf6ed}
.progress[data-state=done]>span,.progress[data-state=lost]>span{border:0;animation:none;background:var(--accent)}
.progress[data-state=done]>span{background:#2f8a4c}
.progress[data-state=done]>span::after{content:"\2713"}
.progress[data-state=lost]>span::after{content:"!"}
@keyframes spin{to{transform:rotate(360deg)}}
#logout{margin:20px auto 0}
@media(max-width:560px){main{padding:16px 14px 32px}.card{padding:16px}.rows{padding:4px 16px}.frame{border-width:6px}.goal{grid-template-columns:1fr 1fr}.goal .amount{grid-column:1/-1;order:-1}.thumbs{grid-template-columns:1fr 1fr}dialog>div{padding:16px}}
@media(max-width:350px){.two{grid-template-columns:1fr}}
@media(prefers-reduced-motion:reduce){.frame canvas{transition:none}.progress>span{animation-duration:3s}}
</style>
</head>
<body>
<main>
<h1 class="brand">
<svg viewBox="0 0 32 32" aria-hidden="true"><rect x="2" y="2" width="28" height="28" rx="7" fill="none" stroke="currentColor" stroke-width="2.5"/><path d="m7 23 7-14 4 8 3-5 5 11" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linejoin="round"/></svg>
<div>strava<span>frame</span></div>
</h1>
<p id="msg" role="status" aria-live="polite" aria-atomic="true" hidden></p>

<form id="setup" class="card auth-card" aria-labelledby="setup-title" hidden>
<h2 id="setup-title">Welcome to your frame</h2>
<p class="help">Start with a password to keep your settings yours.</p>
<p class="help">The 6-digit code is on the frame's screen.</p>
<label for="code">Code from the screen</label>
<input id="code" inputmode="numeric" autocomplete="off" maxlength="6" required>
<label for="newpw">New password (at least 8 characters)</label>
<input id="newpw" type="password" autocomplete="new-password" minlength="8" maxlength="64" required>
<button>Set password</button>
</form>

<form id="login" class="card auth-card" aria-labelledby="login-title" hidden>
<h2 id="login-title">Welcome back</h2><p class="help">Log in to fine-tune your frame.</p>
<label for="pw">Settings password</label>
<input id="pw" type="password" autocomplete="current-password" required>
<button>Log in</button>
</form>

<div id="ready" hidden>
<form id="settings">
<section class="card" aria-labelledby="frame-title">
<h2 id="frame-title">Your frame</h2>
<p class="help" id="hint"></p>
<div class="frame" id="frame"><canvas id="picture" width="800" height="480" role="img" aria-label="Preview of your frame"></canvas></div>
<p class="help" id="note" role="status"></p>
<div id="stats" hidden>
<div><p class="group">Next to your goal</p><div class="two" id="periodStats"></div></div>
<div><p class="group">Last activity</p><div class="two" id="latestStats"></div></div>
<div><p class="group">Blocks</p><div class="two" id="ledgerBlocks"></div></div>
<div><div class="two" id="heatBlock"></div></div>
</div>
<div id="shoeNotice" class="notice" hidden><p id="shoeText"></p>
<button type="button" id="allowShoes" class="secondary small">Reconnect Strava</button></div>
<div id="colorRow" hidden><p class="group" id="colorLabel">Colours</p>
<div class="colors" id="colors" role="group" aria-labelledby="colorLabel"></div></div>
<div class="between"><span>Layout: <b id="layoutName"></b></span><button type="button" id="changeLayout" class="secondary small">Change layout</button></div>
</section>

<section class="card" aria-labelledby="goal-title">
<h2 id="goal-title">Goal</h2>
<div class="goal">
<div><label for="sport">Sport</label>
<select id="sport"><option>Run</option><option>Ride</option><option>Swim</option><option>Hike</option><option>Walk</option></select></div>
<div class="amount"><label for="goal">Goal</label>
<div class="pair"><input id="goal" type="number" required><select id="goalType" aria-label="What the goal counts"></select></div></div>
<div><label for="trackPeriod">Every</label>
<select id="trackPeriod"></select></div>
</div>
<p class="help" id="yearly" hidden>This layout shows a whole year, so its goal is for the year.</p>
</section>

<section class="card rows">
<details id="more">
<summary><h2>More options</h2><span id="moreNow"></span></summary>
<div class="body two">
<div class="wide"><label for="title">Title</label><input id="title" maxlength="64" autocomplete="off" aria-describedby="titleHelp">
<p class="help" id="titleHelp">Leave blank to show your latest activity's name.</p></div>
<div><label for="units">Units</label>
<select id="units"><option value="km">Kilometres</option><option value="mi">Miles</option></select></div>
<div><label for="dateFormat">Date format</label><select id="dateFormat"></select></div>
<div><label for="refreshHours">Refresh every (hours)</label><input id="refreshHours" type="number" min="1" max="168" required></div>
<div><label for="timezone">Time zone</label><select id="timezone"></select></div>
<p class="help wide">A longer refresh interval helps your battery go further.</p>
</div>
</details>
<details id="shoesRow" hidden>
<summary><h2>Shoes</h2><span id="shoesNow"></span></summary>
<div class="body">
<p class="help">When to replace each pair. The frame shows how much of that distance is used.</p>
<div class="two" id="shoeLimits"></div>
</div>
</details>
</section>
<div class="save">
<div id="progress" class="progress" role="status" hidden><span aria-hidden="true"></span><div><b id="progressTitle"></b><p class="help" id="progressText"></p></div></div>
<p class="help" id="unsaved" hidden>Your changes are not on the frame yet.</p>
<button id="saveButton">Save</button>
</div>
</form>

<div class="card rows">
<details id="stravaRow">
<summary><h2>Strava</h2><span id="refreshTokenSet"></span></summary>
<div class="body">
<form id="connect">
<p class="help">Use the credentials from your Strava API app. Connect once, then let the frame do the rest.</p>
<label for="clientID">Client ID</label><input id="clientID" inputmode="numeric" autocomplete="off" placeholder="Your Strava app ID">
<label for="clientSecret">Client secret <span class="badge" id="clientSecretSet"></span></label>
<input id="clientSecret" type="password" autocomplete="new-password" placeholder="Blank keeps the saved one">
<button>Connect Strava</button>
</form>
<div id="strava" class="step" hidden>
<a id="authlink" class="action-link" target="_blank" rel="noopener noreferrer">Approve on Strava</a>
<p>You then come back here and it connects by itself.</p>
<p class="help">If that page does not open, copy its whole address and paste it here.</p>
<form id="finish">
<label for="pasted">Pasted address</label><input id="pasted" autocomplete="off" required>
<button>Finish connecting</button>
</form>
</div>
</div>
</details>

<details id="wifiRow">
<summary><h2>Wi-Fi</h2><span id="network"></span></summary>
<form id="wifi" class="body">
<label for="ssid">Network name</label><input id="ssid" maxlength="32" autocapitalize="off" autocomplete="off" required>
<label for="wifipw">Password <span class="badge" id="passwordSet"></span></label>
<input id="wifipw" type="password" autocomplete="new-password" maxlength="64" placeholder="Blank keeps the saved one">
<p class="help">For another network, blank means no password. The frame tries the new network for 20 seconds and keeps the old one if that fails.</p>
<button type="submit" class="secondary">Change Wi-Fi</button>
</form>

</details>

<details>
<summary><h2>Settings password</h2></summary>
<form id="change" class="body">
<label for="current">Current password</label><input id="current" type="password" autocomplete="current-password" required>
<label for="next">New password</label><input id="next" type="password" autocomplete="new-password" minlength="8" maxlength="64" required>
<button class="secondary">Change password</button>
</form>

</details>

<details>
<summary><h2>Firmware</h2><span id="version"></span></summary>
<div class="body">
<p class="help">Check for the latest release, or install a file built for Stravaframe.</p>
<button id="update" class="secondary">Check for update now</button>
<form id="upload" class="step">
<label for="firmware">Or upload a firmware file (stravaframe.bin)</label>
<input id="firmware" type="file" accept=".bin" required>
<button class="secondary">Upload firmware</button>
</form>
</div>
</details>
</div>
<button id="logout" class="secondary small">Log out</button>

<dialog id="gallery" aria-labelledby="gallery-title"><div>
<div class="between"><h2 id="gallery-title">Choose a layout</h2><button type="button" id="closeGallery" class="secondary small">Close</button></div>
<div class="thumbs" id="layouts"></div>
</div></dialog>
</div>
</main>

<script>
const $ = id => document.getElementById(id);
const wait = ms => new Promise(done => setTimeout(done, ms));

// What Save sends, under the names of the API. Goals are kept in km, hours, activities and metres,
// so that switching units never changes them.
const NAMES = ['title','sport','goalType','goal','goalTime','goalCount','goalElev','periodStats','latestStats',
  'units','refreshHours','trackPeriod','layout','dateFormat','timezone',
  'ledgerColor','heatColor','ledgerBlocks','heatBlock','shoeLimits'];
const GOALS = {
  distance: {name: 'goal', max: 100000},
  time: {name: 'goalTime', max: 8784},
  count: {name: 'goalCount', max: 10000},
  elevation: {name: 'goalElev', max: 300000},
};
const STATS = {
  periodStats: {names: 'periodStatNames', part: 'period', label: 'Goal stat'},
  latestStats: {names: 'latestStatNames', part: 'latest', label: 'Last activity stat'},
  ledgerBlocks: {names: 'blockNames', part: 'block', label: 'Block', layout: 'ledger'},
  heatBlock: {names: 'blockNames', part: 'block', label: 'Block', layout: 'heatmap'},
};
// Layouts with colours to choose. They have blocks instead of single numbers.
const COLORS = {ledger: 'ledgerColor', heatmap: 'heatColor'};
const INKS = {K: '#1c1c1c', W: '#fff', Y: '#f5d000', R: '#c8261b', G: '#2f8a4c', B: '#2456b0'};
const SHOE_LIMIT = {usual: 800, min: 50, max: 5000};  // km
let info;        // the answer of GET /api/settings, with the names of everything there is to choose
let saved = {};
let now = {};    // as shown on the page
let kept = {};   // unsaved changes, put back after logging in again
let slots = [];  // {group, index, part, spot, mark, select}: one stat, on the picture (with its outline) and in the list
let otherPeriod;  // what the goal was for before a layout that shows a whole year was picked
let parts = [];  // where the picture has them; empty when it is only a sample

const changes = () => Object.fromEntries(NAMES.filter(name => now[name] !== saved[name]).map(name => [name, now[name]]));
const miles = () => now.units === 'mi';
// Strava has no climbing for swims.
const goalType = () => now.sport === 'Swim' && now.goalType === 'elevation' ? 'distance' : now.goalType;
const goalUnit = () => !miles() ? 1 : {distance: 1.609344, elevation: 0.3048}[goalType()] || 1;

function setOptions(select, options, value) {
  const list = options.map(([id, name]) => new Option(name, id));
  if (list.map(o => o.value + o.text).join() !== [...select.options].map(o => o.value + o.text).join()) {
    select.replaceChildren(...list);
  }
  select.value = value;
}

const shows = group => STATS[group].layout ? STATS[group].layout === now.layout : !COLORS[now.layout];
const yearly = id => !!info.layouts.find(layout => layout.id === id).yearly;

const usable = group => info[STATS[group].names].filter(stat =>
  (!stat.sports || stat.sports.includes(now.sport)) && !(group === 'periodStats' && stat.id === goalType()));

// The stats on the frame: as chosen, with the first free one instead of any that does not apply.
// The same rule as statsToShow() in stat_logic.h.
function shownStats(group) {
  const ids = usable(group).map(stat => stat.id);
  const list = now[group].split(',');
  list.forEach((id, i) => {
    if (!ids.includes(id)) list[i] = ids.find(other => !list.includes(other)) || id;
  });
  return list;
}

// Picking a stat that is already shown swaps the two.
function chooseStat({group, index}, id) {
  const list = shownStats(group);
  const other = list.indexOf(id);
  if (other >= 0) list[other] = list[index];
  list[index] = id;
  now[group] = list.join();
  update();
}

function chooseLayout(id) {
  if (yearly(id) && !yearly(now.layout)) {
    otherPeriod = now.trackPeriod;
    now.trackPeriod = 0;
  } else if (!yearly(id) && otherPeriod !== undefined) {
    now.trackPeriod = otherPeriod;
    otherPeriod = undefined;
  }
  now.layout = id;
  update();
}

function showColors() {
  const name = COLORS[now.layout];
  $('colorRow').hidden = !name;
  if (!name) return;
  if ($('colors').dataset.of !== name) {
    $('colors').dataset.of = name;
    $('colors').replaceChildren(...info[name + 's'].map(color => {
      const button = document.createElement('button');
      const strip = document.createElement('span');
      const size = 100 / color.inks.length;
      strip.style.background = 'linear-gradient(90deg,' + [...color.inks].map((ink, i) =>
        INKS[ink] + ' ' + i * size + '% ' + (i + 1) * size + '%').join() + ')';
      button.type = 'button';
      button.value = color.id;
      button.append(strip, color.name);
      button.onclick = () => {
        now[name] = color.id;
        update();
      };
      return button;
    }));
  }
  for (const button of $('colors').children) button.setAttribute('aria-pressed', button.value === now[name]);
}

// ----- Shoes -----

const shoesShown = () => Object.keys(STATS).some(group => STATS[group].layout && shows(group) && shownStats(group).includes('shoes'));
const shoeLimits = () => Object.fromEntries(now.shoeLimits.split(',').filter(Boolean).map(entry => entry.split('=')));

function showShoes() {
  const shown = shoesShown();
  const {shoes} = info;
  const text = !shown ? '' :
    !info.refreshTokenSet ? 'Your shoes appear here once Strava is connected.' :
    !shoes ? 'To show your shoes, Strava needs one more permission from you.' :
    !shoes.length ? 'Strava has no shoes of yours yet. Add them there under My Gear, then reconnect.' : '';
  $('shoeNotice').hidden = !text;
  $('shoeText').textContent = text;
  $('allowShoes').textContent = info.refreshTokenSet ? 'Reconnect Strava' : 'Connect Strava';
  $('shoesRow').hidden = !shown || !!text;
  if ($('shoesRow').hidden) return;
  $('shoesNow').textContent = shoes.length === 1 ? '1 pair' : shoes.length + ' pairs';
  const list = shoes.map(shoe => shoe.id + shoe.name + shoe.distance).join() + now.units;
  if ($('shoeLimits').dataset.of === list) return;
  $('shoeLimits').dataset.of = list;
  const unit = miles() ? 1.609344 : 1;
  const name = miles() ? 'miles' : 'km';
  $('shoeLimits').replaceChildren(...shoes.map((shoe, i) => {
    const field = document.createElement('div');
    const label = document.createElement('label');
    const input = document.createElement('input');
    label.textContent = shoe.name + ', ' + Math.round(shoe.distance / 1000 / unit) + ' ' + name + ' so far';
    label.htmlFor = input.id = 'shoe' + i;
    input.type = 'number';
    input.required = true;
    input.min = Math.ceil(SHOE_LIMIT.min / unit);
    input.max = Math.floor(SHOE_LIMIT.max / unit);
    input.value = Math.round((shoeLimits()[shoe.id] || SHOE_LIMIT.usual) / unit);
    input.oninput = () => {
      if (!input.validity.valid) return;
      const limits = {...shoeLimits(), [shoe.id]: Math.round(input.value * unit)};
      // Only the shoes still in use, so that the list doesn't grow for ever.
      now.shoeLimits = shoes.filter(({id}) => limits[id]).map(({id}) => id + '=' + limits[id]).join();
      update(700);
    };
    // The browser can't point at a wrong field inside a closed row.
    input.addEventListener('invalid', () => { $('shoesRow').open = true; });
    field.append(label, input);
    return field;
  }));
}

function showGoal() {
  const {name, max} = GOALS[goalType()];
  const unit = goalUnit();
  const tenths = goalType() === 'distance' || goalType() === 'time' ? 10 : 1;
  const value = Math.round(now[name] / unit * tenths) / tenths;
  $('goal').value = value;
  // An old goal below 1 km may stay.
  $('goal').min = Math.min(value, Math.ceil(tenths / unit) / tenths);
  // The largest goal can round up when shown in miles or feet.
  $('goal').max = Math.max(value, Math.floor(max / unit));
  $('goal').step = goalType() === 'count' ? 1 : 'any';
}

// Shows `now` everywhere but in the field being typed in, then asks for a new picture.
function update(delay = 0) {
  const typing = document.activeElement;
  setOptions($('trackPeriod'), yearly(now.layout) ? [[0, 'Year']] : [[0, 'Year'], [1, 'Month'], [2, 'Week']], now.trackPeriod);
  $('yearly').hidden = !yearly(now.layout);
  for (const name of ['title','sport','units','refreshHours','trackPeriod','dateFormat','timezone']) {
    if ($(name) !== typing || typing.tagName === 'SELECT') $(name).value = now[name];
  }
  setOptions($('goalType'), Object.entries({
    distance: miles() ? 'miles' : 'km',
    time: 'hours',
    count: now.sport.toLowerCase() + 's',
    elevation: (miles() ? 'ft' : 'm') + ' climbed',
  }).filter(([id]) => id !== 'elevation' || now.sport !== 'Swim'), goalType());
  if (typing !== $('goal')) showGoal();
  for (const {group, index, spot, select} of slots) {
    const options = usable(group).map(stat => [stat.id, now.sport === 'Ride' && stat.rideName || stat.name]);
    for (const element of [spot, select]) setOptions(element, options, shownStats(group)[index]);
  }
  $('layoutName').textContent = info.layouts.find(layout => layout.id === now.layout).name;
  for (const button of $('layouts').children) button.setAttribute('aria-pressed', button.value === now.layout);
  showColors();
  showShoes();
  $('moreNow').textContent = (miles() ? 'Miles' : 'Kilometres') + ', ' + $('dateFormat').selectedOptions[0].text +
    ', every ' + (+now.refreshHours === 1 ? 'hour' : now.refreshHours + ' hours') +
    ', ' + (now.timezone || 'UTC').split('/').pop().replaceAll('_', ' ') + ' time';
  $('unsaved').hidden = !Object.keys(changes()).length;
  if (!$('unsaved').hidden) {
    if ($('msg').textContent === SAVED) say('');
    if ($('progress').dataset.state !== 'busy') showProgress('');
  }
  clearTimeout(update.timer);
  update.timer = setTimeout(preview, delay);
}

// ----- The picture -----

const within = (promise, ms) => Promise.race([promise, wait(ms).then(() => { throw new Error('timeout'); })]);

async function drawPicture(address) {
  const image = new Image();
  image.src = address;
  await within(image.decode(), 20000);
  $('picture').getContext('2d').drawImage(image, 0, 0, 800, 480);
}

// One request at a time: the frame answers them one after the other.
let drawing = false, drawAgain = false, drawn, saves = 0;
async function preview(force, quiet) {
  if ($('ready').hidden || !$('goal').validity.valid) return;
  if (drawing) {
    drawAgain = true;
    return;
  }
  const {refreshHours, timezone, ...wanted} = changes();  // neither shows on the preview
  const query = new URLSearchParams(wanted).toString();
  const current = saves + query + now.layout;
  if (!force && current === drawn) return;
  drawing = true;
  $('picture').setAttribute('aria-busy', !quiet);
  try {
    const answer = await within(api('GET', '/api/preview?' + query), 20000);
    await drawPicture('/api/preview.bmp?' + query + '&_=' + Date.now());
    parts = answer.parts;
    drawn = current;
    $('note').textContent = answer.loaded ? '' : 'sport' in wanted || 'trackPeriod' in wanted
      ? 'Your numbers for this goal appear after you save.' : 'Your numbers for this goal are on their way.';
  } catch (error) {
    if (error.status === 400) {
      $('note').textContent = error.message;
    } else if (!quiet) {
      parts = [];
      drawn = '';
      await drawPicture('/preview/' + now.layout + '.png').catch(() => {});
      const button = document.createElement('button');
      button.type = 'button';
      button.className = 'secondary small';
      button.textContent = 'Try again';
      button.onclick = () => preview(true);
      $('note').replaceChildren('The live preview did not load, so this shows sample numbers. ', button);
    }
  }
  $('picture').removeAttribute('aria-busy');
  drawing = false;
  placeSpots();
  if (drawAgain) {
    drawAgain = false;
    preview();
  }
}

// Cuts two places to tap that overlap back to halfway between their numbers.
function separate(a, b) {
  if (a.x >= b.x + b.w || b.x >= a.x + a.w || a.y >= b.y + b.h || b.y >= a.y + a.h) return;
  const gap = (first, second, start, size) => second.mark[start] - first.mark[start] - first.mark[size];
  const across = Math.max(gap(a, b, 'x', 'w'), gap(b, a, 'x', 'w'));
  const down = Math.max(gap(a, b, 'y', 'h'), gap(b, a, 'y', 'h'));
  const [start, size] = across > down ? ['x', 'w'] : ['y', 'h'];
  const [first, second] = a.mark[start] < b.mark[start] ? [a, b] : [b, a];
  const middle = (first.mark[start] + first.mark[size] + second.mark[start]) / 2;
  const end = second[start] + second[size];
  first[size] = Math.min(first[start] + first[size], middle) - first[start];
  second[start] = Math.max(second[start], middle);
  second[size] = end - second[start];
}

// Puts the dropdowns over their numbers. They are listed below only when the picture can't place them.
function placeSpots() {
  const {clientWidth: width, clientHeight: height} = $('frame');
  if (!width) return;
  const scale = width / 800;
  const places = slots.map(slot => {
    const part = shows(slot.group) && parts.find(part => part.name === slot.part);
    if (!part) return null;
    // A little larger than the number, so the outline doesn't run through it.
    // The place to tap is a finger wide where there is room for that.
    const left = part.x - 5, top = part.y - 5, right = part.x + part.width - 2, bottom = part.y + part.height + 1;
    const w = Math.max(44, (right - left) * scale), h = Math.max(44, (bottom - top) * scale);
    const fit = (middle, size, most) => Math.max(0, Math.min(most - size, middle * scale - size / 2));
    const mark = {x: left * scale, y: top * scale, w: (right - left) * scale, h: (bottom - top) * scale};
    return {part, mark, w, h, x: fit((left + right) / 2, w, width), y: fit((top + bottom) / 2, h, height)};
  });
  const found = places.filter(Boolean);
  found.forEach((a, i) => found.slice(i + 1).forEach(b => separate(a, b)));
  const onPicture = found.length > 0;
  const what = COLORS[now.layout] ? 'block' : 'number';
  $('stats').hidden = onPicture;
  for (const group in STATS) $(group).parentNode.hidden = !shows(group);
  $('hint').textContent = onPicture ? 'Click an outlined ' + what + ' to change it.' : 'Choose the ' + what + 's in the list below the picture.';
  slots.forEach(({spot, mark, select}, i) => {
    const place = places[i];
    const focused = document.activeElement;
    spot.hidden = !onPicture || !place;
    select.parentNode.hidden = found.length > 0 && !place;
    if (focused === spot && spot.hidden) select.focus();
    if (focused === select && onPicture) spot.focus();
    if (spot.hidden) return;
    for (const [element, box] of [[spot, place], [mark, place.mark]]) {
      Object.assign(element.style, {left: box.x + 'px', top: box.y + 'px', width: box.w + 'px', height: box.h + 'px'});
    }
    const corner = $('picture').getContext('2d').getImageData(place.part.x + 1, place.part.y + 1, 1, 1).data;
    mark.classList.toggle('light', corner[1] < 128);
  });
}
new ResizeObserver(placeSpots).observe($('frame'));

// New numbers take a while: the frame fetches them and redraws its screen first.
function previewLater() {
  previewLater.timers?.forEach(clearTimeout);
  previewLater.timers = [25, 50, 90].map(seconds => setTimeout(() => preview(true, true), seconds * 1000));
}

// ----- Forms -----

for (const input of document.querySelectorAll('input[type=password]')) {
  const field = document.createElement('div');
  field.className = 'secret-field';
  input.before(field);
  field.append(input);
  const button = document.createElement('button');
  button.type = 'button';
  button.className = 'secret-toggle';
  button.textContent = 'Show';
  button.setAttribute('aria-controls', input.id);
  button.setAttribute('aria-pressed', 'false');
  button.addEventListener('click', () => {
    const visible = input.type === 'password';
    input.type = visible ? 'text' : 'password';
    button.textContent = visible ? 'Hide' : 'Show';
    button.setAttribute('aria-pressed', String(visible));
  });
  field.append(button);
}

function hideSecrets(root = document) {
  for (const field of root.querySelectorAll('.secret-field')) {
    field.querySelector('input').type = 'password';
    const button = field.querySelector('button');
    button.textContent = 'Show';
    button.setAttribute('aria-pressed', 'false');
  }
}

for (const form of document.forms) {
  form.addEventListener('reset', () => hideSecrets(form));
}
// Set when Strava sent the browser back here; kept until the user is logged in.
let returned = new URLSearchParams(location.search);
if (returned.has('code') || returned.has('error')) history.replaceState(null, '', '/');

const SAVED = 'Saved. The screen stays as it is.';
function say(text) {
  $('msg').textContent = text;
  $('msg').hidden = !text;
}

// The state is 'busy', 'done' or 'lost'; none hides the box.
function showProgress(state, title = '', text = '') {
  $('progress').hidden = !state;
  $('progress').dataset.state = state;
  // Only when it changes, so that a screen reader says it once.
  for (const [id, value] of [['progressTitle', title], ['progressText', text]]) {
    if ($(id).textContent !== value) $(id).textContent = value;
  }
}

// What the frame does after Save, with guessed times in seconds: it can't report while it works.
const STEPS = [[0, 'Getting ready to update.'], [5, 'Fetching your activities from Strava.'],
  [10, 'Redrawing the screen. This is the slow part.'], [25, 'Finishing up.']];

// The frame answers nothing while it fetches and redraws, which starts 5 seconds after Save.
// So an answer to a question asked well after that means it has finished.
async function redrawn() {
  const started = Date.now();
  const seconds = () => (Date.now() - started) / 1000;
  const step = () => showProgress('busy', 'Saved. The frame is updating',
    STEPS.filter(([from]) => seconds() >= from).pop()[1]);
  step();
  const steps = setInterval(step, 1000);
  try {
    await wait(8000);
    for (;;) {
      // Read before asking, so that a phone that slept through it all still asks once.
      const last = seconds() >= 180;
      const abort = new AbortController();
      const timer = setTimeout(() => abort.abort(), 4000);
      try {
        if ((await fetch('/api/state', {signal: abort.signal})).ok) return true;
      } catch (e) {
      } finally {
        clearTimeout(timer);
      }
      if (last) return false;
      await wait(2000);
    }
  } finally {
    clearInterval(steps);
  }
}

async function api(method, path, data) {
  const options = {method, credentials: 'same-origin'};
  if (data) options.body = data instanceof Blob ? data : new URLSearchParams(data);
  let response;
  try {
    response = await fetch(path, options);
  } catch (e) {
    throw new Error('No answer from the frame. It may be busy redrawing; try again in a minute.');
  }
  const body = await response.json().catch(() => ({}));
  if (!response.ok) {
    if (response.status === 401 && body.error === 'Not logged in') {
      kept = changes();
      await show();
    }
    throw Object.assign(new Error(body.error || 'Request failed (' + response.status + ')'), {status: response.status});
  }
  return body;
}

async function show() {
  hideSecrets();
  const {mode} = await api('GET', '/api/state');
  for (const id of ['setup','login','ready']) $(id).hidden = id !== mode;
  if (mode === 'ready') {
    await load();
    await finishRedirect();
  }
}

async function finishRedirect() {
  const code = returned.get('code');
  const state = returned.get('state') || '';
  const refused = returned.has('error');
  returned = new URLSearchParams();
  if (refused) return say('Strava was not approved. Tap Connect Strava to try again.');
  if (code) await connectStrava({code, state});
}

// Asks for the shoes only when they are used: Strava has that as a separate, wider permission.
async function askStrava() {
  const {url} = await api('GET', '/api/strava/url' + (shoesShown() || info.shoes ? '?shoes=1' : ''));
  $('authlink').href = url;
  $('strava').hidden = false;
  $('authlink').focus();
}

async function connectStrava(data) {
  say('Connecting...');
  await api('POST', '/api/strava/code', data);
  $('finish').reset();
  $('strava').hidden = true;
  await showConnections();
  previewLater();
  say('Strava connected. The frame redraws in a moment.');
}

async function load() {
  hideSecrets();
  info = await api('GET', '/api/settings');
  saved = Object.fromEntries(NAMES.map(name => [name, info[name]]));
  now = {...saved, ...kept};
  kept = {};
  $('title').placeholder = info.latestActivity;
  setOptions($('dateFormat'), info.dateFormats.map(format => [format.id, format.name]), now.dateFormat);
  // A frame without a time zone is offered this browser's; it takes it on Save.
  const here = Intl.DateTimeFormat().resolvedOptions().timeZone;
  if (!now.timezone && info.timezones.includes(here)) now.timezone = here;
  setOptions($('timezone'), [...(now.timezone ? [] : [['', 'Not set (UTC)']]),
    ...info.timezones.map(name => [name, name.replaceAll('_', ' ')])], now.timezone);
  $('layouts').replaceChildren(...info.layouts.map(layout => {
    const button = document.createElement('button');
    const image = new Image(800, 480);
    image.loading = 'lazy';
    image.src = '/preview/' + layout.id + '.png';
    image.alt = '';
    button.type = 'button';
    button.value = layout.id;
    button.append(image, layout.name);
    button.onclick = () => {
      $('gallery').close();
      chooseLayout(layout.id);
    };
    return button;
  }));
  for (const {spot, mark} of slots) { spot.remove(); mark.remove(); }
  slots = [];
  for (const group in STATS) {
    $(group).replaceChildren();
    now[group].split(',').forEach((id, index, all) => {
      const {part, label} = STATS[group];
      const slot = {group, index, part: part + (index + 1), spot: document.createElement('select'),
        mark: document.createElement('span'), select: document.createElement('select')};
      const field = document.createElement('div');
      const name = document.createElement('label');
      name.textContent = all.length > 1 ? label + ' ' + (index + 1) : label;
      name.htmlFor = slot.select.id = group + (index + 1);
      field.append(name, slot.select);
      $(group).append(field);
      slot.spot.className = 'spot';
      slot.spot.hidden = true;
      slot.spot.setAttribute('aria-label', name.textContent);
      slot.mark.className = 'mark';
      $('frame').append(slot.spot, slot.mark);
      for (const element of [slot.spot, slot.select]) element.onchange = () => chooseStat(slot, element.value);
      slots.push(slot);
    });
  }
  parts = [];
  drawn = undefined;
  otherPeriod = undefined;
  delete $('shoeLimits').dataset.of;
  showConnections(info);
  $('stravaRow').open = !info.refreshTokenSet;
  $('wifiRow').open = !info.ssid;
  update();
}

// Everything that is not part of Save, so that unsaved changes stay.
async function showConnections(s) {
  if (!s) {
    s = await api('GET', '/api/settings');
    for (const name of ['clientID','clientSecretSet','refreshTokenSet','shoes']) info[name] = s[name];
    update();
  }
  $('clientID').value = s.clientID;
  $('clientSecret').value = '';
  $('ssid').value = s.ssid;
  $('wifipw').value = '';
  for (const id of ['passwordSet','clientSecretSet']) $(id).textContent = s[id] ? 'Set' : 'Not set';
  $('refreshTokenSet').textContent = s.refreshTokenSet ? 'Connected' : 'Not connected';
  $('network').textContent = s.ssid || 'Not set';
  $('version').textContent = s.version;
}

for (const name of ['sport','goalType','units','trackPeriod','dateFormat','timezone']) {
  $(name).addEventListener('change', () => {
    now[name] = name === 'trackPeriod' ? +$(name).value : $(name).value;
    update();
  });
}
$('title').addEventListener('input', () => {
  now.title = $('title').value;
  update(700);
});
$('refreshHours').addEventListener('input', () => {
  if ($('refreshHours').validity.valid) now.refreshHours = +$('refreshHours').value;
  update(700);
});
$('goal').addEventListener('input', () => {
  if ($('goal').validity.valid) {
    const {name, max} = GOALS[goalType()];
    now[name] = Math.min(max, $('goal').value * goalUnit());
  }
  update(700);
});
// The browser can't point at a wrong field inside a closed row.
$('refreshHours').addEventListener('invalid', () => { $('more').open = true; });
$('changeLayout').onclick = () => $('gallery').showModal();
$('closeGallery').onclick = () => $('gallery').close();
$('gallery').onclick = e => { if (e.target === $('gallery')) $('gallery').close(); };

function on(id, event, action) {
  $(id).addEventListener(event, async e => {
    e.preventDefault();
    say('');
    try {
      await action();
    } catch (error) {
      say(error.message);
    }
  });
}

on('setup', 'submit', async () => {
  await api('POST', '/api/setup', {code: $('code').value.trim(), password: $('newpw').value});
  $('setup').reset();
  await show();
});
on('login', 'submit', async () => {
  await api('POST', '/api/login', {password: $('pw').value});
  $('login').reset();
  await show();
});
// The frame leaves its network to try the new one, so requests may fail for a while.
async function wifiResult() {
  for (const end = Date.now() + 90000; Date.now() < end;) {
    await wait(2000);
    const abort = new AbortController();
    const timer = setTimeout(() => abort.abort(), 4000);
    try {
      const response = await fetch('/api/wifi/result', {credentials: 'same-origin', signal: abort.signal});
      if (response.status === 401 || response.status === 404) return 'lost';
      const {result} = await response.json();
      if (result !== 'pending') return result;
    } catch (e) {
    } finally {
      clearTimeout(timer);
    }
  }
  return 'lost';
}

on('wifi', 'submit', async () => {
  const ssid = $('ssid').value;
  const button = $('wifi').querySelector('button[type=submit]');
  button.disabled = true;
  try {
    await api('POST', '/api/wifi', {ssid, password: $('wifipw').value});
    say('Trying "' + ssid + '"... this page may lose contact for a moment.');
    const result = await wifiResult();
    if (result === 'ok') {
      say('Connected to "' + ssid + '" and saved. Join that network and open http://stravaframe.local; the frame\'s KEY button shows the address.');
    } else if (result === 'failed') {
      say('Could not join "' + ssid + '". Check the name and password. Nothing was changed.');
    } else {
      say('Lost contact with the frame. If the change worked, join "' + ssid + '" and open http://stravaframe.local (KEY shows the address). If not, the frame keeps the old network.');
    }
  } finally {
    button.disabled = false;
  }
});
on('settings', 'submit', async () => {
  const sent = changes();
  $('saveButton').disabled = true;
  showProgress('busy', 'Saving…', 'Sending your changes to the frame.');
  try {
    const {redraws} = await api('POST', '/api/settings', sent);
    Object.assign(saved, sent);
    saves++;
    update();
    if (!redraws) {
      showProgress('');
      say(SAVED);
    } else if (await redrawn()) {
      // The page can't tell whether the frame reached Strava; if not, it keeps the old screen.
      showProgress('done', 'The frame is connected again',
        'If the screen looks unchanged, the frame could not reach Strava.');
      preview(true, true);
    } else {
      showProgress('lost', 'The frame has not come back', 'Reload this page, or press KEY on the frame to see its address.');
    }
  } catch (error) {
    showProgress('');
    throw error;
  } finally {
    $('saveButton').disabled = false;
  }
});
on('connect', 'submit', async () => {
  await api('POST', '/api/settings', {clientID: $('clientID').value, clientSecret: $('clientSecret').value});
  await showConnections();
  await askStrava();
});
on('allowShoes', 'click', async () => {
  $('stravaRow').open = true;
  if (!info.clientID || !info.clientSecretSet) return $('clientID').focus();
  await askStrava();
});
// Strava is approved in another tab, which gets the answer. This one notices when it is looked at again.
addEventListener('focus', async () => {
  if ($('ready').hidden || $('strava').hidden) return;
  try {
    const {shoes, refreshTokenSet} = await api('GET', '/api/settings');
    if (refreshTokenSet === info.refreshTokenSet && JSON.stringify(shoes) === JSON.stringify(info.shoes)) return;
    Object.assign(info, {shoes, refreshTokenSet});
    $('refreshTokenSet').textContent = 'Connected';
    $('strava').hidden = true;
    update();
    previewLater();
  } catch (error) {
    // The frame may be busy; the next look tries again.
  }
});
on('finish', 'submit', async () => {
  await connectStrava({code: $('pasted').value});
});
on('change', 'submit', async () => {
  await api('POST', '/api/password', {current: $('current').value, password: $('next').value});
  $('change').reset();
  say('Password changed.');
});
on('update', 'click', async () => {
  await api('POST', '/api/update/check', {});
  say('Checking. If there is a newer version the frame installs it and restarts.');
});
on('upload', 'submit', async () => {
  const file = $('firmware').files[0];
  if (file.size > 3145728) throw new Error('That file is too big to be firmware.');
  const button = $('upload').querySelector('button');
  button.disabled = true;
  try {
    await api('GET', '/api/update/upload');
    say('Uploading... keep this page open and the frame powered.');
    await api('POST', '/api/update/upload', file);
    $('upload').reset();
    say('Uploaded. The frame restarts and tries the new version; if that cannot join Wi-Fi and reach GitHub, the old one comes back.');
  } finally {
    button.disabled = false;
  }
});
on('logout', 'click', async () => {
  await api('POST', '/api/logout', {});
  await show();
});

show().catch(error => say(error.message));
</script>
</body>
</html>
)HTML";

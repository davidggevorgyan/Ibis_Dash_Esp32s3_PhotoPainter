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
:root{color-scheme:light;--bg:#f6f5f2;--surface:#fff;--ink:#242722;--muted:#666a63;--border:#e3e4de;--accent:#c83d00;--accent-hover:#a93200;--accent-soft:#fff0e7;--primary:linear-gradient(115deg,#c83d00,#b83416);--hero:linear-gradient(115deg,#fff4e8 0%,#ffe2cf 65%,#ffd2bb 100%);--shadow:0 8px 28px #24272206;--radius:20px}
*{box-sizing:border-box}
[hidden]{display:none!important}
body{font:16px/1.55 system-ui,-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;margin:0;color:var(--ink);background:var(--bg)}
a{color:var(--accent);text-underline-offset:3px}
a:hover{color:var(--accent-hover)}
button,input,select{font:inherit}
button,a,input,select{-webkit-tap-highlight-color:transparent}
:focus-visible{outline:3px solid var(--accent);outline-offset:4px}
.topbar{background:var(--surface);border-bottom:1px solid var(--border)}
.topbar-inner{max-width:1080px;margin:auto;padding:20px 32px;display:flex;align-items:center;justify-content:space-between;gap:16px}
.brand{display:flex;align-items:center;gap:10px;font-size:23px;font-weight:850;letter-spacing:-1px}
.brand svg{width:32px;height:32px;color:var(--accent)}
.brand span{color:var(--accent)}
.eyebrow{font-size:11px;font-weight:750;letter-spacing:1.7px;text-transform:uppercase}
.topbar .eyebrow{color:var(--muted)}
main{max-width:1080px;margin:auto;padding:32px}
.hero{position:relative;overflow:hidden;isolation:isolate;background:var(--hero);border:1px solid #f2cfb9;border-radius:24px;padding:36px 40px;margin-bottom:28px}
.hero-copy{position:relative;z-index:1;max-width:65%}
.hero .eyebrow{color:var(--accent)}
h1{font-size:clamp(30px,4vw,44px);line-height:1.12;letter-spacing:-1.7px;margin:12px 0 14px;font-weight:800}
.hero p{margin:0;color:#6c4938;max-width:420px}
.route-art{position:absolute;width:340px;height:240px;right:-15px;top:0;color:var(--accent);opacity:.6;pointer-events:none}
#msg{position:sticky;top:12px;z-index:5;margin:0 0 24px;background:var(--accent-soft);color:var(--ink);border:1px solid #efc2a6;border-left:4px solid var(--accent);padding:16px 20px;border-radius:12px;box-shadow:var(--shadow);overflow-wrap:anywhere}
#ready{display:grid;grid-template-columns:1.15fr 1fr;gap:24px;align-items:start}
.card{min-width:0;background:var(--surface);border:1px solid var(--border);border-radius:var(--radius);padding:28px;box-shadow:var(--shadow);margin:0}
.card-head{display:flex;align-items:flex-start;gap:14px;margin-bottom:22px}
.section-icon{display:grid;place-items:center;flex-shrink:0;width:42px;height:42px;border-radius:12px;background:var(--accent-soft);color:var(--accent)}
.section-icon svg{width:22px;height:22px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
h2{font-size:21px;line-height:1.3;letter-spacing:-.5px;margin:0 0 5px}
.card-head p{font-size:14px;color:var(--muted);margin:0}
.fields{display:grid;grid-template-columns:1fr 1fr;gap:0 16px}
.fields>div{min-width:0}
label{display:block;margin:16px 0 6px;font-size:13px;font-weight:650}
input,select{width:100%;min-width:0;min-height:46px;padding:11px 12px;border:1px solid var(--border);border-radius:10px;background:var(--surface);color:var(--ink);transition:border-color .15s}
input:not([type=file]),select{height:48px}
select{appearance:none;-webkit-appearance:none;padding-right:38px;background-image:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='16' height='16' viewBox='0 0 16 16'%3E%3Cpath d='m4 6 4 4 4-4' fill='none' stroke='%23666a63' stroke-width='1.8' stroke-linecap='round' stroke-linejoin='round'/%3E%3C/svg%3E");background-repeat:no-repeat;background-position:right 13px center;background-size:16px}
input:hover,select:hover{border-color:#a5a99f}
input::placeholder{color:var(--muted);opacity:1;font-size:13px}
input[type=file]{font-size:13px;padding:8px;overflow:hidden}
input::file-selector-button{font:inherit;background:var(--bg);color:var(--ink);border:1px solid var(--border);border-radius:6px;padding:6px 10px;margin-right:10px;cursor:pointer}
button,.action-link{display:block;width:100%;border:1px solid transparent;border-radius:10px;padding:12px 16px;min-height:46px;margin-top:22px;background:var(--primary);color:#fff;font-size:14px;font-weight:700;text-align:center;cursor:pointer;text-decoration:none;box-shadow:0 3px 8px #c83d0018;transition:box-shadow .15s,transform .15s}
button:hover,.action-link:hover{background:var(--accent-hover);color:#fff;box-shadow:0 5px 14px #c83d0026}
button:active,.action-link:active{transform:translateY(1px)}
button:disabled{opacity:.55;cursor:wait;transform:none;box-shadow:none}
.secret-field{position:relative}
.secret-field input{padding-right:76px}
.secret-field input[type=text]{font-family:ui-monospace,monospace;white-space:pre}
.secret-toggle{position:absolute;right:4px;top:4px;width:64px;min-height:40px;margin:0;padding:8px 4px;border:0;background:var(--surface);color:var(--accent);box-shadow:none;font-size:12px}
.secret-toggle:hover{background:var(--accent-soft);color:var(--accent-hover);box-shadow:none}
.secondary{background:var(--surface);color:var(--ink);border-color:var(--border);box-shadow:none}
.secondary:hover{background:var(--bg);color:var(--ink);box-shadow:none}
.s,.help{font-size:13px;font-weight:400;color:var(--muted)}
p.help{margin:12px 0 0}
.badge{display:inline-block;font-size:11px;font-weight:650;vertical-align:middle;color:var(--muted);background:var(--bg);border:1px solid var(--border);border-radius:20px;padding:3px 9px;letter-spacing:0}
.connection-step{margin-top:24px;padding-top:20px;border-top:1px solid var(--border)}
.connection-step p{font-size:14px}
.connection-step .action-link{margin-top:0}
.auth-card{max-width:480px;margin:0 auto}
.firmware-card,.page-footer,.layout-card{grid-column:1/-1}
.layout-options{display:flex;flex-wrap:wrap;gap:16px}
.layout-options label{flex:1 1 220px;max-width:320px;margin:0;padding:8px;border:2px solid var(--border);border-radius:14px;cursor:pointer}
.layout-options label:has(:checked){border-color:var(--accent);background:var(--accent-soft)}
.layout-options img{display:block;width:100%;height:auto;border:1px solid var(--border);border-radius:6px}
.layout-options input[type=radio]{width:auto;min-height:0;height:auto;margin:10px 8px 4px 2px;padding:0;accent-color:var(--accent)}
.layout-card button{max-width:320px}
.firmware-content{display:grid;grid-template-columns:1fr 1fr;gap:32px}
.firmware-content>div{min-width:0}
.firmware-content p{margin-top:0}
.firmware-content form{padding-left:32px;border-left:1px solid var(--border)}
.firmware-content label{margin-top:0}
.page-footer{display:flex;align-items:center;justify-content:space-between;gap:16px;padding:0 4px;color:var(--muted);font-size:12px}
#logout{width:auto;margin:0;padding:8px 18px;min-height:38px}
@media(max-width:700px){.topbar-inner{padding:16px 20px}.topbar .eyebrow{font-size:9px;letter-spacing:1px}main{padding:20px 16px 32px}.hero{padding:28px 24px;margin-bottom:20px}.hero-copy{max-width:100%}.hero p{max-width:90%}.route-art{right:-90px;opacity:.12}.card{padding:24px}#ready{grid-template-columns:1fr;gap:20px}.firmware-content{grid-template-columns:1fr;gap:24px}.firmware-content form{padding:24px 0 0;border-left:0;border-top:1px solid var(--border)}}
@media(max-width:380px){.fields{grid-template-columns:1fr}.brand{font-size:21px}.topbar .eyebrow{letter-spacing:0}.card{padding:20px}}
@media(prefers-reduced-motion:reduce){button,.action-link,input,select{transition:none}}
</style>
</head>
<body>
<header class="topbar">
<div class="topbar-inner">
<div class="brand">
<svg viewBox="0 0 32 32" aria-hidden="true"><rect x="2" y="2" width="28" height="28" rx="7" fill="none" stroke="currentColor" stroke-width="2.5"/><path d="m7 23 7-14 4 8 3-5 5 11" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linejoin="round"/></svg>
<div>strava<span>frame</span></div>
</div>
<span class="eyebrow">Frame settings</span>
</div>
</header>
<main>
<section class="hero" aria-labelledby="page-title">
<div class="hero-copy">
<span class="eyebrow">Built for your next adventure</span>
<h1 id="page-title">Make it your frame.</h1>
<p>Your activities, your goals, your little daily reminder to get out there.</p>
</div>
<svg class="route-art" viewBox="0 0 340 240" fill="none" aria-hidden="true">
<path d="M-20 170C40 95 65 215 130 143S220 10 370 60M-20 195C45 118 72 238 148 160S232 37 370 83M-20 220C48 144 83 261 165 183S242 66 370 110" stroke="currentColor" stroke-opacity=".12" stroke-width="1.5"/>
<path d="M85 177C120 173 102 126 145 133S162 75 210 93 218 39 281 48" stroke="currentColor" stroke-width="5" stroke-linecap="round"/>
<circle cx="85" cy="177" r="9" fill="#fff" stroke="currentColor" stroke-width="4"/>
<circle cx="281" cy="48" r="13" stroke="currentColor" stroke-opacity=".25" stroke-width="8"/>
<circle cx="281" cy="48" r="6" fill="currentColor"/>
</svg>
</section>
<p id="msg" role="status" aria-live="polite" aria-atomic="true" hidden></p>

<form id="setup" class="card auth-card" aria-labelledby="setup-title" hidden>
<div class="card-head"><div><h2 id="setup-title">Welcome to your frame</h2>
<p>Start with a password to keep your settings yours.</p></div></div>
<p class="help">The 6-digit code is on the frame's screen.</p>
<label for="code">Code from the screen</label>
<input id="code" inputmode="numeric" autocomplete="off" maxlength="6" required>
<label for="newpw">New password (at least 8 characters)</label>
<input id="newpw" type="password" autocomplete="new-password" minlength="8" maxlength="64" required>
<button>Set password</button>
</form>

<form id="login" class="card auth-card" aria-labelledby="login-title" hidden>
<div class="card-head"><div><h2 id="login-title">Welcome back</h2><p>Log in to fine-tune your frame.</p></div></div>
<label for="pw">Settings password</label>
<input id="pw" type="password" autocomplete="current-password" required>
<button>Log in</button>
</form>

<div id="ready" hidden>
<form id="appearance" class="card layout-card" aria-labelledby="layout-title">
<div class="card-head">
<span class="section-icon"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M3 4h18v16H3zM3 9h18M14 9v11"/></svg></span>
<div><h2 id="layout-title">Layout</h2><p>Choose how your frame looks.</p></div>
</div>
<div id="layouts" class="layout-options" role="radiogroup" aria-labelledby="layout-title"></div>
<p class="help">Previews show sample numbers.</p>
<button>Save</button>
</form>

<form id="settings" class="card" aria-labelledby="dashboard-title">
<div class="card-head">
<span class="section-icon"><svg viewBox="0 0 24 24" aria-hidden="true"><rect x="3" y="4" width="18" height="14" rx="2"/><path d="M8 21h8m-4-3v3M7 13l3-4 3 3 4-5"/></svg></span>
<div><h2 id="dashboard-title">Dashboard</h2><p>Give your progress a place to live.</p></div>
</div>
<label for="title">Title (optional)</label><input id="title" maxlength="64" aria-describedby="titleHelp">
<p class="help" id="titleHelp">Leave blank to show your latest activity's name from Strava.</p>
<div class="fields">
<div>
<label for="sport">Sport</label>
<select id="sport"><option>Run</option><option>Ride</option><option>Swim</option><option>Hike</option><option>Walk</option></select>
</div><div>
<label for="goal" id="goalLabel">Goal (km)</label><input id="goal" type="number" min="1" max="100000" step="any" required>
</div><div>
<label for="units">Units</label>
<select id="units"><option value="km">Kilometres</option><option value="mi">Miles</option></select>
</div><div>
<label for="trackPeriod">Tracking period</label>
<select id="trackPeriod"><option value="0">Year</option><option value="1">Month</option><option value="2">Week</option></select>
</div><div>
<label for="dateFormat">Date format</label><select id="dateFormat"></select>
</div><div>
<label for="refreshHours">Refresh every (hours)</label><input id="refreshHours" type="number" min="1" max="168" required>
</div>
</div>
<p class="help">A longer refresh interval helps your battery go further.</p>
<button>Save</button>
</form>

<section class="card" aria-labelledby="strava-title">
<div class="card-head">
<span class="section-icon"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="m4 14 6-11 6 11m-4 0 4 7 4-7"/></svg></span>
<div><h2 id="strava-title">Strava <span class="badge" id="refreshTokenSet"></span></h2><p>Bring your activities to the big picture.</p></div>
</div>
<form id="connect">
<p class="help">Use the credentials from your Strava API app. Connect once, then let the frame do the rest.</p>
<label for="clientID">Client ID</label><input id="clientID" inputmode="numeric" autocomplete="off" placeholder="Your Strava app ID">
<label for="clientSecret">Client secret <span class="badge" id="clientSecretSet"></span></label>
<input id="clientSecret" type="password" autocomplete="new-password" placeholder="Blank keeps the saved one">
<button>Connect Strava</button>
</form>
<div id="strava" class="connection-step" hidden>
<a id="authlink" class="action-link" target="_blank" rel="noopener noreferrer">Approve on Strava</a>
<p>You then come back here and it connects by itself.</p>
<p class="s">If that page does not open, copy its whole address and paste it here.</p>
<form id="finish">
<label for="pasted">Pasted address</label><input id="pasted" autocomplete="off" required>
<button>Finish connecting</button>
</form>
</div>
</section>

<form id="wifi" class="card" aria-labelledby="wifi-title">
<div class="card-head">
<span class="section-icon"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M2 8a16 16 0 0 1 20 0M5 12a11 11 0 0 1 14 0m-10 4a5 5 0 0 1 6 0"/><circle cx="12" cy="20" r="1"/></svg></span>
<div><h2 id="wifi-title">Wi-Fi</h2><p>Keep your frame in the loop.</p></div>
</div>
<label for="ssid">Network name</label><input id="ssid" maxlength="32" autocapitalize="off" autocomplete="off" required>
<label for="wifipw">Password <span class="badge" id="passwordSet"></span></label>
<input id="wifipw" type="password" autocomplete="new-password" maxlength="64" placeholder="Blank keeps the saved one">
<p class="help">For another network, blank means no password. The frame tries the new network for 20 seconds and keeps the old one if that fails.</p>
<button type="submit" class="secondary">Change Wi-Fi</button>
</form>

<form id="change" class="card" aria-labelledby="password-title">
<div class="card-head">
<span class="section-icon"><svg viewBox="0 0 24 24" aria-hidden="true"><rect x="5" y="10" width="14" height="11" rx="2"/><path d="M8 10V7a4 4 0 0 1 8 0v3m-4 5v2"/></svg></span>
<div><h2 id="password-title">Settings password</h2><p>A little security for your setup.</p></div>
</div>
<label for="current">Current password</label><input id="current" type="password" autocomplete="current-password" required>
<label for="next">New password</label><input id="next" type="password" autocomplete="new-password" minlength="8" maxlength="64" required>
<button class="secondary">Change password</button>
</form>

<section class="card firmware-card" aria-labelledby="firmware-title">
<div class="card-head">
<span class="section-icon"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 15V3m-4 4 4-4 4 4M4 14v5a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-5"/></svg></span>
<div><h2 id="firmware-title">Firmware</h2><p>Keep things running at their best.</p></div>
</div>
<div class="firmware-content">
<div>
<p class="help">Installed version <span id="version" class="badge"></span></p>
<p class="help">Check for the latest release, or install a file built for Stravaframe.</p>
<button id="update" class="secondary">Check for update now</button>
</div>
<form id="upload">
<label for="firmware">Or upload a firmware file (stravaframe.bin)</label>
<input id="firmware" type="file" accept=".bin" required>
<button class="secondary">Upload firmware</button>
</form>
</div>
</section>
<footer class="page-footer">
<span>Your frame. Your next adventure.</span>
<button id="logout" class="secondary">Log out</button>
</footer>
</div>
</main>

<script>
const $ = id => document.getElementById(id);
const FIELDS = ['title','sport','units','trackPeriod','dateFormat','refreshHours','clientID'];
const SECRETS = ['clientSecret'];

// The frame always stores the goal in km; keeping that value here makes switching units lossless.
let goalKm = '';
const kmPerUnit = () => $('units').value === 'mi' ? 1.609344 : 1;

function showGoal() {
  const miles = $('units').value === 'mi';
  $('goalLabel').textContent = miles ? 'Goal (miles)' : 'Goal (km)';
  $('goal').min = miles ? 0.7 : 1;
  $('goal').max = miles ? 62137 : 100000;
  $('goal').value = goalKm === '' ? '' : Math.round(goalKm / kmPerUnit() * 10) / 10;
}

$('goal').addEventListener('input', () => {
  goalKm = $('goal').value === '' ? '' : $('goal').value * kmPerUnit();
});
$('units').addEventListener('change', showGoal);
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

function say(text) {
  $('msg').textContent = text;
  $('msg').hidden = !text;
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
    if (response.status === 401 && body.error === 'Not logged in') await show();
    throw new Error(body.error || 'Request failed (' + response.status + ')');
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

async function connectStrava(data) {
  say('Connecting...');
  await api('POST', '/api/strava/code', data);
  $('finish').reset();
  $('strava').hidden = true;
  await load();
  say('Strava connected. The frame redraws in a moment.');
}

async function load() {
  hideSecrets();
  const s = await api('GET', '/api/settings');
  $('layouts').replaceChildren(...s.layouts.map(layout => {
    const label = document.createElement('label');
    const image = new Image(800, 480);
    image.src = `/preview/${layout.id}.png`;
    image.alt = '';
    const radio = document.createElement('input');
    radio.type = 'radio';
    radio.name = 'layout';
    radio.value = layout.id;
    radio.checked = layout.id === s.layout;
    label.append(image, radio, layout.name);
    return label;
  }));
  $('dateFormat').replaceChildren(...s.dateFormats.map(format => new Option(format.name, format.id)));
  for (const id of FIELDS) $(id).value = s[id];
  $('title').placeholder = s.latestActivity;
  goalKm = s.goal;
  showGoal();
  for (const id of SECRETS) $(id).value = '';
  $('ssid').value = s.ssid;
  $('wifipw').value = '';
  for (const id of ['passwordSet','clientSecretSet']) $(id).textContent = s[id] ? 'Set' : 'Not set';
  $('refreshTokenSet').textContent = s.refreshTokenSet ? 'Connected' : 'Not connected';
  $('version').textContent = s.version;
}

// Sends the layout alone, so unsaved edits in other cards stay as typed.
async function saveLayout() {
  const chosen = document.querySelector('input[name=layout]:checked');
  await api('POST', '/api/settings', {layout: chosen.value});
  say('Layout saved. The frame redraws in a moment.');
}

async function save() {
  const data = {goal: goalKm};
  for (const id of FIELDS.concat(SECRETS)) data[id] = $(id).value;
  await api('POST', '/api/settings', data);
  await load();
}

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
    await new Promise(done => setTimeout(done, 2000));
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
on('appearance', 'submit', saveLayout);
on('settings', 'submit', async () => {
  await save();
  say('Saved.');
});
on('connect', 'submit', async () => {
  await save();
  const {url} = await api('GET', '/api/strava/url');
  $('authlink').href = url;
  $('strava').hidden = false;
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

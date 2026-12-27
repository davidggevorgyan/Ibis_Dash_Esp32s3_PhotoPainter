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
body{font:16px/1.4 system-ui,sans-serif;margin:0 auto;max-width:28rem;padding:1rem;color:#111;background:#fff}
h1{font-size:1.5rem}h2{font-size:1.1rem;margin-top:2rem}
label{display:block;margin-top:.8rem;font-weight:600}
input,select,button{font:inherit;box-sizing:border-box;width:100%;padding:.6rem;margin-top:.2rem;border:1px solid #888;border-radius:6px;background:#fff;color:#111}
button{background:#c4320a;border-color:#c4320a;color:#fff;margin-top:1rem}
.s{font-weight:400;color:#666}
#msg{position:sticky;top:0;background:#fff3cd;padding:.6rem;border-radius:6px}
a{color:#c4320a}
</style>
</head>
<body>
<h1>Stravaframe</h1>
<p id="msg" hidden></p>

<form id="setup" hidden>
<p>Choose a settings password. The 6-digit code is on the frame's screen.</p>
<label for="code">Code from the screen</label>
<input id="code" inputmode="numeric" autocomplete="off" maxlength="6" required>
<label for="newpw">New password (at least 8 characters)</label>
<input id="newpw" type="password" autocomplete="new-password" minlength="8" maxlength="64" required>
<button>Set password</button>
</form>

<form id="login" hidden>
<label for="pw">Settings password</label>
<input id="pw" type="password" autocomplete="current-password" required>
<button>Log in</button>
</form>

<div id="ready" hidden>
<form id="wifi">
<h2>Wi-Fi</h2>
<label for="ssid">Network name</label><input id="ssid" maxlength="32" autocapitalize="off" autocomplete="off" required>
<label for="wifipw">Password <span class="s" id="passwordSet"></span></label>
<input id="wifipw" type="password" autocomplete="new-password" maxlength="64" placeholder="Blank keeps the saved one">
<p class="s">For another network, blank means no password. The frame tries the new network for 20 seconds and keeps the old one if that fails.</p>
<button>Change Wi-Fi</button>
</form>
<form id="settings">
<h2>Dashboard</h2>
<label for="name">Name</label><input id="name" maxlength="64">
<label for="title">Title (optional)</label><input id="title" maxlength="64">
<label for="sport">Sport</label>
<select id="sport"><option>Run</option><option>Ride</option><option>Swim</option><option>Hike</option><option>Walk</option></select>
<label for="goal">Goal (km)</label><input id="goal" type="number" min="1" max="100000" step="any" required>
<label for="trackPeriod">Tracking period</label>
<select id="trackPeriod"><option value="0">Year</option><option value="1">Month</option><option value="2">Week</option></select>
<label for="refreshHours">Refresh every (hours)</label><input id="refreshHours" type="number" min="1" max="168" required>
<button>Save</button>
</form>

<form id="connect">
<h2>Strava <span class="s" id="refreshTokenSet"></span></h2>
<label for="clientID">Client ID</label><input id="clientID" inputmode="numeric" autocomplete="off">
<label for="clientSecret">Client secret <span class="s" id="clientSecretSet"></span></label>
<input id="clientSecret" type="password" autocomplete="new-password" placeholder="Blank keeps the saved one">
<button>Connect Strava</button>
</form>
<div id="strava" hidden>
<p><a id="authlink" target="_blank" rel="noopener noreferrer">Approve on Strava</a>. You then come back here and it connects by itself.</p>
<p class="s">If that page does not open, copy its whole address and paste it here.</p>
<form id="finish">
<label for="pasted">Pasted address</label><input id="pasted" autocomplete="off" required>
<button>Finish connecting</button>
</form>
</div>

<h2>Settings password</h2>
<form id="change">
<label for="current">Current password</label><input id="current" type="password" autocomplete="current-password" required>
<label for="next">New password</label><input id="next" type="password" autocomplete="new-password" minlength="8" maxlength="64" required>
<button>Change password</button>
</form>

<h2>Firmware</h2>
<p>Version <span id="version"></span></p>
<button id="update">Check for update now</button>
<form id="upload">
<label for="firmware">Or upload a firmware file (stravaframe.bin)</label>
<input id="firmware" type="file" accept=".bin" required>
<button>Upload firmware</button>
</form>
<button id="logout">Log out</button>
</div>

<script>
const $ = id => document.getElementById(id);
const FIELDS = ['name','title','sport','goal','trackPeriod','refreshHours','clientID'];
const SECRETS = ['clientSecret'];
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
  const s = await api('GET', '/api/settings');
  for (const id of FIELDS) $(id).value = s[id];
  for (const id of SECRETS) $(id).value = '';
  $('ssid').value = s.ssid;
  $('wifipw').value = '';
  for (const id of ['passwordSet','clientSecretSet']) $(id).textContent = s[id] ? 'Set' : 'Not set';
  $('refreshTokenSet').textContent = s.refreshTokenSet ? 'Connected' : 'Not connected';
  $('version').textContent = s.version;
}

async function save() {
  const data = {};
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
  const button = $('wifi').querySelector('button');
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

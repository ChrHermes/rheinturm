#pragma once
#include <Arduino.h>

inline const char webUi[] PROGMEM = R"HTML(<!doctype html>
<html lang="de">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Rheinturm · LED-Test</title>
<style>
:root{font:16px system-ui,sans-serif;color:#eef3f8;background:#101820;color-scheme:dark}
*{box-sizing:border-box}body{margin:0;padding:24px}main{max-width:520px;margin:4vh auto}
h1{font-size:2rem;margin:8px 0}p{color:#b6c4d2;line-height:1.5}.eyebrow{color:#7ee0c3;letter-spacing:.1em;font-size:.8rem}
form{background:#1b2835;padding:24px;border:1px solid #354657;border-radius:16px;margin:24px 0}
label{display:block;margin-bottom:20px}input,select,button{font:inherit;width:100%;padding:12px;border-radius:8px;border:1px solid #526477;margin-top:8px}
input,select{background:#101820;color:#fff}button{cursor:pointer;background:#7ee0c3;color:#10271f;font-weight:700;border:0}
button:disabled{opacity:.5;cursor:wait}button:focus-visible,input:focus-visible,select:focus-visible{outline:3px solid #ffd87a;outline-offset:3px}
#stop{background:#ffb1ad;color:#40100d;margin-top:0}#status{min-height:3em}small{color:#b6c4d2;line-height:1.5;display:block}
</style>
<main>
<span class="eyebrow">NODEMCU · PL9823</span>
<h1>LED-Werkbank</h1>
<p>LED-Kette ausprobieren. Die Muster laufen auf dem Controller weiter, wenn du diese Seite schließt.</p>
<form id="settings">
<label>Anzahl der LEDs<input id="count" name="count" type="number" min="1" max="256" required value="1"></label>
<label>Leuchtmuster<select id="pattern" name="pattern">
<option value="off">Aus</option><option value="alternating">Rot / Grün im Wechsel</option>
<option value="red">Rot</option><option value="green">Grün</option><option value="blue">Blau</option>
<option value="white">Weiß</option><option value="chase">Rotes Lauflicht</option></select></label>
<label>Helligkeit in %<input id="brightness" name="brightness" type="number" min="0" max="100" required value="5"></label>
<label>Schrittdauer in ms<input id="period" name="period" type="number" min="50" max="5000" required value="500"></label>
<small>Mit 5 % beginnen. Versorgung passend zur LED-Anzahl dimensionieren; Weiß belastet sie am stärksten.</small>
<button id="apply" disabled>Anwenden</button>
</form>
<button id="stop" type="button">Alle LEDs aus</button>
<p id="status" role="status" aria-live="polite">Verbindung wird hergestellt …</p>
<small>Daten: D2 / GPIO4 · RGB · Einstellungen gelten bis zum Neustart. Danach bleiben die LEDs aus.</small>
</main>
<script>
const form = document.querySelector('#settings');
const status = document.querySelector('#status');
const apply = document.querySelector('#apply');
let revision = 0;
let mutations = Promise.resolve();
async function request(path, body) {
  const controller = new AbortController();
  const timer = setTimeout(() => controller.abort(), 5000);
  try {
    const response = await fetch(path, {method: body === undefined ? 'GET' : 'POST',
      headers: body === undefined ? {} : {'X-Led-Test': '1'}, body, signal: controller.signal, cache: 'no-store'});
    if (!response.ok) throw new Error(await response.text());
    return await response.json();
  } finally { clearTimeout(timer); }
}
function show(state) {
  for (const key of ['count', 'brightness', 'period', 'pattern']) form.elements[key].value = state[key];
  status.textContent = state.pattern === 'off' ? 'LEDs sind ausgeschaltet.' : 'Muster aktiv · ' + state.count + ' LEDs · ' + state.brightness + ' %';
}
function failed() { status.textContent = 'Keine Bestätigung vom Controller. LED-Zustand unbekannt. Verbindung prüfen und erneut versuchen.'; }
function mutate(path, body) {
  const result = mutations.then(() => request(path, body));
  mutations = result.catch(() => {});
  return result;
}
async function load() {
  const ticket = ++revision;
  try { const state = await request('/api/state'); if (ticket === revision) { show(state); apply.disabled = false; } }
  catch { if (ticket === revision) { failed(); setTimeout(() => { if (ticket === revision) load(); }, 3000); } }
}
form.addEventListener('submit', async event => {
  event.preventDefault();
  const ticket = ++revision;
  apply.disabled = true;
  try { const state = await mutate('/api/settings', new URLSearchParams(new FormData(form))); if (ticket === revision) show(state); }
  catch { if (ticket === revision) failed(); }
  finally { if (ticket === revision) apply.disabled = false; }
});
document.querySelector('#stop').addEventListener('click', async () => {
  const ticket = ++revision;
  apply.disabled = true;
  try { const state = await mutate('/api/stop', new URLSearchParams()); if (ticket === revision) show(state); }
  catch { if (ticket === revision) failed(); }
  finally { if (ticket === revision) apply.disabled = false; }
});
load();
</script>
</html>)HTML";

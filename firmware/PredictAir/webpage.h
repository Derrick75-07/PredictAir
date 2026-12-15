// The live website page (HTML + JavaScript), sent by web.ino
// Kept in a .h file so the Arduino IDE does not mistake the JavaScript for C++ functions
#pragma once

const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>PredictAir</title>
<style>
body{margin:0;font-family:system-ui,sans-serif;background:#f4f5f7;color:#1d2433}
main{max-width:460px;margin:0 auto;padding:24px 16px}
h1{font-size:18px;margin:0 0 16px;color:#5b6475;font-weight:600}
.card{background:#fff;border-radius:14px;padding:16px;margin-bottom:12px;box-shadow:0 1px 3px #0001}
#level{font-size:40px;font-weight:700}
#reason{color:#5b6475;margin-top:2px}
.bar{height:8px;background:#e8eaee;border-radius:4px;margin-top:14px;overflow:hidden}
#fill{height:100%;width:0;border-radius:4px;transition:width .5s}
.small{font-size:13px;color:#5b6475;margin-top:6px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.grid .card{margin:0}
.name{font-size:13px;color:#5b6475}
.value{font-size:26px;font-weight:600;margin-top:4px}
.unit{font-size:14px;color:#5b6475;font-weight:400}
footer{text-align:center;font-size:12px;color:#8a92a3;margin-top:16px}
</style></head><body><main>
<h1>PredictAir &middot; live air quality</h1>
<div class="card">
  <div id="level">--</div>
  <div id="reason">Connecting...</div>
  <div class="bar"><div id="fill"></div></div>
  <div class="small">Fresh air need: <b id="need">--</b> %</div>
</div>
<div class="grid">
  <div class="card"><div class="name">PM2.5 now</div><div class="value"><span id="pm">--</span> <span class="unit">&micro;g/m&sup3;</span></div></div>
  <div class="card"><div class="name">PM2.5 in 5 min</div><div class="value"><span id="soon">--</span> <span class="unit">&micro;g/m&sup3;</span></div></div>
  <div class="card"><div class="name">Temperature</div><div class="value"><span id="temp">--</span> <span class="unit">&deg;C</span></div></div>
  <div class="card"><div class="name">Humidity</div><div class="value"><span id="humid">--</span> <span class="unit">%</span></div></div>
  <div class="card"><div class="name">People</div><div class="value" id="people">--</div></div>
  <div class="card"><div class="name">Window</div><div class="value" id="window">--</div></div>
</div>
<footer id="foot">Updates every 2 seconds</footer>
</main><script>
const colors = {GOOD: '#1e9e5a', WARNING: '#e08a00', ALERT: '#d93636'};
const windows = {shut: 'Shut', half: 'Half open', open: 'Open'};
function show(id, value, decimals) {
  document.getElementById(id).textContent = value === null ? '--' : value.toFixed(decimals);
}
async function update() {
  try {
    const d = await (await fetch('/data')).json();
    const level = document.getElementById('level');
    level.textContent = d.learning ? 'LEARNING' : d.level;
    level.style.color = d.learning ? '#5b6475' : colors[d.level];
    document.getElementById('reason').textContent = d.learning ? 'Measuring the normal air in this room' : d.reason;
    document.getElementById('need').textContent = d.need;
    const fill = document.getElementById('fill');
    fill.style.width = d.need + '%';
    fill.style.background = colors[d.level];
    show('pm', d.pm25, 1);
    show('soon', d.soon, 1);
    show('temp', d.temp, 1);
    show('humid', d.humid, 0);
    document.getElementById('people').textContent = d.people ? 'In room' : 'Empty';
    document.getElementById('window').textContent = windows[d.window];
    document.getElementById('foot').textContent = (d.demo ? 'DEMO MODE (made-up readings) - ' : '') + 'Updated ' + new Date().toLocaleTimeString();
  } catch (e) {
    document.getElementById('foot').textContent = 'No connection to PredictAir';
  }
}
update();
setInterval(update, 2000);
</script></body></html>)HTML";

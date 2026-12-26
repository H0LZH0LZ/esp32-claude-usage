// Einstellungsseite des Boards: Stand der Nutzung, WLAN einrichten, Test-Daten senden.
#pragma once
#include <pgmspace.h>

static const char PAGE_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Claude Usage</title>
<style>
:root{--bg:#141413;--card:#1f1e1d;--line:#3a3936;--text:#f0eee6;--dim:#9c9a92;--acc:#d97757;--ok:#5dbb63;--warn:#e8a33d;--bad:#e5534b}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:16px/1.4 system-ui,sans-serif;padding:16px;max-width:560px;margin:auto}
h1{font-size:20px;color:var(--acc);margin:4px 0 16px}h2{font-size:15px;color:var(--dim);margin:0 0 10px;font-weight:600;text-transform:uppercase;letter-spacing:.04em}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:14px;margin-bottom:14px}
.pct{font-size:32px;font-weight:700}.bar{height:10px;background:var(--line);border-radius:5px;overflow:hidden;margin:6px 0}.bar i{display:block;height:100%;border-radius:5px}
.sub{color:var(--dim);font-size:14px}input,select,button{font:inherit;width:100%;padding:10px;border-radius:8px;border:1px solid var(--line);background:#2a2927;color:var(--text);margin:4px 0 10px}
button{background:var(--acc);border:0;color:#141413;font-weight:700;cursor:pointer}button.alt{background:#2a2927;color:var(--text);border:1px solid var(--line)}
code{background:#2a2927;padding:2px 5px;border-radius:4px;font-size:14px;word-break:break-all}
</style></head><body>
<h1>✳ Claude Usage</h1>
<div id="limits"></div>
<div class="card"><h2>Sitzung</h2><div id="extra" class="sub">–</div></div>
<div class="card"><h2>WLAN</h2>
<div id="net" class="sub">–</div><br>
<label>Netz</label><select id="ssid"><option value="">Suche …</option></select>
<input id="ssidManual" placeholder="oder Name von Hand eingeben">
<label>Passwort</label><input id="pass" type="password" placeholder="leer bei offenem Netz">
<button onclick="saveWifi()">Verbinden</button><div id="wifiMsg" class="sub"></div></div>
<div class="card"><h2>Test</h2><p class="sub">Schickt Beispielwerte ans Display, ohne Claude Code.</p>
<button class="alt" onclick="test()">Test-Daten senden</button></div>
<script>
const $=id=>document.getElementById(id);
const col=u=>u<60?'var(--ok)':u<85?'var(--warn)':'var(--bad)';
function until(t){let s=t-Date.now()/1000;if(s<60)return'gleich';const m=Math.floor(s/60),h=Math.floor(m/60),d=Math.floor(h/24);
return d?`in ${d} T ${h%24} h`:h?`in ${h} h ${m%60} min`:`in ${m} min`}
function lim(name,l){if(!l)return'';const past=l.resets_at&&l.resets_at<=Date.now()/1000,u=past?0:l.used_percentage;
const when=l.resets_at?new Date(l.resets_at*1000).toLocaleString('de-DE',{weekday:'short',hour:'2-digit',minute:'2-digit'}):'';
return`<div class="card"><h2>${name}</h2><div class="pct" style="color:${col(u)}">${Math.round(u)} %</div>
<div class="bar"><i style="width:${u}%;background:${col(u)}"></i></div><div class="sub">${past?'zurückgesetzt':when?`Reset ${when} · ${until(l.resets_at)}`:''}</div></div>`}
async function load(){try{const s=await (await fetch('/api/state')).json();
$('limits').innerHTML=s.received?lim('Session · 5 Stunden',s.five_hour)+lim('Woche · 7 Tage',s.seven_day):'<div class="card sub">Noch keine Daten von Claude Code.</div>';
const e=[];if(s.model)e.push(s.model);if(s.context_percent!=null)e.push('Kontext '+Math.round(s.context_percent)+' %');
if(s.cost_usd!=null)e.push('$'+s.cost_usd.toFixed(2));if(s.age_s!=null)e.push(s.age_s<60?'aktuell':'vor '+Math.round(s.age_s/60)+' min');
$('extra').textContent=e.join(' · ')||'–'}catch(e){}}
async function net(){try{const n=await (await fetch('/api/net')).json();
$('net').innerHTML=n.online?`Verbunden mit <b>${n.ssid}</b><br>Adresse für die Statuszeile: <code>http://${n.host}.local/update</code> oder <code>http://${n.ip}/update</code>`:'Nicht im Heimnetz'+(n.ssid?` (versuche „${n.ssid}“)`:'');}catch(e){}}
async function scan(){try{const l=await (await fetch('/api/scan')).json();l.sort((a,b)=>b.rssi-a.rssi);
$('ssid').innerHTML='<option value="">– Netz wählen –</option>'+l.map(n=>`<option>${n.ssid.replace(/</g,'&lt;')}</option>`).join('')}catch(e){$('ssid').innerHTML='<option value="">Suche fehlgeschlagen</option>'}}
async function saveWifi(){const ssid=$('ssidManual').value||$('ssid').value;if(!ssid){$('wifiMsg').textContent='Bitte ein Netz wählen.';return}
const r=await fetch('/api/wifi',{method:'POST',body:new URLSearchParams({ssid,pass:$('pass').value})});const j=await r.json();
$('wifiMsg').textContent=j.ok?'Gespeichert. Das Board verbindet sich, die neue Adresse steht gleich oben und auf dem Display (lange KEY drücken).':j.error}
async function test(){const t=Math.floor(Date.now()/1000);await fetch('/update',{method:'POST',headers:{'Content-Type':'application/json'},
body:JSON.stringify({model:{display_name:'Test'},context_window:{used_percentage:42},cost:{total_cost_usd:0.73},
rate_limits:{five_hour:{used_percentage:Math.round(Math.random()*100),resets_at:t+9900},seven_day:{used_percentage:Math.round(Math.random()*100),resets_at:t+421200}}})});load()}
load();net();scan();setInterval(load,5000);setInterval(net,10000);
</script></body></html>)HTML";

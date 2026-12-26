/* Demo: beantwortet die Anfragen der Einstellungsseite im Browser (statt src/web.cpp).
   Das Display ist echt (src/usage als WebAssembly, web/usage-view.js), alle Werte sind erfunden. */
window.DEMO = true;
(function () {
  var real = window.fetch, t0 = Date.now(), nets = ['FRITZ!Box Demo'], appass = 0, scanAt = 0, host = 'claude-usage', ntp = 'de.pool.ntp.org';
  var found = [['FRITZ!Box Demo', -52, 0], ['Werkstatt', -64, 0], ['Wohnzimmer', -71, 0], ['Gast', -83, 1]];
  var log = [], src = 2, syncAt = Date.now(), token = 1, fcode = 200, fetchAt = Date.now(), pcAt = -1, scene = 0;
  var view = window.view = new UsageView(document.getElementById('lcd'));
  function note(t) {
    var d = new Date(), z = function (n) { return String(n).padStart(2, '0'); };
    log.push(z(d.getDate()) + '.' + z(d.getMonth() + 1) + '. ' + d.toTimeString().slice(0, 8) + '  ' + t);
    log = log.slice(-40);
  }
  note('Claude-Nutzungsanzeige Demo'); note('Verbinde mit "FRITZ!Box Demo"'); note('Verbunden: http://claude-usage-1.local, http://192.168.178.57');
  note('Uhrzeit aus dem Internet erhalten'); note('Token gespeichert, das Board fragt selbst ab');
  view.ready.catch(function () { document.querySelector('.cap').textContent = 'WebAssembly?'; });

  // Beispiele für die Demo: Werte und Zustand der Abfrage
  var SCENES = [
    ['Wenig verbraucht', 'Little used', 0, 1, 200], ['Fast voll', 'Almost full', 1, 1, 200], ['Limit erreicht', 'Limit reached', 2, 1, 200],
    ['Alte Werte', 'Old values', 3, 1, -1], ['Token abgelaufen', 'Token expired', 4, 3, 401], ['Noch keine Werte', 'No values yet', 4, 0, 0],
    ['Kein WLAN', 'No Wi-Fi', 5, 0, 0]];
  var sel = document.getElementById('sceneSel');
  // In der Übersicht aller Projekte (eingebettet) nur Beispiele mit aktuellen Werten, kein Grau und keine Fehler
  var shown = window.top !== window.self ? 3 : SCENES.length;
  function play(i) {
    scene = i;
    var s = SCENES[i];
    view.sample(s[2], false);
    view.fetchState(s[3]);
    token = s[3] ? 1 : (i === 5 ? 0 : token);
    fcode = s[4];
    fetchAt = Date.now() - (i === 3 ? 40 * 60000 : 0);
    if (i === 6) { nets = []; } else if (!nets.length) { nets = ['FRITZ!Box Demo']; }
    note(i === 4 ? 'Abfrage: Token abgelehnt (HTTP 401)' : i === 3 ? 'Abfrage: keine Verbindung (connection refused)' : 'Beispiel: ' + s[0]);
  }
  window.demoText = function () {
    var en = document.documentElement.lang === 'en';
    view.ready.then(function () { view.set('lang', en ? 1 : 0); });   // Display in der Sprache der Seite
    if (sel) { for (var i = 0; i < sel.options.length; i++) { sel.options[i].text = SCENES[i][en ? 1 : 0]; } }
  };
  if (sel) {
    sel.replaceChildren.apply(sel, SCENES.slice(0, shown).map(function (s, i) { return new Option(s[0], i); }));
    sel.addEventListener('change', function () { view.ready.then(function () { play(+sel.value); }); });
  }

  function config(bad) { return { p: view.params(), host: host, ntp: ntp, bad: bad || '', zones: view.zones() }; }
  function stamp() { var d = new Date(), z = function (n) { return String(n).padStart(2, '0'); }; return d.getFullYear() + '-' + z(d.getMonth() + 1) + '-' + z(d.getDate()) + ' ' + d.toTimeString().slice(0, 8); }
  function answer(path, d) {
    var p = view.params(), k, sec = function (t) { return Math.round((Date.now() - t) / 1000); };
    if (path === '/api/config') {
      for (k in p) { if (d.has(k)) { view.set(k, +d.get(k)); } }
      if (d.has('tz')) { view.zone(view.zones()[+d.get('tz')]); }
      if (d.has('host')) { if (!/^[a-z0-9]([a-z0-9-]{0,30}[a-z0-9])?$/i.test(d.get('host'))) { return config('host'); } host = d.get('host').toLowerCase(); note('Name im Netz: ' + host + '.local'); }
      if (d.has('ntp')) { if (!/^[a-z0-9.:-]+$/i.test(d.get('ntp'))) { return config('ntp'); } ntp = d.get('ntp'); }
      return config();
    }
    if (path === '/api/defaults') { for (k in p) { if (k !== 'lang') { view.set(k, p[k][3]); } } view.zone(''); note('Einstellungen auf Standard zurückgesetzt'); return config(); }
    if (path === '/api/press') { view.press(d.get('key'), d.get('long') === '1'); return config(); }
    if (path === '/api/time') { if (d.get('force')) { src = 1; note('Uhrzeit vom Browser übernommen'); } return { r: 'ok' }; }
    if (path === '/api/reset' || path === '/api/restart') { t0 = Date.now(); note('Claude-Nutzungsanzeige Demo'); return { r: 'ok' }; }
    // Das Token selbst bleibt auch in der Demo nur ein Merker: es wird nirgends abgelegt
    if (path === '/api/token') {
      const t = (d.get('token') || '').trim();
      if (/sk-ant-ort/.test(t) && !/accessToken/.test(t)) { return { r: 'refresh' }; }
      if (/^sk-ant-api/.test(t)) { return { r: 'apikey' }; }
      token = t ? 1 : 0;
      note(token ? 'Neues Token gespeichert' : 'Token gelöscht');
      if (token) { play(0); fcode = 200; fetchAt = Date.now(); } else { view.fetchState(0); }
      return { r: 'ok' };
    }
    if (path === '/api/fetch') {
      if (!token) { return { r: 'notoken' }; }
      setTimeout(function () { play(scene > 2 ? 0 : scene); fetchAt = Date.now(); fcode = 200; }, 1500);
      return { r: 'ok' };
    }
    if (path === '/api/example') { view.sample(+d.get('kind'), true); return { r: 'ok' }; }
    if (path === '/api/status') {
      var on = nets.length > 0, age = view.age();
      return { base: host, host: host + '-1', boards: [], online: +on, ssid: nets[0] || '', ip: on ? '192.168.178.57' : '', rssi: on ? -52 : 0, ap: +!on, appass: appass, fps: view.fps || 0,
               heap: 96, psram: 7900, up: Math.round((Date.now() - t0) / 1000), night: 0, src: src, sync: src === 2 ? sec(syncAt) : -1,
               v: 'Demo', time: stamp(), age: age < 0 ? -1 : Math.round(scene === 3 ? 2400 + age : age), example: 0, pc: pcAt,
               token: token, texp: token ? Math.round(Date.now() / 1000) + 300 * 86400 : 0, fcode: token ? fcode : 0,
               flast: token && fcode ? sec(fetchAt) : -1, fok: token && fcode === 200 ? sec(fetchAt) : -1,
               fnext: token ? Math.max(0, 600 - sec(fetchAt)) : -1, nets: nets };
    }
    if (path === '/api/scan') { scanAt = Date.now(); return { running: 1 }; }
    if (path === '/api/scan?poll') {
      return Date.now() - scanAt < 1500 ? { running: 1 } : { running: 0, networks: found.map(function (f) { return { ssid: f[0], rssi: f[1], open: f[2] }; }) };
    }
    if (path === '/api/wifi') {
      var s = d.get('ssid');
      if (nets.indexOf(s) < 0) { if (nets.length >= 8) { return { r: 'full' }; } nets.push(s); }
      return { r: 'ok' };
    }
    if (path === '/api/wifi/delete') { nets = nets.filter(function (n) { return n !== d.get('ssid'); }); return { r: 'ok' }; }
    if (path === '/api/appass') { appass = d.get('pw') ? 1 : 0; return { r: 'ok' }; }
    return { r: 'notfound' };
  }
  window.fetch = function (url, opt) {
    if (String(url).indexOf('/api/') !== 0) { return real.apply(this, arguments); }
    return view.ready.then(function () {
      if (url === '/api/log') { return new Response(log.join('\n') + '\n'); }
      return new Response(JSON.stringify(answer(url, (opt && opt.body) || new URLSearchParams())), { headers: { 'Content-Type': 'application/json' } });
    });
  };
})();

/* Laufende Anzeige im Browser: src/usage aus der Firmware als WebAssembly (USAGE_WASM).
   Benutzt von Projektseite und Demo. Alle Werte sind erfunden.
     const v = new UsageView(canvas); await v.ready; v.sample(1); v.set('remain', 1); v.press('boot', false);   */
window.UsageView = function (cv) {
  var self = this, ctx = cv.getContext('2d'), ex = null, idx = {}, W = 320, H = 170;
  cv.width = W; cv.height = H;
  self.onChange = null;                      // (Schlüssel, Wert) nach einem Tastendruck
  function str(p) {
    var u = new Uint8Array(ex.memory.buffer), e = p;
    while (u[e]) { e++; }
    return new TextDecoder().decode(u.slice(p, e));
  }
  var zoneShift = 0;
  // Andere Zeitzone als die des Besuchers, '' = Ortszeit
  self.zone = function (name) {
    zoneShift = 0;
    if (!name) { return; }
    try {
      var n = new Date(), wall = function (o) { return new Date(n.toLocaleString('en-US', o)).getTime(); };
      zoneShift = wall({ timeZone: name }) - wall({});
    } catch (e) {}
  };
  function tick() {
    var d = new Date();
    ex.time(Math.floor(d.getTime() / 1000), Math.round(-d.getTimezoneOffset() * 60 + zoneShift / 1000));
  }
  self.set = function (key, v) { if (ex && key in idx) { ex.set(idx[key], v); if (key === 'rot') { cv.style.transform = +v ? 'rotate(180deg)' : ''; } } };
  self.get = function (key) { return ex.get(idx[key]); };
  self.params = function () {                // {Schlüssel: [Wert, kleinster, größter, Standard]} wie /api/config
    var o = {};
    for (var k in idx) { o[k] = [ex.get(idx[k]), ex.limit(idx[k], 0), ex.limit(idx[k], 1), ex.limit(idx[k], 2)]; }
    return o;
  };
  self.zones = function () { var a = []; for (var i = 0; i < ex.zones(); i++) { a.push(str(ex.zone(i))); } return a; };
  // Beispiele: 0 wenig, 1 fast voll, 2 Limit, 3 alte Werte, 4 noch keine Werte, 5 kein WLAN
  self.sample = function (kind, example) { if (ex) { tick(); ex.sample(kind, example ? 1 : 0, performance.now()); } };
  // Zustand der eigenen Abfrage: 0 aus, 1 ok, 2 läuft, 3 abgelaufen, 4 abgelehnt, 5 Pause, 6 offline, 7 Fehler
  self.fetchState = function (state, retry) { if (ex) { ex.fetch(state, retry || 0); } };
  self.age = function () { return ex ? ex.age(performance.now()) : -1; };
  self.press = function (key, long) {
    if (!ex) { return; }
    var p = ex.press(key === 'key' ? 1 : 0, long ? 1 : 0, performance.now());
    if (p >= 0 && self.onChange) { self.onChange(Object.keys(idx)[p], ex.get(p)); }
  };
  self.ready = Promise.resolve().then(function () {
    // snprintf bringt Verweise auf Dateifunktionen mit, die nie aufgerufen werden
    var none = function () { return 0; };
    return WebAssembly.instantiate(Uint8Array.from(atob(window.USAGE_WASM), function (c) { return c.charCodeAt(0); }),
      { wasi_snapshot_preview1: { fd_close: none, fd_seek: none, fd_write: none } });
  }).then(function (r) {
    ex = r.instance.exports;
    if (ex._initialize) { ex._initialize(); }
    for (var i = 0; i < ex.params(); i++) { idx[str(ex.key(i))] = i; }
    tick();
    ex.sample(0, 0, performance.now());
    var visible = true, frames = 0, since = performance.now();
    if (window.IntersectionObserver) {
      new IntersectionObserver(function (e) { visible = e[e.length - 1].isIntersecting; }).observe(cv);
    }
    var last = 0;
    requestAnimationFrame(function loop(t) {
      requestAnimationFrame(loop);
      if (!visible || t - last < 100) { return; }   // wie die Firmware: höchstens 10 Bilder/s
      last = t;
      tick();
      var p = ex.frame(performance.now());
      if (p) { frames++; ctx.putImageData(new ImageData(new Uint8ClampedArray(ex.memory.buffer, p, W * H * 4), W, H), 0, 0); }
      if (t - since > 5000) { self.fps = frames * 1000 / (t - since); frames = 0; since = t; }
      // Beleuchtung nachahmen, aber so, dass auch die dunkelste Stufe erkennbar bleibt
      var b = 0.25 + 0.75 * Math.sqrt(ex.backlight() / 100);
      if (b !== self.light) { self.light = b; cv.style.filter = b > 0.99 ? '' : 'brightness(' + b.toFixed(3) + ')'; }
    });
    return self;
  });
};

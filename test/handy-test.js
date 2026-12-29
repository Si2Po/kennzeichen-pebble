/* Test für den Handy-Teil ohne Uhr: node test/handy-test.js */
var path = require('path'), vm = require('vm'), SRC = path.join(__dirname, '..', 'src', 'pkjs'), fehler = 0;
function ok(b, t) { console.log((b ? '  ✓ ' : '  ✗ ') + t); if (!b) fehler++; }
function warte(ms) { return new Promise(function (r) { setTimeout(r, ms); }); }
var H = {}, raus = [], url = '', speicher = {};
global.localStorage = { getItem: function (k) { return speicher[k] || null; }, setItem: function (k, v) { speicher[k] = String(v); } };
global.Pebble = { addEventListener: function (n, f) { H[n] = f; }, openURL: function (u) { url = u; },
  sendAppMessage: function (m, gut) { raus.push(m); setTimeout(gut, 0); } };
require(path.join(SRC, 'index.js'));
function eintrag(l, c, f, z) {
  var b = new Array(16).fill(0), i;
  for (i = 0; i < l.length; i++) b[i] = l.charCodeAt(i);
  for (i = 0; i < c.length; i++) b[4 + i] = c.charCodeAt(i);
  b[10] = f; for (i = 0; i < 4; i++) b[12 + i] = Math.floor(z / Math.pow(256, i)) % 256;
  return b;
}
// Seite im nachgebauten Browser laufen lassen
function browser(u) {
  var html = decodeURIComponent(u.slice(u.indexOf(',') + 1)), ids = {}, ort = { href: 'data:x?return_to=http%3A%2F%2Fx%2F%3F' };
  function El(t) { return { t: t, kinder: [], style: {}, appendChild: function (k) { this.kinder.push(k); }, set innerHTML(v) { this.kinder = []; } }; }
  var dok = { getElementById: function (i) { return ids[i] || (ids[i] = El(i)); }, createElement: El };
  dok.getElementById('land').value = (html.match(/value="(\w+)" selected>[^<]*\(/) || [])[1];
  dok.getElementById('ton').checked = /id="ton" checked/.test(html);
  dok.getElementById('ein').value = /value="1" selected>Tastatur/.test(html) ? '1' : '0';
  vm.runInNewContext(html.match(/<script>([\s\S]*)<\/script>/)[1], { document: dok, location: ort, Date: Date, JSON: JSON, decodeURIComponent: decodeURIComponent, encodeURIComponent: encodeURIComponent });
  return { html: html, id: dok.getElementById, ort: ort };
}
(async function () {
  H.ready(); await warte(10);
  ok(raus.length === 1 && raus[0].Cmd === 1, 'fragt die Uhr beim Start');
  var alle = [], i; alle.push(['D', 'KuN', 0], ['A', 'GU', 1], ['PL', '', 0]); for (i = 0; i < 15; i++) alle.push(['F', String(10 + i), 0]);
  var zeit = 1798570000, bytes = alle.map(function (a, n) { return eintrag(a[0], a[1], a[2], zeit + n); });
  function teil(ab) { return { payload: { Cmd: 1, Anz: 18, Ab: ab, Daten: [].concat.apply([], bytes.slice(ab, ab + 15)), Land: 'A', Ton: 0, Tastatur: 1 } }; }
  H.showConfiguration(); ok(!url, 'wartet auf die Uhr, wenn noch nichts da ist');
  H.appmessage(teil(0)); H.appmessage(teil(15));
  ok(url.indexOf('data:text/html') === 0, 'öffnet, sobald die ganze Liste da ist');
  var b = browser(url), z = b.id('ls').kinder;
  ok(z.length === 18 && b.id('n').textContent === '17 offen, 1 fertig', 'zeigt 18 Einträge und die Zahlen');
  ok(z[17].kinder[1].kinder[0].textContent === 'D  KÜN' && /Hohenlohekreis, Baden-Württemberg/.test(z[17].kinder[1].kinder[1].textContent), 'Umlaut, Kreis und Bundesland');
  ok(b.id('land').value === 'A' && b.id('ein').value === '1' && b.id('ton').checked === false, 'Einstellungen der Uhr vorausgewählt');
  b.id('w').onclick(); ok(b.id('ls').kinder.length === 17, 'Fertige löschen nimmt den Eintrag aus der Liste');
  var h = b.id('ls').kinder[16].kinder[0]; h.checked = true; h.onchange();
  b.id('land').value = 'CH'; b.id('ton').checked = true; b.id('s').onclick();
  raus = []; H.webviewclosed({ response: b.ort.href.split('?')[1] }); await warte(60);
  ok(raus[0].Cmd === 2 && raus[0].Land === 'CH' && raus[0].Ton === 1 && raus[0].Tastatur === 1, 'schickt die Einstellungen');
  ok(raus[1].Cmd === 3 && raus[1].Daten.length === 32, 'schickt nur die zwei geänderten Einträge');
  var d = raus[1].Daten, t = String.fromCharCode.apply(null, d.slice(0, 32)).replace(/\0/g, '');
  ok(d[10] === 2 && d[26] === 1 && t.indexOf('AGU') === 0 && t.indexOf('DKuN') > 0, 'gelöscht = 2, abgehakt = 1');
  ok(raus[2].Cmd === 1, 'holt danach den neuen Stand');
  raus = []; H.webviewclosed({ response: 'CANCELLED' }); H.webviewclosed({}); await warte(10); ok(!raus.length, 'Abbrechen ändert nichts');
  H.appmessage({ payload: { Cmd: 1, Anz: 0, Ab: 0, Land: 'D', Ton: 1, Tastatur: 0 } }); H.showConfiguration();
  ok(browser(url).id('n').textContent === 'Noch nichts gesammelt.', 'leere Liste');
  console.log(fehler ? fehler + ' Fehler' : 'Alles in Ordnung'); process.exit(fehler ? 1 : 0);
})();

/* Handy-Teil: Einstellungsseite (Zahnrad in der Pebble-App). Braucht kein Internet.
   Nachrichten:
   Uhr -> Handy  Cmd 1 STAND:  Anz (alle Einträge), Ab (Nummer des ersten), Daten (Einträge), Land, Ton, Tastatur
   Handy -> Uhr  Cmd 1 HOLEN:  Uhr schickt den STAND
                 Cmd 2 SETZEN: Land, Ton, Tastatur
                 Cmd 3 LISTE:  Daten; statt "fertig" steht 0 = offen, 1 = fertig, 2 = löschen
   Ein Eintrag hat 16 Bytes wie in main.c: land[4], code[6], fertig, frei, zeit (Sekunden, u32).
   Altes JavaScript benutzen (var, function), nicht jede Pebble-App kann mehr. */
var E = require('./einstellungen');
var JE = 15;               // Einträge je Nachricht
var S = { frisch: false, neu: [], warten: null };

function merke(o) { localStorage.setItem('stand', JSON.stringify(o)); }
function stand() {
  try { return JSON.parse(localStorage.getItem('stand')) || {}; } catch (e) { return {}; }
}
function text(b, ab, n) {
  var s = '';
  for (var i = ab; i < ab + n && b[i]; i++) s += String.fromCharCode(b[i]);
  return s;
}
function lesen(b) {
  var aus = [];
  for (var i = 0; i + 16 <= b.length; i += 16) {
    aus.push({ l: text(b, i, 4), c: text(b, i + 4, 6), f: b[i + 10] ? 1 : 0,
      z: b[i + 12] + b[i + 13] * 256 + b[i + 14] * 65536 + b[i + 15] * 16777216 });
  }
  return aus;
}
function schreiben(e) {
  var b = [], i;
  for (i = 0; i < 4; i++) b.push(i < 3 && e.l.charCodeAt(i) || 0);
  for (i = 0; i < 6; i++) b.push(i < 5 && e.c.charCodeAt(i) || 0);
  return b.concat([e.f, 0, 0, 0, 0, 0]);
}

// Nachrichten nacheinander schicken, bei Fehlern noch zweimal versuchen
var schlange = [], laeuft = false;
function sende(m) { schlange.push({ m: m, n: 0 }); weiter(); }
function weiter() {
  if (laeuft || !schlange.length) return;
  laeuft = true;
  var x = schlange[0];
  Pebble.sendAppMessage(x.m, function () { schlange.shift(); laeuft = false; weiter(); }, function () {
    laeuft = false;
    if (++x.n >= 3) schlange.shift();
    setTimeout(weiter, 300);
  });
}

function stumm() {  // Pebble Round 2 (gabbro) hat keinen Lautsprecher
  try { return Pebble.getActiveWatchInfo().platform === 'gabbro'; } catch (e) { return false; }
}
function oeffnen() {
  if (S.warten) { clearTimeout(S.warten); S.warten = null; }
  Pebble.openURL(E.seite(stand(), S.frisch, stumm()));
}

Pebble.addEventListener('ready', function () { sende({ Cmd: 1 }); });

Pebble.addEventListener('appmessage', function (e) {
  var p = e.payload || {};
  if (p.Cmd !== 1) return;
  if (!p.Ab) S.neu = [];
  if (p.Ab !== S.neu.length) return;  // Teil verpasst: beim nächsten STAND von vorn
  S.neu = S.neu.concat(lesen(p.Daten || []));
  if (S.neu.length < p.Anz) return;
  merke({ land: p.Land, ton: p.Ton, tastatur: p.Tastatur, liste: S.neu });
  S.frisch = true;
  if (S.warten) oeffnen();
});

Pebble.addEventListener('showConfiguration', function () {
  if (S.frisch) { oeffnen(); return; }
  S.warten = setTimeout(oeffnen, 2000);  // Uhr startet gerade erst: kurz auf ihre Liste warten
});

Pebble.addEventListener('webviewclosed', function (e) {
  var r = E.antwort(e && e.response);
  if (!r) return;
  sende({ Cmd: 2, Land: r.land, Ton: r.ton ? 1 : 0, Tastatur: r.tastatur ? 1 : 0 });
  for (var i = 0; i < r.liste.length; i += JE) {
    var b = [];
    r.liste.slice(i, i + JE).forEach(function (x) { b = b.concat(schreiben(x)); });
    sende({ Cmd: 3, Daten: b });
  }
  sende({ Cmd: 1 });
});

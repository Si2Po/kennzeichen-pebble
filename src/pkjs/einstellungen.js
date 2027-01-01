/* Einstellungsseite als data:-Adresse (nichts liegt im Internet, kein Zusatzpaket).
   Zurück zur Pebble-App über return_to bzw. pebblejs://close#. Das "<!--" am Ende schluckt, was die Pebble-App anhängt.
   Antwort: { land, ton, tastatur, liste: [{ l, c, f }] } mit f 0 = offen, 1 = fertig, 2 = löschen (nur Geändertes) */
var D = require('./daten');

var UMLAUT = { a: 'Ä', o: 'Ö', u: 'Ü' };
function zeige(c) { return c.replace(/[aou]/g, function (x) { return UMLAUT[x]; }); }
function esc(s) { return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/"/g, '&quot;'); }

// Skript der Seite. L = Einträge, neueste zuerst: { l, c, f, z, t (Anzeige), o (Ort) }
var SKRIPT = [
  'function el(t,k,x){var e=document.createElement(t);if(k)e.className=k;if(x)e.textContent=x;return e}',
  'function gid(i){return document.getElementById(i)}',
  'function zwei(n){return(n<10?"0":"")+n}',
  'L.forEach(function(x){x.a=x.f});',
  'function malen(){',
  '  var b=gid("ls"),offen=0,fertig=0;b.innerHTML="";',
  '  L.forEach(function(x){',
  '    if(x.f===2)return;if(x.f)fertig++;else offen++;',
  '    var d=new Date(x.z*1000),r=el("label","row"+(x.f?" ok":"")),h=el("input"),m=el("span","nm");',
  '    h.type="checkbox";h.checked=!!x.f;h.onchange=function(){x.f=h.checked?1:0;malen()};',
  '    m.appendChild(el("b","",x.t));',
  '    m.appendChild(el("small","",zwei(d.getDate())+"."+zwei(d.getMonth()+1)+"."+d.getFullYear()+(x.o?" · "+x.o:"")));',
  '    r.appendChild(h);r.appendChild(m);b.appendChild(r);',
  '  });',
  '  gid("n").textContent=offen+fertig?offen+" offen, "+fertig+" fertig":"Noch nichts gesammelt.";',
  '  gid("w").style.display=fertig?"block":"none";',
  '}',
  'gid("w").onclick=function(){L.forEach(function(x){if(x.f===1)x.f=2});malen()};',
  'gid("s").onclick=function(){',
  '  var m=location.href.match(/[?&]return_to=([^&#]*)/),to=m?decodeURIComponent(m[1]):"pebblejs://close#";',
  '  var o={land:gid("land").value,ton:gid("ton").checked,tastatur:gid("ein").value==="1",liste:[]};',
  '  L.forEach(function(x){if(x.f!==x.a)o.liste.push({l:x.l,c:x.c,f:x.f})});',
  '  location.href=to+encodeURIComponent(JSON.stringify(o));',
  '};',
  'malen();'
].join('\n');

var HILFE = [
  ['Oben', 'anderer Vorschlag, bei der Tastatur ABC/123'], ['Oben lang', 'Land ändern'],
  ['Mitte', 'OK, speichern'], ['Mitte lang', 'eingegebenes Land als Standard merken'],
  ['Unten', 'wechselt zwischen Standardland und den letzten Ländern'], ['Unten lang', 'Liste'],
  ['Zurück', 'letztes Zeichen löschen, sonst beenden'],
  ['Blaues Feld antippen', 'Land ändern. Gleich danach OK: zurück zum Standardland'],
  ['Weißes Schild antippen', 'zwischen Zeichnen und Tastatur wechseln']
];

function seite(st, frisch, stumm) {
  var liste = (st.liste || []).slice().reverse().map(function (x) {
    var ort = x.l === 'D' && D.orte[x.c] ? D.orte[x.c].split('|') : null;
    return { l: x.l, c: x.c, f: x.f, z: x.z, t: x.l + '  ' + (x.c ? zeige(x.c) : '(nur Land)'), o: ort ? ort[0] + ', ' + ort[1] : '' };
  });
  var laender = D.laender.map(function (l) {
    return '<option value="' + l[0] + '"' + (l[0] === (st.land || 'D') ? ' selected' : '') + '>' + esc(l[1]) + ' (' + l[0] + ')</option>';
  }).join('');
  var hilfe = HILFE.map(function (h) { return '<dt>' + h[0] + '</dt><dd>' + h[1] + '</dd>'; }).join('');
  var html = '<!doctype html><html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Kennzeichensammler</title><style>' +
    'body{font:17px/1.4 -apple-system,system-ui,sans-serif;margin:0;padding:20px 16px 110px;background:#f3f5f8;color:#171b21}' +
    'h1{font-size:24px;margin:0 0 6px}h2{font-size:18px;margin:28px 0 8px}p{margin:0 0 12px}.sub,small,dd{color:#5a6472}' +
    '.row,.box{display:flex;align-items:center;gap:14px;background:#fff;border-radius:12px;padding:12px 14px;margin-bottom:8px}' +
    '.row input,.box input{width:24px;height:24px;margin:0;flex:none;accent-color:#05a}.nm{flex:1;min-width:0;overflow-wrap:anywhere}.nm b{display:block;font-size:19px;white-space:pre-wrap}' +
    '.ok b{text-decoration:line-through;opacity:.55}small{font-size:15px}.box label{flex:1}' +
    'select{font:17px system-ui,sans-serif;max-width:60%;padding:8px;border:1px solid #c3cad4;border-radius:8px;background:#fff;color:inherit}' +
    'button{font:600 17px system-ui,sans-serif;border-radius:12px;padding:14px;width:100%;border:0}#w{background:transparent;color:#b3261e}' +
    '.fuss{position:fixed;left:0;right:0;bottom:0;padding:12px 16px 24px;background:#f3f5f8;border-top:1px solid #d5dbe3}#s{background:#05a;color:#fff}' +
    'dl{background:#fff;border-radius:12px;padding:12px 14px;margin:0}dt{font-weight:600}dd{margin:0 0 10px}dd:last-child{margin:0}' +
    '@media(prefers-color-scheme:dark){body,.fuss{background:#101317;color:#e7ebf0}.row,.box,dl,select{background:#1c2129}select,.fuss{border-color:#39424f}.sub,small,dd{color:#9ba6b5}#w{color:#ff8a80}.row input,.box input{accent-color:#6ab0ff}}' +
    '</style></head><body><h1>Kennzeichensammler</h1>' +
    (frisch ? '' : '<p class="sub">Die Uhr hat noch nicht geantwortet. Du siehst den letzten bekannten Stand.</p>') +
    '<h2>Gesammelt</h2><p class="sub" id="n"></p><div id="ls"></div><button type="button" id="w">Fertige löschen</button>' +
    '<h2>Einstellungen</h2>' +
    '<div class="box"><label for="land">Standardland</label><select id="land">' + laender + '</select></div>' +
    '<div class="box"><label for="ein">Eingabe</label><select id="ein"><option value="0">Zeichnen</option><option value="1"' + (st.tastatur ? ' selected' : '') + '>Tastatur</option></select></div>' +
    '<div class="box"' + (stumm ? ' style="display:none"' : '') + '><label for="ton">Buchstaben vorlesen</label><input type="checkbox" id="ton"' + (st.ton === 0 ? '' : ' checked') + '></div>' +
    '<h2>Tasten auf der Uhr</h2><dl>' + hilfe + '</dl>' +
    '<div class="fuss"><button type="button" id="s">Speichern</button></div>' +
    '<script>var L=' + JSON.stringify(liste).replace(/</g, '\\u003c') + ';\n' + SKRIPT + '</script></body></html><!--';
  return 'data:text/html;charset=utf-8,' + encodeURIComponent(html);
}

// Antwort der Seite lesen, null = abgebrochen
function antwort(roh) {
  if (!roh) return null;
  var v = [roh];
  try { v.push(decodeURIComponent(roh)); } catch (e) { /* schon entschlüsselt */ }
  for (var i = 0; i < v.length; i++) {
    try { var r = JSON.parse(v[i]); if (r && r.land && Array.isArray(r.liste)) return r; } catch (e) { /* nächster Versuch */ }
  }
  return null;
}
module.exports = { seite: seite, antwort: antwort };

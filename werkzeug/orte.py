"""Baut resources/orte.bin aus werkzeug/kennzeichen-de.tsv. Aufruf im Projektordner: python3 werkzeug/orte.py
Aufbau: Anzahl (u16), dann je Kürzel sortiert 3 Zeichen + Länge (u8) + Beginn des Textes (u16), dann Texte "Kreis\\nBundesland".
Umlaute heißen in der App a, o, u."""
import struct
t = {}
for z in open('werkzeug/kennzeichen-de.tsv', encoding='utf8'):
    if z.strip() and z[0] != '#':
        c, n, l = z.rstrip('\n').split('\t'); t[c.translate(str.maketrans('ÄÖÜ', 'aou'))] = (n + '\n' + l).encode()
blob, wo, ix = b'', {}, b''
for c in sorted(t):
    x = t[c]; assert len(x) < 160 and len(c) <= 3, (c, x)
    if x not in wo: wo[x] = len(blob); blob += x
    ix += struct.pack('<3sBH', c.encode(), len(x), wo[x])
open('resources/orte.bin', 'wb').write(struct.pack('<H', len(t)) + ix + blob)
print(len(t), 'Kürzel,', 2 + len(ix) + len(blob), 'Bytes, längster Text', max(map(len, t.values())))

# Dieselben Daten für die Einstellungsseite am Handy, dazu die Länder aus main.c
import json, re
c = open('src/c/main.c', encoding='utf8').read()
c = c[c.index('LAENDER[] = {'):c.index('// andere Schreibweise')]
laender = [[k, n] for k, n in re.findall(r'\{"(\w+)", "([^"]+)", \'\w\'\}', c) if k not in ('DE', 'GB')]
orte = {k: v.decode().replace('\n', '|') for k, v in t.items()}
open('src/pkjs/daten.js', 'w', encoding='utf8').write('/* Erzeugt von werkzeug/orte.py, nicht von Hand ändern. */\nmodule.exports = {\n  laender: '
    + json.dumps(laender, ensure_ascii=False) + ',\n  orte: ' + json.dumps(orte, ensure_ascii=False, separators=(',', ':')) + '\n};\n')
print(len(laender), 'Länder')

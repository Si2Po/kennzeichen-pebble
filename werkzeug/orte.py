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

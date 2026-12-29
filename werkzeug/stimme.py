"""Baut resources/stimme.bin und src/c/stimme_daten.h: jeder Buchstabe gesprochen (16 kHz, 4-Bit-ADPCM).
Braucht: pip install piper-tts pillow, dazu die Stimme de_DE-thorsten-medium (CC0).
Aufruf im Projektordner: python werkzeug/stimme.py <Pfad zur .onnx-Datei>"""
import sys, wave, io, numpy as np
from piper_tts import PiperVoice
TEXTE = [(c, c + '.') for c in 'ABCDEFGHIJKLMNOPQRSTUVWX'] + [('Y', 'Ypsilon.'), ('Z', 'Zett.'), ('a', 'Ä.'), ('o', 'Ö.'), ('u', 'Ü.')]
TEXTE += list(zip('0123456789', ['Null.', 'Eins.', 'Zwei.', 'Drei.', 'Vier.', 'Fünf.', 'Sechs.', 'Sieben.', 'Acht.', 'Neun.'])) + [('+', 'Gespeichert.')]
STEP = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8]
def adpcm(pcm):
    aus, v, i = bytearray(), 0, 0
    for n, s in enumerate(pcm):
        st = STEP[i]; d = int(s) - v; c = 8 if d < 0 else 0; d = abs(d); vd = st >> 3
        if d >= st: c |= 4; d -= st; vd += st
        if d >= st >> 1: c |= 2; d -= st >> 1; vd += st >> 1
        if d >= st >> 2: c |= 1; vd += st >> 2
        v = max(-32768, min(32767, v - vd if c & 8 else v + vd)); i = max(0, min(88, i + IDX[c & 7]))
        if n & 1: aus[-1] |= c << 4
        else: aus.append(c)
    return bytes(aus)
stimme = PiperVoice.load(sys.argv[1]); blob = b''; zeilen = []
for z, text in TEXTE:
    b = io.BytesIO()
    with wave.open(b, 'wb') as w: stimme.synthesize_wav(text, w)
    b.seek(0)
    with wave.open(b) as w: rate = w.getframerate(); x = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(float)
    t = np.arange(int(len(x) * 16000 / rate)) * rate / 16000
    x = np.interp(t, np.arange(len(x)), np.convolve(x, [.1, .8, .1], 'same'))
    laut = np.where(np.abs(x) > np.abs(x).max() * .01)[0]; x = x[max(0, laut[0] - 320):laut[-1] + 640]
    x[-320:] *= np.linspace(1, 0, 320); x = (x / np.abs(x).max() * 29000).astype(int)
    d = adpcm(x); zeilen.append("  {'%s', %d, %d}," % (z, len(blob), len(d))); blob += d
    print(z, round(len(x) / 16000, 2), end=' | ')
open('resources/stimme.bin', 'wb').write(blob)
open('src/c/stimme_daten.h', 'w').write('// Von werkzeug/stimme.py erzeugt: Zeichen, Beginn und Länge in stimme.bin\nstatic const struct { char z; uint32_t ab, lang; } CLIPS[] = {\n' + '\n'.join(zeilen) + '\n};\n')
print('\ngesamt', len(blob))

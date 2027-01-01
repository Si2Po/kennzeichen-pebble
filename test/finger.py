"""Bedient die App im Emulator mit einem "Finger". Vorher: pebble install --emulator emery --vnc
Aufruf im Projektordner: python3 test/finger.py <Bilderordner> z=KO  tipp=100,20  k=select  lang=up  warte=2  bild=name"""
import os, re, socket, struct, subprocess, sys, time
U = os.environ.get('UHR', 'emery')  # UHR=gabbro für die Pebble Round 2
BR, HO, LX, LY = (260, 260, 85, 102) if U == 'gabbro' else (200, 228, 50, 92)  # Bildschirm, Ecke der Zeichnung
F = {}
for z, f in re.findall(r"\{'(.)', \"([^\"]+)\"\}", open('src/c/erkennung.c').read()): F.setdefault(z, f)
s = socket.create_connection(('127.0.0.1', 5901)); s.settimeout(5)
def rx(n):
    b = b''
    while len(b) < n: b += s.recv(n - len(b))
    return b
rx(12); s.sendall(b'RFB 003.008\n'); rx(rx(1)[0]); s.sendall(b'\1'); rx(4); s.sendall(b'\1')
w, h = struct.unpack('>HH', rx(4)); rx(16); rx(struct.unpack('>I', rx(4))[0])
s.sendall(struct.pack('>BxH2i', 2, 2, 0, -257))  # wichtig: sonst kommen alle Berührungen bei 0,0 an
def p(b, x, y): s.sendall(struct.pack('>BBHH', 5, b, round(x * w / BR), round(y * h / HO))); time.sleep(.012)
def zeichne(z):
    for st in F[z.upper()].split('|') + (['30,-22 32,-21', '65,-22 67,-21'] if z in 'aou' else []):
        q = [(LX + int(x) * .9, LY + int(y) * .95) for x, y in (a.split(',') for a in st.split())]
        p(0, *q[0]); p(1, *q[0])
        for a, b in zip(q, q[1:]):
            m = max(2, int(max(abs(a[0] - b[0]), abs(a[1] - b[1])) / 6))
            for i in range(1, m + 1): p(1, a[0] + (b[0] - a[0]) * i / m, a[1] + (b[1] - a[1]) * i / m)
        p(0, *q[-1]); time.sleep(.08)
def peb(*a): subprocess.run(['pebble', a[0], '--emulator', U, '--vnc', *a[1:]], capture_output=True)
for a in sys.argv[2:]:
    t, _, v = a.partition('=')
    if t == 'z':
        for c in v: zeichne(c); time.sleep(1.1)
    elif t == 'tipp': x, y = map(int, v.split(',')); p(0, x, y); p(1, x, y); time.sleep(.05); p(1, x + 2, y); time.sleep(.05); p(1, x, y); time.sleep(.05); p(0, x, y); time.sleep(.25)
    elif t == 'bild': time.sleep(.2); peb('screenshot', '--no-open', f'{sys.argv[1]}/{v}.png')
    elif t == 'k': peb('emu-button', 'click', v); time.sleep(.3)
    elif t == 'lang': peb('emu-button', 'click', v, '--duration', '900'); time.sleep(.4)
    elif t == 'halten':  # letzten Strich nicht loslassen (für Bilder), danach los=
        q = [(LX + int(x) * .9, LY + int(y) * .95) for x, y in (a.split(',') for a in F[v].split('|')[-1].split())]
        p(0, *q[0]); p(1, *q[0])
        for a, b in zip(q, q[1:]):
            for i in range(1, 13): p(1, a[0] + (b[0] - a[0]) * i / 12, a[1] + (b[1] - a[1]) * i / 12)
        ende = q[-1]
    elif t == 'los': p(0, *ende); time.sleep(1.1)
    elif t == 'warte': time.sleep(float(v))

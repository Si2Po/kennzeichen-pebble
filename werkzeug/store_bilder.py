"""Symbole und Titelbild für den Store. Aufruf im Projektordner:
uv run --no-project --with pillow python werkzeug/store_bilder.py ../kennzeichen-store"""
import sys
from PIL import Image, ImageDraw, ImageFont
D = sys.argv[1]; X = 4; FD = '/usr/share/fonts/truetype/'
SCHRIFT = FD + 'roboto/unhinted/RobotoCondensed-Bold.ttf'; TEXT = FD + 'inter-zorin-os/Inter-Bold.ttf'
BLAU, NACHT = (0, 85, 170), (20, 26, 36)
def schild(d, x, y, b, h, text, land, rand):
    d.rounded_rectangle((x, y, x + b, y + h), h * .16, fill=(0, 0, 0))
    d.rounded_rectangle((x + rand, y + rand, x + b - rand, y + h - rand), h * .12, fill='white')
    s = h * .42
    d.rounded_rectangle((x + rand, y + rand, x + rand + s, y + h - rand), h * .12, fill=BLAU, corners=(True, False, False, True))
    if land: d.text((x + rand + s / 2, y + h * .72), land, font=ImageFont.truetype(SCHRIFT, int(h * .32)), fill='white', anchor='mm')
    f = int(h * .8)
    while ImageFont.truetype(SCHRIFT, f).getlength(text) > b - s - 2 * rand - h * .2: f -= 1
    d.text((x + rand + s + (b - s - 2 * rand) / 2, y + h * .51), text, font=ImageFont.truetype(SCHRIFT, f), fill='black', anchor='mm')
def symbol(n):
    g = n * X; i = Image.new('RGB', (g, g), (255, 196, 0)); d = ImageDraw.Draw(i)
    schild(d, g * .05, g * .31, g * .9, g * .38, 'B EE 5', 'D' if n > 60 else '', max(X, g * .018))
    i.resize((n, n), Image.LANCZOS).save(f'{D}/icon-{n}.png')
for n in (144, 80, 48): symbol(n)
b, h = 720 * X, 320 * X
i = Image.new('RGB', (b, h), NACHT); d = ImageDraw.Draw(i)
schild(d, 36 * X, 58 * X, 300 * X, 78 * X, 'B EE 5', 'D', 3 * X)
d.text((36 * X, 168 * X), 'Kennzeichensammler', font=ImageFont.truetype(TEXT, 28 * X), fill='white')
d.text((36 * X, 220 * X), 'Zeichnen oder tippen.\nSpäter abhaken.', font=ImageFont.truetype(TEXT, 21 * X), fill=(255, 196, 0), spacing=8 * X)
for k, (n, x) in enumerate((('1-zeichnen', 372), ('3-tastatur', 542))):
    w = 150; hh = 171; y = 74
    d.rounded_rectangle(((x - 7) * X, (y - 7) * X, (x + w + 7) * X, (y + hh + 7) * X), 14 * X, fill=(90, 98, 112))
    i.paste(Image.open(f'{D}/screenshots/{n}.png').convert('RGB').resize((w * X, hh * X), Image.LANCZOS), (x * X, y * X))
i.resize((720, 320), Image.LANCZOS).save(f'{D}/titelbild-720x320.png')
o = Image.new('RGB', (740, 540), 'grey'); o.paste(Image.open(f'{D}/titelbild-720x320.png'), (10, 10)); x = 10
for n in (144, 80, 48): o.paste(Image.open(f'{D}/icon-{n}.png'), (x, 340)); x += n + 10
for n in ('4-liste', '5-land'): o.paste(Image.open(f'{D}/screenshots/{n}.png').convert('RGB').resize((170, 194)), (x, 340)); x += 180
o.save(sys.argv[2]) if len(sys.argv) > 2 else None

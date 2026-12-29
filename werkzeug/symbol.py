"""Zeichnet resources/images/menu_icon.png: einzeiliges Kennzeichen mit winziger Schrift "B EE 5".
Aufruf im Projektordner: uv run --no-project --with pillow python werkzeug/symbol.py [Vorschau.png]"""
import sys
from PIL import Image, ImageDraw
K, W, B = (0, 0, 0, 255), (255, 255, 255, 255), (0, 85, 170, 255)
i = Image.new('RGBA', (25, 25), (0, 0, 0, 0)); d = ImageDraw.Draw(i)
d.rounded_rectangle((0, 7, 24, 17), 2, fill=K); d.rectangle((1, 8, 23, 16), fill=W); d.rectangle((1, 8, 4, 16), fill=B)
Z = {'B': '110101110101110', 'E': '111100110100111', '5': '111100111001111'}  # je 3 x 5 Punkte
for c, x in (('B', 6), ('E', 11), ('E', 15), ('5', 20)):
    for n, p in enumerate(Z[c]):
        if p == '1': i.putpixel((x + n % 3, 10 + n // 3), K)
i.save('resources/images/menu_icon.png')
if len(sys.argv) > 1:
    o = Image.new('RGB', (620, 300), 'white'); o.paste(B[:3], (310, 0, 620, 300)); g = i.resize((250, 250), 0)
    o.paste(g, (25, 25), g); o.paste(g, (335, 25), g); o.save(sys.argv[1])

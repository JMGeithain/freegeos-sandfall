#!/usr/bin/env python3
"""Programmsymbol von Sandfall: dunkles Feld im Holzrahmen, darin
Sandberge in Farbbaendern, unten ein gruenes Band von Wand zu Wand,
die rote Linie und eine gelbe T-Form, die gerade faellt. Wie das
Symbol der GeoWorks-1-Fassung, in den 16 GEOS-Farben.

Erzeugt Sandfall/sicon.goh (gross 64x40, normal 48x30, klein 32x20,
Werkzeug 15x15 - alle 4 Bit mit Maske), icon/sandfall-64x40.pcx zum
Nachbearbeiten im Icon-Editor und icon/vorschau.png.
Aufruf:  python3 make_icon.py"""
import os
from PIL import Image

here = os.path.dirname(os.path.abspath(__file__))
GEOS = [(0,0,0),(0,0,170),(0,170,0),(0,170,170),(170,0,0),(170,0,170),(170,85,0),
        (170,170,170),(85,85,85),(85,85,255),(85,255,85),(85,255,255),(255,85,85),
        (255,85,255),(255,255,85),(255,255,255)]
T = -1                       # durchsichtig
BLACK, GREEN, BROWN, LBLUE, LGREEN, LRED, YELLOW = 0, 2, 6, 9, 10, 12, 14


def rect(img, x0, y0, x1, y1, c):
    H, W = len(img), len(img[0])
    for y in range(max(0, y0), min(H, y1)):
        for x in range(max(0, x0), min(W, x1)):
            img[y][x] = c


def icon(W, H):
    """Zeichnung auf W x H, Masse relativ zur Vorlage 64 x 40"""
    img = [[T] * W for _ in range(H)]
    sx, sy = W / 64.0, H / 40.0
    fr = 2 if W >= 32 else 1
    rect(img, 0, 0, W, H, BROWN)
    rect(img, fr, fr, W - fr, H - fr, BLACK)
    # Berge: Hoehe der Oberflaeche je Spalte, darunter Farbbaender
    band = max(1, round(3 * sy))
    for x in range(fr, W - fr):
        u = x / sx
        top = int((21 + 10 * abs(((u - 2) % 36) - 18) / 18 - (6 if u > 40 else 0)) * sy)
        for y in range(top, H - fr):
            d = (y - top) + int(u // 9 * sy)
            img[y][x] = (YELLOW, LGREEN, LBLUE, LRED)[(d // band) % 4]
    # gruenes Band von Wand zu Wand ganz unten
    rect(img, fr, H - fr - max(1, round(3 * sy)), W - fr, H - fr, GREEN)
    # rote Linie
    ly = round(13 * sy)
    rect(img, fr, ly, W - fr, ly + 1, LRED)
    # fallende T-Form
    if W >= 32:
        rect(img, round(24 * sx), round(4 * sy), round(39 * sx), round(8 * sy), YELLOW)
        rect(img, round(29 * sx), round(8 * sy), round(34 * sx), round(12 * sy), YELLOW)
    else:
        rect(img, 5, 2, 10, 4, YELLOW)
        rect(img, 7, 4, 8, 5, YELLOW)
    return img


SIZES = [
    ('SFLargeIconMoniker', 'large', 'icon', 64, 40),
    ('SFSmallIconMoniker', 'standard', 'icon', 48, 30),
    ('SFTinyIconMoniker', 'tiny', 'icon', 32, 20),
    ('SFMiniIconMoniker', 'tiny', 'tool', 15, 15),
]


def bitmap(img):
    """je Zeile zuerst die Maske (1 Bit je Punkt), dann 4 Bit je Punkt"""
    W = len(img[0])
    out = []
    for row in img:
        for x in range(0, W, 8):
            b = 0
            for k in range(8):
                if x + k < W and row[x + k] != T:
                    b |= 0x80 >> k
            out.append(b)
        for x in range(0, W, 2):
            a = max(row[x], 0)
            b = max(row[x + 1], 0) if x + 1 < W else 0
            out.append((a << 4) | b)
    return out


def fmt(d):
    return ',\n'.join('\t\t' + ', '.join('0x%02x' % v for v in d[i:i + 16])
                      for i in range(0, len(d), 16))


def to_image(img, bg):
    W, H = len(img[0]), len(img)
    im = Image.new('RGB', (W, H), bg)
    for y in range(H):
        for x in range(W):
            if img[y][x] != T:
                im.putpixel((x, y), GEOS[img[y][x]])
    return im


parts = ['/* Erzeugt von tools/make_icon.py - Sandfall-Symbol (Sandberge, rote Linie, T-Form) */\n\n']
imgs = []
for name, size, style, W, H in SIZES:
    img = icon(W, H)
    imgs.append(img)
    d = bitmap(img)
    parts.append('@visMoniker %s = {\n    size = %s;\n    style = %s;\n    aspectRatio = normal;\n'
                 '    color = color4;\n    cachedSize = %d, %d;\n    gstring {\n'
                 '\tGSDrawBitmapAtCP(%d),\n\tBitmap(%d, %d, BMC_UNCOMPACTED, (BMF_4BIT | BMT_MASK)),\n'
                 '%s,\n\tGSEndString()\n    }\n}\n\n' % (name, size, style, W, H, len(d) + 6, W, H, fmt(d)))
with open(os.path.join(here, '..', 'Sandfall', 'sicon.goh'), 'w') as f:
    f.write(''.join(parts))

pal = Image.new('P', (64, 40))
flat = []
for c in GEOS:
    flat += list(c)
pal.putpalette(flat + [0] * (768 - len(flat)))
pal.putdata([15 if v == T else v for row in imgs[0] for v in row])
pal.save(os.path.join(here, '..', 'icon', 'sandfall-64x40.pcx'))

row = []
for bg in ((255, 255, 255), (170, 170, 170)):
    ims = [to_image(i, bg).resize((len(i[0]) * 4, len(i) * 4), Image.NEAREST) for i in imgs]
    w = sum(i.width for i in ims) + 20 * len(ims)
    canvas = Image.new('RGB', (w, 170), bg)
    x = 10
    for i in ims:
        canvas.paste(i, (x, 5))
        x += i.width + 20
    row.append(canvas)
prev = Image.new('RGB', (row[0].width, 340))
prev.paste(row[0], (0, 0))
prev.paste(row[1], (0, 170))
prev.save(os.path.join(here, '..', 'icon', 'vorschau.png'))
print('sicon.goh, sandfall-64x40.pcx und vorschau.png geschrieben')

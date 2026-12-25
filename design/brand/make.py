#!/usr/bin/env python3
"""Makes the pictures of the Albatross look: design/brand/*.svg, and the logo
in shell/images (bird.svg, logo.svg, watermark.svg).

Needs fontTools (pip install fonttools). Run from anywhere:
    python3 design/brand/make.py
"""
import sys, os
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen

OUT = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(OUT, '..', '..'))
font = TTFont(os.path.join(REPO, 'shell/fonts/Poppins-Regular.ttf'))
gs = font.getGlyphSet(); cmap = font.getBestCmap(); upm = font['head'].unitsPerEm

def text_path(s, x, baseline, size, tracking=0.0):
    """Outline a word: returns (svg path data, width)."""
    k = size / upm; d = []; pen_x = x
    for i, ch in enumerate(s):
        g = cmap[ord(ch)]
        sp = SVGPathPen(gs, ntos=lambda v: ('%.2f' % v).rstrip('0').rstrip('.'))
        gs[g].draw(TransformPen(sp, (k, 0, 0, -k, pen_x, baseline)))
        d.append(sp.getCommands())
        pen_x += gs[g].width * k + (tracking * size if i < len(s) - 1 else 0)
    return ''.join(d), pen_x - x

def ascender(ch):  # height of a letter above the baseline, in font units
    from fontTools.pens.boundsPen import BoundsPen
    bp = BoundsPen(gs); gs[cmap[ord(ch)]].draw(bp); return bp.bounds[3]

# The mark, on a circle of radius 90 around (100, 100): two pieces cut by an S.
TOP = 'M11 112A90 90 0 0 1 175 50C148 39 112 42 89 62C70 79 48 109 11 112Z'
LOW = ('M16 131C45 140 75 132 95 110C115 88 135 66 160 63C172 62 181 67 186 74'
       'A90 90 0 0 1 100 190C115 175 128 158 142 148C120 160 85 168 58 162C40 158 26 147 16 131Z')

def mark_group(fill, transform=''):
    t = f' transform="{transform}"' if transform else ''
    return f'<g fill="{fill}"{t}>\n<path d="{TOP}"/>\n<path d="{LOW}"/>\n</g>'

def gradient(gid, top, bottom):
    return (f'<linearGradient id="{gid}" x1="0" y1="10" x2="0" y2="190" gradientUnits="userSpaceOnUse">'
            f'<stop offset="0" stop-color="{top}"/><stop offset="1" stop-color="{bottom}"/></linearGradient>')

def write(name, body):  # a name alone goes in design/brand
    with open(os.path.join(OUT, name), 'w') as f: f.write(body)

marks = {
    'pine':    ('#E8C9A8', None),
    'aurora':  ('url(#g)', ('#7EA9A2', '#397B70')),
    'granite': ('url(#g)', ('#A9BBD0', '#829BB8')),
    'snow':    ('#D5E4E8', None),
    'night':   ('#06283B', None),
    'forest':  ('#174F43', None),
}
for n, (fill, grad) in marks.items():
    defs = f'<defs>{gradient("g", *grad)}</defs>\n' if grad else ''
    write(f'mark-{n}.svg', '<svg xmlns="http://www.w3.org/2000/svg" width="180" height="180" viewBox="10 10 180 180">\n'
          f'<title>Albatross</title>\n{defs}{mark_group(fill)}\n</svg>\n')

# The lockup: the mark and "albatross" beside it, in parts of the circle's diameter D.
D = 180.0
L = ascender('l') / upm
big = 0.42 * D / L                          # the l of "albatross" is 0.42 D tall
tx = D + 0.22 * D
word, ww = text_path('albatross', tx, 0.5 * D + 0.21 * D, big)
W = tx + ww
def lockup(path, markfill, wordfill):
    write(path, f'<svg xmlns="http://www.w3.org/2000/svg" width="{W:.0f}" height="{D:.0f}" viewBox="0 0 {W:.1f} {D:.0f}">\n'
          '<title>Albatross</title>\n'
          + mark_group(markfill, 'translate(-10 -10)') + '\n'
          f'<path fill="{wordfill}" d="{word}"/>\n</svg>\n')
lockup('logo-on-dark.svg', '#E8C9A8', '#D5E4E8')
lockup('logo-on-light.svg', '#06283B', '#06283B')

# The pictures the interface uses, in shell/images.
IMAGES = os.path.join(REPO, 'shell', 'images')
# The mark on the albatross button, which is a Winter Night disc.
write(os.path.join(IMAGES, 'bird.svg'), '<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="10 10 180 180">\n'
      '<!-- The Albatross mark, made by design/brand/make.py. -->\n' + mark_group('#E8C9A8') + '\n</svg>\n')
# The whole logo on the login screen.
lockup(os.path.join(IMAGES, 'logo.svg'), '#E8C9A8', '#D5E4E8')
# The whole logo in Winter Night, at the top of the windows that ask for a password.
lockup(os.path.join(IMAGES, 'logo-light.svg'), '#06283B', '#06283B')
# The mark in Winter Night, faint in the corner of the film on the login screen.
write(os.path.join(IMAGES, 'watermark.svg'), '<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="10 10 180 180">\n'
      '<!-- The Albatross mark, made by design/brand/make.py. -->\n' + mark_group('#06283B') + '\n</svg>\n')
print('lockup', round(W), 'x', D)

# The palette, as one picture.
CORE = [('Nordic Pine', '#E8C9A8', '#06283B'), ('Aurora Green', '#397B70', '#FFFFFF'),
        ('Granite Blue', '#829BB8', '#06283B'), ('Winter Night', '#06283B', '#FFFFFF'),
        ('Snow Light', '#D5E4E8', '#06283B'), ('Spruce Forest', '#174F43', '#FFFFFF')]
GREYS = [('#FFFFFF', 'panel'), ('#F5F5F4', 'page'), ('#ECECEB', 'hover'), ('#E0E0E1', 'line'),
         ('#C4C4C5', 'edge'), ('#6B6B6B', 'muted'), ('#4B4B4B', 'button'), ('#222222', 'text')]
EXTRA = [('Lingonberry', '#9E413A'), ('Cloudberry', '#B8692A'), ('Pine Bark', '#8C6A48'), ('Moss', '#5B7536'),
         ('Spruce Forest', '#174F43'), ('Aurora Green', '#397B70'), ('Fjord', '#466B8F'),
         ('Winter Night', '#06283B'), ('Heather', '#7B5A8E'), ('Stone', '#5B6475')]
F = 'font-family="Poppins, Helvetica, Arial, sans-serif"'
s = ['<svg xmlns="http://www.w3.org/2000/svg" width="960" height="540" viewBox="0 0 960 540">',
     '<title>The Albatross colours</title>', '<rect width="960" height="540" fill="#FFFFFF"/>',
     f'<text x="0" y="22" {F} font-size="15" fill="#4B4B4B">The six colours</text>']
for i, (n, c, on) in enumerate(CORE):
    x = i * 160
    s.append(f'<rect x="{x}" y="36" width="152" height="200" rx="14" fill="{c}"/>')
    s.append(f'<text x="{x+16}" y="196" {F} font-size="15" font-weight="500" fill="{on}">{n}</text>')
    s.append(f'<text x="{x+16}" y="218" {F} font-size="13" fill="{on}" opacity="0.85">{c}</text>')
s.append(f'<text x="0" y="280" {F} font-size="15" fill="#4B4B4B">The greys of today stay</text>')
for i, (c, n) in enumerate(GREYS):
    x = i * 120
    s.append(f'<rect x="{x}" y="294" width="112" height="56" rx="10" fill="{c}" stroke="#E0E0E1"/>')
    s.append(f'<text x="{x+2}" y="370" {F} font-size="12" fill="#4B4B4B">{n} {c}</text>')
s.append(f'<text x="0" y="414" {F} font-size="15" fill="#4B4B4B">For telling things apart: groups, categories, profile pictures</text>')
for i, (n, c) in enumerate(EXTRA):
    x = i * 96
    s.append(f'<rect x="{x}" y="428" width="88" height="56" rx="10" fill="{c}"/>')
    s.append(f'<text x="{x+2}" y="504" {F} font-size="11" fill="#4B4B4B">{n}</text>')
    s.append(f'<text x="{x+2}" y="520" {F} font-size="11" fill="#6B6B6B">{c}</text>')
s.append('</svg>\n')
write('palette.svg', '\n'.join(s))

# App icons: a tile in one colour, a symbol in one other. Three examples, as in the sketch.
FOLDER = 'M13 20Q13 17 16 17H27L32 22H48Q51 22 51 25V44Q51 47 48 47H16Q13 47 13 44Z'
HOUSE = 'M12 33L32 15L52 33H46V49H36V38H28V49H18V33Z'
NOTE = 'M9 3l12-2v15a3.5 3 0 1 1-2-2.5V6L11 7.5V18a3.5 3 0 1 1-2-2.5z'
tiles = [('#E8C9A8', '#06283B', FOLDER, ''), ('#174F43', '#FFFFFF', HOUSE, ''),
         ('#CDD7E3', '#174F43', NOTE, 'translate(12 12) scale(1.667)')]
s = ['<svg xmlns="http://www.w3.org/2000/svg" width="420" height="140" viewBox="0 0 420 140">',
     '<title>App icons in the Albatross colours</title>']
for i, (bg, fg, d, t) in enumerate(tiles):
    tr = f' transform="{t}"' if t else ''
    s.append(f'<g transform="translate({i*140+6} 6) scale(2)"><rect x="4" y="4" width="56" height="56" rx="14" fill="{bg}"/>'
             f'<path d="{d}" fill="{fg}"{tr}/></g>')
s.append('</svg>\n')
write('app-icons.svg', '\n'.join(s))

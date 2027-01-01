#!/usr/bin/env python3
# Cuts the app icons out of the developer's picture of them, app-icons-sheet.png:
# each bubble, as a round picture of 128 pixels with a soft edge, without the
# white around it. An icon drawn later on its own, on a clear background, is cut
# from its own picture in the same way. An icon with a shape of its own, not round,
# is made small as it is, inside the circle that the home screen draws around it.
# Needs only Python.
#
#     python3 design/brand/app-icons.py
#
# The clock is not cut out: the home screen draws it with the time in it.

import math
import os
import struct
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
SHEET = os.path.join(HERE, 'app-icons-sheet.png')
OUT = os.path.join(HERE, '..', '..', 'shell', 'images', 'apps')

# The bubbles from the left, near the middle of each. They lie on one line.
ICONS = [('folders', 181), ('inks', 483), ('cells', 780), ('email', 1083),
         ('squid', 1686)]
# Icons with a picture of their own, in place of their bubble in the sheet.
SINGLE = [('ondeck', 'ondeck-icon.png'), ('apps', 'apps-icon.png')]
# Icons with a shape of their own, on a clear background: none at the moment.
SHAPED = []
# Also at their full size in the sheet, for the pictures that Emails and Files and
# folders greet with (shell/Welcome.qml), into shell/images/welcome.
LARGE = ['folders', 'email']
LARGE_SIZE = 292
# Covered enough to count as solid: such a drawing may not go all the way to 255.
SOLID = 250
MIDDLE_Y = 345
# How much of the bubble is kept: the outermost pixels touch the next bubble.
RADIUS = 146.0
SIZE = 128


def read_png(path):
    data = open(path, 'rb').read()
    assert data[:8] == b'\x89PNG\r\n\x1a\n'
    i, idat = 8, b''
    while i < len(data):
        n, = struct.unpack('>I', data[i:i + 4])
        kind, chunk = data[i + 4:i + 8], data[i + 8:i + 8 + n]
        i += 12 + n
        if kind == b'IHDR':
            width, height, depth, colour, _, _, interlace = struct.unpack('>IIBBBBB', chunk)
        elif kind == b'IDAT':
            idat += chunk
    assert depth == 8 and interlace == 0 and colour in (2, 6)
    bpp = 3 if colour == 2 else 4
    raw, stride = zlib.decompress(idat), width * bpp
    pixels, prev, p = bytearray(height * stride), bytearray(stride), 0
    for y in range(height):
        kind, line = raw[p], bytearray(raw[p + 1:p + 1 + stride])
        p += 1 + stride
        for x in range(stride):
            a = line[x - bpp] if x >= bpp else 0
            b = prev[x]
            c = prev[x - bpp] if x >= bpp else 0
            if kind == 1:
                line[x] = (line[x] + a) & 255
            elif kind == 2:
                line[x] = (line[x] + b) & 255
            elif kind == 3:
                line[x] = (line[x] + (a + b) // 2) & 255
            elif kind == 4:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        pixels[y * stride:(y + 1) * stride] = line
        prev = line
    return width, height, bpp, pixels


def write_png(path, width, height, rgba):
    raw = b''.join(b'\x00' + bytes(rgba[y * width * 4:(y + 1) * width * 4]) for y in range(height))

    def chunk(kind, body):
        return (struct.pack('>I', len(body)) + kind + body
                + struct.pack('>I', zlib.crc32(kind + body) & 0xffffffff))
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n'
                           + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 6, 0, 0, 0))
                           + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


width, height, bpp, pixels = read_png(SHEET)


def tinted(x, y):
    o = (int(y) * width + int(x)) * bpp
    return 255 - min(pixels[o], pixels[o + 1], pixels[o + 2]) > 14


def colour_at(x, y):
    x0, y0 = int(math.floor(x)), int(math.floor(y))
    fx, fy = x - x0, y - y0
    c = [0.0, 0.0, 0.0]
    for dx, dy, weight in ((0, 0, (1 - fx) * (1 - fy)), (1, 0, fx * (1 - fy)),
                           (0, 1, (1 - fx) * fy), (1, 1, fx * fy)):
        o = ((y0 + dy) * width + x0 + dx) * bpp
        for k in range(3):
            c[k] += pixels[o + k] * weight
    return c


def cut(name, cx, cy, radius, size=SIZE, folder=OUT):
    scale, steps, out = radius / (size / 2), 4, bytearray()
    for oy in range(size):
        for ox in range(size):
            c, covered = [0.0, 0.0, 0.0], 0
            for sy in range(steps):
                for sx in range(steps):
                    u = ox + (sx + 0.5) / steps - size / 2
                    v = oy + (sy + 0.5) / steps - size / 2
                    if u * u + v * v <= (size / 2) ** 2:
                        covered += 1
                        p = colour_at(cx + u * scale, cy + v * scale)
                        for k in range(3):
                            c[k] += p[k]
            if covered:
                out += bytes(int(round(c[k] / covered)) for k in range(3))
                out += bytes([int(round(255 * covered / steps / steps))])
            else:
                out += b'\0\0\0\0'
    write_png(os.path.join(folder, name + '.png'), size, size, out)
    print(name + '.png')


for name, cx in ICONS:
    cy = MIDDLE_Y
    # The middle of the bubble, from where its edges are a little above the middle.
    for _ in range(3):
        y = int(cy - 100)
        left = int(cx - 135)
        while not tinted(left, y):
            left += 1
        right = int(cx + 135)
        while not tinted(right, y):
            right -= 1
        cx = (left + right) / 2
    cut(name, cx, cy, RADIUS)
    if name in LARGE:
        cut(name + '-icon', cx, cy, RADIUS, LARGE_SIZE, os.path.join(OUT, '..', 'welcome'))

for name, picture in SINGLE:
    width, height, bpp, pixels = read_png(os.path.join(HERE, picture))

    def solid(x, y):
        return pixels[(y * width + x) * bpp + 3] > 200

    # The round icon is what is not clear: its edges along the middle row and column.
    xs = [x for x in range(width) if solid(x, height // 2)]
    cx = (xs[0] + xs[-1]) / 2
    ys = [y for y in range(height) if solid(int(cx), y)]
    cy = (ys[0] + ys[-1]) / 2
    # A little inside the soft edge, so that nothing clear is mixed in.
    cut(name, cx, cy, min(xs[-1] - xs[0], ys[-1] - ys[0]) / 2 - 3)


def shaped(name, picture):
    w, h, depth, px = read_png(os.path.join(HERE, picture))
    assert depth == 4
    alpha = lambda x, y: px[(y * w + x) * 4 + 3]
    # The half-clear pixels along the edge carry stray colours from the drawing: they
    # take the colour of the nearest solid pixel, and the faintest are cleared.
    clean = bytearray(px)
    for y in range(h):
        for x in range(w):
            a = alpha(x, y)
            if a >= SOLID or a == 0:
                continue
            o = (y * w + x) * 4
            if a < 16:
                clean[o + 3] = 0
                continue
            best = None
            for r in range(1, 9):
                for dy in range(-r, r + 1):
                    for dx in (-r, r) if abs(dy) < r else range(-r, r + 1):
                        nx, ny = x + dx, y + dy
                        if 0 <= nx < w and 0 <= ny < h and alpha(nx, ny) >= SOLID:
                            best = (ny * w + nx) * 4
                            break
                    if best is not None:
                        break
                if best is not None:
                    break
            if best is None:
                clean[o + 3] = 0
            else:
                clean[o:o + 3] = px[best:best + 3]
    # The middle of the shape, and how far its farthest corner is from it, so that it
    # all fits inside the circle with a little room.
    solid = [(x, y) for y in range(0, h, 2) for x in range(0, w, 2) if clean[(y * w + x) * 4 + 3] > 128]
    cx = (min(x for x, _ in solid) + max(x for x, _ in solid)) / 2
    cy = (min(y for _, y in solid) + max(y for _, y in solid)) / 2
    reach = max(math.hypot(x - cx, y - cy) for x, y in solid) * 1.04
    scale, steps, out = 2 * reach / SIZE, 8, bytearray()
    for oy in range(SIZE):
        for ox in range(SIZE):
            c, total = [0.0, 0.0, 0.0], 0.0
            for sy in range(steps):
                for sx in range(steps):
                    x = int(cx + (ox + (sx + 0.5) / steps - SIZE / 2) * scale)
                    y = int(cy + (oy + (sy + 0.5) / steps - SIZE / 2) * scale)
                    if 0 <= x < w and 0 <= y < h:
                        o = (y * w + x) * 4
                        a = clean[o + 3]
                        total += a
                        for k in range(3):
                            c[k] += clean[o + k] * a
            if total:
                out += bytes(int(round(c[k] / total)) for k in range(3))
                out += bytes([int(round(total / steps / steps))])
            else:
                out += b'\0\0\0\0'
    write_png(os.path.join(OUT, name + '.png'), SIZE, SIZE, out)
    print(name + '.png')


for name, picture in SHAPED:
    shaped(name, picture)

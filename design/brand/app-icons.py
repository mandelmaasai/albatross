#!/usr/bin/env python3
# Cuts the app icons out of the developer's picture of them, app-icons-sheet.png:
# each bubble, as a round picture of 128 pixels with a soft edge, without the
# white around it. Needs only Python.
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
         ('ondeck', 1385), ('squid', 1686)]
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
    scale, steps, out = RADIUS / (SIZE / 2), 4, bytearray()
    for oy in range(SIZE):
        for ox in range(SIZE):
            c, covered = [0.0, 0.0, 0.0], 0
            for sy in range(steps):
                for sx in range(steps):
                    u = ox + (sx + 0.5) / steps - SIZE / 2
                    v = oy + (sy + 0.5) / steps - SIZE / 2
                    if u * u + v * v <= (SIZE / 2) ** 2:
                        covered += 1
                        p = colour_at(cx + u * scale, cy + v * scale)
                        for k in range(3):
                            c[k] += p[k]
            if covered:
                out += bytes(int(round(c[k] / covered)) for k in range(3))
                out += bytes([int(round(255 * covered / steps / steps))])
            else:
                out += b'\0\0\0\0'
    write_png(os.path.join(OUT, name + '.png'), SIZE, SIZE, out)
    print(name + '.png')

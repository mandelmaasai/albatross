#!/usr/bin/env python3
"""Draws the soft shadow under cards and dialogs: shell/images/shadow.png.

A card with corners of 18, blurred, in Winter Night at 12 %. The shell stretches
it with a BorderImage, so one small picture serves every card of every size, and
it costs nothing to draw, also without a graphics card. Needs only Python.

    python3 design/brand/shadow.py
"""

import math
import os
import struct
import zlib

PAD = 24         # How far the shadow reaches past the card: three times the blur.
SIGMA = 8.0      # The blur, as 16 pixels in the design.
RADIUS = 18      # The corners of a card.
INNER = 64       # The card in the picture; its middle is stretched.
COLOUR = (0x06, 0x28, 0x3B)  # Winter Night
STRENGTH = 0.12
SIZE = INNER + 2 * PAD
FINE = 4         # Drawn finer first, so that the rounded corners are smooth.


def card():
    """How much of each pixel the card covers, 0 to 1."""
    cover = [[0.0] * SIZE for _ in range(SIZE)]
    lo, hi = PAD, PAD + INNER
    for y in range(SIZE):
        for x in range(SIZE):
            inside = 0
            for sy in range(FINE):
                for sx in range(FINE):
                    px = x + (sx + 0.5) / FINE
                    py = y + (sy + 0.5) / FINE
                    cx = min(max(px, lo + RADIUS), hi - RADIUS)
                    cy = min(max(py, lo + RADIUS), hi - RADIUS)
                    if lo <= px <= hi and lo <= py <= hi and \
                            math.hypot(px - cx, py - cy) <= RADIUS:
                        inside += 1
            cover[y][x] = inside / (FINE * FINE)
    return cover


def blur(rows):
    reach = int(3 * SIGMA)
    kernel = [math.exp(-(i * i) / (2 * SIGMA * SIGMA)) for i in range(-reach, reach + 1)]
    total = sum(kernel)
    kernel = [k / total for k in kernel]

    def along(line):
        out = []
        for i in range(len(line)):
            s = 0.0
            for k, w in enumerate(kernel):
                j = i + k - reach
                if 0 <= j < len(line):
                    s += line[j] * w
            out.append(s)
        return out

    rows = [along(r) for r in rows]
    columns = [along([rows[y][x] for y in range(SIZE)]) for x in range(SIZE)]
    return [[columns[x][y] for x in range(SIZE)] for y in range(SIZE)]


def png(path, alpha):
    raw = bytearray()
    for row in alpha:
        raw.append(0)
        for a in row:
            raw.extend(COLOUR)
            raw.append(round(255 * STRENGTH * min(1.0, a)))

    def chunk(kind, data):
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 6, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
        f.write(chunk(b"IEND", b""))


if __name__ == "__main__":
    here = os.path.dirname(os.path.abspath(__file__))
    out = os.path.join(here, "..", "..", "shell", "images", "shadow.png")
    png(os.path.normpath(out), blur(card()))
    print("shell/images/shadow.png", SIZE, "x", SIZE)

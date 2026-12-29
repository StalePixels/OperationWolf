#!/usr/bin/env python3
"""Puts the picture of a held state together on this computer, and compares it with the Next's.

    state.py FOLDER

FOLDER has state.txt and the picture that next/state.lua saved. It needs the original.
"""
import glob
import os
import sys

sys.dont_write_bytecode = True
TOP = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
sys.path[:0] = [os.path.join(TOP, 'tools', 'art'), os.path.join(TOP, 'tools', 'map')]
import people  # noqa: E402
import places  # noqa: E402
import shapes  # noqa: E402
from PIL import Image  # noqa: E402

folder = sys.argv[1]
state = {l.split()[0]: bytes.fromhex(l.split()[1]) for l in open(os.path.join(folder, 'state.txt'))}
objs, game = state['objs'], state['game']
camera = int.from_bytes(state['camera'], 'little')
bank = shapes.BANKS[game[3]]
finals, use = shapes.pictures()
tiles, colours = places.paint(bank), places.palette(bank)
want = {}
for y in range(160):
    r = shapes.ROWS[bank][y >> 4]
    for x in range(184):
        w = (camera + x) & 4095
        if r is None:
            v = places.SKY + min(9, (y & 15) // 5)
        elif r == ('lines',):
            v = places.MATS + 5 * list(places.STAGES[bank]['mats']).index('road') + 2
        else:
            v = tiles[shapes.map_row(bank, r)[w >> 4] if isinstance(r, int) else r[1]][y & 15][w & 15]
        want[x, y] = colours[v]
for plane in range(6, 0, -1):
    for n in range(16):
        o = objs[16 * n:16 * n + 16]
        if o[0] == 0xFF or o[11] != plane or o[1] >= 0x80 or (bank, o[0] + (o[1] & 3)) not in use:
            continue
        k, right = use[bank, o[0] + (o[1] & 3)]
        name, rows = people.paint(finals[k])
        pal = people.colours(people.NAMES[name])
        x0, y0 = 2 * o[1] - 48 - 2 * (o[1] & 3) + right, o[2] - 32
        for y, row in enumerate(rows):
            for x, v in enumerate(row):
                if v and (x0 + x, y0 + y) in want:
                    want[x0 + x, y0 + y] = pal[v]
im = Image.open(sorted(glob.glob(os.path.join(folder, '**', '*.png'), recursive=True))[0]).convert('RGB')
im = im.resize((360, 288), Image.NEAREST).crop((48, 48, 232, 208))
sx, sy = (game[25] - 6) * 8, (game[26] - 4) * 8
bad = []
for (x, y), c in want.items():
    if sx <= x < sx + 16 and sy <= y < sy + 16:             # the sight
        continue
    got = tuple(round(v * 7 / 255) for v in im.getpixel((x, y)))
    if got != c and not (c[0] == 7 and c[1] == 0):
        bad.append((x, y, c, got))
print('stage %d, %d things: %d of %d pixels differ' % (game[3], sum(objs[16 * n] != 0xFF for n in range(16)), len(bad), len(want)))
if bad:
    print(bad[:5])
sys.exit(bool(bad))

#!/usr/bin/env python3
"""Paints everything and writes data/game.bin, src/game/data.h and gfx/palettes/panel.nxp.

The file has the difference between each painted picture and the original's, and what is wholly our
own: the palettes and the tables. It needs the original.

    python3 tools/pack_data.py
"""
import os
import sys

sys.dont_write_bytecode = True
TOP = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
sys.path[:0] = [os.path.join(TOP, 'tools', 'art'), os.path.join(TOP, 'tools', 'map')]
import front  # noqa: E402
import people  # noqa: E402
import places  # noqa: E402
import shapes  # noqa: E402
from shade import hexes  # noqa: E402

ORIGINALS = 52              # the tiles of the original
SKY, FLAT = 52, 53          # and ours: the sky, and flat road
PLACES = 64                 # tiles of a stage

# The palettes of the panel and the texts, 16 colours each. 0 is the paper. A letter takes 1 to 8 from
# its top to its foot, and an icon from its left to its right.
TEXT = ['000 000 000 000 000 000 000 000', '246 246 135 135 124 124 013 013', '753 742 731 720 610 510 400 300', '757 747 736 625 514 503 402 301',
        '575 474 373 262 151 141 030 020', '577 477 377 267 156 145 134 023', '775 774 763 752 741 730 620 510', '777 777 667 667 556 556 445 334']
# The sight: its outline and its lines. The second is for a hit.
SIGHTS = [['000', '000', '777'], ['000', '300', '760']]
ICONS = ['300 510 721 742 731 610 400 200',             # 8: the tip of a bullet
         '310 530 752 775 763 641 420 210',             # 9: its case
         '020 131 252 474 363 141 030 010',             # 10: a grenade
         '556 667 556 445 334 334 223 112',             # 11: a block of the damage, not lit
         '743 732 721 710 600 500 400 300', '775 774 763 752 741 730 620 510',   # 12, 13: lit
         '111 111 112 112 112 111 111 111',             # 14: a bullet that is fired
         '000 774 773 763 752 641 530 420']             # 15: the magazine: 1 is its lines


def nine(c):
    """The two bytes of a colour in the hardware's order."""
    r, g, b = c
    if r == 7 and g == 0 and b >= 6:                    # the transparent colour of Layer 2
        g = 1
    return bytes((r << 5 | g << 2 | b >> 1, b & 1))


def colours(cs, size):
    out = b''.join(nine(c) for c in cs)
    return out + bytes(size - len(out))


def tiles(bank):
    """The tiles, and for each of the 10 rows a row of the map, or 0x80 and the tile that fills it."""
    out = bytearray(PLACES * 256)
    for n, art in places.paint(bank).items():
        was = shapes.tile(bank, n)
        for y in range(16):
            for x in range(16):
                out[n * 256 + y * 16 + x] = art[y][x] ^ (255 if was[y][x] else 0)
    road = places.MATS + 5 * list(places.STAGES[bank]['mats']).index('road') + 2 if ('lines',) in shapes.ROWS[bank] else 0
    for y in range(16):
        out[(SKY * 256) + 16 * y:(SKY * 256) + 16 * y + 16] = bytes([places.SKY + min(9, y // 5)]) * 16
        out[(FLAT * 256) + 16 * y:(FLAT * 256) + 16 * y + 16] = bytes([road]) * 16
    return bytes(out), [0x80 | SKY if r is None else 0x80 | FLAT if r == ('lines',) else 0x80 | r[1] if isinstance(r, tuple) else r for r in shapes.ROWS[bank]]


def sprites():
    finals, use = shapes.pictures()
    body, table, first = bytearray(), bytearray(), 0
    for p in finals:
        name, art = people.paint(p)
        across, down = (p['wide'] + 1) // 2, (p['high'] + 15) // 16
        for ty in range(down):
            for tx in range(across):
                for y in range(16):
                    for x in range(0, 16, 2):
                        two = 0
                        for k in (0, 1):
                            px, py = tx * 16 + x + k, ty * 16 + y
                            v = art[py][px] ^ p['rows'][py][px] if py < p['high'] and px < p['wide'] * 8 else 0
                            two = two << 4 | v
                        body.append(two)
        table += bytes((0xFF if p['at'] < 0xC000 else shapes.BANKS.index(p['bank']), p['wide'], p['high'], name)) + p['at'].to_bytes(2, 'little') \
            + first.to_bytes(2, 'little')
        first += across * down
    which = bytearray()
    for bank in shapes.BANKS:
        for n in range(shapes.FRAMES):
            which += bytes(use.get((bank, n), (0xFF, 0)))
    return bytes(body), bytes(table), bytes(which), len(finals), first


def pad(b, n=8192):
    return bytes(b) + bytes(-len(b) % n)


def main():
    out, rows, pals = bytearray(), [], b''
    for bank in shapes.BANKS:
        t, r = tiles(bank)
        out += pad(t)
        rows.append(r)
        pals += colours(places.palette(bank), 512)
    body, table, which, n, count = sprites()
    out += pad(body)
    pics, pal = front.paint()
    title = bytearray()
    for k, pic in enumerate(pics):
        was = front.bits(k)[0]
        title += bytes(v ^ (255 if b else 0) for line, w in zip(pic, was) for v, b in zip(line, w))
    out += pad(title)
    maps = []
    for text in TEXT + ICONS:
        maps += [(7, 6, 1) if text is ICONS[7] else (0, 0, 0)] + hexes(text) + [(7, 7, 7)] * 7
    last = pals + colours(pal, 512) + colours([c for name in people.NAMES for c in people.colours(name)] + [c for t in SIGHTS for c in hexes(' '.join(t + ['000'] * 13))], 512)
    at_table = len(last)
    os.makedirs(os.path.join(TOP, 'gfx', 'palettes'), exist_ok=True)
    with open(os.path.join(TOP, 'gfx', 'palettes', 'panel.nxp'), 'wb') as f:
        f.write(colours(maps, 512))
    last += pad(table, 1024 + 256)
    at_which = len(last)
    last += which
    assert len(last) <= 8192, len(last)
    out += pad(last)
    os.makedirs(os.path.join(TOP, 'data'), exist_ok=True)
    with open(os.path.join(TOP, 'data', 'game.bin'), 'wb') as f:
        f.write(out)
    lines = ['/* Written by tools/pack_data.py: what is in data/game.bin, and where. */', '#ifndef DATA_H', '#define DATA_H', '',
             '#define GAME_BIN  %dUL' % len(out), '#define N_PICTURES %d' % n, '#define N_TILES    %d' % count, '',
             '/* In the page of the tables. */', '#define AT_PLACE_COLOURS  0           /* 512 bytes for each stage */', '#define AT_TITLE_COLOURS  3072',
             '#define AT_SPRITE_COLOURS 3584', '#define AT_PICTURES       %d        /* picture_t */' % at_table,
             '#define AT_WHICH          %d        /* for each stage and sprite: the picture, and how far right it is */' % at_which, '',
             '#define N_GROUND   %d         /* tiles of the original in each stage */' % ORIGINALS, '',
             '/* The 10 rows of each stage: a row of its map, or 0x80 and the tile that fills it. */', '#define ROWS { \\']
    lines += ['    %s, \\' % ', '.join('0x%02X' % v for v in r) for r in rows] + ['}', '', '#endif', '']
    with open(os.path.join(TOP, 'src', 'game', 'data.h'), 'w') as f:
        f.write('\n'.join(lines))
    print(len(out), 'bytes,', count, 'tiles of sprites')


if __name__ == '__main__':
    main()

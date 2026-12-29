"""Paints the sprites. A picture has regions of one material each, given as boxes in its own pixels.
A material is three colours, dark to light. All materials of one palette share the outline.

Colour 0 is nothing. Each picture has 15 colours of one of the palettes below.
"""
import shade
from shade import hexes

OUT = '000'
# palette: material: three colours
PALETTES = {
    'men': {'cloth': '120 341 562', 'skin': '421 743 765', 'boot': '100 311 532', 'steel': '112 334 667', 'red': '500'},
    'sand': {'cloth': '210 431 653', 'skin': '421 743 765', 'boot': '100 311 532', 'steel': '112 334 667', 'red': '500'},
    'folk': {'cloth': '224 446 667', 'skin': '421 743 765', 'dress': '402 614 736', 'hair': '100 210 431', 'white': '777'},
    'car': {'body': '121 342 564', 'dark': '011 122 344', 'tyre': '111 222 444', 'glass': '134 356 577', 'lamp': '760'},
    'sky': {'body': '123 245 467', 'glass': '035 257 577', 'dark': '011 122 344', 'red': '300 600 742', 'lamp': '777'},
    'fire': {'smoke': '222 444 666', 'fire': '300 620 760', 'hot': '750 772 777', 'ash': '100 210 321', 'red': '500'},
    'big': {'skin': '310 632 754', 'cloth': '120 231 452', 'red': '300 510 721', 'steel': '112 334 667', 'white': '777'},
    'goods': {'brass': '310 640 772', 'steel': '112 345 677', 'green': '020 151 474', 'red': '300 610 742', 'white': '777'},
    'beast': {'pink': '411 633 755', 'brown': '200 421 642', 'white': '334 556 777', 'red': '500 710 750', 'x': '770'},
}
NAMES = list(PALETTES)
ALL = 0, 0, 99, 99


def men(head, cloth, boot, gun=None, hat=None):
    """Somebody who stands: rows of his face, his clothes and his boots."""
    z = [('cloth', *ALL), ('skin', 0, head[0], 99, head[1])]
    if hat is not None:
        z.append((hat, 0, 0, 99, head[0]))
    z.append(('cloth', 0, cloth[0], 99, cloth[1]))
    z.append(('boot', 0, boot, 99, 99))
    if gun:
        z.append(('steel', *gun))
    return z


CAR = [('body', *ALL), ('glass', 14, 0, 19, 7), ('glass', 1, 2, 8, 7), ('dark', 4, 8, 48, 16), ('lamp', 1, 9, 4, 11), ('tyre', 9, 12, 22, 24),
       ('tyre', 35, 12, 48, 24)]
CAR2 = [(m, a if m == 'body' else a + 4, b, c if m == 'body' else c + 4, d) for m, a, b, c, d in CAR]
CAR2[-2:] = [('tyre', 13, 12, 25, 24), ('tyre', 38, 12, 50, 24)]
CHOPPER = [('body', *ALL), ('dark', 0, 0, 56, 3), ('glass', 3, 11, 19, 19), ('red', 45, 0, 56, 20), ('dark', 0, 27, 26, 32), ('dark', 18, 3, 24, 7)]
CHOPPER2 = [('body', *ALL), ('dark', 0, 0, 56, 3), ('glass', 9, 11, 21, 19), ('red', 51, 0, 56, 20), ('dark', 4, 27, 30, 32), ('dark', 18, 3, 24, 7)]
FRONT = [('body', *ALL), ('dark', 0, 0, 32, 3), ('glass', 8, 9, 25, 16), ('dark', 0, 23, 32, 32), ('red', 14, 17, 18, 27)]
SHIP = [('body', *ALL), ('dark', 0, 27, 56, 32), ('glass', 24, 11, 33, 16), ('red', 0, 24, 56, 28), ('lamp', 37, 0, 41, 6)]
BLAST = [('fire', *ALL)]
ROUND = [('green', *ALL)]
KNIFE = lambda y: [('steel', *ALL), ('brass', 0, y, 99, y + 3), ('red', 0, y + 3, 99, 99)]
FOLK = lambda y0, y1, legs: [('cloth', *ALL), ('hair', 0, 0, 99, y0), ('skin', 0, y0, 99, y1), ('skin', 0, legs, 99, 99)]
GIRL = [('dress', *ALL), ('hair', 0, 0, 99, 4), ('skin', 8, 4, 15, 9), ('hair', 0, 26, 99, 32), ('skin', 0, 12, 4, 17), ('skin', 19, 9, 24, 16)]

# (bank of the first copy, or 'c' for the part that every stage has, and its number): palette, regions
PAINT = {
    ('c', 0): ('car', CAR), ('c', 2): ('car', CAR2),
    ('c', 4): ('car', [('body', *ALL), ('dark', 0, 2, 24, 7)]), ('c', 7): ('car', [('body', *ALL), ('dark', 0, 0, 9, 16)]),
    ('c', 8): ('car', [('body', *ALL), ('dark', 24, 3, 38, 8)]), ('c', 10): ('car', [('body', *ALL)]),
    ('c', 5): ('fire', [('fire', *ALL), ('ash', 0, 0, 16, 32), ('ash', 48, 0, 64, 32), ('ash', 0, 0, 64, 8), ('hot', 22, 13, 43, 32)]),
    ('c', 12): ('men', [('cloth', *ALL), ('skin', 0, 2, 8, 9), ('boot', 23, 0, 32, 16)]),
    ('c', 13): ('men', [('cloth', *ALL), ('skin', 0, 2, 8, 9), ('boot', 23, 0, 32, 16)]),
    ('c', 14): ('men', [('cloth', *ALL), ('skin', 3, 2, 12, 9), ('boot', 25, 0, 32, 16)]),
    ('c', 15): ('men', [('cloth', *ALL), ('skin', 5, 2, 14, 9), ('boot', 27, 0, 32, 16)]),
    ('c', 24): ('men', men((3, 6), (6, 20), 21)), ('c', 25): ('men', men((3, 6), (6, 20), 21)),
    ('c', 26): ('men', men((3, 6), (6, 20), 21)), ('c', 27): ('men', men((3, 6), (6, 20), 21)),
    ('c', 30): ('men', men((3, 7), (7, 25), 26, (9, 15, 20, 20))), ('c', 31): ('men', men((3, 7), (7, 25), 26, (0, 15, 14, 20))),
    ('c', 32): ('men', men((3, 7), (7, 25), 26, (10, 15, 24, 20))), ('c', 33): ('men', men((3, 7), (7, 25), 26, (4, 15, 16, 20))),
    ('c', 34): ('men', [('cloth', *ALL), ('skin', 0, 1, 7, 7), ('steel', 0, 9, 8, 13), ('boot', 0, 19, 16, 24)]),
    ('c', 35): ('men', [('cloth', *ALL), ('skin', 13, 4, 19, 9), ('steel', 19, 0, 24, 19), ('boot', 0, 18, 24, 24), ('skin', 0, 0, 5, 5)]),
    ('c', 36): ('men', [('cloth', *ALL), ('skin', 4, 1, 10, 7), ('steel', 3, 9, 11, 13), ('boot', 0, 19, 16, 24)]),
    ('c', 37): ('men', [('cloth', *ALL), ('skin', 7, 2, 17, 8), ('boot', 0, 19, 24, 24), ('skin', 0, 0, 5, 5), ('skin', 19, 0, 24, 5)]),
    ('c', 38): ('fire', [('smoke', *ALL), ('fire', 4, 34, 14, 48), ('fire', 12, 37, 24, 48), ('fire', 22, 35, 34, 48), ('fire', 33, 31, 41, 48), ('fire', 40, 27, 48, 40)]),
    ('c', 40): ('fire', [('fire', *ALL), ('hot', 8, 8, 22, 26)]),
    ('c', 42): ('goods', [('steel', *ALL), ('green', 0, 0, 10, 16)]), ('c', 46): ('goods', [('steel', *ALL), ('brass', 0, 12, 24, 16)]),
    ('c', 50): ('goods', [('brass', *ALL)]), ('c', 54): ('goods', [('red', *ALL), ('white', 11, 0, 17, 4)]), ('c', 58): ('goods', [('brass', *ALL), ('steel', 0, 12, 24, 16)]),
    ('c', 71): ('goods', ROUND), ('c', 72): ('goods', ROUND + [('brass', 0, 0, 6, 5)]), ('c', 73): ('goods', ROUND + [('brass', 14, 2, 24, 8)]),
    ('c', 74): ('goods', ROUND + [('brass', 15, 15, 24, 24)]),
    ('c', 75): ('sand', men((4, 8), (8, 25), 26, None, 'red')), ('c', 76): ('sand', men((4, 8), (8, 25), 26, None, 'red')),
    ('c', 77): ('sand', men((4, 8), (8, 25), 26, None, 'red')), ('c', 78): ('sand', men((4, 8), (8, 25), 26, None, 'red')),
    ('c', 83): ('folk', FOLK(3, 6, 20)), ('c', 84): ('folk', FOLK(3, 6, 20)), ('c', 85): ('folk', FOLK(6, 10, 20)), ('c', 86): ('folk', FOLK(3, 6, 20)),
    ('c', 89): ('folk', [('cloth', *ALL), ('hair', 7, 0, 13, 4), ('skin', 0, 4, 18, 9), ('cloth', 5, 9, 18, 16), ('hair', 0, 16, 24, 26), ('skin', 0, 26, 24, 32)]),
    ('c', 93): ('goods', KNIFE(8)), ('c', 94): ('goods', [('steel', *ALL)]), ('c', 95): ('goods', KNIFE(8)), ('c', 96): ('goods', [('steel', *ALL)]),
    ('c', 97): ('goods', KNIFE(19)),
    ('c', 98): ('car', [('body', *ALL), ('dark', 0, 2, 10, 7), ('dark', 20, 2, 32, 7)]),
    ('c', 99): ('car', [('dark', *ALL), ('body', 0, 2, 12, 24), ('lamp', 9, 17, 15, 24)]),
    ('c', 100): ('fire', [('hot', *ALL)]), ('c', 101): ('fire', [('hot', *ALL), ('fire', 0, 0, 4, 16), ('fire', 12, 0, 16, 16)]),
    (0, 11): ('folk', [('dress', *ALL), ('hair', 11, 0, 24, 5), ('skin', 11, 4, 22, 8), ('skin', 3, 5, 9, 10), ('skin', 0, 16, 24, 24)]),
    (0, 16): ('folk', [('cloth', *ALL), ('hair', 0, 0, 24, 3), ('skin', 0, 3, 24, 8), ('white', 0, 26, 24, 32), ('skin', 9, 24, 14, 28)]),
    (0, 18): ('folk', [('cloth', *ALL), ('hair', 0, 0, 24, 3), ('skin', 0, 3, 24, 8), ('white', 0, 26, 24, 32), ('skin', 9, 24, 14, 28)]),
    (0, 17): ('folk', [('cloth', *ALL), ('hair', 0, 3, 40, 8)]), (0, 19): ('folk', [('cloth', *ALL), ('hair', 0, 3, 40, 8)]),
    (0, 20): ('goods', [('red', *ALL), ('white', 9, 2, 17, 15), ('steel', 0, 15, 32, 24)]),
    (0, 28): ('big', [('cloth', *ALL), ('red', 17, 0, 40, 8), ('skin', 18, 8, 40, 16), ('skin', 0, 17, 18, 28), ('steel', 16, 40, 44, 45), ('skin', 27, 16, 34, 20)]),
    (0, 29): ('big', [('cloth', *ALL), ('skin', 0, 0, 11, 22), ('red', 12, 2, 50, 12), ('skin', 17, 11, 36, 22), ('skin', 39, 18, 56, 38), ('steel', 10, 36, 40, 41),
                      ('steel', 24, 0, 50, 5)]),
    (0, 41): ('goods', [('white', *ALL), ('red', 5, 7, 20, 17)]),
    (0, 62): ('sky', CHOPPER), (0, 64): ('sky', CHOPPER2), (0, 66): ('sky', FRONT), (0, 67): ('sky', FRONT),
    (0, 70): ('men', [('cloth', *ALL), ('skin', 7, 0, 13, 6), ('steel', 1, 7, 7, 14), ('boot', 0, 19, 16, 24)]),
    (0, 79): ('sand', men((4, 8), (8, 24), 24, (0, 12, 9, 17), 'red')), (0, 80): ('sand', men((5, 9), (9, 24), 24, (0, 7, 12, 12), 'red')),
    (0, 81): ('sand', men((5, 9), (9, 26), 27, None, 'red')), (0, 82): ('sand', men((5, 9), (9, 26), 27, None, 'red')),
    (1, 1): ('sand', men((6, 10), (10, 23), 24)), (1, 3): ('sand', men((6, 10), (10, 25), 26)),
    (1, 9): ('beast', [('white', *ALL), ('red', 0, 0, 7, 4), ('brown', 12, 4, 24, 10)]), (1, 11): ('beast', [('white', *ALL), ('red', 4, 0, 11, 4), ('brown', 12, 7, 24, 12)]),
    (1, 20): ('beast', [('pink', *ALL)]), (1, 21): ('beast', [('pink', *ALL)]), (1, 22): ('beast', [('pink', *ALL)]), (1, 23): ('beast', [('pink', *ALL)]),
    (1, 68): ('men', [('cloth', *ALL), ('skin', 7, 3, 14, 8), ('steel', 14, 4, 24, 10), ('boot', 2, 16, 20, 23)]),
    (1, 69): ('men', [('cloth', *ALL), ('skin', 7, 3, 14, 7), ('steel', 14, 4, 24, 10), ('boot', 2, 16, 20, 23)]),
    (1, 71): ('men', [('cloth', *ALL), ('skin', 8, 3, 15, 8), ('steel', 0, 6, 11, 14), ('boot', 8, 18, 32, 24), ('boot', 24, 8, 32, 16)]),
    (1, 72): ('sky', SHIP), (1, 74): ('sky', SHIP),
    (1, 73): ('sky', [('body', *ALL), ('dark', 0, 8, 9, 14)]), (1, 75): ('sky', [('body', *ALL), ('dark', 3, 8, 13, 14)]),
    (1, 76): ('sky', [('body', *ALL)]), (1, 78): ('sky', [('body', *ALL), ('dark', 9, 9, 15, 14)]),
    (3, 16): ('folk', GIRL[:1] + [('hair', 0, 0, 24, 5), ('skin', 5, 4, 13, 9), ('skin', 0, 10, 6, 16), ('hair', 0, 27, 24, 32)]),
    (3, 17): ('folk', GIRL), (3, 18): ('folk', GIRL[:1] + [('hair', 0, 0, 99, 4), ('skin', 9, 4, 17, 9), ('skin', 4, 9, 9, 16), ('hair', 0, 26, 24, 32)]),
    (3, 19): ('folk', GIRL), (3, 70): ('folk', [('dress', *ALL), ('hair', 8, 0, 20, 4), ('skin', 9, 3, 16, 7), ('skin', 1, 16, 8, 22), ('skin', 0, 25, 24, 32), ('hair', 8, 14, 20, 24)]),
    (4, 9): ('big', [('skin', *ALL), ('red', 19, 0, 52, 5), ('cloth', 22, 26, 62, 40)]), (4, 68): ('big', [('skin', *ALL), ('white', 11, 9, 20, 12)]),
    (4, 69): ('big', [('skin', *ALL), ('cloth', 17, 3, 44, 40), ('steel', 38, 13, 53, 40), ('steel', 3, 25, 34, 28)]),
    (6, 1): ('men', men((3, 8), (8, 25), 26, (0, 8, 9, 14))), (6, 3): ('men', men((3, 8), (8, 25), 26, (3, 8, 12, 14))),
    (6, 11): ('goods', [('white', *ALL)]),
    (6, 22): ('folk', [('cloth', *ALL), ('hair', 5, 3, 15, 6), ('skin', 5, 6, 15, 12), ('skin', 1, 8, 6, 16), ('skin', 16, 5, 24, 15), ('hair', 5, 20, 20, 33), ('skin', 5, 33, 20, 40)]),
    (6, 23): ('folk', [('cloth', *ALL), ('hair', 4, 3, 14, 6), ('skin', 4, 6, 14, 12), ('skin', 0, 12, 7, 19), ('skin', 15, 5, 22, 15), ('hair', 5, 20, 20, 33), ('skin', 5, 33, 20, 40)]),
    (7, 63): ('sky', [('body', *ALL), ('lamp', 9, 8, 32, 15), ('red', 0, 2, 32, 5)]), (7, 65): ('sky', [('body', *ALL), ('red', 6, 9, 21, 12)]),
}
for _n in (90, 91, 92):
    PAINT['c', _n] = PAINT['c', 89]


def colours(name):
    """The 16 colours of a palette: nothing, the outline, then the materials."""
    c = [(0, 0, 0)] + hexes(OUT)
    for text in PALETTES[name].values():
        c += hexes(text)
    assert len(c) <= 16, name
    return c + [(7, 7, 7)] * (16 - len(c))


def paint(picture):
    """(number of its palette, rows of colours 0 to 15)"""
    key = ('c' if picture['at'] < 0xC000 else picture['bank'], picture['n'])
    name, zones = PAINT[key]
    first, at = {}, 2
    for m, text in PALETTES[name].items():
        first[m] = at, len(text.split())
        at += len(text.split())
    rows, w, h = picture['rows'], picture['wide'] * 8, picture['high']

    def get(x, y):
        v = rows[y][x] if 0 <= x < w and 0 <= y < h else 0
        return None if not v else v - 1

    out = []
    for y in range(h):
        line = []
        for x in range(w):
            if get(x, y) is None:
                line.append(0)
                continue
            for m, x0, y0, x1, y1 in zones:
                if x0 <= x < x1 and y0 <= y < y1:
                    mat = m
            at, n = first[mat]
            edge = any(0 <= x + dx < w and 0 <= y + dy < h and get(x + dx, y + dy) is None for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            t = shade.tone(get, x, y)
            if not get(x, y) and edge:
                line.append(1)
            elif n == 1:
                line.append(at if get(x, y) else 2 if name == 'sky' else 1)
            else:
                line.append(at + (0 if t < 0.3 else 1 if t < 0.74 else 2))
        out.append(line)
    return NAMES.index(name), out

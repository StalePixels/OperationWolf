"""The pictures of the original, in the plain form that the program makes too.

A sprite is rows of pixels: 0 nothing, 1 dark, 2 light. In the file each byte of pixels has its AND
byte in front, and odd rows run from right to left. A tile of the ground is 16x16 pixels of 0 and 1.
The original also has copies of a sprite moved 2, 4 or 6 pixels to the right. `finals` has one entry
for each different picture, and `use` says for each bank and number which one, and how far it moves.
"""
import functools

import memory

BANKS = 0, 1, 3, 4, 6, 7            # of the six stages, in order
FRAMES = 102
_banks, _places = memory.load()


@functools.lru_cache(None)
def seen(bank):
    return bytes(memory.seen(_banks, bank))


def word(m, a):
    return m[a] | m[a + 1] << 8


def entry(bank, n):
    """(address, bytes in a row, rows) of sprite n."""
    m = seen(bank)
    a = word(m, 0xFFED) + 4 * n
    return word(m, a), m[a + 3] // 4, m[a + 2] * 2


def sprite(bank, address, wide, high):
    m, p, out = seen(bank), address, []
    for y in range(high):
        row = [0] * (wide * 8)
        for i in range(wide):
            x = wide - 1 - i if y & 1 else i
            keep, ink = m[p], m[p + 1]
            p += 2
            for b in range(8):
                k = 128 >> b
                row[x * 8 + b] = 2 if ink & k else 0 if keep & k else 1
        out.append(row)
    return out


def _moved(a, b):
    """How far right b is of a, when it is the same picture."""
    if len(a) != len(b):
        return None
    w = max(len(a[0]), len(b[0])) + 8
    wide = [r + [0] * (w - len(r)) for r in a]
    other = [r + [0] * (w - len(r)) for r in b]
    for s in range(0, 8, 2):
        if all(([0] * s + r)[:w] == o and not any(r[w - s:]) for r, o in zip(wide, other)):
            return s
    return None


@functools.lru_cache(None)
def pictures():
    finals, use, known = [], {}, {}
    for bank in BANKS:
        for n in range(FRAMES):
            at, w, h = entry(bank, n)
            if not at or not w:
                continue
            key = (bank if at >= 0xC000 else -1, at, w, h)
            if key not in known:
                p = sprite(bank, at, w, h)
                for k, f in enumerate(finals):
                    s = _moved(f['rows'], p)
                    if s is not None:
                        known[key] = k, s
                        break
                else:
                    known[key] = len(finals), 0
                    finals.append({'bank': bank, 'n': n, 'at': at, 'wide': w, 'high': h, 'rows': p})
            use[bank, n] = known[key]
    return finals, use


# The rows of each stage from the top, 16 lines each: the number of a row of its map, or
# ('tile', n) for one tile all along, None for an empty row, ('lines',) for even lines.
T = lambda n: ('tile', n)
ROWS = {
    0: (0, 1, 2, 3, 4, T(1), T(1), T(0x33), T(0x33), T(0x33)),
    1: (0, 1, 2, 3, 4, 5, 6, T(0), T(0), T(0)),
    3: (0, 1, 2, 3, 4, T(10), T(9), T(9), T(9), T(9)),
    4: (0, 1, 2, 3, 4, 5, T(11), T(10), T(10), T(10)),
    6: (None, 0, 1, 2, 3, 4, T(10), T(9), T(9), T(9)),
    7: (None, 0, 1, 2, T(2), T(3), ('lines',), ('lines',), 3, ('lines',)),
}


@functools.lru_cache(None)
def tile(bank, n):
    m, p, out = seen(bank), 0xC000 + 128 * n, []
    for y in range(16):
        a, b = m[p], m[p + 1]
        p += 2
        out.append([(a << 8 | b) >> (15 - x) & 1 for x in range(16)])
    return out


@functools.lru_cache(None)
def map_row(bank, r):
    return seen(bank)[0xDA00 + 256 * r:0xDB00 + 256 * r]


if __name__ == '__main__':
    f, u = pictures()
    print(len(f), 'pictures,', sum((p['wide'] + 1) // 2 * ((p['high'] + 15) // 16) for p in f), 'tiles')

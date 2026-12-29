"""Paints the four pictures of the title. The original gives each cell of 8x8 pixels two colours;
here each of its colours has a tone of its own, and a chequer is the tone between."""
import shade
import shapes

AT = 0x8BCE                 # 4 pictures: 64 rows of 10 bytes, then 8 rows of 10 colours
WIDE, HIGH, SIZE = 80, 64, 720
# black, blue, red, magenta, green, cyan, yellow, white: the camouflage, skin, and the sky behind
TONES = [(0, 0, 1), (1, 2, 3), (6, 3, 1), (5, 2, 5), (3, 5, 2), (4, 6, 7), (7, 6, 4), (7, 7, 7)]


def bits(n):
    """(rows of 0 and 1, colour of each cell) of picture n."""
    m, a = shapes.seen(0), AT + SIZE * n
    rows = [[m[a + y * 10 + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(WIDE)] for y in range(HIGH)]
    return rows, [m[a + 640 + c] for c in range(80)]


def paint():
    """(4 pictures of indexes, the palette)"""
    known, out = {(0, 0, 0): 0}, []
    for n in range(4):
        rows, cells = bits(n)

        def get(x, y):
            return rows[y][x] if 0 <= x < WIDE and 0 <= y < HIGH else None

        pic = []
        for y in range(HIGH):
            line = []
            for x in range(WIDE):
                a = cells[(y >> 3) * 10 + (x >> 3)]
                ink, paper = TONES[a & 7], TONES[a >> 3 & 7]
                k = shade.tone(get, x, y)
                k = 0 if k < 0.2 else 1 if k > 0.8 else k
                c = tuple(int(p + (i - p) * k + 0.5) for i, p in zip(ink, paper))
                if c[0] == 7 and c[1] == 0 and c[2] >= 6:
                    c = 7, 1, c[2]
                line.append(known.setdefault(c, len(known)))
            pic.append(line)
        out.append(pic)
    assert len(known) < 227
    pal = [(0, 0, 0)] * 256
    for c, n in known.items():
        pal[n] = c
    return out, pal

"""The memory of the running game, and the place in the disk of each byte.

banks[n] has the 16384 bytes of RAM bank n, as they are when the loader jumps to START.
places[n] has the offset in the disk image of each of those bytes, or -1 for a byte that is not from the disk.
"""
import os
import sys

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
NAME = 'Operation Wolf (Erbe).dsk'
START = 0x8798
FIRST = 0x5CD8                      # tracks 10 to 15 go here, and on
LOADS = (0, 16), (1, 20), (3, 24), (4, 28), (6, 32), (7, 36)    # bank, first of its 4 tracks
PATCH = 0x2420, 0x1A80 + 0x111, 26  # these bytes of the loader go to bank 7 at the end


def disk():
    path = os.path.join(TOP, 'original', NAME)
    if not os.path.exists(path):
        sys.exit('missing: original/' + NAME)
    return open(path, 'rb').read()


def sectors(d):
    """The offsets in the image, of each byte of the disk in the order of its sectors."""
    out, at = [], 256
    while at < len(d) and d[at:at + 10] == b'Track-Info':
        ids = {d[at + 26 + 8 * n]: at + 256 + 512 * n for n in range(d[at + 21])}
        out += [ids[k] for k in sorted(ids)]
        at += 256 + 512 * len(ids)
    return out


def load():
    d = disk()
    s = sectors(d)
    place = lambda n: s[n >> 9] + (n & 511)
    banks = {n: bytearray(16384) for n in range(8)}
    places = {n: [-1] * 16384 for n in range(8)}

    def put(bank, off, n):
        places[bank][off] = place(n)
        banks[bank][off] = d[place(n)]

    for n in range(0xC000 - FIRST):
        a = FIRST + n
        put(5 if a < 0x8000 else 2, a & 0x3FFF, 10 * 4608 + n)
    for bank, track in LOADS:
        for n in range(16384):
            put(bank, n, track * 4608 + n)
    off, n, count = PATCH
    for i in range(count):
        put(7, off + i, n + i)
    return banks, places


def seen(banks, bank=0):
    """64K as the Z80 has it with this bank at 0xC000. The ROM is 0."""
    return bytearray(16384) + banks[5] + banks[2] + banks[bank]

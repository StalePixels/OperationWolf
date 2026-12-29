#!/usr/bin/env python3
"""Decodes every item of map.json into build/map/items/, follows every pointer, and lists the bytes
of the disk that are in no item.

    python3 tools/map/check.py
"""
import json
import os
import sys

sys.dont_write_bytecode = True
import memory  # noqa: E402
import shapes  # noqa: E402

try:
    from PIL import Image
except ImportError:
    sys.exit('Pillow is missing')

OUT = os.path.join(memory.TOP, 'build', 'map', 'items')


def image(rows, name):
    im = Image.new('L', (len(rows[0]), len(rows)))
    im.putdata([v for r in rows for v in r])
    im.save(os.path.join(OUT, name.replace('/', '-') + '.png'))


def bits(data, wide):
    return [[255 if data[y + (x >> 3)] >> (7 - (x & 7)) & 1 else 0 for x in range(wide * 8)] for y in range(0, len(data), wide)]


def script_end(m, at, lo, hi, what):
    """Follows a script to its end. Returns the address after it."""
    while True:
        if not lo <= at < hi:
            sys.exit('%s: a script leaves the records at %04x' % (what, at))
        c = m[at]
        if c < 0xF9:
            if c >= shapes.FRAMES:
                sys.exit('%s: sprite %d at %04x' % (what, c, at))
            at += 4
        elif c >= 0xFE:
            return at + 1
        else:
            if c in (0xFC, 0xFD) and m[at + 1] != 0xFF and (m[at + 1] & 127) > 60:
                sys.exit('%s: record %d at %04x' % (what, m[at + 1], at))
            at += 3 if c == 0xFB else 2


def records(bank, item):
    """Every record of the table, from its first byte to the end of its script. A record that comes by itself has 10
    bytes in front of its script, and one that follows a hit has 6."""
    m = shapes.seen(bank)
    lo = int(item['address'], 16)
    hi, table = lo + item['length'], shapes.word(m, 0xFFF5)
    starts = {n: shapes.word(m, table + 2 * n) for n in range(61)}
    waves, choices = shapes.word(m, 0xFFEF), shapes.word(m, 0xFFF1)
    come = {m[waves + 2 * n + 1] & 127 for n in range(m[0xFFFF])} | {m[choices + n] & 127 for n in range(63)} | set(range(0x13, 0x1B)) | {0x15, 0x1D, 0x1E}
    come |= {n + 1 for n in range(3) if n | 0x80 in m[choices:choices + 63]} | ({4} if 0x82 in m[choices:choices + 63] else set())
    seen, todo, hit = set(), [(n, 10) for n in come], 0
    while todo:
        n, front = todo.pop()
        if (n, front) in seen:
            continue
        seen.add((n, front))
        a = starts[n]
        end = script_end(m, a + front, lo, hi, 'bank %d record %d' % (bank, n))
        links = [(m[a + 6], 6)] if front == 10 else []
        at = a + front
        while at < end:
            c = m[at]
            if c == 0xFC:
                links.append((m[at + 1], 10))
            elif c == 0xFD:
                links.append((m[at + 1], 6))
            at += 4 if c < 0xF9 else 3 if c == 0xFB else 2 if c < 0xFE else 1
        for k, kind in links:
            if k != 0xFF:
                todo.append((k & 127, kind))
                if k & 0x80 and kind == 6:
                    todo.append(((k & 127) + 1, kind))
        hit += front == 6
    return len(seen), hit


def main():
    items = json.load(open(os.path.join(memory.TOP, 'tools', 'map', 'map.json')))
    disk = memory.disk()
    owner = bytearray(len(disk))
    os.makedirs(OUT, exist_ok=True)
    kinds = {}
    for i in items:
        data = b''
        for p in i['pieces']:
            if p['offset'] + p['length'] > len(disk):
                sys.exit(i['id'] + ' is outside of the disk')
            data += disk[p['offset']:p['offset'] + p['length']]
            owner[p['offset']:p['offset'] + p['length']] = b'\1' * p['length']
        a, kind = int(i['address'], 16), i['kind']
        if data != shapes.seen(i['bank'])[a:a + len(data)]:
            sys.exit(i['id'] + ': the disk and the memory are not equal')
        kinds[kind] = kinds.get(kind, 0) + 1
        if kind == 'bitmap':
            image(bits(data, i['width_bytes']), i['id'])
        elif kind == 'font':
            image(bits(data, 1), i['id'])
        elif kind == 'sprite':
            image([[(90, 0, 255)[v] for v in r] for r in shapes.sprite(i['bank'], a, i['width_bytes'], i['height'])], i['id'])
        elif kind == 'tiles':
            rows = [[0] * (52 * 16) for _ in range(16)]
            for t in range(52):
                for y, r in enumerate(shapes.tile(i['bank'], t)):
                    rows[y][t * 16:t * 16 + 16] = [255 * v for v in r]
            image(rows, i['id'])
        elif kind == 'map':
            if max(data) > 51:
                sys.exit(i['id'] + ': tile %d' % max(data))
            rows = []
            for r in range(i['rows']):
                tiles = [shapes.tile(i['bank'], t) for t in data[256 * r:256 * r + 256]]
                rows += [[255 * v for t in tiles for v in t[y]] for y in range(16)]
            image(rows, i['id'])
        elif kind == 'texts':
            with open(os.path.join(OUT, i['id'].replace('/', '-') + '.txt'), 'w') as f:
                f.write(''.join(chr(c & 127) + ('\n' if c & 128 else '') if 32 <= c & 127 < 127 else '<%02X>' % c for c in data))
        elif kind == 'records':
            print('%s: %d records, %d of them after a hit' % ((i['id'],) + records(i['bank'], i)))
    print(len(items), 'items:', ', '.join('%d %s' % (v, k) for k, v in sorted(kinds.items())))
    sector_of = {b for at in memory.sectors(disk) for b in range(at, at + 512)}
    runs = []
    for i in range(len(disk)):
        if not owner[i]:
            what = 'fill' if disk[i] in (0, 0xE5) else 'data'
            if i not in sector_of:
                what = 'headers'
            if runs and runs[-1][1] == i and runs[-1][2] == what:
                runs[-1][1] = i + 1
            else:
                runs.append([i, i + 1, what])
    total = {}
    for a, b, w in runs:
        total[w] = total.get(w, 0) + b - a
    print('in no item:', ', '.join('%d bytes of %s' % (v, k) for k, v in total.items()))
    merged = []
    for a, b, w in runs:
        if w == 'data' or merged and w == 'fill' and merged[-1][1] == a and b - a < 16:
            if merged and merged[-1][1] == a:
                merged[-1][1] = b
            else:
                merged.append([a, b])
    for a, b in merged:
        if b - a >= 8:
            where = next(('bank %d, %04X' % (bank, PLACE[bank].index(a) + {2: 0x8000, 5: 0x4000}.get(bank, 0xC000)) for bank in PLACE if a in PLACE[bank]), 'only on the disk')
            print('  %d to %d: %s' % (a, b - 1, where))


PLACE = memory.load()[1]
if __name__ == '__main__':
    main()

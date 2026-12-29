#!/usr/bin/env python3
"""Writes map.json: every item of the original, from the tables that lead to it.

    python3 tools/map/items.py
"""
import json
import os
import sys

sys.dont_write_bytecode = True
import memory  # noqa: E402
import shapes  # noqa: E402

BANKS, PLACES = memory.load()
STAGE = {0: 'setup', 1: 'jungle', 3: 'village', 4: 'magazine', 6: 'camp', 7: 'airport'}


def pieces(bank, a, n):
    """The places in the disk of n bytes at address a."""
    out = []
    for i in range(a, a + n):
        b = 5 if i < 0x8000 else 2 if i < 0xC000 else bank
        at = PLACES[b][i & 0x3FFF]
        if at < 0:
            sys.exit('%04x of bank %d is not from the disk' % (i, bank))
        if out and out[-1]['offset'] + out[-1]['length'] == at:
            out[-1]['length'] += 1
        else:
            out.append({'file': 1, 'offset': at, 'length': 1})
    return out


def main():
    items = []

    def add(name, kind, bank, a, n, **more):
        items.append(dict({'id': name, 'kind': kind, 'bank': bank, 'address': '0x%04X' % a, 'length': n, 'pieces': pieces(bank, a, n)}, **more))

    m = shapes.seen(0)
    add('front/texts', 'texts', 0, 0x5CD8, 0x70)
    add('front/way-out', 'code', 0, 0x5D5D, 0x12)
    add('front/start', 'code', 0, 0x788F, 0x2AE)
    add('front/key-names', 'texts', 0, 0x7B3D, 0x20)
    add('front/keys', 'table', 0, 0x7B5D, 0x30)
    add('front/name-texts', 'texts', 0, 0x7B8D, 0x3F)
    add('front/best', 'code', 0, 0x7BCC, 0x168)
    add('front/best-table', 'table', 0, 0x7D34, 0x73)
    add('front/cheat', 'code', 0, 0x7DA7, 0x3F)
    add('front/play-texts', 'texts', 0, 0x7DE6, 0x152)
    add('front/waits', 'code', 0, 0x7F38, 0xAD)
    add('panel/picture', 'bitmap', 0, 0x8000, 1728, width_bytes=9, height=192)
    add('panel/colours', 'attributes', 0, 0x86C0, 216)
    add('front/title', 'code', 0, 0x8798, 0x175)
    add('front/makers', 'texts', 0, 0x890D, 0xA4)
    add('front/big-letters', 'code', 0, 0x89B1, 0x45)
    add('fonts/main', 'font', 0, 0x89F6, 472, count=59)
    for n in range(4):
        add('title/picture%d' % n, 'bitmap', 0, 0x8BCE + 720 * n, 640, width_bytes=10, height=64)
        add('title/colours%d' % n, 'attributes', 0, 0x8BCE + 720 * n + 640, 80)
    add('play/blits', 'code', 0, 0x9A00, 0xB6)
    add('play/state', 'variables', 0, 0x9AB6, 0x18)
    add('play/pass', 'code', 0, 0x9ACE, 0x4F7)
    add('play/continue-text', 'texts', 0, 0x9FC5, 0xF)
    add('play/things', 'code', 0, 0x9FD4, 0x8FB)
    add('play/copy-table', 'table', 0, 0xA8CF, 80)
    add('sound/player', 'code', 0, 0xA91F, 0x495)
    add('sound/pitches', 'table', 0, 0xADB4, 192)
    add('sound/chords', 'table', 0, 0xAE74, 65)
    add('sound/shapes', 'table', 0, 0xAEB5, 193)
    add('sound/tunes', 'table', 0, 0xAF76, 31)
    add('sound/effect-player', 'code', 0, 0xAF95, 0xFD)
    add('sound/effects', 'table', 0, 0xB092, 0xD1)
    add('sound/chance', 'code', 0, 0xB163, 0x1F)
    add('sound/patterns', 'tune', 0, 0xB182, 0x3AE - 0x182)
    add('play/ground', 'code', 0, 0xBF4B, 0xB5)
    for n, a in enumerate((0xBB4E, 0xBB8E, 0xBBCE)):
        add('sight/%d' % n, 'sprite', 0, a, 64, width_bytes=2, height=16)
    for n, a in enumerate((0x712F, 0x713F, 0x714F)):
        add('panel/icon%d' % n, 'bitmap', 0, a, 16, width_bytes=2, height=8)
    done = set()
    for bank in shapes.BANKS:
        s, name = shapes.seen(bank), STAGE[bank]
        for n in range(shapes.FRAMES):
            at, w, h = shapes.entry(bank, n)
            key = (at, w, h, bank if at >= 0xC000 else 0)
            if at and w and key not in done:
                done.add(key)
                add('%s/sprite%d' % (name if at >= 0xC000 else 'common', n), 'sprite', key[3], at, w * h * 2, width_bytes=w, height=h, masked=True)
        rows = sum(isinstance(r, int) for r in shapes.ROWS[bank])
        head = lambda k: shapes.word(s, k)
        add(name + '/tiles', 'tiles', bank, 0xC000, 52 * 128, count=52)
        add(name + '/map', 'map', bank, 0xDA00, rows * 256, rows=rows)
        add(name + '/sprite-table', 'table', bank, head(0xFFED), 408)
        add(name + '/counts', 'table', bank, head(0xFFF7), 11)
        add(name + '/pace', 'table', bank, head(0xFFF9), 32)
        add(name + '/map-code', 'code', bank, head(0xFFFB), head(0xFFE7) - head(0xFFFB))
        add(name + '/texts', 'texts', bank, head(0xFFE7), head(0xFFEB) - head(0xFFE7))
        add(name + '/ground-code', 'code', bank, head(0xFFEB), head(0xFFEF) - head(0xFFEB))
        add(name + '/waves', 'table', bank, head(0xFFEF), 2 * s[0xFFFF])
        a = head(0xFFEF) + 2 * s[0xFFFF]
        add(name + '/records', 'records', bank, a, head(0xFFF1) - a)
        add(name + '/choices', 'table', bank, head(0xFFF1), 64)
        add(name + '/scores', 'table', bank, head(0xFFF3), 8)
        add(name + '/record-table', 'table', bank, head(0xFFF5), 122)
        if bank in (6, 7):
            add(name + '/first-things', 'table', bank, 0xFFC5, 34)
        add(name + '/head', 'table', bank, 0xFFE7, 25)
    path = os.path.join(memory.TOP, 'tools', 'map', 'map.json')
    with open(path, 'w') as f:
        f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in items) + '\n]\n')
    print(len(items), 'items')


if __name__ == '__main__':
    main()

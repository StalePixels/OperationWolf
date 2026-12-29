#!/usr/bin/env python3
"""The place of the ground: the original's own drawing beside the formula of view.c, for each stage,
each phase and some columns of the map. rules.py runs it.

    ground.py PROGRAM MEMORY-FOLDER
"""
import os
import subprocess
import sys

sys.dont_write_bytecode = True
TOP = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import shapes  # noqa: E402

bad = 0
for stage, bank in enumerate(shapes.BANKS):
    rows = sum(isinstance(r, int) for r in shapes.ROWS[bank])
    down = bank in (0, 6, 7)
    for phase in range(1, 8):
        for column in (0, 37, 200, 250):
            out = subprocess.run([sys.argv[1], os.path.join(sys.argv[2], 'start%d.bin' % stage), str(phase), str(column), str(bank), str(rows)],
                                 stdout=subprocess.PIPE).stdout
            camera = (column * 16 + 8 - 2 * phase if down else column * 16 + 2 * phase) & 4095
            wrong = 0
            for y in range(160):
                r = shapes.ROWS[bank][y >> 4]
                for x in range(184):
                    w = (camera + x) & 4095
                    if r is None:
                        v = 0
                    elif isinstance(r, int):
                        v = shapes.tile(bank, shapes.map_row(bank, r)[w >> 4])[y & 15][w & 15]
                    elif r[0] == 'tile':
                        v = shapes.tile(bank, r[1])[y & 15][w & 15]
                    else:
                        continue
                    wrong += v != out[y * 23 + (x >> 3)] >> (7 - (x & 7)) & 1
            if wrong > 1:                   # one tile of the jungle has a wrong point in its moved copies
                bad += 1
                print('stage %d phase %d column %d: %d pixels differ' % (stage, phase, column, wrong))
print('ground:', 'differs' if bad else 'equal')
sys.exit(bad > 0)

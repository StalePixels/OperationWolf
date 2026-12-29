#!/usr/bin/env python3
"""The rules beside the original's own code, in all stages.

    rules.py [PASSES [SEEDS]]

Both get the same keys and random numbers. After each pass every thing, count, sound and the score
must be equal. A game stops at the end of the stage or of the player, and where the original
writes over its own memory or takes a record that is not there. It needs the original in original/ and a C compiler.
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.dont_write_bytecode = True
TOP = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import memory  # noqa: E402
import shapes  # noqa: E402

OUT = os.path.join(TOP, 'build', 'test')
passes = sys.argv[1] if len(sys.argv) > 1 else '1600'
seeds = int(sys.argv[2]) if len(sys.argv) > 2 else 40


def cc(name, *files):
    subprocess.check_call([os.environ.get('CC', 'cc'), '-O2', '-w', '-DHOST', '-I' + os.path.join(TOP, 'src'), '-o', os.path.join(OUT, name)]
                          + [os.path.join(TOP, f) for f in files])


os.makedirs(OUT, exist_ok=True)
cc('rules', 'test/rules/compare.c', 'src/rules/rules.c', 'src/game/state.c')
cc('tunes', 'test/tunes/compare.c', 'src/game/tune.c')
cc('ground', 'test/rules/ground.c')
for n, bank in enumerate(shapes.BANKS):
    with open(os.path.join(OUT, 'stage%d.bin' % n), 'wb') as f:
        f.write(shapes.seen(bank))
    subprocess.check_call([os.path.join(OUT, 'rules'), os.path.join(OUT, 'stage%d.bin' % n), str(n), '1', '0', os.path.join(OUT, 'start%d.bin' % n)])


def one(job):
    stage, seed = job
    r = subprocess.run([os.path.join(OUT, 'rules'), os.path.join(OUT, 'stage%d.bin' % stage), str(stage), str(seed), passes], stdout=subprocess.PIPE, text=True)
    return r.returncode, r.stdout


with ThreadPoolExecutor(8) as pool:
    results = list(pool.map(one, [(s, k) for s in range(6) for k in range(1, seeds + 1)]))
bad = [t for c, t in results if c]
print('rules: %d games, %d passes' % (len(results), sum(int(t.split(': ')[1].split()[0]) for c, t in results if not c)), 'equal' if not bad else 'DIFFERENT')
print('   stopped where the original writes over itself:', sum('itself' in t for _, t in results))
print(''.join(bad[:4]), end='')
r = subprocess.run([os.path.join(OUT, 'tunes'), os.path.join(OUT, 'stage0.bin')], stdout=subprocess.PIPE, text=True)
print('tunes and effects:', 'equal' if not r.returncode else r.stdout)
g = subprocess.run([sys.executable, os.path.join(TOP, 'test', 'rules', 'ground.py'), os.path.join(OUT, 'ground'), OUT], stdout=subprocess.PIPE, text=True)
print(g.stdout, end='')
sys.exit(bool(bad) or r.returncode or g.returncode)

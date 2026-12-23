#!/usr/bin/env python3
"""Compare LGN-544-TLF approach runs: how many draws the sub-area's generator made before room 1, and from where.

Usage: python3 -I levels/LGN-544-TLF/approach_cmp.py <run dir>...   (runs of recomp/run_course.sh; reads rng.bin)

The sub-area generator is taken to be the object that serves the WAIT box's coin blasters (site 0x1140980). Room 1's
arrival is the first new-actor batch (site 0x128712c) after update 900, which is when its blasters' Magikoopas and
the room's other actors start; the index there is the number of the generator's draws before it.
"""
import collections
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools'))
import read_rng  # noqa: E402

B = 0x7000000000
COIN, BIRTH = B + 0x1140980, B + 0x128712c

for run in sys.argv[1:]:
    r = read_rng.load(os.path.join(run, 'rng.bin'))
    coins_all = r[r['lr'] == COIN]
    obj = collections.Counter(coins_all['obj'].tolist()).most_common(1)[0][0]
    m = r[r['obj'] == obj]
    coins = m[m['lr'] == COIN]
    births = m[(m['lr'] == BIRTH) & (m['pos'] > 900)]
    arr = int(births['pos'].min()) if len(births) else -1
    corr = m[(m['pos'] > coins['pos'].max()) & (m['pos'] < arr)]
    sites = {hex(k - B): v for k, v in collections.Counter(corr['lr'].tolist()).items()}
    print(f'{os.path.basename(run.rstrip("/"))}: sub-area entry {m["pos"].min()}, coin draws {len(coins)} '
          f'(updates {coins["pos"].min()}..{coins["pos"].max()}), corridor draws {len(corr)} {sites}, '
          f'room 1 arrival {arr} (entry + {arr - m["pos"].min()}), index at arrival {int((m["pos"] < arr).sum())}')

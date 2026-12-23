#!/usr/bin/env python3
"""Summarise a hand-play input log written by play_room.sh (LOCK_KEYLOG in recomp_patches/lockhook.c).

Usage: python3 -I read_keylog.py [log; default: the newest extracted/play/keys-*.txt]
Each line of the log is one player update: count, button bits (hex), x, y, left stick x, y. An attempt starts when
Mario is back at the course start. For every attempt that reached the hidden top row (y = 368 in the blind room) this
prints each change of the held buttons from then on, how many updates (sixtieths of a second) each state lasted, and
where Mario was when it ended.
"""
import glob, os, sys
B = {0x1: 'A', 0x2: 'B', 0x4: 'X', 0x8: 'Y', 0x40: 'L', 0x80: 'R', 0x100: 'ZL', 0x200: 'ZR',
     0x1000: 'LEFT', 0x2000: 'UP', 0x4000: 'RIGHT', 0x8000: 'DOWN'}
def nm(r):
    s = '+'.join(n for m, n in B.items() if r[1] & m)
    if r[4] or r[5]: s += ' stick(%+d,%+d)' % (round(r[4] / 32767), round(r[5] / 32767))
    return s or '-'
here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))   # the repo root
path = sys.argv[1] if len(sys.argv) > 1 else max(glob.glob(os.path.join(here, 'extracted/play/keys-*.txt')), key=os.path.getmtime)
rows = []
for l in open(path):
    f = l.split()
    if len(f) >= 4: rows.append((int(f[0]), int(f[1], 16), float(f[2]), float(f[3]), int(f[4]) if len(f) > 5 else 0, int(f[5]) if len(f) > 5 else 0))
starts = [0] + [i for i in range(1, len(rows)) if rows[i][2:4] == (72.0, 16.0) and rows[i - 1][2:4] != (72.0, 16.0)]
atts = [rows[a:b] for a, b in zip(starts, starts[1:] + [len(rows)])]
print(f'{path}: {len(rows)} updates, {len(atts)} attempts')
for k, a in enumerate(atts):
    i0 = next((i for i, r in enumerate(a) if abs(r[3] - 368) < .01 and r[2] < 360 and i > 200), None)
    door = any(abs(r[2] - 392) < 1 and abs(r[3] - 96) < 1 for r in a); lock = any(abs(r[2] - 784) < 1 and abs(r[3] - 32) < 1 for r in a)
    print(f'attempt {k + 1}: {len(a)} updates, ends at x {a[-1][2]:.1f} y {a[-1][3]:.1f}' + ('' if i0 is not None else ' (never on the top row)')
          + (' THROUGH THE DOOR' if door else '') + (' INTO THE LOCK' if lock else ''))
    if i0 is None: continue
    prev = None; since = i0
    for i in range(max(0, i0 - 40), len(a)):
        if prev is None or nm(a[i]) != prev:
            if prev is not None: print('   %-30s %4d upd  -> x %.2f y %.2f' % (prev, i - since, a[i - 1][2], a[i - 1][3]))
            prev, since = nm(a[i]), i
        if door and abs(a[i][2] - 392) < 1 and abs(a[i][3] - 96) < 1: break
    print('   %-30s %4d upd  -> x %.2f y %.2f' % (prev, i + 1 - since, a[i][2], a[i][3]))

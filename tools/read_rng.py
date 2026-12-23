#!/usr/bin/env python3
"""Summarise a LOCK_RNG_OUT file. Usage: read_rng.py rng.bin [lo hi]  (pad positions; default: all with pos >= 0)
Prints calls per generator object and per call site (return address relative to main = 0x7000000000)."""
import sys, numpy as np, collections
dt = np.dtype([('pos', '<i8'), ('lr', '<u8'), ('obj', '<u8'), ('s', '<u4', 4), ('reg', '<u8', 5)])
def load(p): return np.fromfile(p, dtype=dt)
if __name__ == '__main__':
    r = load(sys.argv[1]); lo = int(sys.argv[2]) if len(sys.argv) > 2 else 0; hi = int(sys.argv[3]) if len(sys.argv) > 3 else 1 << 60
    print(len(r), 'calls total;', int((r['pos'] < 0).sum()), 'before the first player update')
    m = r[(r['pos'] >= lo) & (r['pos'] < hi)]
    for obj, n in collections.Counter(m['obj'].tolist()).most_common(8):
        mm = m[m['obj'] == obj]
        print(f'obj {obj:#x}: {n} calls, pos {mm["pos"].min()}..{mm["pos"].max()}, first state {mm["s"][0].tolist()}')
        for lr, k in collections.Counter(mm['lr'].tolist()).most_common(12):
            pp = mm['pos'][mm['lr'] == lr]
            print(f'    site main+{lr-0x7000000000:#x}: {k} calls, pos {pp.min()}..{pp.max()}')

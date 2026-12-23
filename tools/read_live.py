#!/usr/bin/env python3
"""Read a LOCK_LIVE_OUT file (recomp/patches/lockhook.c): the live actors of the player's area at each player update.

Usage: read_live.py live.bin [profile id ...]     one line per actor: when and where it was first and last seen, and its name
Importable: records(path) yields (pos, px, py, count, actors); actors is a numpy array with fields
serial, prof, parked, b521, x, y, vx, vy, w520 (x, y in px, 16 per tile, y up, the actor's feet).
lives(path) -> {serial: dict(prof, first, last, x0, y0, x1, y1)}, last_pos.
"""
import sys, struct, numpy as np
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from smm2_names import prof
ACT = np.dtype([('serial', '<u4'), ('prof', '<u2'), ('parked', 'u1'), ('b521', 'u1'),
                ('x', '<f4'), ('y', '<f4'), ('vx', '<f4'), ('vy', '<f4'), ('w520', '<u4')])
def records(path):
    d = open(path, 'rb').read(); o = 0
    while o + 24 <= len(d):
        pos, px, py, count, n = struct.unpack_from('<qffII', d, o); o += 24
        if o + n * ACT.itemsize > len(d): break
        yield pos, px, py, count, np.frombuffer(d, ACT, n, o); o += n * ACT.itemsize
def lives(path):
    out = {}; pos = -1
    for pos, px, py, count, a in records(path):
        for r in a:
            s = int(r['serial']); e = out.get(s)
            if e is None: e = out[s] = dict(prof=int(r['prof']), first=pos, x0=float(r['x']), y0=float(r['y']))
            e['last'] = pos; e['x1'] = float(r['x']); e['y1'] = float(r['y'])
    return out, pos
if __name__ == '__main__':
    want = {int(v) for v in sys.argv[2:]}
    lv, end = lives(sys.argv[1])
    for s, e in sorted(lv.items()):
        if want and e['prof'] not in want: continue
        gone = '' if e['last'] == end else f" gone after {e['last']}"
        print(f"serial {s:5d} prof {e['prof']:3d} from {e['first']:6d} at ({e['x0']/16:6.2f},{e['y0']/16:6.2f})"
              f" last ({e['x1']/16:6.2f},{e['y1']/16:6.2f}){gone}  {prof(e['prof'])}")

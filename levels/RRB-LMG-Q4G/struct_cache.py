#!/usr/bin/env python3
"""Cache the per-update tracks of chosen profiles from a LOCK_LIVE_OUT log as one .npz (structural tests, 2026-12-04).

Usage: struct_cache.py <run name> [first update, default 12200]
Writes extracted/levels/RRB-LMG-Q4G/struct/<run>.npz: pos (updates), and for each profile in PROFS an array
<name>_serial, and <name>_x/_y/_vx/_vy/_w (updates x actors, NaN where the actor is not alive), plus Mario's px, py.
"""
import sys, os, numpy as np
sys.path.insert(0, 'tools')
from read_live import records
PROFS = {244: 'star', 95: 'goomba', 162: 'db', 24: 'seesaw', 47: 'icicle'}
def main():
    run = sys.argv[1]; first = int(sys.argv[2]) if len(sys.argv) > 2 else 12200
    path = f'extracted/levels/RRB-LMG-Q4G/runs/{run}/live.bin'
    rows = []; poss = []; mar = []
    for pos, px, py, count, a in records(path):
        if pos < first: continue
        poss.append(pos); mar.append((px, py)); rows.append(a[np.isin(a['prof'], list(PROFS))].copy())
    out = dict(pos=np.array(poss), mario=np.array(mar, dtype=np.float32))
    for prof, name in PROFS.items():
        ser = sorted({int(s) for a in rows for s in a['serial'][a['prof'] == prof]})
        idx = {s: i for i, s in enumerate(ser)}
        arr = {k: np.full((len(rows), len(ser)), np.nan, np.float32) for k in ('x', 'y', 'vx', 'vy')}
        w = np.zeros((len(rows), len(ser)), np.uint32); pk = np.zeros((len(rows), len(ser)), np.uint8)
        for t, a in enumerate(rows):
            for r in a[a['prof'] == prof]:
                j = idx[int(r['serial'])]
                for k in arr: arr[k][t, j] = r[k]
                w[t, j] = r['w520']; pk[t, j] = r['parked'] | (r['b521'] << 4)
        out[name + '_serial'] = np.array(ser)
        for k in arr: out[f'{name}_{k}'] = arr[k]
        out[name + '_w'] = w; out[name + '_pk'] = pk
    dst = f'extracted/levels/RRB-LMG-Q4G/struct/{run}.npz'
    np.savez_compressed(dst, **out)
    print(run, 'updates', poss[0], poss[-1], {n: len(out[n + '_serial']) for n in PROFS.values()}, '->', dst)
main()

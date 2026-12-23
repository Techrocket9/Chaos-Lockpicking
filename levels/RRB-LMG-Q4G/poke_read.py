#!/usr/bin/env python3
"""Read a batch of same-code perturbation trials (poke_trials.py; structure.md): each poked trial against its own
unpoked base, from the seesaw's angle and speed per update (.fld) and the Goombas' arrival times at x 232.5.

Usage: poke_read.py <run name>      (runs/<run>/trials.jsonl and runs/<run>/fld/)
Per trial: when the angle first differs, when the difference first passes 0.1, 1 and 10 degrees, whether the two runs
are bit for bit the same again at the end (and from when), and how many Goombas after the poke arrive at x 232.5 on
the same update as in the base before the first that does not.
"""
import sys, json, os, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from struct_seesaw import fld_series
def arrivals(row):
    out = {}
    for c in row.get('cross', []):
        if c[1] == 0 and c[2] not in out: out[c[2]] = c[0]
    return out
def main():
    run = sys.argv[1]; R = f'extracted/levels/RRB-LMG-Q4G/runs/{run}'
    rows = {}
    for l in open(R + '/trials.jsonl'):
        r = json.loads(l); rows[r['name']] = r
    res = []
    for name, r in sorted(rows.items()):
        k, what = name.split('.', 1)
        if what == 'base' or 'fail' in r: continue
        b = rows.get(k + '.base')
        if b is None: continue
        p0, a0, s0 = fld_series(f'{R}/fld/{k}.base.fld'); p, a, s = fld_series(f'{R}/fld/{name}.fld')
        n = min(len(a), len(a0)); da = np.abs(a[:n] - a0[:n]); ds = np.abs(s[:n].astype(np.float64) - s0[:n])
        diff = (da > 0) | (ds > 0)
        nz = np.nonzero(diff)[0]
        first = int(p[nz[0]]) if len(nz) else None
        last = int(p[nz[-1]]) if len(nz) else None
        same_end = bool(len(nz) == 0 or nz[-1] < n - 200)
        def passes(th):
            i = np.nonzero(da > th)[0]
            return int(p[i[0]]) if len(i) else None
        t_poke = int(what[1:].split('.')[0])
        A0 = arrivals(b); A = arrivals(r)
        after = sorted((t, sr) for sr, t in A0.items() if t > t_poke)
        kept = 0
        for t, sr in after:
            if A.get(sr) == t: kept += 1
            else: break
        alls = sum(1 for t, sr in after if A.get(sr) == t)
        res.append((k, what, t_poke, first, passes(0.1), passes(1.0), passes(10.0), same_end, last, kept, alls, len(after), float(da.max())))
    print('code what              poke   first  >0.1deg  >1deg  >10deg  same-at-end(last diff)  goombas kept in a row / same in all / after the poke   max deg')
    for x in res:
        k, what, tp, first, p01, p1, p10, same, last, kept, alls, na, mx = x
        f = lambda v: '   -  ' if v is None else '%6d' % (v - tp)
        print(f'{k:>3} {what:<18} {tp:6d} {f(first)} {f(p01)} {f(p1)} {f(p10)}   {"yes" if same else "no ":3} {"" if last is None else last - tp:>7}   {kept:3d} / {alls:3d} / {na:3d}   {mx:8.3f}')
    # by poke size
    print()
    for key in sorted({x[1].split('.', 1)[1] for x in res}):
        sel = [x for x in res if x[1].split('.', 1)[1] == key]
        kind = {x[1][0] for x in sel}
        t1 = [x[5] - x[2] for x in sel if x[5] is not None]
        print(f'size {key:>9} ({"".join(sorted(kind))}): trials {len(sel):3d}  never differ {sum(x[3] is None for x in sel):2d}  same again at the end {sum(x[7] for x in sel):2d}  pass 1 degree {len(t1):2d}'
              + (f'  after median {int(np.median(t1))} (min {min(t1)}, max {max(t1)}) updates' if t1 else '')
              + f'  Goombas kept in a row: median {int(np.median([x[9] for x in sel]))}')
main()

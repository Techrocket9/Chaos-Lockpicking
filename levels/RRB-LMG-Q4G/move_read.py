#!/usr/bin/env python3
"""Read a batch of smallest key changes (poke_trials.py moves; structure.md): each trial against its code's unchanged
run, from the seesaw's angle and speed per update (.fld), the stars' fall out of the pen (crossing rule 6,
"244:y:<200"), where the stars are every 200 updates (snap) and the 60 drops.

Usage: move_read.py <run name>      (runs/<run>/trials.jsonl and runs/<run>/fld/)
Per trial: how the moved star's fall out of the pen changed (updates later, px to the right), when the seesaw first
differs, when the angle difference first passes 0.1, 1 and 10 degrees (updates after 12,233, the release), how many
drops from the first keep the target Goomba's arrival, how many of the 60 do, and whether the run is the base's again
at the end. Updates are a trial's count (one more than a plain run's log).
"""
import sys, json, os, numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
from struct_seesaw import fld_series
import warp_code as W
REL = 12233
def fall(r): return {c[2]: c for c in r.get('cross', []) if c[1] == 6}
def tracks(r):
    out = {}
    for pos, ser, prof, x, y in r.get('snap', []):
        if prof == 244: out.setdefault(ser, []).append((pos, x, y))
    return out
def main():
    run = sys.argv[1]; R = f'extracted/levels/RRB-LMG-Q4G/runs/{run}'
    rows = {}
    for l in open(R + '/trials.jsonl'):
        r = json.loads(l); rows[r['name']] = r
    res = []
    print('code move           fall-out of the moved star(s)       seesaw first differs  >0.1deg  >1deg  >10deg   drops kept from the first / same of 60   same at the end')
    for name, r in sorted(rows.items()):
        k, kind, *sers = name.split('.')
        if kind == 'base': continue
        if 'fail' in r: print(k, name, 'FAILED', r['fail']); continue
        b = rows[k + '.base']
        p0, a0, s0 = fld_series(f'{R}/fld/{k}.base.fld'); p, a, s = fld_series(f'{R}/fld/{name}.fld')
        n = min(len(a), len(a0)); da = np.abs(a[:n] - a0[:n]); ds = np.abs(s[:n].astype(np.float64) - s0[:n])
        nz = np.nonzero((da > 0) | (ds > 0))[0]
        first = int(p[nz[0]]) - REL if len(nz) else None
        same_end = bool(len(nz) == 0 or nz[-1] < n - 200)
        def passes(th):
            i = np.nonzero(da > th)[0]
            return int(p[i[0]]) - REL if len(i) else None
        sb, _ = W.score_line(b); sr, _ = W.score_line(r)
        ob = [off for _, _, off, _ in sb]; orr = [off for _, _, off, _ in sr]
        kept = next((i for i, (u, v) in enumerate(zip(ob, orr)) if u != v), min(len(ob), len(orr)))
        alls = sum(u == v for u, v in zip(ob, orr))
        F0, F1 = fall(b), fall(r); what = []
        for sr_ in sers:
            e0, e1 = F0.get(int(sr_)), F1.get(int(sr_))
            what.append('?' if not e0 or not e1 else f'{e1[0] - e0[0]:+d} upd {e1[3] - e0[3]:+.1f} px' + ('' if e1[5] == e0[5] else ' turned'))
        others = sum(1 for s_ in F0 if str(s_) not in sers and F0[s_] != F1.get(s_))
        note = ''
        if kind == 'tw':
            T = tracks(r); ta, tb = T.get(int(sers[0]), []), T.get(int(sers[1]), [])
            note = f'  twins together at all {len(ta)} snapshots: {ta == tb and len(ta) > 0}'
        f = lambda v: '    - ' if v is None else '%6d' % v
        print(f'{k:>3} {kind + "." + ".".join(sers):<15} {"; ".join(what):<34} {f(first):>12}        {f(passes(0.1))} {f(passes(1.0))} {f(passes(10.0))}      {kept:3d} / {alls:3d}        {"yes" if same_end else "no"}'
              + (f'  ({others} other stars fall out differently)' if others else '') + note)
        jump = any(abs(F1[int(s_)][0] - F0[int(s_)][0]) > 1 for s_ in sers if int(s_) in F0 and int(s_) in F1)
        res.append((k, kind, first, passes(1.0), kept, alls, same_end, jump, len(ob)))
    print()
    print('kind   trials  never differ  same at the end  pass 1 degree: median (min..max) updates after the release   drops kept: median, and trials keeping >= 3, 5, 10, 20, 40, all')
    for kind in ('id', 'tw', 'c+1', 'c-1', 'x+1', 'x-1', 'x+6', 'x-6', 'bal'):
        for part, sel in (('', [x for x in res if x[1] == kind and not x[7]]), (' (fall-out moved by a whole hop)', [x for x in res if x[1] == kind and x[7]])):
            if not sel: continue
            t1 = [x[3] for x in sel if x[3] is not None]; kp = [x[4] for x in sel]
            print(f'{kind:<5} {len(sel):6d} {sum(x[2] is None for x in sel):10d} {sum(x[6] for x in sel):14d}          '
                  + (f'{int(np.median(t1)):6d} ({min(t1)}..{max(t1)})' if t1 else '     -') + f'{"":24s}{int(np.median(kp)):3d}   '
                  + ' '.join(str(sum(v >= q for v in kp)) for q in (3, 5, 10, 20, 40)) + f' {sum(x[4] >= x[8] for x in sel)}' + part)
    gentle = [x for x in res if x[1] in ('c+1', 'c-1', 'x+1', 'x-1', 'x+6', 'x-6') and not x[7]]
    if gentle:
        kp = np.array([x[4] for x in gentle]); t1 = np.array([x[3] if x[3] is not None else 10**9 for x in gentle])
        print(f'\nall single-star moves that did not move the fall-out by a hop ({len(gentle)}): drops kept from the first, by code:')
        for k in sorted({x[0] for x in gentle}):
            v = np.array([x[4] for x in gentle if x[0] == k]); print(f'  code {k}: median {int(np.median(v))}, mean {v.mean():.1f}, max {v.max()}, sorted {sorted(v.tolist())}')
        print('  share still keeping every drop up to drop d: ' + '  '.join(f'd={d}: {np.mean(kp >= d):.2f}' for d in (1, 2, 3, 4, 5, 6, 8, 10, 15, 20, 30)))
        print('  share whose angle is still within 1 degree of the base t updates after the release: ' + '  '.join(f't={t}: {np.mean(t1 > t):.2f}' for t in (200, 400, 600, 800, 1000, 1500, 2000, 3000, 5000)))
main()

#!/usr/bin/env python3
"""Read a batch of pair moves (poke_trials.py pairs; structure.md, "A tool-assisted key"): changes of two stars made
to cancel, each against the run it was made from.

Usage: pair_read.py <run name>      (runs/<run>/trials.jsonl and runs/<run>/fld/)
Comparisons, per pair of stars A, B (B set onto A's path):
  spread     pd against pb   the clocks e, e + 1 become e - 1, e + 2 (A one ahead, B one more behind)
  wide       pw against pb   e - 2, e + 3
  split      pa against tb   twins at e, e become e - 1, e + 1
  A ahead    pa against pb   one star moved by one update (the control: a single smallest move)
  B behind   pl against pb   the same, the other star
  B behind'  pb against tb   the same, from the twins
  exchange   px against pb   A and B exchanged: must be the same run
Per comparison: how the two stars' fall out of the pen changed (crossing rule 6), when the seesaw first differs and
when its angle is 0.1, 1 and 10 degrees off (updates after 12,233, the release), how many drops from the first keep
the target Goomba's arrival exactly, and within one update, and whether the run is the other again at the end.
Updates are a trial's count (one more than a plain run's log).
"""
import sys, json, os, numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
from struct_seesaw import fld_series
import warp_code as W
REL = 12233
CMP = [('spread', 'pd', 'pb'), ('wide', 'pw', 'pb'), ('split', 'pa', 'tb'), ('A ahead', 'pa', 'pb'), ('B behind', 'pl', 'pb'),
       ("B behind'", 'pb', 'tb'), ('exchange', 'px', 'pb')]
def fall(r): return {c[2]: c for c in r.get('cross', []) if c[1] == 6}
def main():
    run = sys.argv[1]; R = f'extracted/levels/RRB-LMG-Q4G/runs/{run}'
    rows = {}
    for l in open(R + '/trials.jsonl'):
        r = json.loads(l)
        if 'fail' in r: print(r['name'], 'FAILED', r['fail']); continue
        rows[r['name']] = r
    ser = {}
    def series(name):
        if name not in ser: ser[name] = fld_series(f'{R}/fld/{name}.fld')
        return ser[name]
    res = []
    print('code pair      what        fall-out of A; B                       seesaw first differs  >0.1deg  >1deg  >10deg   drops kept exactly / within one update   same at the end')
    pairs = sorted({tuple(n.split('.')[:1] + n.split('.')[2:]) for n in rows if n.split('.')[1] == 'pb'})
    for k, a_, b_ in pairs:
        for what, new, old in CMP:
            n1, n0 = f'{k}.{new}.{a_}.{b_}', f'{k}.{old}.{a_}.{b_}'
            if n1 not in rows or n0 not in rows: continue
            r, b = rows[n1], rows[n0]
            p0, a0, s0 = series(n0); p, a, s = series(n1)
            n = min(len(a), len(a0)); da = np.abs(a[:n] - a0[:n]); ds = np.abs(s[:n].astype(np.float64) - s0[:n])
            nz = np.nonzero((da > 0) | (ds > 0))[0]
            first = int(p[nz[0]]) - REL if len(nz) else None
            same_end = bool(len(nz) == 0 or nz[-1] < n - 200)
            def passes(th):
                i = np.nonzero(da > th)[0]
                return int(p[i[0]]) - REL if len(i) else None
            ob = [off for _, _, off, _ in W.score_line(b)[0]]; orr = [off for _, _, off, _ in W.score_line(r)[0]]
            m = min(len(ob), len(orr))
            kept = next((i for i in range(m) if ob[i] != orr[i]), m)
            near = next((i for i in range(m) if (ob[i] is None) != (orr[i] is None) or (ob[i] is not None and abs(ob[i] - orr[i]) > 1)), m)
            F0, F1 = fall(b), fall(r); desc = []
            for sr in (int(a_), int(b_)):
                e0, e1 = F0.get(sr), F1.get(sr)
                desc.append('?' if not e0 or not e1 else f'{e1[0] - e0[0]:+d} upd {e1[3] - e0[3]:+.1f} px')
            hop = any(sr in F0 and sr in F1 and abs(F1[sr][0] - F0[sr][0]) > 6 for sr in (int(a_), int(b_)))
            f = lambda v: '    - ' if v is None else '%6d' % v
            print(f'{k:>3} {a_ + "." + b_:<9} {what:<10} {"; ".join(desc):<38} {f(first):>12}        {f(passes(0.1))} {f(passes(1.0))} {f(passes(10.0))}      {kept:3d} / {near:3d}                        {"yes" if same_end else "no"}'
                  + ('   (a fall-out moved by a whole hop)' if hop else ''))
            res.append((what, first, passes(0.1), passes(1.0), kept, near, same_end, hop, m))
    print()
    print('what        pairs  never differ  same at the end   1 degree off: median (min..max) updates after the release   drops kept within one update: sorted          keeping >= 1, 2, 3, 5, 10')
    for what, _, _ in CMP:
        for part, sel in (('', [x for x in res if x[0] == what and not x[7]]), ('  (a fall-out moved by a whole hop)', [x for x in res if x[0] == what and x[7]])):
            if not sel: continue
            t1 = [x[3] for x in sel if x[3] is not None]; nr = sorted(x[5] for x in sel)
            print(f'{what:<10} {len(sel):5d} {sum(x[1] is None for x in sel):10d} {sum(x[6] for x in sel):14d}           '
                  + (f'{int(np.median(t1)):6d} ({min(t1)}..{max(t1)})' if t1 else '     -          ') + f'{"":22s}{str(nr):<44s} '
                  + ' '.join(str(sum(v >= q for v in nr)) for q in (1, 2, 3, 5, 10)) + part)
main()

#!/usr/bin/env python3
"""RRB-LMG-Q4G: work the check backwards along a Goomba's trip, and estimate the seesaw's angle.

Usage (repo root): .venv/bin/python -I levels/RRB-LMG-Q4G/stages.py <run> [<run2>]
  <run> is a folder with live.bin from a full-length run with Mario in the cell (LOCK_LIVE_OUT).

Prints
  1. how long each Goomba took over each stage of its trip (fired -> x 219 -> 225 -> 227 -> 232.5);
  2. for each of the 60 drops, the Goomba it is meant for and the time that Goomba must take over the one stage
     that varies (x 219 -> 225, "the stretch"), next to what it took in this run.  The required times share one
     offset: they take a kill to need the Goomba at x 232.5 fifteen updates after the icicle leaves (seen in
     star_effects.md: offsets 14 and 15 killed every time, 16 sometimes, 13 and 17 never), so a stretch one less
     (offset 14) kills too, and one more (offset 16) only with the right sub-update position;
  3. the seesaw's angle over time, estimated from the Dry Bones standing on its left arm (the line from the pivot's
     top (218.5, 4.0) through the Dry Bones; + = right arm up).  Wrong while the Dry Bones is in the air.
  With two runs: how far the two angle histories are apart, by time.
"""
import sys, math, collections
sys.path.insert(0, 'tools')
import numpy as np, read_live
HITS = [12754, 13007, 13319, 13619, 13880, 14216, 14485, 14746, 15104, 15339, 15640, 15957, 16251, 16514, 16831,
        17094, 17384, 17716, 17989, 18300, 18555, 18877, 19156, 19454, 19759, 20034, 20319, 20654, 20907, 21181,
        21495, 21782, 22062, 22386, 22657, 22941, 23260, 23530, 23823, 24116, 24437, 24685, 24976, 25320, 25556,
        25860, 26177, 26466, 26728, 27065, 27335, 27593, 27940, 28208, 28494, 28792, 29095, 29390, 29672, 29963]
MARKS = (219.0, 225.0, 227.0, 232.5)
FIXED = 23, 53 + 42                      # fired -> 219, and 225 -> 232.5 (seen: 118 of 120, and 116 of 120 Goombas)
OFFSET = 15                              # Goomba reaches x 232.5 this many updates after the icicle leaves y 12: a kill
                                         # (14 and 15 always, 16 sometimes; star_effects.md, 2026-12-02; was 20 before)
def load(run):
    g = collections.defaultdict(list); dry = {}
    for pos, px, py, cnt, a in read_live.records(run + '/live.bin'):
        if pos < 12230: continue
        for r in a:
            p = int(r['prof'])
            if p == 95: g[int(r['serial'])].append((pos, float(r['x']) / 16))
            elif p == 162: dry[pos] = (float(r['x']) / 16, float(r['y']) / 16)
    rows = []
    for s, t in sorted(g.items()):
        c = [next((q[0] for q in t if q[1] >= x), None) for x in MARKS]
        rows.append([t[0][0]] + c)
    return rows, dry
def angle(dry): return {p: math.degrees(math.atan((y - 4.0) / (x - 218.5))) for p, (x, y) in dry.items() if p > 12320}
def required(rows):
    """[(drop, Goomba index, required stretch)] with the one Goomba whose required stretch is nearest the usual."""
    out = []
    for i, h in enumerate(HITS):
        need = h + 42 + OFFSET
        c = [(j, need - FIXED[1] - (r[0] + FIXED[0])) for j, r in enumerate(rows)]
        out.append((i + 1,) + min(c, key=lambda q: abs(q[1] - 180)))
    return out
if __name__ == '__main__':
    runs = [load(r) for r in sys.argv[1:3]]
    rows, dry = runs[0]
    full = [r for r in rows if None not in r]
    for name, k0, k1 in (('fired -> 219', 0, 1), ('219 -> 225', 1, 2), ('225 -> 227', 2, 3), ('227 -> 232.5', 3, 4)):
        v = [r[k1] - r[k0] for r in full]
        print(f'{name:13s} min {min(v):4d} max {max(v):4d} mean {np.mean(v):6.1f} sd {np.std(v):5.1f}  most common {collections.Counter(v).most_common(3)}')
    req = required(rows)
    print('drop: Goomba (0-based, in firing order), stretch it must take (offset 15; one less also kills), stretch it took here')
    for d, j, t in req:
        took = rows[j][2] - rows[j][1] if rows[j][2] else None
        print(f'  {d:2d}: Goomba {j:3d}  must {t:3d}  took {took}')
    print('required stretch times:', [t for _, _, t in req])
    th = angle(dry); v = np.array([th[p] for p in sorted(th)])
    print('angle (deg): min %.1f max %.1f mean %.1f sd %.1f; biggest change in one update %.2f' % (v.min(), v.max(), v.mean(), v.std(), np.abs(np.diff(v)).max()))
    f = np.abs(np.fft.rfft(v - v.mean())) ** 2
    print('strongest periods (updates):', [round(len(v) / k, 1) for k in (np.argsort(f[1:])[::-1][:4] + 1)])
    if len(runs) > 1:
        th2 = angle(runs[1][1])
        for lo in list(range(12320, 13320, 100)) + [15000, 20000, 25000, 29000]:
            m = [abs(th[p] - th2[p]) for p in range(lo, lo + 100) if p in th and p in th2]
            if m: print(f'  mean |angle difference| in {lo}..{lo + 99}: {np.mean(m):5.1f}')

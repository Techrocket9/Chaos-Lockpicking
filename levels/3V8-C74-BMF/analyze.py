#!/usr/bin/env python3
"""Tabulate batch.py summaries for 3V8-C74-BMF and test the lock's rules against them.

Usage (from the repo root): python3 -I levels/3V8-C74-BMF/analyze.py <tag> [<tag> ...]
Per run: count, the tiles where parachute Bob-ombs were crushed on update 4,930, the lit Bob-ombs that loaded on the
second visit, and whether those are exactly the lit tiles within |dx| + |dy| <= 2 of a parachute Bob-omb's death,
on update 4,930 or earlier (the rule under test).
Then: how often a Bob-omb's box overlaps each coin tile on update 4,929, with and without being crushed, and when
each run's Bob-ombs first leave the paths of the first run in the file (the reference, normally `none`).
"""
import sys, os, json, collections
P = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LIT = [(3, 88), (5, 90), (4, 91), (4, 93), (4, 95), (5, 96), (7, 96), (9, 96), (18, 84), (18, 86), (18, 88), (19, 86), (23, 86)]
COINS = LIT + [(5, 88), (20, 85)]
TARGET = [(5, 88), (4, 93), (7, 96), (18, 86), (23, 86)]
def tile(x, y): return (int(x // 1), int((y + 0.5) // 1))        # the tile holding a Bob-omb's centre (y is its feet)
def freed(centres): return {t for t in LIT if any(abs(t[0] - c[0]) + abs(t[1] - c[1]) <= 2 for c in centres)}
def overlap(x, y, t):                                             # area of the 1 x 1 box at feet (x, y) inside tile t
    w = min(x + 0.5, t[0] + 1) - max(x - 0.5, t[0]); h = min(y + 1, t[1] + 1) - max(y, t[1])
    return max(w, 0) * max(h, 0)
rows = []
for tag in sys.argv[1:]:
    rows += [json.loads(l) for l in open(f'{P}/extracted/levels/3V8-C74-BMF/batch/{tag}.jsonl')]
rows = [r for r in rows if 'error' not in r]
ref = rows[0]; bad = 0; hist = collections.Counter(); ov_dead = []; ov_alive = []; ntile = collections.Counter()
for r in rows:
    crush = [d for d in r['die'] if d[2] == 136 and d[0] == 4930]
    other = [d for d in r['die'] if d[2] == 136 and d[0] not in (4930, 5268, 5507)]
    cs = [tile(d[3], d[4]) for d in crush]; early = [tile(d[3], d[4]) for d in other if d[0] < 4930]
    lit = {(int(l[2]), int(l[3])) for l in r['lit2'] if l[0] > 5100} - {(2, 86)}
    ok = lit == freed(cs + early); bad += not ok; hist[r['count']] += 1
    dead = {d[1] for d in crush}
    for s, (x, y, vx, vy) in r['para'].items():
        best = max(COINS, key=lambda t: overlap(x, y, t)); o = overlap(x, y, best)
        if o > 0: (ov_dead if int(s) in dead else ov_alive).append((round(o, 2), best, round(x, 2), round(y, 2), r['name']))
        if int(s) in dead: ntile[tile(x, y + 0)] += 0
    for c in cs: ntile[c] += 1
    # first update (in steps of 30) at which any Bob-omb is more than 0.05 tile from the reference run's
    div = None
    for i in range(min(len(v) for v in list(r['traj'].values()) + list(ref['traj'].values()))):
        a = sorted(tuple(v[i]) for v in r['traj'].values()); b = sorted(tuple(v[i]) for v in ref['traj'].values())
        if any(abs(p[0] - q[0]) + abs(p[1] - q[1]) > 0.05 for p, q in zip(a, b)): div = 2280 + 30 * i; break
    name = r['name'].split('_', 1)[1]
    print(f"{name:6s} count {r['count']:2d} crushed at {cs} lit loaded {sorted(lit)}{'' if ok else '  RULE MISMATCH, predicted ' + str(sorted(freed(cs + early)))}"
          f"{' other deaths ' + str([(d[0], d[3], d[4], d[5], d[6]) for d in other]) if other else ''} leaves the reference at {div}")
print(f'\n{len(rows)} runs, rule mismatches {bad}, counts {sorted(hist.items())}')
print('crushes by tile:', sorted(ntile.items()), ' target tiles:', TARGET)
print('overlap with a coin tile on 4,929, crushed:', sorted(ov_dead))
print('overlap with a coin tile on 4,929, not crushed:', sorted(ov_alive))

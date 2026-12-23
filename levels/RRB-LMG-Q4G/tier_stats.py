#!/usr/bin/env python3
"""tier_stats.py <trials.jsonl>...   offsets per drop by family attribute; codes that pass every drop of the run"""
import sys, json, collections
sys.path.insert(0, 'levels/RRB-LMG-Q4G')
import warp_code as w
rows = {}
for p in sys.argv[1:]:
    for l in open(p):
        o = json.loads(l)
        if 'fail' in o: continue
        sc, pen = w.score_line(o); rows[o['name']] = ([(off, kill) for k, t0, off, kill in sc], len(pen))
nd = max(len(v[0]) for v in rows.values())
print(len(rows), 'codes,', nd, 'drops')
def hit(off, kill): return off is not None and (kill or 14 <= off <= 17)
for d in range(nd):
    c = collections.Counter(v[0][d][0] for v in rows.values() if len(v[0]) > d)
    print(f'drop {d + 1}: kills {sum(1 for v in rows.values() if len(v[0]) > d and v[0][d][1])}, in 14..17 {sum(1 for v in rows.values() if len(v[0]) > d and hit(*v[0][d]))};  offsets:',
          ' '.join(f'{k}:{n}' for k, n in sorted(c.items(), key=lambda kv: (kv[0] is None, kv[0]))))
def attrs(n):
    a = n.split('.'); tail = a[-1]
    return {'rows': a[0], 'sweep': '.'.join(a[1:-1]), 'auto': tail[0], 'first': tail[1], 'gap': tail[2:]}
for key in ('rows', 'sweep', 'auto', 'first', 'gap'):
    g = collections.defaultdict(list)
    for n, v in rows.items():
        try: g[attrs(n)[key]].append(v)
        except Exception: pass
    print(f'by {key}:')
    for k, vs in sorted(g.items()):
        print(f'  {k:10s} {len(vs):3d} codes; hits per drop:', ' '.join(f'{sum(1 for v in vs if len(v[0]) > d and hit(*v[0][d])):3d}' for d in range(nd)),
              '| stars in the pen', min(v[1] for v in vs), 'to', max(v[1] for v in vs))
best = sorted(rows.items(), key=lambda kv: -next((i for i, q in enumerate(kv[1][0]) if not hit(*q)), len(kv[1][0])))
print('most drops passed in a row from the first:')
for n, v in best[:12]:
    print(f'  {n:22s} {next((i for i, q in enumerate(v[0]) if not hit(*q)), len(v[0]))} :', ' '.join(f'{off:+d}{"K" if kill else ""}' if off is not None else 'none' for off, kill in v[0]), f'({v[1]} stars)')

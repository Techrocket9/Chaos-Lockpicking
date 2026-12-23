"""late_stars.py <trials.jsonl>...   stars that reach the star column only after the pen has opened (12,233), per code,
and what the drops do with them: for each drop, codes in the window (14..17) by the number of stars on the seesaw
when that drop's Goomba is fired (stars in the pen at the opening + late ones arrived by then)."""
import sys, json, collections
sys.path.insert(0, 'levels/RRB-LMG-Q4G')
import warp_code as W

OPEN = 12234
rows = []
for p in sys.argv[1:]:
    for l in open(p):
        o = json.loads(l)
        if 'cross' not in o: continue
        sc, pen = W.score_line(o)
        late = {}
        for pos, rule, serial, x, y, vx, vy in o['cross']:
            if rule == 3 and pos >= OPEN and 212 < x / 16 < 216: late.setdefault(serial, pos)
        rows.append((o['name'], len(pen), sorted(late.values()), sc))
nl = collections.Counter(len(r[2]) for r in rows)
print(len(rows), 'codes; late stars per code:', dict(sorted(nl.items())))
arr = sorted(t for r in rows for t in r[2])
if arr: print('late arrivals: first', arr[0], 'median', arr[len(arr) // 2], 'last', arr[-1])
nd = max(len(r[3]) for r in rows)
for d in range(nd):
    tab = collections.defaultdict(lambda: [0, 0])
    for name, npen, late, sc in rows:
        if len(sc) <= d or sc[d][2] is None: continue
        t0 = sc[d][1]; n = npen + sum(1 for t in late if t <= t0 - 280)     # on the seesaw when the target Goomba is fired
        tab[n][1] += 1; tab[n][0] += 14 <= sc[d][2] <= 17
    print(f'drop {d + 1}: ' + '  '.join(f'{n}:{h}/{c}' for n, (h, c) in sorted(tab.items()) if c >= 8))
print('codes with late stars, by how many (pen count 26..34 only): in the window per drop')
for k in sorted(nl):
    sel = [r for r in rows if len(r[2]) == k and 26 <= r[1] <= 34]
    if len(sel) < 5: continue
    out = []
    for d in range(nd):
        v = [r[3][d][2] for r in sel if len(r[3]) > d and r[3][d][2] is not None]
        out.append(f'{sum(14 <= x <= 17 for x in v)}/{len(v)}')
    print(f'  {k} late: {len(sel)} codes | ' + '  '.join(out))

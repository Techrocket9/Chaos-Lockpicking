"""tier_fit.py <trials.jsonl>...   what the early drops respond to, over many codes: per number of stars in the pen,
the share of codes in the window (14..17) and the median offset at each drop; and how much of each drop's offset a
straight-line fit on the stars' pen-phase histogram explains (leave-one-out)."""
import sys, json, collections, statistics as st
import numpy as np
sys.path.insert(0, 'levels/RRB-LMG-Q4G')
import warp_code as W

rows = []
for p in sys.argv[1:]:
    for l in open(p):
        o = json.loads(l)
        if 'cross' not in o: continue
        sc, pen = W.score_line(o)
        ph = sorted((e + 1) % 462 for e in pen) if pen and not isinstance(pen[0], (list, tuple)) else sorted((e[0] + 1) % 462 for e in pen)
        rows.append((o['name'], ph, [s[2] for s in sc], [s[3] for s in sc]))
nd = max(len(r[2]) for r in rows)
print(f'{len(rows)} codes, up to {nd} drops')
by = collections.defaultdict(list)
for r in rows: by[len(r[1])].append(r)
print('stars codes | per drop: in window / codes (median offset)')
for n in sorted(by):
    out = []
    for d in range(nd):
        v = [r[2][d] for r in by[n] if len(r[2]) > d and r[2][d] is not None]
        if not v: out.append('      -      '); continue
        out.append(f'{sum(14 <= x <= 17 for x in v):3d}/{len(v):3d} ({st.median(v):+4.0f})')
    print(f'{n:5d} {len(by[n]):5d} | ' + ' '.join(out))
print('all stars    | ' + ' '.join(f'{sum(1 for r in rows if len(r[2]) > d and r[2][d] is not None and 14 <= r[2][d] <= 17):3d}/{sum(1 for r in rows if len(r[2]) > d and r[2][d] is not None):3d}       ' for d in range(nd)))
# straight-line fit of each drop's offset on (1, N, histogram of pen phases in B bins), leave-one-out
for B in (0, 6, 11):
    res = []
    for d in range(min(nd, 4)):
        use = [r for r in rows if len(r[2]) > d and r[2][d] is not None]
        y = np.array([r[2][d] for r in use], float)
        X = np.array([[1.0, len(r[1])] + ([0] * B if not B else list(np.histogram(r[1], bins=B, range=(0, 462))[0][:-1])) for r in use], float)
        if B == 0: X = X[:, :2]
        H = X @ np.linalg.pinv(X.T @ X) @ X.T; e = (y - H @ y) / (1 - np.clip(np.diag(H), 0, 0.99))
        res.append(f'drop {d + 1}: sd {y.std():4.1f}, left after the fit {np.sqrt((e ** 2).mean()):4.1f}')
    print(f'fit on N' + (f' and {B} phase bins' if B else '') + ': ' + '; '.join(res))

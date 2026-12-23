#!/usr/bin/env python3
"""How far back a stretch time reaches (structure.md, "Working backwards from the output"): from the trial batches that
have the seesaw's angle and speed on every update (pk_A, mv_A: LOCK_TRIAL_FIELDS "24:844,24:840") and each Goomba's
crossing of x 219 and x 225 (crossing rules "95:x:3504" and "95:x:3600").

Usage: back_reach.py [run ...]            (default: mv_A pk_A)
A crossing is one Goomba's trip over the stretch: it enters at update e (x 219) and takes T updates to x 225.
Printed:
  1. which part of the seesaw's history T reads: T against the angle sampled every 4 updates over a window of the
     crossing (ridge regression on the angle, its two signed parts and their squares; R2 on runs held out);
  2. what the seesaw's two numbers at one update say about T, by how long before the entry (R2 from a 24 x 24 table
     of quantiles; with and without what the Goomba's number alone says), and the other way round: how much narrower
     the seesaw's state is once T is given to one update;
  3. how much one crossing's T says about the next ones (the same run).
Only crossings of runs that have left their base are used twice (a changed run is its base again until the change
shows): a run's crossings count from 600 updates after its angle first differs by 1 degree from its base's.
"""
import sys, os, json, numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
from struct_seesaw import fld_series
ROOT = 'extracted/levels/RRB-LMG-Q4G'
OFF = np.arange(-1000, 244, 4)                       # offsets from the entry at which the angle and speed are kept
def load(run):
    cache = f'{ROOT}/struct/back_{run}.npz'
    if os.path.exists(cache): return dict(np.load(cache))
    R = f'{ROOT}/runs/{run}'; rows = {}
    for l in open(R + '/trials.jsonl'):
        r = json.loads(l)
        if 'fail' not in r: rows[r['name']] = r
    ser = {}
    for name in rows:
        f = f'{R}/fld/{name}.fld'
        if os.path.exists(f): ser[name] = fld_series(f)
    out = dict(code=[], run=[], j=[], e=[], T=[], ang=[], spd=[]); names = sorted(ser)
    for ri, name in enumerate(names):
        k = name.split('.')[0]; p, a, s = ser[name]; first = int(p[0])
        t0 = 0
        if name != k + '.base' and k + '.base' in ser:
            pb, ab, sb = ser[k + '.base']; n = min(len(a), len(ab)); d = np.nonzero(np.abs(a[:n] - ab[:n]) > 1.0)[0]
            t0 = int(p[d[0]]) + 600 if len(d) else 10**9     # never left its base: nothing new in it
        r = rows[name]
        ent = sorted((c[0], c[2]) for c in r['cross'] if c[1] == 4); ex = {c[2]: c[0] for c in r['cross'] if c[1] == 5}
        for j, (e, sr) in enumerate(ent):
            if sr not in ex or e < t0 or e + OFF[0] < first or e + OFF[-1] - first >= len(a): continue
            i = e - first + OFF
            out['code'].append(int(k)); out['run'].append(ri); out['j'].append(j); out['e'].append(e); out['T'].append(ex[sr] - e)
            out['ang'].append(a[i].astype(np.float32)); out['spd'].append(s[i].astype(np.float32))
    out = {k: np.array(v) for k, v in out.items()}
    np.savez_compressed(cache, **out)
    return out
def r2_table(x, y, t, nb=24):
    """R2 of t on (x, y) from a table of nb x nb quantile cells (within-cell variance with n - 1)."""
    qx = np.searchsorted(np.quantile(x, np.linspace(0, 1, nb + 1)[1:-1]), x)
    cell = np.zeros(len(t), np.int64)
    for b in range(nb):                              # y in quantiles within each x band, so cells hold equal numbers
        m = qx == b
        if m.sum() < nb: continue
        cell[m] = b * nb + np.searchsorted(np.quantile(y[m], np.linspace(0, 1, nb + 1)[1:-1]), y[m])
    ss = 0.0; n = 0
    for c in np.unique(cell):
        v = t[cell == c]
        if len(v) > 1: ss += v.var(ddof=1) * len(v); n += len(v)
    return 1 - (ss / n) / t.var(ddof=1)
def ridge_cv(F, t, groups, lam=3.0, folds=6):
    """R2 on held-out groups of a ridge fit of t on the standardised columns of F."""
    g = np.unique(groups); rng = np.random.default_rng(1); rng.shuffle(g); pred = np.zeros(len(t))
    for f in range(folds):
        te = np.isin(groups, g[f::folds]); tr = ~te
        mu = F[tr].mean(0); sd = F[tr].std(0) + 1e-9; A = (F[tr] - mu) / sd; B = (F[te] - mu) / sd
        w = np.linalg.solve(A.T @ A + lam * np.eye(A.shape[1]), A.T @ (t[tr] - t[tr].mean()))
        pred[te] = B @ w + t[tr].mean()
    return 1 - ((t - pred) ** 2).mean() / t.var()
def feats(a):
    lo, hi = np.minimum(a, 0), np.maximum(a, 0)
    return np.hstack([a, lo * lo, hi * hi, np.minimum(a, -12), np.maximum(a, 12)])
def main():
    runs = sys.argv[1:] or ['mv_A', 'pk_A']
    D = [load(r) for r in runs]; base = 0
    for d in D: d['run'] = d['run'] + base; base = d['run'].max() + 1
    d = {k: np.concatenate([x[k] for x in D]) for k in D[0]}
    ok = np.abs(d['T'] - np.median(d['T'])) <= 70
    key = np.column_stack([d['code'], d['j'], d['e'], d['T'], np.round(d['ang'][:, 250] * 1e5), np.round(d['ang'][:, 150] * 1e5)]).astype(np.int64)
    _, first = np.unique(key, axis=0, return_index=True); uniq = np.zeros(len(ok), bool); uniq[first] = True
    m = ok & uniq; d = {k: v[m] for k, v in d.items()}
    T = d['T'].astype(np.float64); n = len(T)
    print(f'{n} crossings of {len(np.unique(d["run"]))} runs ({(~ok).sum()} left out as more than 70 from the median, {(ok & ~uniq).sum()} as copies)')
    print(f'stretch T: mean {T.mean():.1f}, sd {T.std():.1f}; entries from update {d["e"].min()} to {d["e"].max()}')
    jm = np.zeros(n)                                 # what the Goomba's number alone says (the schedule): mean T by code and j
    for c in np.unique(d['code']):
        for j in np.unique(d['j'][d['code'] == c]):
            s = (d['code'] == c) & (d['j'] == j); jm[s] = T[s].mean() if s.sum() > 3 else T[d['code'] == c].mean()
    res = T - jm
    print(f'by the Goomba\'s number alone (same code, same place in the schedule): R2 {1 - res.var() / T.var():.3f}; what is left has sd {res.std():.1f}')
    i0 = int(np.nonzero(OFF == 0)[0][0])
    print('\n1. T against the angle over a window of the crossing (offsets from the entry; R2 on held-out runs)')
    for a, b in ((0, 240), (0, 60), (60, 120), (120, 180), (180, 240), (100, 240), (-60, 0), (-120, -60), (-240, -120)):
        sel = (OFF >= a) & (OFF <= b)
        print(f'   {a:5d}..{b:4d}: {ridge_cv(feats(d["ang"][:, sel].astype(np.float64)), T, d["run"]):.3f}   (of what the number alone leaves: {ridge_cv(feats(d["ang"][:, sel].astype(np.float64)), res, d["run"]):.3f})')
    print('\n2. T against the seesaw\'s angle and speed at one update, by updates before the entry (table R2; negative = after it)')
    print('   before entry   R2 of T    R2 of what the number alone leaves    bits about T')
    for lag in (-200, -160, -120, -80, -40, 0, 40, 80, 120, 160, 200, 300, 400, 600, 800, 1000):
        i = int(np.nonzero(OFF == -lag)[0][0]); a = d['ang'][:, i].astype(np.float64); s = d['spd'][:, i].astype(np.float64)
        r_all = r2_table(a, s, T); r_res = r2_table(a, s, res)
        print(f'   {lag:6d}        {r_all:6.3f}      {r_res:6.3f}                           {-0.5 * np.log2(max(1e-9, 1 - max(r_res, 0))):.2f}')
    print('\n   the other way round: spread of the seesaw\'s angle among crossings with the same T (to one update), over the spread of all')
    for lag in (-120, 0, 100, 200, 300, 400, 600):
        i = int(np.nonzero(OFF == -lag)[0][0]); a = d['ang'][:, i].astype(np.float64); s = d['spd'][:, i].astype(np.float64)
        wa = ws = 0.0; cnt = 0
        for t in np.unique(T):
            sel = np.abs(T - t) <= 1
            if sel.sum() > 30: wa += a[sel].std() * (T == t).sum(); ws += s[sel].std() * (T == t).sum(); cnt += (T == t).sum()
        print(f'   {lag:5d} before the entry: angle {wa / cnt / a.std():.2f}, speed {ws / cnt / s.std():.2f}')
    print('\n3. one crossing\'s T (less what its number says) against later crossings of the same run: correlation')
    idx = {(r, j): k for k, (r, j) in enumerate(zip(d['run'], d['j']))}
    for dj in (1, 2, 3, 4, 6, 8):
        a = []; b = []
        for (r, j), k in idx.items():
            k2 = idx.get((r, j + dj))
            if k2 is not None: a.append(res[k]); b.append(res[k2])
        print(f'   {dj} Goombas later ({len(a)} pairs): {np.corrcoef(a, b)[0, 1]:+.3f}')
main()

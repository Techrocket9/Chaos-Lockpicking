#!/usr/bin/env python3
"""What of a code survives the chaos in the 60 stretch times (structure.md)?

  key_imprint.py anova <poke run>            same code, different microstate (poke_trials.py): is the late part of the
                                             stretch series more alike between trials of one code than between codes?
  key_imprint.py xphase <trials.jsonl>...    full-length trials of different codes: does a star's place in its
                                             sideways cycle of 98 (kept for the whole run) show in the stretch times?
"""
import sys, os, json, numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); sys.path.insert(0, 'tools')
import full_fit as F, star_pen, warp_code as W
T219 = np.array(F.T219, float)
def anova(run):
    R = f'extracted/levels/RRB-LMG-Q4G/runs/{run}/trials.jsonl'
    data = F.load([R]); by = {}
    base = {t['name'].split('.')[0]: t for t in data if t['name'].endswith('.base')}
    for t in data:
        k, what = t['name'].split('.', 1)
        if what == 'base': continue
        tp = int(what[1:].split('.')[0])
        b = base[k]['stretch']; s = t['stretch']
        differs = np.nonzero(~(s == b) & ~(np.isnan(s) & np.isnan(b)))[0]
        if not len(differs): continue                       # absorbed: the same run as the base
        by.setdefault(k, []).append((tp, int(differs[0]), s))
        by[k].append((0, 0, b)) if not any(x[0] == 0 for x in by[k]) else None
    print('trials that left the base, per code:', {k: len(v) for k, v in by.items()})
    # a stretch more than 60 from its drop's median is a Goomba held on the arm or a wrongly matched target (10 of
    # 7,560 values in pk_A, one of them 1,734): left out, or one such value sets a whole band's spread
    med = np.nanmedian(np.array([s for v in by.values() for tp, first, s in v]), axis=0)
    left = 0
    for v in by.values():
        for i, (tp, first, s) in enumerate(v):
            bad = np.abs(s - med) > 60; left += int(bad.sum())
            if bad.any(): s = s.copy(); s[bad] = np.nan; v[i] = (tp, first, s)
    print('values left out (more than 60 from the drop median):', left)
    for lo, hi, gap in ((0, 10, 0), (10, 25, 6), (25, 40, 6), (40, 60, 6)):
        # per drop: the trials whose first differing drop is at least `gap` drops before this one (or the base)
        ssw = ssb = 0.0; dfw = dfb = 0
        for d in range(lo, hi):
            groups = []
            for k, v in sorted(by.items()):
                x = np.array([s[d] for tp, first, s in v if (tp == 0 or first + gap <= d) and not np.isnan(s[d])])
                if len(x) >= 3: groups.append(x)
            if len(groups) < 2: continue
            allx = np.concatenate(groups); gm = allx.mean()
            ssw += sum(((g - g.mean()) ** 2).sum() for g in groups); dfw += sum(len(g) - 1 for g in groups)
            ssb += sum(len(g) * (g.mean() - gm) ** 2 for g in groups); dfb += len(groups) - 1
        if dfb == 0: continue
        msw, msb = ssw / dfw, ssb / dfb
        nbar = (dfw + dfb + (hi - lo)) / max(1, (dfb + (hi - lo)))    # rough group size
        share = max(0.0, (msb - msw) / nbar) / (max(0.0, (msb - msw) / nbar) + msw)
        print(f'drops {lo + 1:2d}..{hi:2d}: sd within a code {msw ** .5:5.2f}  F = {msb / msw:5.2f} (df {dfb}, {dfw})  share of variance that goes with the code: {share:.2f}')
def places(line):
    """each star's place in the seesaw's sideways cycle of 98 at update 12,233, from the state it entered the pen in
    (85% of stars come down the shaft and enter in one state, so theirs follows from the entry update alone; the top
    row's come in at twelve other places). The pen repeats after 462 updates, so only the entry update mod 462 is stepped."""
    out = []; seen = set()
    for pos, rule, serial, x, y, vx, vy in line.get('cross', []):
        if rule == 3 and pos < 12234 and 212 < x / 16 < 215 and serial not in seen:
            seen.add(serial); n = 12234 - pos; n = n if n < 924 else 462 + n % 462
            xph, yph = star_pen.phases(12233 - n, x, y, vx, vy)
            out.append(xph if xph <= 32 else xph + 32)
    return out
def xphase(paths):
    data = [t for t in F.load(paths) if not np.isnan(t['stretch']).all()]
    tb = star_pen.table(); rows = []
    lines = {}
    for p in paths:
        for l in open(p):
            o = json.loads(l)
            if 'fail' not in o: lines[o['name']] = o
    X98 = []; Y = []; G = []; NS = []
    for gi, t in enumerate(data):
        a = np.array(places(lines[t['name']]))                     # each star's place in the 98-cycle at 12,233
        for d in range(60):
            if np.isnan(t['stretch'][d]): continue
            ph = (a + int(T219[d]) - 12233) % 98                    # where each star is when the target passes x 219
            X98.append(np.bincount(ph, minlength=98)); Y.append(t['stretch'][d]); G.append((gi, d, t['off'])); NS.append(len(a))
    X98 = np.array(X98, float); Y = np.array(Y); G = np.array(G); NS = np.array(NS, float)
    print('codes', len(data), 'samples', len(Y), 'stars per code', int(NS.min()), '..', int(NS.max()))
    # remove each drop's mean and slope in the star count, per blaster state
    res = np.zeros_like(Y)
    for d in range(60):
        for off in (0, 1):
            m = (G[:, 1] == d) & (G[:, 2] == off)
            if m.sum() < 4: res[m] = np.nan; continue
            A = np.stack([np.ones(m.sum()), NS[m] - NS[m].mean()], 1); c, *_ = np.linalg.lstsq(A, Y[m], rcond=None); res[m] = Y[m] - A @ c
    ok = ~np.isnan(res); X98, res, G, NS = X98[ok], res[ok], G[ok], NS[ok]
    print('residual sd after each drop\'s mean and star-count slope: %.2f' % res.std())
    # harmonics of the 98-cycle
    b = np.arange(98)
    for h in (1, 2, 3):
        C = X98 @ np.cos(2 * np.pi * h * b / 98); S = X98 @ np.sin(2 * np.pi * h * b / 98)
        A = np.stack([C, S], 1); c, *_ = np.linalg.lstsq(A, res, rcond=None); fit = A @ c
        r2 = 1 - ((res - fit) ** 2).sum() / (res ** 2).sum()
        # permutation null: shuffle which code's stars go with which code's series
        rng = np.random.default_rng(h); null = []
        codes = np.unique(G[:, 0])
        for _ in range(300):
            perm = dict(zip(codes, rng.permutation(codes)))
            idx = {c0: np.nonzero(G[:, 0] == c0)[0] for c0 in codes}
            Xp = np.zeros_like(A)
            for c0 in codes:
                src = idx[perm[c0]]; dst = idx[c0]
                # the other code's star places, at this code's drops
                dmap = {int(G[i, 1]): i for i in src}
                for i in dst:
                    j = dmap.get(int(G[i, 1]))
                    Xp[i] = A[j] if j is not None else 0
            cp, *_ = np.linalg.lstsq(Xp, res, rcond=None); null.append(1 - ((res - Xp @ cp) ** 2).sum() / (res ** 2).sum())
        print(f'harmonic {h} of the 98-cycle: R2 {r2:.4f} (amplitude {np.hypot(*c):.3f} updates a star); shuffled codes: median {np.median(null):.4f}, 95% {np.percentile(null, 95):.4f}')
    # the whole 98-bin kernel by ridge, cross-validated by code
    codes = np.unique(G[:, 0]); rng = np.random.default_rng(7); fold = {c0: i % 5 for i, c0 in enumerate(rng.permutation(codes))}
    f = np.array([fold[c0] for c0 in G[:, 0]])
    Xc = X98 - X98.mean(1, keepdims=True)
    for lam in (1, 10, 100, 1000):
        pred = np.zeros_like(res)
        for k in range(5):
            tr = f != k; w = np.linalg.solve(Xc[tr].T @ Xc[tr] + lam * np.eye(98), Xc[tr].T @ res[tr]); pred[~tr] = Xc[~tr] @ w
        print(f'98-bin kernel, ridge {lam:5d}: cross-validated R2 {1 - ((res - pred) ** 2).sum() / (res ** 2).sum():+.4f}')
if __name__ == '__main__':
    if sys.argv[1] == 'anova': anova(sys.argv[2])
    else: xphase(sys.argv[2:])

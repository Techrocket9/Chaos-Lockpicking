#!/usr/bin/env python3
"""RRB-LMG-Q4G: how wide is the next step of a reverse tree, the one from "the Goomba takes T over the stretch" back
to the seesaw?  From existing full-length runs (live.bin and mem.bin), no new runs.

Usage (repo root): .venv/bin/python -I levels/RRB-LMG-Q4G/reverse_tree.py [<run> ...]
  default: the twelve full runs with a seesaw dump, in two groups (1 to 3 stars; 16 or 32 stars).

For every Goomba crossing (x 219 -> 225) it takes the seesaw's exact angle and speed (mem.bin, +0x844 and +0x840) at
the update the Goomba reaches x 219 (a fixed update for each Goomba) and at later updates, and prints
  1. how well the seesaw's state at entry predicts the stretch (leave-one-out, 5 nearest crossings of the same
     parity in the group): the spread of the error, and how often it is within one update;
  2. the same with the angle 40, 80 and 120 updates later added (the history during the crossing);
  3. for crossings with the same stretch (to one update), how far apart their seesaw states are, next to all crossings:
     what a required stretch tells about the seesaw;
  4. star landings on the arm during a crossing.
"""
import os, sys, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, 'tools'); sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, '..', '3V8-C74-BMF'))
import numpy as np
import stages, many_stars as ms  # noqa: E402

RUNS = 'extracted/levels/RRB-LMG-Q4G/runs/'
FEW = ['f218', 'f219', 'f218_219', 'f230_231', 'f219_230_231']
MANY = ['ms16', 'ms16_late', 'ms16_late234b', 'ms32', 'ms32_no222', 'ms32c', 'ms32c_late']
LATER = (40, 80, 120)


def crossings(run):
    """[(parity, stretch, angle at entry, speed at entry, angle at +40, +80, +120, star landings on the arm)]"""
    rows, _ = stages.load(run); m = ms.Mem(run)
    at = {int(t): i for i, t in enumerate(m.t)}
    land = sorted(q[0] for q in ms.landings(run, m) if q[4])
    out = []
    for j, r in enumerate(rows):
        if r[1] is None or r[2] is None or r[1] not in at or r[2] not in at: continue
        i = at[r[1]]
        if i + LATER[-1] >= len(m.ang): continue
        n = sum(r[1] <= t < r[2] for t in land)
        out.append((j & 1, r[2] - r[1], m.ang[i], float(m.spd[i])) + tuple(m.ang[i + d] for d in LATER) + (n,))
    return out


def loo(X, y, par, k=5):
    """Leave-one-out prediction of y from the k nearest rows of X (standardised) with the same parity."""
    Z = (X - X.mean(0)) / (X.std(0) + 1e-12); pred = np.zeros(len(y))
    for i in range(len(y)):
        d = ((Z - Z[i]) ** 2).sum(1); d[i] = np.inf; d[par != par[i]] = np.inf
        pred[i] = np.median(y[np.argsort(d)[:k]])
    return pred


def report(name, runs):
    c = np.array([q for r in runs for q in crossings(RUNS + r if '/' not in r else r)], dtype=float)
    par, y = c[:, 0], c[:, 1]
    print(f'== {name}: {len(runs)} runs, {len(c)} crossings; stretch mean {y.mean():.1f} sd {y.std():.1f}')
    for label, cols in (('angle and speed at entry', [2, 3]), ('+ angle at +40, +80, +120', [2, 3, 4, 5, 6])):
        e = loo(c[:, cols], y, par) - y
        print(f'   stretch from {label:28s}: error sd {e.std():5.1f}, within 1 update {np.mean(np.abs(e) <= 1) * 100:4.1f}%,'
              f' within 5 {np.mean(np.abs(e) <= 5) * 100:4.1f}%')
    print('   seesaw state by stretch (crossings with the same stretch, to one update), against all crossings:')
    names = ('angle at entry', 'speed at entry', 'angle at +40', 'angle at +80', 'angle at +120')
    allsd = c[:, 2:7].std(0); groups = collections.defaultdict(list)
    for q in c: groups[int(q[1]) // 2].append(q[2:7])
    w = [np.array(g) for g in groups.values() if len(g) >= 8]
    within = np.sqrt(np.mean([g.var(0) for g in w], axis=0)); rng_ = np.mean([np.ptp(g, axis=0) for g in w], axis=0)
    for n, a, b, r in zip(names, allsd, within, rng_):
        print(f'     {n:15s}: sd over all {a:8.4f}, sd within one stretch value {b:8.4f} ({b / a * 100:3.0f}%), mean range {r:8.4f}')
    print(f'     ({len(w)} stretch values with 8 or more crossings)')
    n = c[:, 7]
    print(f'   star landings on the arm during a crossing: mean {n.mean():.1f}, min {n.min():.0f}, max {n.max():.0f}')


if __name__ == '__main__':
    if len(sys.argv) > 1: report('given runs', sys.argv[1:])
    else:
        report('1 to 3 stars', FEW); report('16 or 32 stars', MANY)

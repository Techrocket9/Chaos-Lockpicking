#!/usr/bin/env python3
"""A star as a function (structure.md, "A star as a function"): how far each star's landings can be told without
running the machine.

Usage: star_rule.py <run in struct/, e.g. ms32> [first update, default 12320] [last, default 30000]
Needs struct/<run>.npz (struct_cache.py) and struct/<run>.seesaw.npz (struct_seesaw.py: the angle per update).

1. With the arm's angle given: the star lands on the first update on which it is falling, was above the arm the update
   before, and its free height (star_law.py's flight law from its launch) is at or under the arm's top,
       56 + (x - 3496) * tan(angle) + 8 / cos(angle)   px, with that update's angle and the star's x on that update
   (the pivot is (3496, 56), the arm 8 px thick each way; positive angle = left arm down). Counted: flights whose
   landing update the rule gives, and for flights that end on something else (the lift's top at 79.95, the ground
   at 32, the ledges by the walls) that the rule does not catch the star earlier.
2. With nothing given: a clock of fixed period. How far the landing update t and the ladder c = t + height / 4 (in
   updates) are from it n bounces on.
"""
import sys, numpy as np
D = 'extracted/levels/RRB-LMG-Q4G/struct/'
def surf(x, phi): return 56.0 + (x - 3496.0) * np.tan(phi) + 8.0 / np.cos(phi)
def flight(k):
    k = np.asarray(k, float); return np.where(k <= 42, 4 * k - 0.09375 * k * (k + 1), -1.3125 - 4 * (k - 42))
def main():
    run = sys.argv[1]; first = int(sys.argv[2]) if len(sys.argv) > 2 else 12320; last = int(sys.argv[3]) if len(sys.argv) > 3 else 30000
    d = np.load(D + run + '.npz'); s = np.load(D + run + '.seesaw.npz')
    pos = d['pos']; X = d['star_x'].astype(float); Y = d['star_y'].astype(float); VY = d['star_vy'].astype(float)
    A = np.full(len(pos), np.nan); A[np.searchsorted(pos, s['pos'])] = np.deg2rad(s['ang'])
    i0 = np.searchsorted(pos, first); i1 = np.searchsorted(pos, last)
    F = []; T = []; C = []
    for j in range(X.shape[1]):
        vy = VY[:, j]
        L = np.nonzero((vy[:-1] == 0) & (np.abs(vy[1:] - 3.8125) < 1e-6))[0]
        L = L[(L >= i0) & (L < i1)]
        if len(L) < 3: continue
        F += [(j, a, b) for a, b in zip(L[:-1], L[1:])]
        T.append(pos[L].astype(float)); C.append(pos[L] + Y[L, j] / 4)
    # 1. the rule
    res = {}; wrong = []; onarm = 0; fit = []
    for j, a, b in F:
        K = b - a; ks = np.arange(0, K + 1)
        h = Y[a + 1, j] - 3.8125 + flight(ks)                        # k = 0: the height it is launched from
        S = surf(X[a:b + 1, j], A[a:b + 1])
        fall = (3.8125 - 0.1875 * (ks - 1)) < 0
        above = h > S; above[0] = above[0] or abs(Y[a, j] - S[0]) < 0.02      # launched from the arm: above it
        hit = (h[1:] <= S[1:]) & fall[1:] & above[:-1]
        k1 = int(np.argmax(hit)) + 1 if hit.any() else None
        arm = abs(Y[b, j] - S[K]) < 0.01
        if arm: onarm += 1; fit.append(Y[b, j] - S[K])
        good = (k1 == K) if arm else (k1 is None or k1 >= K)
        kind = ('ends on the arm, ' if arm else 'ends elsewhere, ') + ('right' if good else 'rule says none' if k1 is None else 'rule early' if k1 < K else 'rule late')
        res[kind] = res.get(kind, 0) + 1
        if not good: wrong.append((j, a, b, k1, arm, h, S))
    n = len(F); right = sum(v for k, v in res.items() if k.endswith('right'))
    print(f'{run}, {first} to {last}: {len(T)} stars, {n} flights, {onarm} end on the arm (landing height against the formula: sd {np.std(fit):.5f} px, largest {np.abs(fit).max():.5f})')
    print(f'the rule, with the angle given: right on {right} of {n} flights ({100 * right / n:.2f}%)');
    for k in sorted(res): print(f'    {k}: {res[k]}')
    for j, a, b, k1, arm, h, S in wrong:
        K = b - a; q = slice(max(1, K - 2), K + 1)
        print(f'    star {j:2d} {pos[a]} -> {pos[b]} ({K} updates), rule {k1}; free height less arm on the last updates {np.round((h - S)[q], 4)}; x {X[a + q.start:b + 1, j].round(1)}; logged y {Y[a + q.start:b + 1, j].round(3)}; angle {np.rad2deg(A[a + q.start:b + 1]).round(3)}')
    # 2. nothing given
    P = np.concatenate([np.diff(t) for t in T]); PC = np.concatenate([np.diff(c) for c in C])
    print(f'flights: mean {P.mean():.3f} updates, sd {P.std():.2f}; ladder step: mean {PC.mean():.3f}, sd {PC.std():.2f}')
    print('with nothing given (a clock of that period), n bounces on:  sd of the landing update, largest;  sd of the ladder, largest')
    for nb in (1, 2, 5, 14, 28, 50, 100, 200, 400):
        et = [t[nb:] - t[:-nb] - nb * P.mean() for t in T if len(t) > nb]; ec = [c[nb:] - c[:-nb] - nb * PC.mean() for c in C if len(c) > nb]
        if not et: continue
        et = np.concatenate(et); ec = np.concatenate(ec)
        print(f'    {nb:4d}: {et.std():6.2f} {np.abs(et).max():6.1f}    {ec.std():6.2f} {np.abs(ec).max():6.1f}')
main()

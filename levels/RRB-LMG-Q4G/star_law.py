#!/usr/bin/env python3
"""The Super Star on the seesaw as a clock (structure.md): its flight law checked against a logged run, its landings,
and how its "ladder" (4 * update + landing height in px) moves from one landing to the next.

Usage: star_law.py <run in struct/, e.g. ms32> [first update, default 12300]
Needs struct/<run>.npz (struct_cache.py).
"""
import sys, numpy as np
def flight(k):                      # height in px over the launch height, k updates after the landing update
    k = np.asarray(k, float)
    return np.where(k <= 42, 4 * k - 0.09375 * k * (k + 1), -1.3125 - 4 * (k - 42))
def landings(pos, y, vy):
    """Indices t where the star has landed: vy == 0 and the next update's vy is the launch speed 3.8125."""
    ok = (vy[:-1] == 0) & (np.abs(vy[1:] - 3.8125) < 1e-6)
    return np.nonzero(ok)[0]
def main():
    run = sys.argv[1]; first = int(sys.argv[2]) if len(sys.argv) > 2 else 12300
    d = np.load(f'extracted/levels/RRB-LMG-Q4G/struct/{run}.npz')
    pos = d['pos']; X = d['star_x']; Y = d['star_y']; VX = d['star_vx']; VY = d['star_vy']
    i0 = np.searchsorted(pos, first)
    bad_flight = 0; nfl = 0; rows = []
    for j in range(X.shape[1]):
        y = Y[i0:, j].astype(np.float64); vy = VY[i0:, j].astype(np.float64); x = X[i0:, j].astype(np.float64)
        live = ~np.isnan(y)
        if live.sum() < 100: continue
        L = landings(pos[i0:], y, vy)
        for a, b in zip(L[:-1], L[1:]):
            k = np.arange(1, b - a)                      # the updates in flight (not the landing update itself)
            pred = y[a + 1] + flight(k) - flight(1) if len(k) else y[a]      # from the first update in flight: on the landing update the arm carries the star
            err = np.abs(pred - y[a + 1:b]).max() if len(k) else 0
            nfl += 1; bad_flight += err > 2e-3
            rows.append((j, pos[i0 + a], pos[i0 + b], x[a], y[a], x[b], y[b], err))
    r = np.array(rows)
    print(f'{run}: stars {X.shape[1]}, flights {nfl}, flights off the law by more than 0.002 px: {bad_flight}')
    T = r[:, 2] - r[:, 1]; dy = r[:, 6] - r[:, 4]
    print('flight length: min %d max %d mean %.2f' % (T.min(), T.max(), T.mean()))
    hist = np.bincount(T.astype(int)); print('flight lengths:', {int(k): int(v) for k, v in enumerate(hist) if v})
    # the ladder: 4 * t + y. In a fall (flight over 42) it should step by 166.6875 plus what the landing snap adds.
    step = 4 * T + dy
    fall = T > 42
    print('ladder step, flights over 42 updates: n %d  mean %.3f  sd %.3f  min %.3f  max %.3f  (166.6875 + snap)' % (fall.sum(), step[fall].mean(), step[fall].std(), step[fall].min(), step[fall].max()))
    rise = T < 42
    if rise.sum(): print('ladder step, flights under 42: n %d  mean %.3f  sd %.3f  min %.3f  max %.3f' % (rise.sum(), step[rise].mean(), step[rise].std(), step[rise].min(), step[rise].max()))
    eq = T == 42
    if eq.sum(): print('ladder step, flights of 42: n %d  mean %.3f  sd %.3f' % (eq.sum(), step[eq].mean(), step[eq].std()))
    # where it lands
    yl = r[:, 6] / 16
    lift = np.abs(yl * 16 - 79.95) < 0.01                      # the lift's top is 79.95 px (y 5.0 less 0.05 px)
    print('landing height: on the lift (79.95 px): %d (%.1f%%), on the ground at y 2.0: %d, on the arm: %d; range %.3f..%.3f tiles' % (lift.sum(), 100 * lift.mean(), (yl == 2.0).sum(), (~lift & (yl != 2.0)).sum(), yl.min(), yl.max()))
    # the snap: how far above the free-flight height the landing put it (px)
    snap = r[:, 6] - (r[:, 4] + flight(T))
    print('landing snap (px above the free flight): mean %.3f sd %.3f min %.3f max %.3f' % (snap.mean(), snap.std(), snap.min(), snap.max()))
    # per star: total ladder drift against the ideal 166.6875 a bounce, in updates
    for j in sorted(set(r[:, 0].astype(int)))[:40]:
        m = r[:, 0] == j; n = m.sum()
        drift = (step[m] - 166.6875).sum() / 4
        print(f'  star {j:2d}: bounces {n:3d}  first {int(r[m, 1][0])}  mean period {T[m].mean():.3f}  ladder delay {drift:7.1f} updates in all ({drift / n:.3f} a bounce)  x period check: {int(r[m,1][0])}')
main()

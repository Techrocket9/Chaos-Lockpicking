#!/usr/bin/env python3
"""RRB-LMG-Q4G: the lock's 60 required stretch times are not unrelated numbers: they carry the period of the lift
under the seesaw's left arm (426 updates), as the stretch times of every 32-star run do.  From existing runs.

Usage (repo root): .venv/bin/python -I levels/RRB-LMG-Q4G/lift_pattern.py [corr|period|fit|lift] ...
  lift [<run>]       the lift's path from a live log that has profile 8 (default cell1): range, turns, exact period
  corr [<run>...]    correlation of the stretch times between runs (all 122 Goombas) and of each run's targets (the
                     odd Goombas) with the required times; sd of the difference; share within one update
  period [<run>...]  the periods that explain most of each sequence (least squares, one sine), for the targets alone
                     (one sample every ~292 updates: 426 and ~925 and ~173 are then the same thing) and for all
                     Goombas with the odd/even means removed (one every ~146: this tells them apart)
  fit [<run>...]     the sine of period 426 fitted to the targets: mean, amplitude, phase, share explained, what is left
Stretch = x 219 -> 227 less 53 (stages.py; with many stars 225 -> 227 is not fixed, many_stars.md), measured against
the update the Goomba reaches x 219 (fired + 23).  Default runs: the seven many-star runs and cell1, f218.
"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, 'tools'); sys.path.insert(0, HERE)
import numpy as np
import read_live, stages  # noqa: E402

RUNS = 'extracted/levels/RRB-LMG-Q4G/runs/'
DEFAULT = ['ms32', 'ms32_no222', 'ms32c', 'ms32c_late', 'ms16', 'ms16_late', 'ms16_late234b', 'cell1', 'f218']
LIFT = 426
N = 122


def path(r): return r if '/' in r else RUNS + r


def load(run):
    """fired, stretch (219 -> 227 less 53), per Goomba in firing order (nan where a mark was not reached)"""
    rows, _ = stages.load(path(run)); rows = rows[:N]
    fired = np.array([q[0] for q in rows], float)
    s = np.array([(q[3] - q[1] - 53) if (q[1] and q[3]) else np.nan for q in rows], float)
    return fired, s


def required(run='cell1'):
    rows, _ = stages.load(path(run)); out = np.full(N, np.nan)
    for _, j, t in stages.required(rows):
        if j < N: out[j] = t
    return out


def corr(a, b):
    ok = ~np.isnan(a) & ~np.isnan(b); d = a[ok] - b[ok]
    return float(np.corrcoef(a[ok], b[ok])[0, 1]), float(d.std()), float(np.mean(np.abs(d - np.round(d.mean())) <= 1)), float(np.mean(np.abs(d) <= 1))


def sine(t, y, P, nh=1):
    ok = ~np.isnan(y); t = t[ok]; y = y[ok]
    X = [np.ones(len(t))]
    for h in range(1, nh + 1): X += [np.cos(2 * np.pi * h * t / P), np.sin(2 * np.pi * h * t / P)]
    X = np.array(X).T; c = np.linalg.lstsq(X, y, rcond=None)[0]; e = y - X @ c
    return 1 - e.var() / y.var(), c, e


def best(t, y, top=4):
    Ps = np.arange(100, 1300, 0.5); r2 = np.array([sine(t, y, P)[0] for P in Ps])
    loc = [i for i in range(1, len(Ps) - 1) if r2[i] > r2[i - 1] and r2[i] >= r2[i + 1]]
    return ', '.join(f'{Ps[i]:.1f} ({r2[i]:.2f})' for i in sorted(loc, key=lambda i: -r2[i])[:top])


def cmd_lift(run='cell1'):
    v = np.array([(pos, float(r['x']) / 16) for pos, px, py, c, a in read_live.records(path(run) + '/live.bin')
                  for r in a if int(r['prof']) == 8 and pos >= 12200])
    t, x = v[:, 0], v[:, 1]; d = np.sign(np.diff(x))
    tp = [int(t[i + 1]) for i in range(len(d) - 1) if d[i] and d[i + 1] and d[i] != d[i + 1]]
    P = next((P for P in range(50, 2000) if len(x) > P + 2000 and np.all(np.abs(x[:2000] - x[P:P + 2000]) < 1e-6)), None)
    print(f'lift (profile 8) in {run}: centre x {x.min():.2f}..{x.max():.2f}; turns at {tp[:6]} (every {sorted(set(np.diff(tp)))}); '
          f'its x repeats exactly every {P} updates')


def cmd_corr(runs):
    D = {r: load(r) for r in runs}; REQ = required(); odd = np.arange(1, N, 2)
    print('between runs, all Goombas: correlation / sd of the difference')
    print(' ' * 15 + ' '.join(f'{r[:10]:>10s}' for r in runs))
    for a in runs:
        print(f'{a:15s}' + ' '.join(('%+.2f/%4.1f ' % corr(D[a][1], D[b][1])[:2]) if a != b else '     -     ' for b in runs))
    print('targets against the required times: correlation, sd of the difference, share within one update')
    for a in runs:
        c = corr(D[a][1][odd], REQ[odd]); print(f'  {a:15s} {c[0]:+.2f}  {c[1]:5.1f}  {c[3]:.2f}')
    many = [r for r in runs if r.startswith('ms32')]
    if len(many) > 1:
        m = np.nanmean([D[r][1] for r in many], axis=0); c = corr(m[odd], REQ[odd])
        print(f'  mean of {len(many)} 32-star runs: {c[0]:+.2f}  {c[1]:5.1f}')


def cmd_period(runs):
    D = {r: load(r) for r in runs}; REQ = required(); odd = np.arange(1, N, 2); t = D[runs[0]][0] + 23
    print('targets only (period (share of the variance explained)):')
    print(f'  {"required":15s} {best(t[odd], REQ[odd])}')
    for r in runs: print(f'  {r:15s} {best(t[odd], D[r][1][odd])}')
    print('all Goombas, odd and even means removed:')
    for r in runs:
        y = D[r][1].copy()
        for p in (0, 1): y[p::2] -= np.nanmean(y[p::2])
        print(f'  {r:15s} {best(t, y)}')


def cmd_fit(runs):
    D = {r: load(r) for r in runs}; REQ = required(); odd = np.arange(1, N, 2); t = D[runs[0]][0] + 23
    print(f'one sine of period {LIFT} fitted to the targets (phase: of the cosine at update 0); two harmonics in brackets')
    for lab, y in [('required', REQ[odd])] + [(r, D[r][1][odd]) for r in runs]:
        r2, c, e = sine(t[odd], y, LIFT); r22, _, e2 = sine(t[odd], y, LIFT, 2)
        print(f'  {lab:15s} mean {c[0]:6.1f}  amplitude {np.hypot(c[1], c[2]):5.1f}  phase {np.degrees(np.arctan2(c[2], c[1])):+5.0f} deg  '
              f'explains {r2:.2f} ({r22:.2f})  left sd {e.std():4.1f} ({e2.std():4.1f}) of {np.nanstd(y):4.1f}')


if __name__ == '__main__':
    cmd = sys.argv[1] if len(sys.argv) > 1 else 'fit'; runs = sys.argv[2:] or DEFAULT
    if cmd == 'lift': cmd_lift(*sys.argv[2:3])
    elif cmd == 'corr': cmd_corr(runs)
    elif cmd == 'period': cmd_period(runs)
    else: cmd_fit(runs)

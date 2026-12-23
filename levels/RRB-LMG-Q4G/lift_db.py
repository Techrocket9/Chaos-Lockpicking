#!/usr/bin/env python3
"""RRB-LMG-Q4G: what the 60 stored times say about where the maker's Dry Bones was.

A Goomba's stretch time (x 219 -> 227 less 53, stages.py) depends on the lift's phase when it starts (the lift under
the seesaw's left arm, period 426, at its right end at 12,393 + 426 k: lift_pattern.py), and how it depends on that
phase differs with the Dry Bones' place on the left arm (r, its distance from the pivot: db_ratchet.py). From full
runs whose Dry Bones is logged this builds two reference curves, "near" (r < 4.8) and "far" (r >= 4.8), and asks
which the stored times follow, drop by drop.

Usage (repo root):
  .venv/bin/python -I levels/RRB-LMG-Q4G/lift_db.py phase                 the 60 required stretch times by lift phase
  .venv/bin/python -I levels/RRB-LMG-Q4G/lift_db.py curves [<run>...]     each run's mean stretch by lift phase, all
                                                                          Goombas, split by the Dry Bones' place
  .venv/bin/python -I levels/RRB-LMG-Q4G/lift_db.py fit [<run>...]        reference curves from these runs (default the
        four 32-star runs); log-likelihood of the stored times under "near all along", "far all along" and the best
        change from near to far; the same test on each reference run against where its Dry Bones really was
  .venv/bin/python -I levels/RRB-LMG-Q4G/lift_db.py passes <run>...       each time the lift is at its right end (12,819
        + 426 k): the Dry Bones' r before and after, the window in which the lift can take it (the left arm has to
        come down through the height where the Dry Bones' feet are at the lift's top, within w updates of the pass:
        w = (sqrt(r^2 - 1) - 3.125) * 35.5), how high the left arm is around the pass, and whether it was taken.
        Needs a run with a seesaw dump (mem.bin, LOCK_MEM_OUT with profile 24) and the Dry Bones in its live log.
"""
import os, sys, math, struct
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, 'tools'); sys.path.insert(0, HERE)
import numpy as np
import stages  # noqa: E402

RUNS = 'extracted/levels/RRB-LMG-Q4G/runs/'
LIFT0, LIFT = 12393, 426                 # the lift's centre is at its right end (x 213.5) at LIFT0 + k * LIFT
NB = 8
REF = ['ms32', 'ms32_no222', 'ms32c', 'ms32c_late']
FAR = 4.8


def path(r): return r if '/' in r else RUNS + r


def required():
    rows, _ = stages.load(path('cell1')); req = stages.required(rows)
    return np.array([t for d, j, t in req], float), [rows[j][0] for d, j, t in req]


def crossings(run, fired_targets):
    """[(fired, lift phase at x 219, stretch, the Dry Bones' r at x 219, is a target)] for every Goomba of a run"""
    rows, dry = stages.load(path(run)); out = []
    for r in rows:
        if not (r[1] and r[3]): continue
        rr = math.hypot(dry[r[1]][0] - 218.5, dry[r[1]][1] - 3.5) if r[1] in dry else float('nan')
        out.append((r[0], (r[1] - LIFT0) % LIFT, r[3] - r[1] - 53, rr, r[0] in fired_targets))
    return out


def curve(sel):
    m, s, n = [], [], []
    for b in range(NB):
        v = [q[2] for q in sel if b * LIFT / NB <= q[1] < (b + 1) * LIFT / NB]
        m.append(np.mean(v) if v else np.nan); s.append(np.std(v) if len(v) > 2 else np.nan); n.append(len(v))
    return np.array(m), np.array(s), n


def ll(T, ph, c):
    b = min(int(ph * NB / LIFT), NB - 1)
    s = max(c[1][b], 8.0)
    return -0.5 * ((T - c[0][b]) / s) ** 2 - math.log(s)


def cmd_phase():
    REQ, fired = required()
    L = sorted(((f + 23 - LIFT0) % LIFT, int(t), d + 1) for d, (f, t) in enumerate(zip(fired, REQ)))
    print('lift phase when the target reaches x 219 (0 = lift at its right end, under the star column), required stretch, drop')
    for ph, t, d in L: print(f'  {ph:3d}  {t:3d}  drop {d:2d}  ' + '#' * (t - 140))


def cmd_curves(runs):
    REQ, fired = required()
    ph = [(f + 23 - LIFT0) % LIFT for f in fired]
    print(f'{"lift phase from":26s}' + ' '.join(f'{int(b * LIFT / NB):6d}' for b in range(NB)))
    print(f'{"required (60 targets)":26s}' + ' '.join(f'{m:6.1f}' for m in curve([(0, p, t) for p, t in zip(ph, REQ)])[0]))
    for run in runs:
        d = crossings(run, fired)
        for name, sel in (('all', d), (f'r < {FAR}', [q for q in d if q[3] < FAR]), (f'r >= {FAR}', [q for q in d if q[3] >= FAR])):
            if len(sel) >= 16: print(f'{run + " " + name + " (" + str(len(sel)) + ")":26s}' + ' '.join(f'{m:6.1f}' for m in curve(sel)[0]))


def cmd_fit(runs):
    REQ, fired = required()
    ph = [(f + 23 - LIFT0) % LIFT for f in fired]
    D = {r: crossings(r, fired) for r in runs}
    pool = [q for r in runs for q in D[r]]
    near = curve([q for q in pool if q[3] < FAR]); far = curve([q for q in pool if q[3] >= FAR])
    for name, c in (('near', near), ('far', far)):
        print(f'reference {name:4s} ({sum(c[2])} crossings): ' + ' '.join(f'{a:5.1f}+-{b:4.1f}' for a, b in zip(c[0], c[1])))
    LN = np.array([ll(T, p, near) for T, p in zip(REQ, ph)]); LF = np.array([ll(T, p, far) for T, p in zip(REQ, ph)])
    k = max(range(61), key=lambda k: LN[:k].sum() + LF[k:].sum())
    print(f'stored times: log-likelihood near all along {LN.sum():.1f}, far all along {LF.sum():.1f}; best: near for the first {k} drops, then far ({LN[:k].sum() + LF[k:].sum():.1f})')
    print('  far minus near, drop by drop: ' + ' '.join(f'{x:+.1f}' for x in LF - LN))
    for r in runs:
        d = [q for q in D[r] if q[4]]
        ln = np.array([ll(q[2], q[1], near) for q in d]); lf = np.array([ll(q[2], q[1], far) for q in d])
        k = max(range(len(d) + 1), key=lambda k: ln[:k].sum() + lf[k:].sum())
        true = next((i for i, q in enumerate(d) if q[3] >= FAR), None)
        print(f'  {r:12s} (in the reference itself): best change after {k} targets; its Dry Bones is first at r >= {FAR} at target {true}')


def window(r):
    """updates either side of a lift pass in which a Dry Bones at distance r can be left standing on the lift"""
    return (math.sqrt(r * r - 1) - 3.125) * 35.5 if r * r > 1 else -1.0


def cmd_passes(runs):
    import seesaw
    for run in runs:
        d = open(path(run) + '/mem.bin', 'rb').read(); o = 0; ang = {}
        while o + 24 <= len(d):
            pos, addr, serial, prof, ln = struct.unpack_from('<qQIHH', d, o)
            if prof == 24 and not (serial & 0x80000000) and ln >= 0x848: ang[pos] = seesaw.deg(struct.unpack_from('<I', d, o + 24 + 0x844)[0])
            o += 24 + ln
        rows, dry = stages.load(path(run)); ts = sorted(ang)
        rr = lambda t: math.hypot(dry[t][0] - 218.5, dry[t][1] - 3.5) if t in dry else float('nan')   # noqa: E731
        print(f'{run}: angle dumped {ts[0]}..{ts[-1]} (+ = right arm up)')
        print('  lift pass | r before -> after | window w, height the arm must pass | left arm up (deg) at -40, -20, 0, +20, +40, +60 | comes down through that height at')
        t = LIFT0 + LIFT
        while t + 130 <= ts[-1]:
            if t - 80 >= ts[0]:
                rb, ra = rr(t - 60), rr(t + 130); w = window(rb); h = math.degrees(math.asin(min(1.0, 1 / rb)))
                down = [u - t for u in range(t - 70, t + 110) if -ang[u - 1] >= h > -ang[u]]
                took = 'TAKEN' if ra - rb > 0.8 and ra > 5.8 else ('moved' if abs(ra - rb) > 0.05 else '')
                print(f'  {t} | {rb:.2f} -> {ra:.2f} | {w:5.1f} {h:5.1f} | ' + ' '.join(f'{-ang[t + q]:+6.1f}' for q in (-40, -20, 0, 20, 40, 60))
                      + ' | ' + (', '.join(f'{q:+d}' for q in down) or '-') + '  ' + took)
            t += LIFT


if __name__ == '__main__':
    a = sys.argv[1:]
    if not a: raise SystemExit(__doc__)
    if a[0] == 'phase': cmd_phase()
    elif a[0] == 'curves': cmd_curves(a[1:] or REF + ['ms16', 'cell1', 'ms50', 'ms67'])
    elif a[0] == 'fit': cmd_fit(a[1:] or REF)
    elif a[0] == 'passes': cmd_passes(a[1:])
    else: raise SystemExit(__doc__)

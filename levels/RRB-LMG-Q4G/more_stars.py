#!/usr/bin/env python3
"""RRB-LMG-Q4G: inputs with more than 32 stars (more_stars.md).

Usage (repo root): .venv/bin/python -I levels/RRB-LMG-Q4G/more_stars.py <command> ...
  pads                 write the inputs of more_stars.md into levels/RRB-LMG-Q4G/ (stars50.pad, stars67.pad,
                       stars100.pad, stars100_twin.pad)
  route <run>          Mario's way through the star room (from the live log's player position): where he is every
                       50 updates from 1,900 to 12,300, and every star: block, release, pen entry, phase, whether it
                       is in the pen at 12,233 and alive at the end (a star that vanishes early was collected)
  twin <A> <B>         the clean one-star twin check: the state (position and velocity, every bit) of every star at
                       12,233 in both runs, matched by block; lists every star that differs
  regime <run>...      the regime table: shares of updates at rest, at +45, above +20 degrees, and the angle's
                       histogram (10-degree bins from -45), from 12,234
The other tables come from many_stars.py (stars, seesaw, goombas, pair), lift_pattern.py (fit, corr, period) and
star_effects.py (kills), with the new runs on the command line.

The route (all timed in pad-script positions; a button on position i reaches the game on update i + 1):
  R17  the 32-star pads' first part (many_stars.build): Mario lands in gap row 17, jumps under (218..226, 18) and
       (228..234, 18) while walking right, leaves the wall at 2,284, walks left off row 17 to row 15 (x 217.0).
  climb from row 15: UP at x 217.0 grabs the vine at x 217 (x snaps to 217.125) and Mario climbs 1 px an update,
       up through the donuts of column 217; RIGHT + A at y ~(row - 0.3) jumps him off into the gap row.
  R19, R21, R23 (blocks of rows 20, 22, 24): from rest at x ~218.5, thirteen jumps every 9 updates (218..226),
       18 updates of RIGHT past the vines and donut column at x 226..228 (a jump at x 227 in row 25 reveals the
       hidden block (227, 26) and kills the coin blaster on top: never jump there), ten more jumps (228..235), on to
       the wall (x 236.506) and a standing jump under (236, r). Which blocks a sweep hits depends on the springs it
       meets (a jump can hit nothing or a block already hit), so every sweep was checked in a probe (more_stars.md).
  down and up again: from the wall, LEFT for 300 updates: Mario walks off the row's left end (off the donut
       (217, r - 1)), falls down column 216 to row 15 and stands against the wall at x 216.5; RIGHT 8 and he rests
       at x 217.004, from where the next climb starts. Each climb is timed so that the stars of the row below have
       left the row he climbs into (they slide right in it to the donut column at x 227 and go up it; the right
       half's go to x 236.5 first and back), and the climb to row 25 so that row 24's stars have left row 25.
  R25 (blocks of row 26): the same jumps with five after x 227 (they gave 229..234; 100 stars in all; the video
       says the game holds no more, which was not tested); their stars go over the top of row 26. Then LEFT to the wall at x 216.5 and Mario falls down
       column 216 to row 15 before any star of row 26 comes down the shaft.
  R15  the 32-star pads' row-15 part: (218..226, 16) and (228..233, 16) by jumps, then a standing jump at t15 under
       (234, 16) when no other star is near, then right to the waiting spot (235.5, 14).
The twin is the same input with the jump under (234, 16) 256 updates later (the springs' period).
"""
import os, sys, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, 'tools'); sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, '..', '3V8-C74-BMF'))
import numpy as np

RUNS = 'extracted/levels/RRB-LMG-Q4G/runs'
END = 31500
LIM = 0x20000000


# ---- the inputs ---------------------------------------------------------------------------------------------------
def _reps(n, skip=()):
    """n times: jump (one update of A) while walking right, then 8 updates of RIGHT: one ?-block every 9 updates."""
    out = []
    for i in range(n): out += [(9, 'RIGHT')] if i in skip else [(1, 'RIGHT A'), (8, 'RIGHT')]
    return out


def _total(s): return sum(c for c, _ in s)


def _until(s, t, b):
    n = t - _total(s); assert n >= 0, (t, _total(s))
    if n: s.append((n, b))
    return s


def r17(s):
    """many_stars.build's first part with its defaults (t17 2,210, dep 2,284): row 18's 16 stars, Mario to row 15."""
    s += [(30, '-'), (1916, 'RIGHT'), (44, '-')] + _reps(13) + [(18, 'RIGHT')] + _reps(7, skip=(6,))
    _until(s, 2210, 'RIGHT'); s += [(1, 'RIGHT A')]
    _until(s, 2284, 'RIGHT'); s += [(260, 'LEFT'), (8, 'RIGHT'), (130, '-')]
    return s


def climb(s, t, up, land):
    """from rest at the vine x 217: UP from t for `up` updates, RIGHT + A, RIGHT 30; idle until `land`"""
    _until(s, t, '-'); s += [(up, 'UP'), (1, 'RIGHT A'), (30, 'RIGHT')]
    return _until(s, land, '-')


def sweep(s, t, right=10, wall=True):
    """from rest at x ~218.3 in a gap row from t: the row's left half, past x 227 without jumping, `right` more jumps;
    with wall, on to the wall and a standing jump at t + 270 (under (236, r))."""
    _until(s, t, '-'); s += _reps(13) + [(18, 'RIGHT')] + _reps(right)
    if wall:
        _until(s, t + 250, 'RIGHT'); _until(s, t + 270, '-'); s += [(1, 'A')]
    return s


def down_to_15(s, t, n=260):
    """LEFT from t for n updates (off the row's left end, down column 216 to row 15, against the wall at 216.5),
    RIGHT 8: Mario comes to rest at x 217.0 in row 15, as in the 32-star pads"""
    _until(s, t, '-'); s += [(n, 'LEFT'), (8, 'RIGHT')]
    return s


def r15(s, t, t15):
    """many_stars.build's row-15 part from t (Mario at rest at x 217.0), the standing jump under (234, 16) at t15,
    then right to the waiting spot"""
    _until(s, t, '-')
    s += [(24, 'RIGHT')] + _reps(11) + [(4, 'RIGHT')] + _reps(7)
    s.pop(); _until(s, t15, '-'); s += [(1, 'A'), (20, '-'), (200, 'RIGHT')]
    return s


def build(top=25, late=0):
    """top: the highest gap row swept (19, 21 or 25). late: delay of the (234, 16) jump (the twin).
    After each upper row Mario walks left off it, falls down column 216 to row 15 and climbs again from x 217.0 (UP
    from row 15: 60 updates to jump off into row 19, 92 into 21, 124 into 23, 156 into 25). Sweeps start at fixed
    updates (row 20 at 2,790, 22 at 3,790, 24 at 4,790, 26 at 6,240); the row-15 sweep starts at 2,682 + k * 256, the
    32-star pads' spring phase, and t15 is 1,080 later, as in stars32c.pad."""
    s = r17([])
    climb(s, 2682, 60, 2790)                       # row 15 -> row 19
    sweep(s, 2790)                                 # row 20: 18 stars
    down_to_15(s, 3100, 300)
    if top == 19:
        S15 = 2682 + 3 * 256
    else:
        climb(s, 3650, 92, 3790)                   # row 15 -> row 21
        sweep(s, 3790)                             # row 22: 18 stars
        down_to_15(s, 4100, 300)
        if top == 21:
            S15 = 2682 + 7 * 256
        else:
            climb(s, 4618, 124, 4790)              # row 15 -> row 23
            sweep(s, 4790)                         # row 24: 18 stars
            down_to_15(s, 5100, 300)
            climb(s, 6036, 156, 6240)              # row 15 -> row 25
            sweep(s, 6240, right=5, wall=False)    # row 26: 14 stars
            s += [(300, 'LEFT'), (8, 'RIGHT')]
            S15 = 2682 + 17 * 256
    r15(s, S15, S15 + 1080 + late)
    return _until(s, END, '-')


PADS = {'stars50': dict(top=19), 'stars67': dict(top=21), 'stars100': dict(top=25),
        'stars100_twin': dict(top=25, late=256)}


def cmd_pads(out=HERE, only=None):
    for name, kw in PADS.items():
        if only and name not in only: continue
        p = os.path.join(out, name + '.pad')
        with open(p, 'w') as f:
            for c, b in build(**kw): f.write(f'{c} {b}\n')
        print('wrote', p)


# ---- tables -------------------------------------------------------------------------------------------------------
def _run(r): return ','.join(q if '/' in q else os.path.join(RUNS, q) for q in r.split(','))


def _blk(e): return (int(round(e['x0'] - 0.5)), int(round(e['y0'])))


def cmd_route(run, step=250):
    step = int(step)
    import read_live, star_effects as se
    run = _run(run); print(f'{se.name_of(run)}: Mario every {step} updates (x, y in tiles)')
    line = []
    for pos, px, py, c, a in read_live.records(os.path.join(se.live_dir(run), 'live.bin')):
        if 1900 <= pos <= 12300 and pos % step == 0: line.append(f'{pos} ({px / 16:.2f},{py / 16:.2f})')
        if pos > 12300: break
    for i in range(0, len(line), 6): print('  ' + ' | '.join(line[i:i + 6]))
    import many_stars as ms
    t = ms.star_table(run)
    # many_stars' pen box ends at y 15.54; with many stars some are at the top of their bounce, y 15.5430, at 12,233:
    # count those as in the pen (x within the pen's walls)
    at = {k: e['at'] for k, e in se.stars(run).items()}
    t = [q[:4] + (q[4] or (at[q[0]] is not None and se.PEN[0] <= at[q[0]][0] / 16 <= se.PEN[1] and 13.0 <= at[q[0]][1] / 16 <= 15.6),) + q[5:] for q in t]
    rows = collections.defaultdict(list)
    for s_, blk, rel, pen, inpen, last, end in t: rows[blk[1]].append((blk[0], rel, pen, inpen, last >= min(end, 30525)))
    print(f'stars: {len(t)}; in the pen at 12,233: {sum(q[4] for q in t)}; alive to the restart (30,525) or the end: {sum(q[5] >= min(q[6], 30525) for q in t)}; '
          f'last pen entry {max((q[3] or 0) for q in t)}')
    for y in sorted(rows):
        r = sorted(rows[y]); bad = [f'({x},{y})' for x, rel, pen, inp, alive in r if not (inp and alive)]
        print(f'  row {y}: {len(r)} stars, x {",".join(str(q[0]) for q in r)}; released {min(q[1] for q in r)}..{max(q[1] for q in r)}; '
              f'pen entries {min(q[2] for q in r if q[2])}..{max(q[2] for q in r if q[2])}' + (f'; NOT in the pen or lost: {bad}' if bad else ''))
    ph = sorted(q[3] % 462 for q in t if q[3])
    print(f'  pen phases: {len(set(ph))} distinct of {len(ph)}; largest gap between neighbouring phases '
          f'{max(np.diff(ph + [ph[0] + 462]))}')


def cmd_twin(a, b):
    import star_effects as se
    A, B = se.stars(_run(a)), se.stars(_run(b))
    ka = {_blk(e): e for e in A.values()}; kb = {_blk(e): e for e in B.values()}
    print(f'{se.name_of(a)}: {len(ka)} stars, {se.name_of(b)}: {len(kb)} stars; blocks only in one: '
          f'{sorted(set(ka) ^ set(kb))}')
    same = diff = 0
    for k in sorted(set(ka) & set(kb)):
        ea, eb = ka[k], kb[k]
        if ea['at'] == eb['at'] and ea['pen'] == eb['pen'] and ea['rel'] == eb['rel']: same += 1
        else:
            diff += 1
            print(f'  differs: {k} released {ea["rel"]}/{eb["rel"]} pen {ea["pen"]}/{eb["pen"]} at 12,233 {ea["at"]} / {eb["at"]}')
    print(f'identical (release, pen entry, and position and velocity at 12,233 to the bit): {same}; different: {diff}')


def _spells(m):
    out, n = [], 0
    for v in m:
        if v: n += 1
        elif n: out.append(n); n = 0
    if n: out.append(n)
    return out


def cmd_regime(runs):
    import many_stars as ms, star_effects as se
    print('run: updates from 12,234; at rest (speed 0): share, spells, longest; at +45: share, longest; > +20: share, '
          'spells, longest; angle mean sd; histogram (10-degree bins from -45)')
    for run in runs:
        m = ms.Mem(_run(run)); k = m.t >= 12234; a = m.ang[k]; raw = m.raw[k]; sp = m.spd[k]
        rest, p45, up = sp == 0, raw >= LIM, a > 20
        sr, s4, su = _spells(rest), _spells(p45), _spells(up)
        h = np.histogram(a, bins=np.arange(-45, 46, 10))[0] / len(a)
        print(f'{se.name_of(_run(run))}: {len(a)}; rest {rest.mean():.2%} {len(sr)} {max(sr, default=0)}; +45 {p45.mean():.2%} '
              f'{max(s4, default=0)}; >+20 {up.mean():.2%} {len(su)} {max(su, default=0)}; mean {a.mean():+.1f} sd {a.std():.1f}; '
              f'hist ' + ' '.join(f'{v:.3f}' for v in h))


def regular(run):
    """stages.load's rows without the Goombas that are not in the usual firing schedule (cell1's fire times): ms100
    has one more Goomba, fired 24 updates after the first. Returns (rows, extra fire times, index map all -> regular)."""
    import stages
    ref = {r[0] for r in stages.load(_run('cell1'))[0]}
    rows, _ = stages.load(_run(run).split(',')[0])
    keep = [j for j, r in enumerate(rows) if r[0] in ref]
    return [rows[j] for j in keep], [r[0] for r in rows if r[0] not in ref], {j: i for i, j in enumerate(keep)}


def cmd_goombas(runs):
    """the many_stars.py goombas row and the lift_pattern.py fit row, on the regular Goombas only (the same numbers as
    those scripts for runs without an extra Goomba)"""
    import stages, lift_pattern as lp, star_effects as se, many_stars as ms
    print('run | Goombas (extra fired at) | G0 G1 | targets mean sd lag-1 | dev mean sd | 225->227=53 | kills (drop:regular '
          'Goomba:offset) | lift fit: mean amplitude phase explains (2 harmonics) left sd of sd | targets vs required: corr, sd of difference')
    REQ = lp.required()
    for run in runs:
        rows, extra, imap = regular(run)
        s_ = [(r[2] - r[1]) if r[1] is not None and r[2] is not None else None for r in rows]
        odd = [s_[j] for j in range(1, len(s_), 2) if s_[j] is not None]
        req = stages.required(rows); dev = np.array([s_[j] - t for _, j, t in req if s_[j] is not None])
        full = [r for r in rows if None not in r]; f53 = np.mean([r[3] - r[2] == 53 for r in full])
        ps = se.passings(_run(run))[0]
        kills = [(k, imap.get(j, f'extra {j}'), off) for name, k, t0, j, off, est, kt, gt, it in ps if kt]
        fired = np.array([r[0] for r in rows[:lp.N]], float)
        st = np.array([(r[3] - r[1] - 53) if (r[1] and r[3]) else np.nan for r in rows[:lp.N]], float)
        o = np.arange(1, lp.N, 2); r2, c, e = lp.sine(fired[o] + 23, st[o], lp.LIFT); r22, _, e2 = lp.sine(fired[o] + 23, st[o], lp.LIFT, 2)
        print(f'{se.name_of(_run(run))} | {len(rows)} ({extra}) | {s_[0]} {s_[1]} | {np.mean(odd):.1f} {np.std(odd):.1f} {ms.corr1(odd):+.2f} | '
              f'{dev.mean():+.1f} {dev.std():.1f} | {f53:.0%} | {len(kills)}: ' + ' '.join(f'{k}:{j}:{o_}' for k, j, o_ in kills) +
              f' | {c[0]:.1f} {np.hypot(c[1], c[2]):.1f} {np.degrees(np.arctan2(c[2], c[1])):+.0f} {r2:.2f} ({r22:.2f}) {e.std():.1f} ({e2.std():.1f}) of {np.nanstd(st[o]):.1f}'
              f' | {lp.corr(st[o], REQ[o])[0]:+.2f} {lp.corr(st[o], REQ[o])[1]:.1f}')


if __name__ == '__main__':
    c, args = sys.argv[1], sys.argv[2:]
    if c == 'pads': cmd_pads(*(args[:1] or [HERE]), only=args[1:] or None)
    elif c == 'route': cmd_route(*args)
    elif c == 'twin': cmd_twin(*args)
    elif c == 'regime': cmd_regime(args)
    elif c == 'goombas': cmd_goombas(args)

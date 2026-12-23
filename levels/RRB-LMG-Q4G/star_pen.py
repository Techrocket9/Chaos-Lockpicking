#!/usr/bin/env python3
"""A star's place in the pen at update 12,233 from the event of its entry (crossing rule "244:y:<256" of a trial
line: update, x, y, vx, vy in px), by the star's own law: 1 px an update sideways between the pen's walls
(3399.5 and 3432.5 px), gravity 0.1875 to a fall speed of 4, a hop of 3.8125 off the floor (208 px).

Importable: pen_state(t, x, y, vx, vy, at=12233) -> (x, y, vx, vy) at update `at`
            phases(t, x, y, vx, vy) -> (xph, yph): xph 0..65 (updates since it last left the left wall going right),
                                       yph 0..41 (updates since its last landing), both at 12,233
            table() -> {entry update mod 462: (xph, yph, a)}: every star enters the pen in the same state, so its
                       place at 12,233 is a function of its entry update mod 462 (a plain run's count; a trial
                       line's is one more). a is its place in the seesaw's sideways cycle of 98 at 12,233
                       (0..48 going right from the left wall, 49..97 coming back): xph, or xph + 32 going left.
Usage: star_pen.py check <run with a live.bin from before the pen>     the law against a logged run
This is the plain pen: exact for a star from the shaft up to the release. It does not hold for the top row's stars
(the pen's right wall has a corner that costs them updates of their sideways cycle), and the release itself merges
some phases: 462 phases come out in 424 ways (structure.md, release_read.py).
"""
import sys, numpy as np
WL, WR, FLOOR = 3399.5, 3432.5, 208.0
f32 = np.float32
def step(x, y, vx, vy):
    """One update of a star in the pen (float32, as the game: checked by `check`)."""
    x = f32(x + vx)
    if x < WL: x = f32(2 * WL - x); vx = -vx
    elif x > WR: x = f32(2 * WR - x); vx = -vx
    if vy == 0 and y == FLOOR: vy = f32(4.0)          # the landing update shows vy 0; the hop starts from 3.8125
    vy = f32(max(vy - f32(0.1875), -4.0)); y = f32(y + vy * f32(1 / 16.0) * 16)
    if y <= FLOOR: y = f32(FLOOR); vy = f32(0)
    return x, y, vx, vy
def pen_state(t, x, y, vx, vy, at=12233):
    x, y, vx, vy = f32(x), f32(y), f32(vx), f32(vy)
    for _ in range(int(at - t)): x, y, vx, vy = step(x, y, vx, vy)
    return float(x), float(y), float(vx), float(vy)
def phases(t, x, y, vx, vy, at=12233):
    X, Y, VX, VY = pen_state(t, x, y, vx, vy, at)
    xph = int(round(X - WL - 0.4)) if VX > 0 else int(round(65 - (X - WL - 0.6)))   # going left: 33 at the right wall .. 65
    # yph: updates since the landing update (vy 0 at the floor): vy = 4 - 0.1875 * k for k = 1..42
    yph = 0 if (VY == 0 and Y == FLOOR) else int(round((4.0 - VY) / 0.1875))
    return xph % 66, yph % 42
ENTRY = (3404.1, 254.6875, -1.0, -4.0)          # every star's state on the update it is first below y 16 (seen in every run)
def table():
    out = {}
    for t in range(12233 - 462 * 3, 12233 - 462 * 2):
        xph, yph = phases(t, *ENTRY)
        out[t % 462] = (xph, yph, xph if xph <= 32 else xph + 32)
    return out
if __name__ == '__main__' and sys.argv[1] == 'table':
    tb = table(); print(len(tb), 'entry phases;', len({v[:2] for v in tb.values()}), 'distinct places')
    for p in range(0, 462, 33): print(p, tb[p])
if __name__ == '__main__' and sys.argv[1] == 'check':
    sys.path.insert(0, 'tools')
    from read_live import records
    path = f'extracted/levels/RRB-LMG-Q4G/runs/{sys.argv[2]}/live.bin'
    ent = {}; at = {}; prev = {}
    for pos, px, py, count, a in records(path):
        if pos > 12233: break
        for r in a[a['prof'] == 244]:
            s = int(r['serial']); y = float(r['y'])
            if s not in ent and s in prev and prev[s] >= 256 > y: ent[s] = (pos, float(r['x']), y, float(r['vx']), float(r['vy']))
            prev[s] = y
            if pos == 12233: at[s] = (float(r['x']), float(r['y']), float(r['vx']), float(r['vy']))
    bad = 0
    for s, e in sorted(ent.items()):
        got = pen_state(*e); want = at.get(s)
        ok = want is not None and max(abs(a - b) for a, b in zip(got, want)) < 1e-3
        bad += not ok
        print(s, 'entry', e[0], '%.3f %.3f %+.0f %.3f' % e[1:], '-> at 12,233', '%.4f %.4f %+.0f %.4f' % got, 'logged', want and '%.4f %.4f %+.0f %.4f' % want, 'ok' if ok else 'DIFFERENT', 'phases', phases(*e))
    print('stars', len(ent), 'different', bad)

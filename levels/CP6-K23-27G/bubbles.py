#!/usr/bin/env python3
"""The 70 Lava Bubbles of CP6-K23-27G in a LOCK_LIVE_OUT log (tools/read_live.py): where they are, which of them a
switch flip would crush, and how they spread.

Usage (from the repo root):
  python3 -I levels/CP6-K23-27G/bubbles.py <live.bin> curve [from to]     how many a flip to OFF would kill, per update
  python3 -I levels/CP6-K23-27G/bubbles.py <live.bin> at <update>         each Bubble at one update: place, heading, in blue?
  python3 -I levels/CP6-K23-27G/bubbles.py <live.bin> spread [from to]    groups, headings, bubble-on-bubble contacts
The log needs profile 185 (LOCK_LIVE_IDS=185,...). Updates are pad-script positions.

The press test (README, "The lock"): on the frame after a flip, an enemy dies when a block that just turned solid
meets a horizontal segment from x - HW + 2 to x + HW - 2, at heights y + FOOT, then up in steps of 8 to y + HEAD
(x, y: the actor's feet, px). The Bubble's sensor sizes are not read from the game yet; SENSORS lists the settings
that reproduce run long's six deaths at 26,436 exactly, and `curve` reports the count under each.
"""
import sys, os, numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools'))
from read_live import records
from course_map import load

COURSE = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'course', 'course_data.decrypted.bin')
objs, *_ = load(COURSE, 'sub')
BLUE = sorted((round(o['x'] - 0.5), round(o['y'] - 0.5)) for o in objs if o['id'] == 100 and not o['fl'] & 4)
RED = sorted((round(o['x'] - 0.5), round(o['y'] - 0.5)) for o in objs if o['id'] == 100 and o['fl'] & 4)
# (half width, foot, head) in px; all fit run long's deaths. MID is the one used where one number is wanted.
SENSORS = [(6.0, 2, 10), (8.0, 4, 12), (7.0, 3, 11), (5.5, 1, 8), (10.5, 8, 14)]
MID = SENSORS[0]

def grid(cells):
    g = np.zeros((200, 64), bool)
    for x, y in cells: g[y, x] = True
    return g
GBLUE, GRED = grid(BLUE), grid(RED)

def pressed(x, y, sensor=MID, g=GBLUE):
    """Vectorised press test: x, y arrays (px) -> bool array."""
    hw, foot, head = sensor
    x = np.asarray(x, float); y = np.asarray(y, float)
    hits = np.zeros(x.shape, bool)
    heights = list(np.arange(foot, head, 8.0)) + [float(head)]
    for dy in heights:
        ty = np.floor((y + dy) / 16).astype(int)
        for tx in (np.floor((x - hw + 2) / 16).astype(int), np.floor((x + hw - 2) / 16).astype(int)):
            ok = (ty >= 0) & (ty < g.shape[0]) & (tx >= 0) & (tx < g.shape[1])
            hits |= ok & g[np.clip(ty, 0, g.shape[0] - 1), np.clip(tx, 0, g.shape[1] - 1)]
    return hits

def bubbles(path, lo=0, hi=1 << 40):
    for pos, px, py, count, a in records(path):
        if pos < lo: continue
        if pos > hi: break
        yield pos, a[a['prof'] == 185]

def curve(path, lo, hi):
    rows = []
    for pos, b in bubbles(path, lo, hi):
        rows.append((pos, len(b), [int(pressed(b['x'], b['y'], s).sum()) for s in SENSORS]))
    if not rows: return
    n = np.array([r[2] for r in rows])
    print(f"updates {rows[0][0]}..{rows[-1][0]} ({len(rows)}), Bubbles alive {rows[0][1]}..{rows[-1][1]}")
    for k, s in enumerate(SENSORS):
        c = n[:, k]; best = int(np.argmax(c))
        print(f"  sensor hw {s[0]} foot {s[1]} head {s[2]}: mean {c.mean():.2f} kills, max {c.max()} at {rows[best][0]},"
              f" histogram {np.bincount(c).tolist()}")
    c = n[:, 0]
    top = np.argsort(-c, kind='stable')[:12]
    print('  best updates (MID):', [(rows[i][0], int(c[i])) for i in sorted(top)])

def at(path, t):
    for pos, b in bubbles(path, t, t):
        hit = pressed(b['x'], b['y'])
        for r, h in sorted(zip(b, hit), key=lambda z: int(z[0]['serial'])):
            ang = np.degrees(np.arctan2(r['vy'], r['vx']))
            print(f"  {int(r['serial']):4d} ({r['x']/16:7.3f},{r['y']/16:7.3f}) v ({r['vx']:+.3f},{r['vy']:+.3f}) {ang:7.2f} deg"
                  f" |v| {np.hypot(r['vx'], r['vy']):.3f} {'IN BLUE' if h else ''}")
        print(f"  {int(hit.sum())} of {len(b)} in blue (MID sensor)")

def spread(path, lo, hi, every=500):
    prev = None; contacts = 0; turns_free = 0
    for pos, b in bubbles(path, lo, hi):
        if len(b) == 0: continue
        xy = np.stack([b['x'], b['y']], 1)
        if pos % every == 0:
            d = np.hypot(*(xy[:, None, :] - xy[None, :, :]).transpose(2, 0, 1)); np.fill_diagonal(d, 1e9)
            # groups: Bubbles within 4 px of another chain together
            lab = list(range(len(b)))
            def f(i):
                while lab[i] != i: lab[i] = lab[lab[i]]; i = lab[i]
                return i
            for i, j in zip(*np.nonzero(d < 4)): lab[f(i)] = f(j)
            groups = len({f(i) for i in range(len(b))})
            ang = np.degrees(np.arctan2(b['vy'], b['vx']))
            print(f"{pos}: {len(b)} alive, {groups} groups (4 px), x {b['x'].min()/16:.1f}..{b['x'].max()/16:.1f}"
                  f" y {b['y'].min()/16:.1f}..{b['y'].max()/16:.1f}, distinct headings {len(np.unique(np.round(ang, 2)))},"
                  f" nearest pair {d.min():.2f} px")
        prev = b
    return

if __name__ == '__main__':
    path, cmd = sys.argv[1], sys.argv[2]
    rest = [int(v) for v in sys.argv[3:]]
    if cmd == 'curve': curve(path, *(rest or [0, 1 << 40]))
    elif cmd == 'at': at(path, rest[0])
    elif cmd == 'spread': spread(path, *(rest or [0, 1 << 40]))
    else: sys.exit(__doc__)

#!/usr/bin/env python3
"""RRB-LMG-Q4G: the Dry Bones on the seesaw's left arm as a slow variable of the output machine.

Its distance r from the seesaw's pivot (218.5, 3.5) is its lever arm (it weighs 1). r starts at 3.04, is pushed out by
the wall at x 216 when the left arm swings up steeply, and can end at the arm's far end (6.1 to 6.3). Trials made with
LOCK_TRIAL_SNAP (trials.sh, trialsB.sh since 2026-12-04) carry its place every 50 updates as "snap".

Usage:
  .venv/bin/python -I levels/RRB-LMG-Q4G/db_ratchet.py <trials.jsonl>...            tables: each drop's offsets by r
  .venv/bin/python -I levels/RRB-LMG-Q4G/db_ratchet.py --list <trials.jsonl>...     one line per code
  .venv/bin/python -I levels/RRB-LMG-Q4G/db_ratchet.py --live <run>...              r through a plain run's live log

A code named "K.<name>" or "B.<name>" was run with the roof's coin blaster knocked off (one more Goomba, at 12,325).
"""
import sys, os, json, math, statistics
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools'))
import warp_code as W

PIVOT = (218.5, 3.5)
BINS = [(0, 3.3, 'r < 3.3'), (3.3, 3.9, '3.3..3.9'), (3.9, 4.8, '3.9..4.8'), (4.8, 5.8, '4.8..5.8'), (5.8, 9, 'r >= 5.8')]


def radius(x, y): return math.hypot(x / 16 - PIVOT[0], y / 16 - PIVOT[1])


def load(paths):
    """-> [dict(name, off (blaster off), n (stars in the pen), drops [(k, icicle update, offset, killed)], r {update: r})]"""
    out = []
    for p in paths:
        for l in open(p):
            o = json.loads(l)
            if 'fail' in o or 'snap' not in o: continue
            sc, pen = W.score_line(o)
            out.append(dict(name=o['name'], off=o['name'].startswith(('K.', 'B.')), n=len(pen), drops=sc,
                            r={pos: radius(x, y) for pos, serial, prof, x, y in o['snap'] if prof == 162}))
    return out


def r_at(t, pos):
    """r at the last snapshot at or before pos"""
    k = [p for p in t['r'] if p <= pos]
    return t['r'][max(k)] if k else None


def cmd_list(data):
    for t in data:
        far = next((p for p in sorted(t['r']) if t['r'][p] >= 5.8), None)
        print(f"{t['name']:24s} {'off  ' if t['off'] else 'stand'} {t['n']:2d} stars  far end from {far if far else '-':>6}  "
              + '  '.join(f"{off:+d}{'K' if kill else ''}@{r_at(t, t0):.1f}" if off is not None else 'none' for k, t0, off, kill in t['drops']))


def cmd_tables(data):
    for world, title in ((False, 'BLASTER STANDING'), (True, 'BLASTER OFF')):
        g = [t for t in data if t['off'] == world]
        if not g: continue
        print(f'{title}: {len(g)} codes.  In the window (14..17) / codes, and the median offset, by where the Dry Bones is when the icicle leaves')
        print('  drop | ' + ' | '.join(f'{b[2]:^14s}' for b in BINS))
        for d in range(8):
            cells = []
            for lo, hi, _ in BINS:
                v = [t['drops'][d][2] for t in g if len(t['drops']) > d and t['drops'][d][2] is not None
                     and (r_at(t, t['drops'][d][1]) or 0) >= lo and (r_at(t, t['drops'][d][1]) or 0) < hi]
                cells.append(f'{sum(14 <= q <= 17 for q in v):3d}/{len(v):3d} {statistics.median(v):+4.0f}' if v else '       .      ')
            print(f'    {d + 1}  | ' + ' | '.join(f'{c:^14s}' for c in cells))
        print('  when the Dry Bones first is at the far end (r >= 5.8), by stars in the pen: codes, and how many by drop 1, 3, 6, 8 (never)')
        for n in sorted({t['n'] for t in g}):
            h = [t for t in g if t['n'] == n]
            far = [next((p for p in sorted(t['r']) if t['r'][p] >= 5.8), None) for t in h]
            by = [sum(f is not None and f <= lim for f in far) for lim in (12796, 13361, 14258, 14788)]
            print(f'    {n:2d} stars: {len(h):3d} codes  ' + ' '.join(f'{b:3d}' for b in by) + f'  ({sum(f is None for f in far)})')


def cmd_live(runs):
    import read_live
    for run in runs:
        p = os.path.join(W.run_dir(run), 'live.bin'); last = None; steps = []
        for pos, px, py, c, a in read_live.records(p):
            if pos < 12300: continue
            for q in a:
                if int(q['prof']) != 162: continue
                r = radius(float(q['x']), float(q['y']))
                if last is None or abs(r - last) > 0.05: steps.append((pos, r)); last = r
        print(run, ' '.join(f'{p}:{r:.2f}' for p, r in steps[:60]), '...' if len(steps) > 60 else '')


if __name__ == '__main__':
    a = sys.argv[1:]
    if not a: raise SystemExit(__doc__)
    if a[0] == '--live': cmd_live(a[1:])
    elif a[0] == '--list': cmd_list(load(a[1:]))
    else: cmd_tables(load(a))

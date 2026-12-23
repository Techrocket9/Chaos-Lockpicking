#!/usr/bin/env python3
"""RRB-LMG-Q4G, the maker's deleted first upload (TG3-PP3-W3G, "v1"): codes for the trial loop, and their scores.

The first upload runs locally as a title mod of its own (extracted/levels/RRB-LMG-Q4G/title_mod_v1, made by
tools/make_title_mod.py from course_TG3-PP3-W3G/course_data.bcd). The same entry pad lands Mario on the same spot,
(218.80, 17.00), so the trial loop forks at 1,980 as it does for the live level (trials.sh with MOD=title_mod_v1).
What differs for a code (README, "The first upload run in the game"):
  - ten springs, in the even columns 218..236, one slanted line of period 256 (BOTTOM below, from run v1_entry);
    the lift and bump times per gap row are warp_code.py's (row 17 seen: lift 2,007, star of (218, 18) at 2,026);
  - 110 star blocks: columns 218..236 in block rows 20..26, 218..234 in rows 16 and 18; no ladder, no coin blaster,
    no hidden block, no eighth spring of another period; the way up and down is at the left wall (vines at x 217 and
    218, donuts at (217, 16..26));
  - the floor under the waiting spot (235.506, 14.0) goes at 11,010 ("ENTER CODE WITHIN 3 MINUTES") and the stars
    leave their pen then; the first icicle drop is at 11,347 and the last, the 60th, at 28,028.

A code is warp_code.py's: "auto" (keep the entry's own bonk into (218, 18)), "row:column@pass" places, "skip".
Places with a floor under them: gap rows 15 and 17 at columns 218..234, gap rows 19 to 25 at 218..236 (row 19's
(235..236, 18) is ground).

Usage (repo root):
  python3 -I levels/RRB-LMG-Q4G/v1_code.py plan <code>
  python3 -I levels/RRB-LMG-Q4G/v1_code.py trials <out.txt> <name=code>... | probe | fam:<route>[:<lasts>]
  python3 -I levels/RRB-LMG-Q4G/v1_code.py score <trials.jsonl>... [--kills]
  python3 -I levels/RRB-LMG-Q4G/v1_code.py passes <trials.jsonl>... [--deep N --trials <trials.txt> --out <out.txt>] [--alarm N]
  python3 -I levels/RRB-LMG-Q4G/v1_code.py show <route> [<lasts>]          the family's codes with their passes
Run a trials file through all 60 drops with
  MOD=title_mod_v1 SNAP=162:11100:50:340 BUILD=build/smm2_rrb5 sh levels/RRB-LMG-Q4G/trials.sh <name> <file> <jobs> 26200
and a family with v1_queue.sh (shared-prefix mode, stopped at the first drop without a Goomba 12 to 15 updates after).

The families (fam:<route>): plain codes a player can walk in this room, one standing place a pass.
  route  D   up the left wall at once, then rows 25, 23, 21, 19 (top down: no star is met)
         S   down to row 15 at once, row 15 left to right, up the shaft, row 25 right to left, then rows 23, 21
         T   row 17 first (where he lands), then down to 15, the shaft, 25 right to left, 23
         TD  row 17 first, then up the left wall and rows 25, 23, 21
  each row after those fixed ones in one of four orders (PATS): LR, RL, and the two that go out on every other
  column and come back on the rest (ZA from 218, ending at 220; ZB from 220, ending at 218), which need no walk
  without a block.  Rows 19 to 23 are closed on the right, so a row change is at the left wall (donuts down, vines
  up); the shaft joins row 15's right end to row 25's only.
  start  a  the entry's own star kept (pass 0)      n  not (he steps away, or under 220 at pass 0 in row 17)
  timing each place at the first pass he can be there by, for a fast player (f: runs) or a slow one (s: walks), and
         with no pass (0) or one more pass (1) let go at every change of row: MODEL below, a guess, not measured
  lasts  the code cut after each of these passes (default 29 to 33: a star released later is not in the pen at
         11,010), and where its second and its third row end (names E2, E3) if that is not one of them
Name <route>.<the rows' orders>.<start><timing>.L<last> (or .E<rows>), a cut row as <order>c<blocks left>.
"""
import os, sys, json, collections
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import warp_code as W

# the springs' turns at the bottom (y 14), one period before the first seen in v1_entry (1,982 ... 1,934)
W.BOTTOM = {218: 1726, 220: 1721, 222: 1715, 224: 1710, 226: 1705, 228: 1699, 230: 1694, 232: 1689, 234: 1683, 236: 1678}
W.STAND_X = {}
OPEN = 11010            # the floor of the waiting spot goes and the pen opens
COLS = {15: list(range(218, 235, 2)), 17: list(range(218, 235, 2)), 19: list(range(218, 237, 2)),
        21: list(range(218, 237, 2)), 23: list(range(218, 237, 2)), 25: list(range(218, 237, 2))}
PATS = {'LR': list(range(218, 237, 2)), 'RL': list(range(236, 217, -2)),
        'ZA': [218, 222, 226, 230, 234, 236, 232, 228, 224, 220], 'ZB': [220, 224, 228, 232, 236, 234, 230, 226, 222, 218]}
# a player's times, in updates: a tile on foot, a row down at the left wall (the donut gives way), a row up (the
# vine, through the donut), the shaft from row 15's right end to row 25's; 26 after a lift before he moves, 6 to
# be standing before the next.  Guesses: f a player who runs, s one who walks.
MODEL = {'f': (6.0, 70, 32, 180), 's': (11.0, 100, 50, 280)}
ROUTES = {'D': ([25, 23, 21, 19], [None, None, None, None]), 'S': ([15, 25, 23, 21], ['LR', 'RL', None, None]),
          'T': ([17, 15, 25, 23], [('LR', 'ZA'), 'LR', 'RL', None]), 'TD': ([17, 25, 23, 21], [('LR', 'ZA'), None, None, None])}
LAND = (1950, 17, 218.8)        # where and when he can first move in the star room (he lands at 1,940)


def need(p, q, m):
    """updates from the lift at place p = (row, column) until a player stands ready at q"""
    u, down, up, shaft = MODEL[m]; (r, c), (r2, c2) = p, q
    if r == r2: return 26 + u * abs(c2 - c) + 6
    wall = u * (c + 0.5 - 217.5) + (down if r2 < r else up) * abs(r2 - r) // 2 + u * (c2 + 0.5 - 217.5)
    if r == 15 and r2 == 25: wall = min(wall, u * (235 - c - 0.5) + shaft + u * (237 - c2 - 0.5))
    return 26 + wall + 6


def timed(seq, auto, m, slack):
    """seq: [(row, [columns in order])] -> [(row, column, pass)], each place at the first pass he can make"""
    out = []; prev = None
    for r, cols in seq:
        for c in cols:
            if prev is None and auto and (r, c) == (17, 218): prev = (17, 218, 0); continue          # the entry's own
            if prev is None:
                if auto: p, t0, kk = (17, 218), W.lift_time(17, 218, 0), 0
                else: p, t0, kk = (LAND[1], LAND[2] - 0.5), LAND[0] - 26, 0
            else: p, t0, kk = prev[:2], W.lift_time(*prev), prev[2]
            k = kk
            while W.lift_time(r, c, k) - t0 < need(p, (r, c), m): k += 1
            if p[0] != r and (prev is not None or auto): k += slack
            out.append((r, c, k)); prev = (r, c, k)
    return out


def family(route, lasts=(29, 30, 31, 32, 33)):
    """{name: code}"""
    import itertools
    rows, fixed = ROUTES[route]; out = {}; seen = set()
    choices = [list(PATS) if f is None else list(f) if isinstance(f, tuple) else [f] for f in fixed]
    for combo in itertools.product(*choices):
        for auto in (True, False):
            for m in MODEL:
                for slack in (0, 1):
                    seq = [(r, [c for c in PATS[pt] if c in COLS[r]]) for r, pt in zip(rows, combo)]
                    if not auto and rows[0] == 17: seq[0] = (17, [c for c in seq[0][1] if c != 218])    # he steps on at once
                    pl = timed(seq, auto, m, slack)
                    ends = [(f'E{i + 1}', max(q[2] for q in pl if q[0] == rows[i])) for i in (1, 2)]
                    for tag, last in [(f'L{v}', v) for v in lasts] + [e for e in ends if e[1] <= max(lasts)]:
                        cut = [q for q in pl if q[2] <= last]
                        if tag[0] == 'E': cut = [q for q in cut if q[0] in rows[:int(tag[1:])]]
                        if not cut: continue
                        label = []
                        for r, pt in zip(rows, combo):
                            n = sum(1 for q in cut if q[0] == r); full = len([c for c in PATS[pt] if c in COLS[r]]) - (r == 17)
                            if n: label.append(pt + (f'c{n}' if n < full else ''))
                        code = ' '.join((['auto'] if auto else []) + [f'{r}:{c}@{k}' for r, c, k in cut])
                        try: ws = W.warp_string(W.warps(code)[0])
                        except SystemExit: continue
                        if ws in seen: continue
                        seen.add(ws); out[f'{route}.{"-".join(label)}.{"a" if auto else "n"}{m}{slack}.{tag}'] = code
    return out


def check(code):
    for r, c, k in W.parse(code)[1]:
        if c not in COLS[r]: raise SystemExit(f'{r}:{c}: no floor to stand on there (columns {COLS[r][0]}..{COLS[r][-1]})')


def cmd_plan(code):
    check(code); w, auto, places = W.warps(code)
    print(f'{len(places)} places' + (', and the entry\'s own (218, 18) at 2,026' if auto else ''))
    for r, c, k in places: print(f'  row {r} column {c} pass {k}: lift {W.lift_time(r, c, k)}, star of ({c}, {r + 1}) appears {W.appear_time(r, c, k)}')
    print('LOCK_WARPS=' + W.warp_string(w, jump=False))


def sweep_code(rows, per_row=None, first=1, auto=True, n=None, gap=0, order='LR'):
    """rows in order, each swept in its columns (LR or RL), one place a pass from pass `first`, cut after n places"""
    toks = ['auto'] if auto else []; k = first; m = 0
    for i, r in enumerate(rows):
        cols = COLS[r] if order == 'LR' else COLS[r][::-1]
        if per_row: cols = cols[:per_row]
        if i and gap: k += gap
        for c in cols:
            if n is not None and m >= n: break
            toks.append(f'{r}:{c}@{k}'); k += 1; m += 1
    return ' '.join(toks)


def probe():
    """the first look at the machine: no star, the entry's own, one star at several blocks and passes, and top-down
    sweeps of 2 to 30 places"""
    T = [('z', ''), ('a', 'auto')]
    for k in (3, 10, 20, 30): T.append((f'one.r25c228p{k}', f'25:228@{k}'))       # (no "@" in a name: the hook reads it)
    for r, c in ((25, 218), (25, 236), (21, 226), (17, 234), (15, 218)): T.append((f'one.r{r}c{c}p10', f'{r}:{c}@10'))
    for n in (1, 2, 4, 8, 12, 16, 20, 24, 28, 30): T.append((f'TD.a.n{n}', sweep_code([25, 23, 21, 19], n=n)))
    T.append(('TD.a.n16.late', sweep_code([25, 23, 21, 19], n=15) + ' 23:230@17'))
    T.append(('TD.a.n16.other', sweep_code([25, 23, 21, 19], n=15) + ' 21:230@16'))
    T.append(('TD.z.n16', sweep_code([25, 23, 21, 19], n=16, auto=False)))
    return T


def cmd_trials(out, pairs):
    with open(out, 'w') as f, open(out + '.codes', 'w') as fc:
        for n, code in pairs:
            check(code); w, auto, places = W.warps(code)
            f.write(f'{n} {W.warp_string(w) or "-"}\n'); fc.write(f'{n}\t{code}\n')
    print(f'{len(pairs)} trials -> {out}')


def cmd_passes(paths, deep=None, trials=None, out=None, alarm=None):
    """a batch stopped at the first missed drop: codes by drops killed in a row from the first, those of three or more"""
    cnt = collections.Counter(); best = []; seen = set(); fails = 0; top = 0
    for p in paths:
        if not os.path.exists(p): continue
        for l in open(p):
            try: o = json.loads(l)
            except ValueError: continue
            if 'fail' in o: fails += o.get('lost', 1); continue
            if o['name'] in seen: continue
            seen.add(o['name']); sc, pen = score_line(o)
            m = next((i for i, s in enumerate(sc) if not s[3]), len(sc)); cnt[m] += 1; top = max(top, m)
            if m >= 3: best.append((m, o['name'], len(pen), sc, o.get('end')))
    print(f"{' '.join(os.path.basename(os.path.dirname(p)) for p in paths)}: {len(seen)} codes" + (f', {fails} lost in failed children' if fails else '')
          + '; drops killed in a row from the first: ' + ', '.join(f'{m}: {c}' for m, c in sorted(cnt.items())))
    for m, name, npen, sc, end in sorted(best, key=lambda b: (-b[0], b[1])):
        print(f'  {name}  {npen} stars in the pen, {m} of {len(sc)} (to {end}): '
              + ' '.join(('none' if off is None else f'{off:+d}') + ('K' if kill else '') for k, t0, off, kill in sc))
    if deep is not None and trials and out:
        want = {b[1] for b in best if b[0] >= deep}
        with open(out, 'w') as f: f.writelines(l for l in open(trials) if l.strip() and l.split()[0] in want)
        print(f'  {len(want)} codes kill {deep} or more -> {out}')
    if alarm is not None and top >= alarm: raise SystemExit(3)


def score_line(o):
    """-> [(drop, icicle update, nearest Goomba's offset, killed)], stars in the pen before it opens"""
    reach = {}; knock = {}; drops = []; pen = {}
    for pos, rule, serial, x, y, vx, vy in o.get('cross', []):
        if rule == 0: reach.setdefault(serial, pos)
        elif rule == 1 and abs(x / 16 - 232.5) < 0.6: drops.append(pos)
        elif rule == 2 and x / 16 > 230: knock.setdefault(serial, pos)
        elif rule == 3 and pos <= OPEN and 212 < x / 16 < 215: pen.setdefault(serial, pos)
    out = []
    for k, t0 in enumerate(sorted(drops), 1):
        c = sorted((abs(t - t0 - 14), t - t0, s) for s, t in reach.items() if -60 <= t - t0 <= 90)
        out.append((k, t0, c[0][1] if c else None, bool(c) and c[0][2] in knock))
    return out, sorted(pen.values())


def cmd_score(paths, kills=False):
    hist = collections.Counter(); khist = collections.Counter()
    for path in paths:
        for l in open(path):
            o = json.loads(l)
            if 'fail' in o: print(o['name'], 'FAILED', o['fail']); continue
            sc, pen = score_line(o); nk = sum(1 for s in sc if s[3])
            for k, t0, off, kill in sc:
                if off is not None: hist[off] += 1; khist[off] += kill
            print(f"{o['name']:18s} {len(pen):2d} in pen  {len(sc):2d} drops  {nk:2d} kills: "
                  + ' '.join(('none' if off is None else f'{off:+d}') + ('K' if kill else '') for k, t0, off, kill in sc))
    if kills:
        print('offset: drops, kills')
        for off in sorted(hist): print(f'  {off:+4d}: {hist[off]:4d} {khist[off]:4d}')


def main():
    a = sys.argv[1:]
    if a[:1] == ['plan'] and len(a) == 2: cmd_plan(a[1])
    elif a[:1] == ['trials'] and len(a) >= 3:
        pairs = []
        for s in a[2:]:
            if s == 'probe': pairs += probe()
            elif s.startswith('fam:'):
                f = s.split(':'); pairs += list(family(f[1], *([tuple(int(v) for v in f[2].split(','))] if len(f) > 2 else [])).items())
            else: n, _, code = s.partition('='); pairs.append((n, code))
        cmd_trials(a[1], pairs)
    elif a[:1] == ['show'] and len(a) in (2, 3):
        for n, code in family(a[1], *([tuple(int(v) for v in a[2].split(','))] if len(a) > 2 else [])).items(): print(n, '|', code)
    elif a[:1] == ['passes'] and len(a) >= 2:
        opt = {}; paths = []; i = 1
        while i < len(a):
            if a[i] in ('--deep', '--alarm'): opt[a[i][2:]] = int(a[i + 1]); i += 2
            elif a[i] in ('--trials', '--out'): opt[a[i][2:]] = a[i + 1]; i += 2
            else: paths.append(a[i]); i += 1
        cmd_passes(paths, **opt)
    elif a[:1] == ['score'] and len(a) >= 2: cmd_score([p for p in a[1:] if p != '--kills'], '--kills' in a)
    else: raise SystemExit(__doc__)


if __name__ == '__main__': main()

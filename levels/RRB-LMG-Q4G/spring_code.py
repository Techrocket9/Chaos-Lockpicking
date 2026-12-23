#!/usr/bin/env python3
"""RRB-LMG-Q4G: spring-timed codes, one standing place per spring cycle (spring_codes.md).

The maker's code was entered with the star room's springs: Mario stands under a ?-block and the next up-pass of a
spring bonks his head into it. A code is a list of standing places, one per spring cycle; this script turns one into a
pad script and checks a run of it.

Usage (repo root): .venv/bin/python -I levels/RRB-LMG-Q4G/spring_code.py <command> ...
  build <name> <code> [--probe] [--end N] [--out DIR]
                       write <DIR>/code_<name>.pad (DIR defaults to levels/RRB-LMG-Q4G); the code is written into the
                       pad's first line as a comment, so `check` finds it in the run's input.pad. Prints the plan: per
                       entry the cycle, row, block, Mario's x, the spring and the expected bump and star times.
                       --probe: no row change or waiting spot unless asked; the pad ends at the last pass + 120 (or N).
  plan <code> [--probe]  the same without writing a file
  check <run> [<code>]   from the run's live log (LOCK_LIVE_OUT): every star (block, update it appeared, pen entry, pen
                       phase = entry mod 462, in the pen at 12,233 or not, collected), every block bump (profile 42),
                       Mario's lifts; compared with the code's intended list (from input.pad's comment, or <code>):
                       flags doubles, misses, extra releases, early or late bumps and stars Mario collected.
  natural              print the natural codes of spring_codes.md (S1..S4)
  walk N               the walking model: distance and time to rest of an N-update tap

<run> is a run folder, or a bare name under extracted/levels/RRB-LMG-Q4G/runs.

Code format: entries separated by spaces or commas, each
    <row>:<col>[:L|:R][@<cycle>]      stand in gap row <row> (15 or 17) under block (<col>, <row> + 1);
                                      L / R picks the left or right spring under an even column (default L, the
                                      spring at <col> - 1; the end columns 218, 228 have only R, 226, 234 only L)
    <row>:x=<x>[@<cycle>]             stand at Mario x = <x> (probes)
    wall                              (row 17 only) walk to the wall (x 234.506) and take the known way down to row 15
                                      (many_stars.build: LEFT 260 from the wall at 2,284 + 256 k, RIGHT 8): at rest at
                                      x 217.004 in row 15, 398 updates later
    drop                              (row 17, left part) walk left onto the donut (217, 16) (rest at x 217.325, as in
                                      f218); it drops him to row 15 about 42 updates later, at the same x
    spot                              walk right along row 15 to the waiting spot (235.5, 14)
    wait=<cycles>                     let that many cycles pass without a standing place (Mario stays where he is)
<cycle> is the spring cycle k: the up-pass whose spring at x 219.5 bottoms out (y 14) at 1,990 + 256 k. Without
@, an entry takes the next cycle it can reach. Cycle 0 in row 17 is the automatic first bonk (Mario lands at x 218.797,
at rest from 1,976, under (218, 18)): a code starting with 17:218@0 needs no move.
Mario must stay in rows 15 and 17 here; upper rows need climbs (spring_codes.md, "Upper rows").

The walking model (seen, f218 and the probes): from rest, each update a direction is held the speed grows by 0.1 px
while below 0.6 px, then by 0.03 px to 1.5 px; released, it falls by 0.05 px an update to 0; x moves by the speed
each update. A button at pad position i shows in the live log's x at update i + 2. Moves are made in the springs'
quiet window of the row (spring_codes.md), so no spring is in Mario's row while he walks; a walk too long for one
window stops in a place no spring reaches and goes on next cycle. If the code does not start with 17:218@0, Mario
first steps out of reach of the automatic first bonk. The donut (233, 14) under row 15 drops 47 updates after he
first stands on it and is back 120 after: (233, 16) is taken with one foot on (232, 14), and a later walk across the
donut steps off first and waits for it (walking into its hole killed Mario twice).
"""
import os, re, sys, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, 'tools')
import numpy as np
import read_live

RUNS = 'extracted/levels/RRB-LMG-Q4G/runs'
PERIOD = 256
# bottom turn (y 14) of each star-room spring (x = column + 0.5), first one after the course starts; + 256 k
BOTTOM = {219: 1734, 221: 1729, 223: 1723, 225: 1718, 229: 1707, 231: 1702, 233: 1697}
TPU = 1.5 / 16                       # spring speed, tiles an update
HALF = 0.49375                       # Mario's half-width (tiles)
PEN = (212.49, 214.51, 13.0, 15.6)
START17 = (218.796875, 1976)         # Mario at rest in row 17 (x, from update)
WALLX17 = 234.50626
DEP0 = 2284                          # many_stars: leave the wall of row 17 at 2,284 + 256 k
DROPX = 217.325                      # f218: at rest here on the donut (217, 16), which drops him to row 15 ~42 later
ROW15_X = 217.004                    # ... at rest in row 15 at x 217.004, 398 updates later (pad positions)
LOG_DELAY = 2                        # pad position i -> live-log x at update i + 2

# ---- the bonk map (spring_codes.md, seen in rows 15 and 17, and 19 in part) ------------------------------------------
REACH = 13 / 16                      # a spring's up-pass lifts Mario iff |x - (column + 0.5)| < 13 px
HEAD = 2 / 16                        # it bumps the block(s) over x - 2 px and x + 2 px: two blocks iff |x - n| < 2 px
# where to stand (offset of Mario's x from the block column's left edge): the middle of the zone that releases only
# that block. Odd column (over a spring): 2..14 px. Even column, left spring: 2..5 px; right spring: 11..14 px
# (5..11 px: no spring reaches him).
ZONE_MID = {'odd': 0.50, 'evenL': 3.5 / 16, 'evenR': 12.5 / 16}
# after the spring's bottom turn (y 14): the update Mario starts to rise, the bump (profile 42) and the star (244)
LIFT_AFTER_BOTTOM = {15: 3, 17: 25, 19: 46}
BUMP_AFTER_BOTTOM = {15: 5, 17: 30, 19: 51}
STAR_AFTER_BUMP = 14


def spring_y(c, t):
    """the spring at column c's bottom y at update t"""
    ph = (t - BOTTOM[c]) % PERIOD
    return 14 + TPU * ph if ph <= 128 else 26 - TPU * (ph - 128)


def occupancy(r, k):
    """[lo, hi]: the updates of cycle k when some spring's bottom is within a tile of gap row r's floor (down-pass of
    the cycle's start and up-pass), i.e. a spring is in the row"""
    w = (r - 13) / TPU
    return min(BOTTOM.values()) + PERIOD * (k + 1) - w, max(BOTTOM.values()) + PERIOD * (k + 1) + w


def up_occupancy(r, k):
    w0, w1 = (r - 15) / TPU, (r - 13) / TPU
    return min(BOTTOM.values()) + PERIOD * (k + 1) + w0, max(BOTTOM.values()) + PERIOD * (k + 1) + w1


def lift_time(c, r, k):
    if r in LIFT_AFTER_BOTTOM: off = LIFT_AFTER_BOTTOM[r]
    else: off = round(25 + (r - 17) / TPU)              # inferred for rows 21..25 (seen: 19 = 17 + 21)
    return BOTTOM[c] + PERIOD * (k + 1) + off


def bump_time(c, r, k):
    if r in BUMP_AFTER_BOTTOM: off = BUMP_AFTER_BOTTOM[r]
    else: off = round(30 + (r - 17) / TPU)              # inferred for rows 21..25
    return BOTTOM[c] + PERIOD * (k + 1) + off


def blocks_at(x):
    """the block columns a lift at x bumps (one or two), and the spring that lifts him (None: no spring reaches)"""
    c = [c for c in BOTTOM if abs(x - (c + 0.5)) < REACH]
    if not c: return [], None
    return sorted({int(np.floor(x - HEAD)), int(np.floor(x + HEAD))}), c[0]


def cycle_of(t, r):
    """the cycle whose row-r up-pass of spring 219 is at or after t"""
    k = 0
    while lift_time(219, r, k) < t: k += 1
    return k


# ---- walking ------------------------------------------------------------------------------------------------------
def tap(n):
    """an n-update tap from rest: (distance px, updates from the first press to the last move)"""
    v = x = 0.0; u = 0
    for i in range(n):
        v = v + 0.1 if v < 0.6 - 1e-9 else min(v + 0.03, 1.5); x += v; u += 1
    while v > 1e-9:
        v = max(v - 0.05, 0.0); x += v; u += 1
    return x, u


TAPS = [(n,) + tap(n) for n in range(1, 120)]


SEE_DOWN = True                      # stand in place before the down-pass of the cycle too


def window(r, k, xa, xb):
    """(earliest start, latest end) of a walk in gap row r from x xa to xb (tiles) for the passes of cycle k: after the
    springs on the way have left the row (with 15 updates for a bonk to settle) in cycle k - 1, and before they enter it
    in cycle k (the down-pass, or the up-pass if not SEE_DOWN or k = 0)"""
    lo, hi = min(xa, xb), max(xa, xb)
    cs = [c for c in BOTTOM if hi > c + 0.5 - REACH and lo < c + 0.5 + REACH]
    if not cs: return -10 ** 9, 10 ** 9
    a = (r + 1 - 14) / TPU; b = (r - 15) / TPU
    start = max(BOTTOM[c] + PERIOD * k + a + 15 for c in cs)
    if SEE_DOWN and k > 0: end = min(BOTTOM[c] + PERIOD * (k + 1) - a for c in cs) - 3
    else: end = min(BOTTOM[c] + PERIOD * (k + 1) + b for c in cs) - 3
    return start, end


def move(P, x, tx, r, k, free):
    """pad lines that take Mario from x to tx (px) in gap row r in time for cycle k, starting no earlier than free;
    -> (x reached, pad position he is at rest, lines) or None if it does not fit"""
    d = tx - x
    if abs(d) <= 0.2:
        return x, free, []
    st, en = window(r, k, x / 16, tx / 16)
    t = start = int(max(free, P.t, st)); lines = []
    if start > P.t: lines.append((start - P.t, '-'))
    while abs(d) > 0.2:
        n, D, u = max((q for q in TAPS if q[1] <= abs(d) + 0.08), key=lambda q: q[1], default=TAPS[0])
        lines += [(n, 'RIGHT' if d > 0 else 'LEFT'), (u + 1 - n, '-')]; t += u + 1
        d -= D if d > 0 else -D
    if t + LOG_DELAY > en: return None
    return tx - d, t, lines


def spring_of(x, r=17):
    """the springs that reach Mario at x"""
    return [c for c in BOTTOM if abs(x - (c + 0.5)) < REACH]


# donuts in the floor of a gap row: standing on one alone drops it (seen: S1's first run, (233, 14) under x 233.49 in
# row 15 dropped ~30 updates after he stopped, he fell into it and died at the spring's bottom turn). Stand with part of
# a foot on the solid neighbour instead.
DONUTS = {15: (227, 233), 17: (217, 227)}
DEAD = (220.5, 222.5, 224.5, 226.45, 228.5, 230.5, 232.5)   # places no spring reaches (and off the donuts)
DONUT_BACK = 210                     # a donut drops ~47 updates after Mario first stands on it (sc_p15A: contact 3,566,
                                     # falls 3,613, gone 3,629, back 3,749, when he left its tile); counted from the lift
DONUT_X = 0.30                       # x in the odd column's zone with the left foot on column col - 1


def x_for(col, side=None, row=17):
    """Mario's x for releasing only (col, row + 1), and the spring that lifts him"""
    if col % 2 == 1:
        if col in DONUTS.get(row, ()): return col + DONUT_X, col
        return col + ZONE_MID['odd'], col
    if col == 218 and side in (None, 'R'): return START17[0], 219          # where Mario lands: the automatic first bonk
    if side is None: side = 'R' if col in (218, 228) else 'L'
    if col in (218, 228) and side == 'L' or col in (226, 234) and side == 'R':
        raise ValueError(f'no {side} spring under column {col}')
    return (col + ZONE_MID['evenL'], col - 1) if side == 'L' else (col + ZONE_MID['evenR'], col + 1)


# ---- codes --------------------------------------------------------------------------------------------------------
ENTRY = re.compile(r'^(?:(?P<row>\d+):(?:x=(?P<x>[\d.]+)|(?P<col>\d+)(?::(?P<side>[LR]))?)|(?P<kw>wall|spot|drop)|wait=(?P<wait>\d+))(?:@(?P<cyc>\d+))?$')


def parse(code):
    out = []
    for tok in re.split(r'[\s,]+', code.strip()):
        if not tok or tok.startswith('#'): continue
        m = ENTRY.match(tok)
        if not m: raise ValueError(f'bad entry {tok!r}')
        d = m.groupdict()
        out.append(dict(tok=tok, row=int(d['row']) if d['row'] else None, x=float(d['x']) if d['x'] else None,
                        col=int(d['col']) if d['col'] else None, side=d['side'], kw=d['kw'],
                        wait=int(d['wait']) if d['wait'] else None, cyc=int(d['cyc']) if d['cyc'] else None))
    return out


class Pad:
    def __init__(self):
        self.s = []; self.t = 0

    def until(self, t, b='-'):
        n = int(t) - self.t; assert n >= 0, (t, self.t)
        if n: self.s.append((n, b)); self.t += n

    def add(self, n, b):
        self.s.append((n, b)); self.t += n


def leave_donuts(P, plan, held, x, tx, r, free, after):
    """before a walk from x (px) to tx (tiles) in row r that crosses a donut Mario has stood on (held: column -> update
    it is back): step off its tile to the solid side he stands on, and wait until it is back. -> (x, free)"""
    for d, tfree in list(held.items()):
        lo_, hi_ = min(x / 16, tx), max(x / 16, tx)
        away = (x / 16 > d + 0.5 and tx > x / 16) or (x / 16 < d + 0.5 and tx < x / 16)   # walks off on his solid side
        if away: del held[d]; continue
        if hi_ + HALF > d and lo_ - HALF < d + 1:
            if x / 16 + HALF > d + 0.02 and x / 16 - HALF < d + 0.98:
                off = (d - 0.70 if x / 16 < d + 0.5 else d + 1.70) * 16
                P.until(max(P.t, free, after)); n, D, u = max((q for q in TAPS if q[1] <= abs(off - x) + 0.08), key=lambda q: q[1])
                P.add(n, 'LEFT' if off < x else 'RIGHT'); P.add(u + 1 - n, '-'); x += -D if off < x else D
                plan.append(dict(tok='(off)', cycle=None, row=r, x=x / 16, info=f'off the donut ({d}, {r - 1}) from {P.t - u - 1}; '
                                 f'it is back by ~{tfree}, the next walk waits for it'))
            free = max(free, P.t, tfree); del held[d]
    return x, free


def build(code, probe=False, end=None):
    """-> (pad lines, plan rows). Plan row: dict(cycle, row, x, col(s), spring, lift, bump, star, tok)."""
    E = parse(code)
    P = Pad(); P.add(30, '-'); P.add(1916, 'RIGHT')
    x, row, free = START17[0] * 16, 17, START17[1]                   # x in px; free = first pad position a press may come (Mario still slides at 1,975)
    held = {}                                                      # donut column -> update it is back in place
    k_next = 0; plan = []; last_pass = free; after = 0     # after: the last standing place's lift is over
    if E and not (E[0]['row'] == 17 and E[0]['col'] == 218 and E[0]['cyc'] in (None, 0) or E[0]['kw'] == 'drop'):
        # out of the reach of spring 219 before its automatic first bonk (seen: 6 updates of LEFT -> x 218.459, nothing)
        P.until(free); P.add(6, 'LEFT'); x -= tap(6)[0]; free = P.t + tap(6)[1] - 6 + 1
        plan.append(dict(tok='(away)', cycle=None, row=17, x=x / 16, info='LEFT 6 at 1,976: out of reach of the first bonk (218, 18)'))
    for e in E:
        if e['kw'] == 'wall':
            assert row == 17, 'wall: Mario must be in row 17'
            P.until(max(P.t, free, after)); n = 40; P.add(n, 'RIGHT')
            x = WALLX17 * 16; free = P.t + 2
            dep = DEP0 + PERIOD * max(0, -(-(free - DEP0) // PERIOD))
            # leave after the up-pass of the cycle in progress
            P.until(dep); P.add(260, 'LEFT'); P.add(8, 'RIGHT')
            free = dep + 398; x = ROW15_X * 16; row = 15
            k_next = cycle_of(free + 40, 15); last_pass = free
            plan.append(dict(tok='wall', cycle=None, row=15, x=ROW15_X, info=f'leave the wall at {dep}, row 15 at rest from {free}'))
            continue
        if e['kw'] == 'drop':
            assert row == 17 and x / 16 < 222, 'drop: Mario must be in the left part of row 17'
            k = k_next; lo, hi = up_occupancy(17, k)
            t0 = max(free, P.t, after)
            n, D, u = max((q for q in TAPS if q[1] <= x - DROPX * 16 + 0.08), key=lambda q: q[1])
            if t0 + 16 > lift_time(219, 17, k) - 4: t0 = max(t0, int(hi) + 3); k += 1     # out of reach of spring 219 in time
            P.until(t0); P.add(n, 'LEFT'); x -= D; rest = t0 + u + LOG_DELAY
            free = rest + 60; row = 15; k_next = cycle_of(free + 40, 15)
            plan.append(dict(tok='drop', cycle=None, row=15, x=x / 16, info=f'LEFT {n} from {t0}: at rest at x {x / 16:.3f} on the donut (217, 16) at {rest}, in row 15 by ~{rest + 42}'))
            continue
        if e['kw'] == 'spot':
            assert row == 15, 'spot: Mario must be in row 15'
            x, free = leave_donuts(P, plan, held, x, 235.5, 15, free, after)
            t0 = max(free, P.t, after)
            lo, hi = occupancy(15, cycle_of(t0, 15))
            if t0 > lo - 60: t0 = max(t0, int(hi) + 3)
            P.until(t0); P.add(200, 'RIGHT'); free = P.t
            plan.append(dict(tok='spot', cycle=None, row=15, x=235.5, info=f'RIGHT from {t0}: on the waiting spot by ~{t0 + 150}'))
            last_pass = P.t
            continue
        if e['wait'] is not None:
            k_next += e['wait']; continue
        r = e['row']
        if r != row: raise ValueError(f'{e["tok"]}: Mario is in row {row} (use wall to go from 17 to 15)')
        if e['x'] is not None: tx, sp = e['x'], None
        else: tx, sp = x_for(e['col'], e['side'], r)
        k = e['cyc'] if e['cyc'] is not None else k_next
        if k < k_next: raise ValueError(f'{e["tok"]}: cycle {k} is already past (next is {k_next})')
        x, free = leave_donuts(P, plan, held, x, tx, r, free, after)
        k0 = k
        while True:
            res = move(P, x, tx * 16, r, k, free)
            if res is not None: break
            if e['cyc'] is not None:
                raise ValueError(f'{e["tok"]}: the move does not fit before the passes of cycle {k}; give a later @cycle')
            if k > k0:
                # too far for one quiet window: stop on the way in a place no spring reaches, then go on next cycle
                mids = sorted((m for m in DEAD if min(x / 16, tx) < m < max(x / 16, tx)), key=lambda m: abs(m - tx))
                hop = next((h for h in ((m, move(P, x, m * 16, r, k, free)) for m in mids) if h[1] is not None), None)
                if hop is None and k > k0 + 4: raise ValueError(f'{e["tok"]}: no way found')
                if hop is not None:
                    x, free, lines = hop[1]; P.s += lines; P.t = sum(c for c, _ in P.s)
                    plan.append(dict(tok='(hop)', cycle=None, row=r, x=x / 16, info=f'a stop out of the springs\' reach, at rest from {free + LOG_DELAY}'))
            k += 1
        x, free, lines = res; P.s += lines; P.t = sum(c for c, _ in P.s)
        xs = x / 16; sps = spring_of(xs, r)
        cols, c0 = blocks_at(xs)
        if e['x'] is None and (cols != [e['col']] or c0 != sp):
            raise ValueError(f'{e["tok"]}: Mario at {xs:.3f} would bump {cols} with spring {c0}')
        lt = lift_time(c0, r, k) if c0 else None; bt = bump_time(c0, r, k) if c0 else None
        plan.append(dict(tok=e['tok'], cycle=k, row=r, x=xs, cols=cols, spring=c0,
                         lift=lt, bump=bt, star=bt + STAR_AFTER_BUMP if bt else None,
                         info=f'at rest from {free + LOG_DELAY}' + ('' if len(sps) == 1 else f'; springs overlapped {sps}')))
        last_pass = max(last_pass, occupancy(r, k)[1])
        after = int(max(BOTTOM.values()) + PERIOD * (k + 1) + (r - 13) / TPU) + 15 if c0 else 0
        for d in DONUTS.get(r, ()):
            if xs + HALF > d + 0.02 and xs - HALF < d + 0.98: held[d] = (lt or P.t) + DONUT_BACK
        k_next = k + 1
    if end is None: end = int(last_pass) + 120 if probe else 13400
    P.until(max(end, P.t))
    return P.s, plan


def write_pad(path, code, lines):
    with open(path, 'w') as f:
        f.write(f'# spring_code.py code: {code}\n')
        for c, b in lines: f.write(f'{c} {b}\n')


def show_plan(plan, lines):
    print('entry        cycle row   x        blocks      spring  lift   bump   star   note')
    for p in plan:
        if p.get('cycle') is None:
            print(f'{p["tok"]:12s} {"":5s} {p["row"]:3d}  {p["x"]:8.3f}  {"":40s} {p["info"]}'); continue
        print(f'{p["tok"]:12s} {p["cycle"]:5d} {p["row"]:3d}  {p["x"]:8.3f}  {str(p["cols"]):11s} {p["spring"] or "-":>6} '
              f'{p["lift"] or "-":>6} {p["bump"] or "-":>6} {p["star"] or "-":>6}  {p["info"]}')
    print(f'pad: {len(lines)} lines, {sum(c for c, _ in lines)} updates')


# ---- natural codes ------------------------------------------------------------------------------------------------
ROW = list(range(218, 227)) + list(range(228, 235))
NATURAL = {
    # row 18 left to right (218 at the automatic first bonk), down, row 16 left to right, the waiting spot
    'S1': ' '.join(['17:218@0'] + [f'17:{c}' for c in ROW[1:]] + ['wall'] + [f'15:{c}' for c in ROW] + ['spot']),
    # standing on the springs only (odd columns), one per cycle: row 18 then row 16 (14 stars)
    'S2': ' '.join([f'17:{c}' for c in ROW if c % 2] + ['wall'] + [f'15:{c}' for c in ROW if c % 2] + ['spot']),
}


# ---- check --------------------------------------------------------------------------------------------------------
def _run(r): return r if '/' in r else os.path.join(RUNS, r)


def code_of(run):
    p = os.path.join(run, 'input.pad')
    for l in open(p):
        if l.startswith('# spring_code.py code:'): return l.split(':', 1)[1].strip()
    return None


def scan(run):
    """stars, bumps, Mario's track, from live.bin"""
    stars, bumps, mario = {}, {}, []
    end = 0
    for pos, px, py, c, a in read_live.records(os.path.join(run, 'live.bin')):
        end = pos; mario.append((pos, px / 16, py / 16))
        for r in a:
            p = int(r['prof'])
            if p == 244:
                s = int(r['serial']); X = float(r['x']) / 16; Y = float(r['y']) / 16
                e = stars.setdefault(s, dict(rel=pos, x0=X, y0=Y, pen=None, at=None, last=pos, xy=(X, Y)))
                e['last'] = pos; e['xy'] = (X, Y)
                if e['pen'] is None and PEN[0] <= X <= PEN[1] and PEN[2] <= Y <= PEN[3]: e['pen'] = pos
                if pos == 12233: e['at'] = (X, Y)
            elif p == 42:
                s = int(r['serial'])
                if s not in bumps: bumps[s] = dict(t=pos, x=float(r['x']) / 16, y=float(r['y']) / 16)
    return stars, bumps, mario, end


def lifts(mario, t0=1976):
    """[(first update, floor row, x, top y)]: Mario leaves a gap row's floor and comes back to it within a tile (a
    spring's lift; a jump looks the same, the pads here have none)"""
    out = []; floor = None; cur = None
    for pos, x, y in mario:
        if pos < t0: continue
        if abs(y - round(y)) < 1e-4:
            if cur is not None and round(y) == cur[1] and cur[3] - cur[1] < 0.95: out.append(tuple(cur))
            cur = None; floor = round(y)
        elif cur is None and floor is not None and y > floor:
            cur = [pos, floor, x, y]
        elif cur is not None:
            cur[3] = max(cur[3], y)
    return out


def cmd_check(run, code=None):
    run = _run(run); code = code or code_of(run)
    stars, bumps, mario, end = scan(run)
    print(f'{os.path.basename(run)}: live log to {end}; {len(stars)} stars, {len(bumps)} bumps')
    want = []
    try:
        _, plan = build(code) if code else (None, [])
    except ValueError:
        print(f'(input.pad comment {code!r} is not a code)'); plan = []
    want = [p for p in plan if p.get('cycle') is not None]
    by_block = collections.defaultdict(list)
    for s, e in sorted(stars.items(), key=lambda q: q[1]['rel']):
        blk = (int(round(e['x0'] - 0.5)), int(round(e['y0'])))
        by_block[blk].append((s, e))
    # Mario's position at each update
    M = {pos: (x, y) for pos, x, y in mario}
    print('stars (release order): block, appeared, Mario 19 updates before, pen entry, phase, at 12,233')
    rows = []
    for s, e in sorted(stars.items(), key=lambda q: q[1]['rel']):
        blk = (int(round(e['x0'] - 0.5)), int(round(e['y0'])))
        m = M.get(e['rel'] - STAR_AFTER_BUMP - 5, (float('nan'), float('nan')))
        coll = e['last'] < end and e['pen'] is None
        st = 'collected or lost' if coll else ('pen' if e['at'] and PEN[0] <= e['at'][0] <= PEN[1] else ('-' if end < 12233 else 'NOT IN PEN'))
        rows.append((blk, e['rel'], e['pen']))
        print(f'  ({blk[0]},{blk[1]}) {e["rel"]:6d}  Mario ({m[0]:.3f},{m[1]:.2f})  pen {e["pen"] or "-":>6}  '
              f'phase {e["pen"] % 462 if e["pen"] else "-":>4}  {st}' + (f' (last seen {e["last"]} at {e["xy"][0]:.2f},{e["xy"][1]:.2f})' if coll else ''))
    print('bumps (profile 42): update, block' + ('' if bumps else ' (none in the log: thinned live log)'))
    if bumps:
        print('  ' + ' '.join(f'{b["t"]}:({int(round(b["x"] - 0.5))},{int(round(b["y"]))})' for b in sorted(bumps.values(), key=lambda q: q['t'])))
    L = lifts(mario)
    print(f'Mario lifted (no jumps in these pads): {len(L)}: ' + ' '.join(f'{t}@({x:.3f},{fl})^{top - fl:.2f}' for t, fl, x, top in L[:80]))
    if want:
        print('intended against seen:')
        got = {}
        for blk, lst in by_block.items(): got[blk] = lst
        used = set(); bad = 0
        for p in want:
            exp = [(c, p['row'] + 1) for c in p['cols']]
            seen = []
            for blk, lst in got.items():
                for s, e in lst:
                    if s in used: continue
                    if p['star'] - 30 <= e['rel'] <= p['star'] + 30 and blk[1] == p['row'] + 1: seen.append((blk, e['rel'], s, e))
            for q in seen: used.add(q[2])
            sb = sorted(q[0] for q in seen)
            ok = sb == sorted(exp) and all(q[1] == p['star'] for q in seen)
            note = 'ok' if ok else ('MISS' if not seen else ('DOUBLE' if len(seen) > len(exp) else ('WRONG BLOCK' if sb != sorted(exp) else 'TIME')))
            bad += not ok
            ph = [f'{q[3]["pen"] % 462}' if q[3]['pen'] else '-' for q in seen]
            print(f'  {p["tok"]:10s} c{p["cycle"]:<3d} x {p["x"]:.3f} expect {exp} star {p["star"]}; seen '
                  + (', '.join(f'{b} {t} ph {h}' for (b, t, _, _), h in zip(sorted(seen), ph)) or 'nothing') + f'  {note}')
        extra = [(blk, e['rel']) for blk, lst in got.items() for s, e in lst if s not in used]
        print(f'  {bad} entries not as intended; releases not in the code: {sorted(extra, key=lambda q: q[1])}')
        dbl = [b for b, l in by_block.items() if len(l) > 1]
        if dbl: print('  blocks with more than one star (?):', dbl)
    ph = sorted(e['pen'] % 462 for e in stars.values() if e['pen'])
    if ph:
        print(f'pen phases ({len(ph)} stars in the pen, {len(set(ph))} distinct): {ph}')
        print(f'  last pen entry {max(e["pen"] for e in stars.values() if e["pen"])}; largest gap between neighbouring phases {max(np.diff(ph + [ph[0] + 462]))}')


def main():
    a = sys.argv[1:]
    if not a: print(__doc__); return
    c = a[0]
    flags = {k: True for k in a if k == '--probe'}
    def opt(n, d=None):
        return a[a.index(n) + 1] if n in a else d
    if c in ('build', 'plan'):
        if c == 'build': name, code = a[1], a[2]
        else: name, code = None, a[1]
        code = NATURAL.get(code, code)
        lines, plan = build(code, probe='--probe' in flags, end=int(opt('--end')) if opt('--end') else None)
        show_plan(plan, lines)
        if name:
            p = os.path.join(opt('--out', HERE), f'code_{name}.pad'); write_pad(p, code, lines); print('wrote', p)
    elif c == 'check': cmd_check(*a[1:3])
    elif c == 'natural':
        for k, v in NATURAL.items(): print(k, v)
    elif c == 'walk':
        n = int(a[1]); print(f'tap {n}: {tap(n)[0]:.3f} px, {tap(n)[1]} updates')


if __name__ == '__main__':
    main()

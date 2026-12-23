#!/usr/bin/env python3
"""RRB-LMG-Q4G: test a code by placing Mario under its blocks with the hook's warps (no route needed).

A code is a list of standing places, each "gap row : spring column @ pass": Mario stands under block (column,
row + 1) when the slanted line of springs comes up through that row for the k-th time (README, "The input: the star
room"; pass 0 of row 17 is the one that bonks him into (218, 18) by itself after the walking entry). Between places
he is parked on the waiting spot, where no star comes by. That is exact for the output of any way of walking the
same code that touches no star: the machine sees only which stars were released and when (`sp_late1` against
`cell1`), and the check below says whether the warped run's own stars all reached the pen.

Usage (repo root; the venv has numpy):
  .venv/bin/python -I levels/RRB-LMG-Q4G/warp_code.py plan <code>
  .venv/bin/python -I levels/RRB-LMG-Q4G/warp_code.py run <name> <code> [--end N] [--left 1,3]
        one hidden game run of the code to update N (default 13,400: three drops), then `check`.  --left: Mario holds
        LEFT around those drops (one update later each).  Needs the build with LOCK_WARPS (RECOMP_BUILD below).
  .venv/bin/python -I levels/RRB-LMG-Q4G/warp_code.py check <run>...
        stars (block, appeared, against the code), the pen at 12,232 (phases), the target Goombas' offsets and kills
  .venv/bin/python -I levels/RRB-LMG-Q4G/warp_code.py family [name...]      the named natural codes (FAMILY below)
  .venv/bin/python -I levels/RRB-LMG-Q4G/warp_code.py trials <out.txt> <name=code>...   lines for LOCK_TRIALS (warp lists)
  .venv/bin/python -I levels/RRB-LMG-Q4G/warp_code.py score <trials.jsonl>   offsets and kills of each trial
  python3 -I levels/RRB-LMG-Q4G/warp_code.py passes <trials.jsonl>... [--deep N --trials <trials.txt> --out <out.txt>] [--alarm N]
        a search batch in short: codes by drops passed in a row from the first, and those that pass three or more
  python3 -I levels/RRB-LMG-Q4G/warp_code.py audit <trials.txt> <trials.jsonl> <other trials.txt> <other trials.jsonl>
        the codes two batches have in common (as warp lists): are their lines the same up to the shorter end?
  python3 -I levels/RRB-LMG-Q4G/warp_code.py missing <trials.txt> <trials.jsonl> <out.txt>
        the lines of a trials file that have no result yet (none, or only a failed one), as a trials file: what to run
        again after a batch that lost a child (the shared-prefix mode, LOCK_TRIAL_TREE, reports only how many)

Code syntax, tokens separated by spaces:
  auto          keep the entry's own bonk into (218, 18) at pass 0 (without it Mario is parked before it)
  17:219@1      gap row 17, column 219, pass 1
  17:221        the same row or another, the next pass (previous pass + 1)
  skip          let one pass go by (the next token's pass is one later); skip=3 for three
  8:19@12       the eighth spring (x 235.5, period 170): column 235 in gap row 19 at its 12th turn (see EIGHTH)
  kill@2210     a jump at x 227.5 in gap row 25 on that update: the hidden block (227, 26) appears and the coin blaster
                on top of column 227 is knocked off (it is up there from about 2,150; with it standing, the stars of
                (229..236, 26) stay on the roof for good: wp_D_LR).  `run` presses A; in the trial loop the kill has
                to be in the base run (scratch_spring/trials.sh, BASE=kill).
Times are pad-script updates.  A place is taken 36 updates before the spring lifts Mario and left 26 after.
"""
import os, sys, json, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, 'tools'); sys.path.insert(0, HERE)

RUNS = 'extracted/levels/RRB-LMG-Q4G/runs'
BUILD = 'build/smm2_rrb'          # the copy of the recomp's build that has LOCK_WARPS (recomp/run_course.sh, RECOMP_BUILD)
PERIOD = 256
BOTTOM = {219: 1734, 221: 1729, 223: 1723, 225: 1718, 229: 1707, 231: 1702, 233: 1697}   # the spring's turn at y 14
# updates from that turn to the lift and to the bump, per gap row (15 to 19 seen in spring_codes.md; 21 to 25 from
# probe wp_up, see MEASURED): the star appears 14 updates after the bump
LIFT = {15: 3, 17: 25, 19: 46, 21: 64, 23: 89, 25: 110}
BUMP = {15: 5, 17: 30, 19: 51, 21: 69, 23: 94, 25: 115}     # (all six seen: sc_S2b, wp_D_LR)
EIGHTH = (1905, 170)              # the spring at x 235.5: its first turn at the bottom (y 18) and its period
# the eighth spring, from its turn at the bottom (e8_probe, 2026-12-04: lifts at 2,248, 2,440, 2,631, 2,822 after the
# turns at 2,245, 2,415, 2,585, 2,755; the blocks hit at 2,250, 2,445, 2,636, 2,824; each star 14 updates later)
LIFT8 = {19: 3, 21: 25, 23: 46, 25: 67}
BUMP8 = {19: 5, 21: 30, 23: 51, 25: 69}
PARK = (3768.10009765625, 224.0)  # the waiting spot (235.506, 14.0), in pixels as the game holds it
PEN = (212.49, 214.51, 13.0, 15.6)
IN, OUT = 36, 26
STAND_X = {(15, 233): 233.30}      # (233, 14) is a donut: one foot on (232, 14), as spring_code.py does
HITS = [12754, 13007, 13319, 13619, 13880, 14216, 14485, 14746, 15104, 15339, 15640, 15957, 16251, 16514, 16831,
        17094, 17384, 17716, 17989, 18300, 18555, 18877, 19156, 19454, 19759, 20034, 20319, 20654, 20907, 21181,
        21495, 21782, 22062, 22386, 22657, 22941, 23260, 23530, 23823, 24116, 24437, 24685, 24976, 25320, 25556,
        25860, 26177, 26466, 26728, 27065, 27335, 27593, 27940, 28208, 28494, 28792, 29095, 29390, 29672, 29963]


def lift_time(r, c, k):
    if c == 235: return EIGHTH[0] + EIGHTH[1] * k + LIFT8[r]
    return BOTTOM[c] + PERIOD * (k + 1) + LIFT[r]


def appear_time(r, c, k):
    if c == 235: return EIGHTH[0] + EIGHTH[1] * k + BUMP8[r] + 14
    return BOTTOM[c] + PERIOD * (k + 1) + BUMP[r] + 14


def parse(code):
    """-> (auto, [(row, col, k)]) in time order"""
    auto = False; out = []; k = 0
    for tok in code.split():
        if tok == 'auto': auto = True; continue
        if tok.startswith('kill@'): continue
        if tok.startswith('skip'):
            k += int(tok.split('=')[1]) if '=' in tok else 1; continue
        if tok.startswith('8:'):
            r, j = tok[2:].split('@'); out.append((int(r), 235, int(j))); continue
        rc, _, kk = tok.partition('@'); r, c = (int(v) for v in rc.split(':'))
        k = int(kk) if kk else k + 1
        if c not in BOTTOM or r not in LIFT: raise SystemExit(f'{tok}: rows {sorted(LIFT)}, columns {sorted(BOTTOM)}')
        out.append((r, c, k))
    out.sort(key=lambda p: lift_time(*p))
    return auto, out


def kills(code): return sorted(int(t[5:]) for t in code.split() if t.startswith('kill@'))


def warps(code):
    """-> [(update, x px, y px)] and the places with their lift times"""
    auto, places = parse(code); last = 2042 if auto else 1986
    w = [((2041 if auto else 1985),) + PARK]      # after the entry's own bonk (lift 2,015), or before it
    if not auto and places and places[0][2] == 0:
        # a place at the entry's own pass (row 17; lifts 1,999 to 2,015 for columns 225 to 219): he is put there at
        # 1,981, straight from where he came to rest (a trial forks at 1,980), and never parked first
        r, c, k = places[0]; t = lift_time(r, c, k)
        if r != 17 or t < 1995: raise SystemExit(f'{r}:{c}@0: only row 17, columns 219 to 225, can be had at the entry\'s pass')
        w = [(1981, STAND_X.get((r, c), c + 0.5) * 16.0, r * 16.0), (t + OUT,) + PARK]; last = t + OUT; places = places[1:]
    kl = kills(code)
    for t in kl: w += [(t - 15, 227.5 * 16.0, 25 * 16.0), (t, 227.5 * 16.0, 25 * 16.0, 'j'), (t + 30,) + PARK]   # ('j': the jump, for a trial)
    for r, c, k in places:
        t = lift_time(r, c, k)
        if any(t - IN <= q + 30 and q - 15 <= t + OUT for q in kl): raise SystemExit(f'{r}:{c}@{k}: its lift at {t} is too close to a kill')
        if t - IN < last: raise SystemExit(f'{r}:{c}@{k}: its lift at {t} is too close to the place before (free from {last})')
        w.append((t - IN, STAND_X.get((r, c), c + 0.5) * 16.0, r * 16.0)); w.append((t + OUT,) + PARK); last = t + OUT
    w.sort()
    return w, auto, parse(code)[1]


def warp_string(w, jump=True):
    """the list for LOCK_WARPS or a trial line; a kill's jump is an entry "N:x:y:j", which only a trial acts on (the
    hook changes his state to the jump state there; a plain run jumps from its pad, so give it jump=False)"""
    return ','.join(f'{e[0]}:{e[1]!r}:{e[2]!r}' + (':j' if len(e) > 3 else '') for e in w if jump or len(e) == 3)


def cmd_plan(code):
    w, auto, places = warps(code)
    print(f'{len(places)} places' + (', and the entry\'s own (218, 18) at 2,034' if auto else ''))
    for r, c, k in places:
        a = appear_time(r, c, k)
        print(f'  row {r} column {c} pass {k}: lift {lift_time(r, c, k)}, star of ({c}, {r + 1}) appears {a}')
    print('LOCK_WARPS=' + warp_string(w, jump=False))
    if kills(code): print('trial line: ' + warp_string(w))


def run_dir(r): return r if '/' in r else os.path.join(RUNS, r)


def cmd_run(name, code, end=13400, left=()):
    import subprocess
    w, auto, places = warps(code); d = run_dir(name); os.makedirs(d, exist_ok=True)
    lines = ['# warp_code.py code: ' + code, '30 -', '1916 RIGHT']; t = 1946
    for q in kills(code):                        # A from the update before the kill, 8 updates
        lines += [f'{q - 1 - t} -', '8 A']; t = q + 7
    for k in sorted(left):                       # LEFT held from 20 updates before the hit to 60 after it
        a = HITS[k - 1] - 20; lines += [f'{a - t} -', '80 LEFT']; t = a + 80
    lines.append(f'{end - t} -')
    pad = os.path.join(d, 'code.pad'); open(pad, 'w').write('\n'.join(lines) + '\n')
    open(os.path.join(d, 'code.txt'), 'w').write(code + '\n')
    env = dict(os.environ, TITLE_MOD=os.path.abspath('extracted/levels/RRB-LMG-Q4G/title_mod'), LOCK_HIDE_TITLE='1',
               TRACE_LEN='0x240', SETTLE='1', RECOMP_BUILD=BUILD, LOCK_WARPS=warp_string(w, jump=False),
               LOCK_LIVE_OUT=os.path.abspath(os.path.join(d, 'live.bin')), LOCK_LIVE_FROM=os.environ.get('LIVE_FROM', '1900'),
               LOCK_LIVE_IDS=os.environ.get('LIVE_IDS', '95,47,244,62'))
    if env['LOCK_LIVE_IDS'] == 'all': del env['LOCK_LIVE_IDS']       # every profile (a big log: set LIVE_FROM late)
    subprocess.run(['sh', 'recomp/run_course.sh', d, pad, '12300'], env=env, check=False)
    cmd_check(d)


def scan(run):
    """stars {serial: [(pos, x, y)]}, and Mario [(pos, x, y)], from the run's live log"""
    import read_live
    stars = collections.defaultdict(list); mario = []
    for pos, px, py, c, a in read_live.records(os.path.join(run_dir(run), 'live.bin')):
        mario.append((pos, px / 16, py / 16))
        for r in a:
            if int(r['prof']) == 244: stars[int(r['serial'])].append((pos, float(r['x']) / 16, float(r['y']) / 16))
    return stars, mario


def cmd_check(run):
    import star_effects
    d = run_dir(run); p = os.path.join(d, 'code.txt'); code = open(p).read().strip() if os.path.exists(p) else None
    stars, mario = scan(run)
    if not mario: print(f'{run}: no live log'); return
    end = mario[-1][0]; print(f'{os.path.basename(d)}: to update {end}' + (f', code: {code}' if code else ''))
    want = {}
    if code:
        auto, places = parse(code)
        if auto: want[(218, 18)] = 2034
        for r, c, k in places: want[(c, r + 1)] = appear_time(r, c, k)
    seen = {}; phases = []; lost = []
    for s, t in sorted(stars.items(), key=lambda kv: kv[1][0][0]):
        b = (int(t[0][1]), int(t[0][2])); seen.setdefault(b, []).append(t[0][0])
        ent = next((q[0] for q in t if PEN[0] <= q[1] <= PEN[1] and PEN[2] <= q[2] <= PEN[3]), None)
        at = next((q for q in t if q[0] == min(end, 12232)), None)
        inpen = at is not None and PEN[0] <= at[1] <= PEN[1] and PEN[2] <= at[2] <= PEN[3]
        if end >= 12232 and not inpen: lost.append((b, t[0][0], t[-1][0]))
        elif ent is not None: phases.append(ent % 462)
    for b in sorted(set(want) | set(seen), key=lambda b: (seen.get(b) or [want.get(b) or 0])[0]):
        got = seen.get(b, []); w = want.get(b)
        note = '' if (w is None and not got) else 'NOT RELEASED' if not got else 'not in the code' if b not in want else \
            '' if w is None else 'as predicted' if got[0] == w else f'predicted {w}: {got[0] - w:+d}'
        col, row = b
        base = f', bump = turn + {(got[0] - 14 - BOTTOM[col]) % PERIOD}' if got and col in BOTTOM else ''
        print(f'  block ({col}, {row}): appeared {got[0] if got else "-"}  {note}{base}')
    print(f'  {len(stars)} stars released, {len(phases)} in the pen at {min(end, 12232)}' + (f', NOT THERE: {lost}' if lost else ''))
    print('  pen phases:', ' '.join(str(v) for v in sorted(phases)))
    if end < 12850: return
    try: ps, g, kn, dr, order = star_effects.passings(d)
    except Exception as e: print('  (no Goomba data:', e, ')'); return
    for k, (t0, si) in enumerate(dr, 1):
        cand = [(abs(off - 15), j, off, kt) for name, kk, tt, j, off, est, kt, gt, it in ps if kk == k]
        if not cand: print(f'  drop {k} (icicle leaves {t0}): no Goomba within -40..60'); continue
        cand.sort(); _, j, off, kt = cand[0]
        verdict = 'KILL' if kt else 'in the window with LEFT' if 14 <= off <= 17 else 'miss'
        print(f'  drop {k} (icicle leaves {t0}): nearest Goomba {j} at offset {off:+.0f}: {verdict}')
    print(f'  kills: {len(kn)} of {len(dr)} drops')


# ---- natural codes ----------------------------------------------------------------------------------------------
L7 = [219, 221, 223, 225, 229, 231, 233]
def sweep(row, cols): return [f'{row}:{c}' for c in cols]
def rows_code(rows, order, first=1, gap=0, auto=True):
    """rows in that order, each swept by order(row index) -> columns; `gap` passes let go at each change of row"""
    toks = ['auto'] if auto else []; k = first
    for i, r in enumerate(rows):
        cols = order(i)
        toks.append(f'{r}:{cols[0]}@{k}'); toks += [f'{r}:{c}' for c in cols[1:]]; k += len(cols) + gap
    return ' '.join(toks)

LR = lambda i: L7
RL = lambda i: L7[::-1]
SNAKE = lambda i: L7 if i % 2 == 0 else L7[::-1]
SNAKE2 = lambda i: L7[::-1] if i % 2 == 0 else L7
OUTW = lambda i: [225, 223, 221, 219, 229, 231, 233]      # from the ladder: left half outwards, then right half
OUTW2 = lambda i: [229, 231, 233, 225, 223, 221, 219]
UP5, DOWN5 = [17, 19, 21, 23, 25], [25, 23, 21, 19, 17]
FAMILY = {
    # bottom-up from the entry row, five rows, a block every pass; the entry's own star kept
    'U_LR': rows_code(UP5, LR), 'U_RL': rows_code(UP5, RL), 'U_SN': rows_code(UP5, SNAKE), 'U_SN2': rows_code(UP5, SNAKE2),
    'U_OUT': rows_code(UP5, OUTW), 'U_OUT2': rows_code(UP5, OUTW2),
    # top-down (no star ever crosses Mario's row), after the entry's own star and the climb: first pass 1 or 2
    'D_LR': rows_code(DOWN5, LR), 'D_RL': rows_code(DOWN5, RL), 'D_SN': rows_code(DOWN5, SNAKE), 'D_SN2': rows_code(DOWN5, SNAKE2),
    'D_LR2': rows_code(DOWN5, LR, first=2), 'D_RL2': rows_code(DOWN5, RL, first=2),
}


def cmd_family(names):
    for n in (names or FAMILY): print(f'{n}: {FAMILY[n]}')


# ---- tier 1: the codes a person would think of first (README, "Attack strategy") ---------------------------------
SWEEPS = {'LR': L7, 'RL': L7[::-1], 'OUT': [225, 223, 221, 219, 229, 231, 233], 'OUT2': [229, 231, 233, 225, 223, 221, 219],
          'IN': [219, 221, 223, 225, 233, 231, 229], 'IN2': [233, 231, 229, 219, 221, 223, 225]}
ROWS = {'D5': [25, 23, 21, 19, 17], 'U5': [17, 19, 21, 23, 25], 'U15': [15, 17, 19, 21, 23], 'D6': [25, 23, 21, 19, 17, 15],
        'U6': [15, 17, 19, 21, 23, 25]}
LAST_PASS = 37      # a star released after about pass 37 is not in the pen at 12,233


def tier1():
    """{name: code}: rows in order (ROWS), every row swept the same way or alternately (SWEEPS; 'LR/RL' alternates),
    a block at every pass, with or without the entry's own star, starting at pass 1 or 2, 0 or 1 passes let go at each
    change of row; what does not fit before LAST_PASS is cut off."""
    out = {}
    pats = [(n, n) for n in SWEEPS] + [('LR', 'RL'), ('RL', 'LR'), ('OUT', 'OUT2'), ('OUT2', 'OUT')]
    for rn, rows in ROWS.items():
        for pa, pb in pats:
            for auto in (1, 0):
                for first in (1, 2):
                    for gap in (0, 1):
                        toks = ['auto'] if auto else []; k = first
                        for i, r in enumerate(rows):
                            cols = [c for j, c in enumerate(SWEEPS[pa if i % 2 == 0 else pb]) if k + j <= LAST_PASS]
                            if not cols: break
                            if r == 15 and first == 1 and i == 0: cols = cols  # (row 15's pass 1: lifts from 2,212 on, after the entry)
                            toks.append(f'{r}:{cols[0]}@{k}'); toks += [f'{r}:{c}' for c in cols[1:]]; k += len(cols) + gap
                        name = f'{rn}.{pa}' + (f'-{pb}' if pb != pa else '') + f'.{"a" if auto else "n"}{first}g{gap}'
                        out[name] = ' '.join(toks)
    return out


def tier_u5k(last=LAST_PASS):
    """{name: code}: the bottom-up five rows (17 to 25) as a player would do them from where he lands, and the roof's
    coin blaster knocked off when he is at the top row.  Name U5.<sweep>.<start>g<gap>.<kill>:
      start  z0  no entry star: he steps under the first block at once and has it at the entry's own pass (pass 0;
                 only sweeps whose first block is 219 or 225)
             a1  the entry's star, then the first block at pass 1        n1  no entry star, first block at pass 1
      kill   s   never (the blaster stands)      b  before the top row's first block      m  in the top row, between
             the two blocks either side of column 227      e  after the top row's last block
    The jump is 100 updates after the lift before it.  (a1 and n1 with kill s are tier 1's U5 codes.)"""
    out = {}
    pats = [(n, n) for n in SWEEPS] + [('LR', 'RL'), ('RL', 'LR'), ('OUT', 'OUT2'), ('OUT2', 'OUT')]
    rows = ROWS['U5']
    for pa, pb in pats:
        for start, auto, first in (('z0', 0, 0), ('a1', 1, 1), ('n1', 0, 1)):
            if start == 'z0' and SWEEPS[pa][0] not in (219, 225): continue
            for gap in (0, 1):
                places = []; k = first
                for i, r in enumerate(rows):
                    cols = [c for j, c in enumerate(SWEEPS[pa if i % 2 == 0 else pb]) if k + j <= last]
                    places += [(r, c, k + j) for j, c in enumerate(cols)]; k += len(cols) + gap
                top = [p for p in places if p[0] == 25]; below = [p for p in places if p[0] != 25]
                if not top: continue
                cross = next((i for i in range(len(top) - 1) if (top[i][1] < 227) != (top[i + 1][1] < 227)), None)
                for kill in 'sbme':
                    if kill == 's' and start != 'z0': continue
                    if kill == 'm' and cross is None: continue
                    after = None if kill == 's' else below[-1] if kill == 'b' else top[cross] if kill == 'm' else top[-1]
                    toks = (['auto'] if auto else []) + [f'{r}:{c}@{kk}' for r, c, kk in places]
                    if after: toks.append(f'kill@{lift_time(*after) + 100}')
                    out[f'U5.{pa}' + (f'-{pb}' if pb != pa else '') + f'.{start}g{gap}.{kill}'] = ' '.join(toks)
    return out


def tier_sh(last=LAST_PASS):
    """{name: code}: the routes that use the shaft on the right (vines at x 234..238 from the bottom row's right end
    into the top row through a one-way wall; both of the maker's versions have it, and it is the only way from row 15
    to row 25 that crosses no star's path): row 15 swept left to right, then the top row right to left, then the rows
    below it.  Name <route>.<pattern>.<start>g<gap>.<kill>:
      route   S5  rows 15, 25, 23, 21, 19 (he walks left off row 17 at once and drops to row 15)
              S6  the same and row 17 last, as far as the passes go
              T6  row 17 first (where he lands), then 15, 25, 23, 21, 19
      pattern the sweeps of the rows after the top row (tier 1's ten: one sweep for all, or two in turn from row 23)
      start   a1  the entry's star, first block at pass 1     n1  no entry star, first block at pass 1
              z0  (T6) row 17 left to right from the entry's own pass     r1  (T6) row 17 right to left from pass 1
              (a1 and n1 in T6: row 17 left to right)
      gap     g0 no pass let go, gs one let go at the shaft only, g1 one at every change of row
      kill    s never, m the blaster knocked off as he crosses column 227 in the top row (100 updates after the lift
              at (229, 26))
    What does not fit before the last pass is cut off."""
    out = {}
    pats = [(n, n) for n in SWEEPS] + [('LR', 'RL'), ('RL', 'LR'), ('OUT', 'OUT2'), ('OUT2', 'OUT')]
    for route in ('S5', 'S6', 'T6'):
        for pa, pb in pats:
            for start in (('z0', 'a1', 'n1', 'r1') if route == 'T6' else ('a1', 'n1')):
                for gap in ('g0', 'gs', 'g1'):
                    seq = [(17, SWEEPS['RL' if start == 'r1' else 'LR'])] if route == 'T6' else []
                    seq += [(15, SWEEPS['LR']), (25, SWEEPS['RL'])]
                    seq += [(r, SWEEPS[pa if i % 2 == 0 else pb]) for i, r in enumerate([23, 21, 19] + ([17] if route == 'S6' else []))]
                    k = 0 if start == 'z0' else 1; places = []
                    for r, cols in seq:
                        cols = [c for j, c in enumerate(cols) if k + j <= last]
                        places += [(r, c, k + j) for j, c in enumerate(cols)]
                        k += len(cols) + (1 if gap == 'g1' or (gap == 'gs' and r == 15) else 0)
                    at229 = next((q for q in places if q[0] == 25 and q[1] == 229), None)
                    for kill in 'sm':
                        if kill == 'm' and at229 is None: continue
                        toks = (['auto'] if start == 'a1' else []) + [f'{r}:{c}@{kk}' for r, c, kk in places]
                        if kill == 'm': toks.append(f'kill@{lift_time(*at229) + 100}')
                        out[f'{route}.{pa}' + (f'-{pb}' if pb != pa else '') + f'.{start}{gap}.{kill}'] = ' '.join(toks)
    return out


SWEEPS8 = dict(SWEEPS, OI=[225, 223, 221, 219, 233, 231, 229], OI2=[229, 231, 233, 219, 221, 223, 225])


def tier_mx(route='S6', start='a1', gap='gs', kill='m', top='RL', lasts=(36, 37, 38, 39)):
    """{name: code}: one shaft route (tier_sh) with every row after the top row swept in each of the eight orders that
    take the row a half at a time (SWEEPS8: either half first, each half inwards or outwards; tier_sh has six of them,
    and only one sweep for all rows or two in turn).  route, start, gap, kill as in tier_sh; top is the top row's
    sweep (RL and IN2 begin at the shaft); the code is cut after each of the passes in lasts, and a code equal to an
    earlier one as a warp list is left out.  Name <route>x.<top>.<the sweeps of the rows after the top row>.<start><gap>.<kill>.L<last>:
    a row the cut leaves n blocks of is <sweep>c<n> (under the first sweep that begins so), one it leaves none of is
    not named.  Made for the trial loop's tree (LOCK_TRIAL_TREE): the codes differ late, so they share most of a run."""
    import itertools
    after = [23, 21, 19] + ([17] if route == 'S6' else [])
    out = {}; seen = set()
    for combo in itertools.product(SWEEPS8, repeat=len(after)):
        for last in lasts:
            seq = [(17, 'RL' if start == 'r1' else 'LR')] if route == 'T6' else []
            seq += [(15, 'LR'), (25, top)] + list(zip(after, combo))
            k = 0 if start == 'z0' else 1; places = []; label = []
            for i, (r, sw) in enumerate(seq):
                cols = [c for j, c in enumerate(SWEEPS8[sw]) if k + j <= last]
                places += [(r, c, k + j) for j, c in enumerate(cols)]
                if i >= len(seq) - len(after) and cols: label.append(sw + (f'c{len(cols)}' if len(cols) < 7 else ''))
                k += len(cols) + (1 if gap == 'g1' or (gap == 'gs' and r == 15) else 0)
            at229 = next((q for q in places if q[0] == 25 and q[1] == 229), None)
            if kill == 'm' and at229 is None: continue
            toks = (['auto'] if start == 'a1' else []) + [f'{r}:{c}@{kk}' for r, c, kk in places]
            if kill == 'm': toks.append(f'kill@{lift_time(*at229) + 100}')
            code = ' '.join(toks); ws = warp_string(warps(code)[0])
            if ws in seen: continue
            seen.add(ws); out[f'{route}x.{top}.{"-".join(label)}.{start}{gap}.{kill}.L{last}'] = code
    return out


def gen_codes(tag, rows, allowed, start, gap, kill, lasts, period=None):
    """{name: code}: the general form of tier_mx.  rows: gap rows in the order he does them; allowed: for each row the
    sweeps it may have (names in SWEEPS8), every combination is written; start: a letter and the first pass, 'a1' the
    entry's star and the first block at pass 1, 'n2' no entry star and the first block at pass 2, 'z0' row 17 from the
    entry's own pass; gap: g0 a block at every pass, g1 a pass let go at every change of row, gs one let go after row
    15 only (the shaft); kill: s never, k at 2,210 (before the first block, as trialsB.sh's base run), b 100 updates
    after the last place before the top row, m 100 after the top-row place from which he next crosses column 227,
    e 100 after the top row's last place; lasts: the code cut after each of these passes (a code equal to an
    earlier one as a warp list is left out); period 2 keeps only the combinations in which the rows with a choice
    take two sweeps in turn (the same one included).  Name <tag>.<sweeps of the rows with a choice>.<start><gap>.<kill>.L<last>,
    a cut row as <sweep>c<blocks left>."""
    import itertools
    out = {}; seen = set(); free = [i for i, a in enumerate(allowed) if len(a) > 1]
    for combo in itertools.product(*allowed):
        if period and any(combo[i] != combo[free[j % period]] for j, i in enumerate(free)): continue
        for last in lasts:
            k = int(start[1:]); places = []; label = []
            for i, (r, sw) in enumerate(zip(rows, combo)):
                cols = [c for j, c in enumerate(SWEEPS8[sw]) if k + j <= last]
                if k == 0 and (r != 17 or not cols or cols[0] not in (219, 221, 223, 225)): cols = []      # (warps: what the entry's pass can have)
                places += [(r, c, k + j) for j, c in enumerate(cols)]
                if i in free and cols: label.append(sw + (f'c{len(cols)}' if len(cols) < 7 else ''))
                k += len(cols) + (1 if gap == 'g1' or (gap == 'gs' and r == 15) else 0)
            if not places or (start[0] == 'z') != (places[0][2] == 0): continue
            top = [q for q in places if q[0] == 25]; after = None
            if kill == 'b': after = next((places[i - 1] for i, q in enumerate(places) if q[0] == 25 and i), None)
            elif kill == 'm': after = next((top[i] for i in range(len(top) - 1) if (top[i][1] < 227) != (top[i + 1][1] < 227)), None)
            elif kill == 'e': after = top[-1] if top else None
            if kill in 'bme' and after is None: continue
            toks = (['auto'] if start[0] == 'a' else []) + [f'{r}:{c}@{kk}' for r, c, kk in places]
            if kill == 'k': toks.append('kill@2210')
            elif after: toks.append(f'kill@{lift_time(*after) + 100}')
            code = ' '.join(toks)
            try: ws = warp_string(warps(code)[0])
            except SystemExit: continue                                  # a place too close to the knock-off or to the one before
            if ws in seen: continue
            seen.add(ws); out[f'{tag}.{"-".join(label)}.{start}{gap}.{kill}.L{last}'] = code
    return out


def with_eighth(code, rows=(25, 23, 21, 19)):
    """the code with the eighth spring's block (235, row + 1) added in each of those gap rows where it fits: at the
    spring's first lift that falls between the code's place at column 233 of that row and the place after it (or, if
    none does, between the place before and that one), 62 updates clear of both and 45 clear of a kill (so that the
    two places and the jump do not overlap in a trial).  A person at the row's right end is two tiles from it.  With
    the blaster standing the top row's (235, 26) is left out (its star stays on the roof).
    -> (code, the rows added)"""
    auto, places = parse(code); kl = kills(code); toks = code.split(); added = []
    times = sorted(lift_time(*q) for q in places)
    for r in rows:
        if r == 25 and not kl: continue
        at = next((q for q in places if q[0] == r and q[1] == 233), None)
        if at is None: continue
        t = lift_time(*at); i = times.index(t)
        after = (t + 62, (times[i + 1] if i + 1 < len(times) else 12200) - 62)
        before = ((times[i - 1] if i else (2042 if auto else 1986)) + 62, t - 62)
        for lo, hi in (after, before):
            j = next((j for j in range(1, 62) if lo <= lift_time(r, 235, j) <= hi and all(abs(lift_time(r, 235, j) - q) > 45 + IN for q in kl)), None)
            if j is not None: toks.append(f'8:{r}@{j}'); added.append(r); times = sorted(times + [lift_time(r, 235, j)]); break
    return ' '.join(toks), added


def cmd_trials(out, pairs):
    T1 = tier1()
    if pairs == ['tierU5K']:
        TK = tier_u5k(); T1 = dict(T1, **TK); pairs = [f'{n}={n}' for n in TK]
    if pairs and pairs[0] in ('tierSH', 'tierSHa', 'tierSHb'):
        # tierSHa: the patterns made of LR and RL only; tierSHb: the others; codes equal as warp lists written once
        TK = tier_sh(); T1 = dict(T1, **TK); simple = lambda n: set(n.split('.')[1].split('-')) <= {'LR', 'RL'}
        seen = set(); keep = []
        for n, c in TK.items():
            if pairs[0] == 'tierSHa' and not simple(n) or pairs[0] == 'tierSHb' and simple(n): continue
            ws = warp_string(warps(c)[0])
            if ws not in seen: seen.add(ws); keep.append(n)
        pairs = [f'{n}={n}' for n in keep]
    if pairs and pairs[0] in ('tierSH39a', 'tierSH39b'):
        # the shaft routes that end in the last passes: S6 and T6 run to pass 38 and to pass 39 (tierSH cuts them at 37);
        # name <tierSH name>.L<last pass>; a: the patterns made of LR and RL only, b: the others
        simple = lambda n: set(n.split('.')[1].split('-')) <= {'LR', 'RL'}
        seen = {warp_string(warps(c)[0]) for c in tier_sh().values()}; TK = {}; keep = []
        for last in (38, 39):
            for n, c in tier_sh(last).items():
                if n[:2] in ('S6', 'T6') and simple(n) == (pairs[0] == 'tierSH39a'): TK[f'{n}.L{last}'] = c
        T1 = dict(T1, **TK)
        for n, c in TK.items():
            ws = warp_string(warps(c)[0])
            if ws not in seen: seen.add(ws); keep.append(n)
        pairs = [f'{n}={n}' for n in keep]
    if pairs and pairs[0] in ('tierSH39aE', 'tierSH39bE'):
        # tierSH39a / b again with the eighth spring's blocks where they fit (with_eighth): name <name>.E<rows added>
        simple = lambda n: set(n.split('.')[1].split('-')) <= {'LR', 'RL'}
        TK = {}; seen = set()
        for last in (38, 39):
            for n, c in tier_sh(last).items():
                if n[:2] not in ('S6', 'T6') or simple(n) != (pairs[0] == 'tierSH39aE'): continue
                c8, added = with_eighth(c)
                if not added: continue
                ws = warp_string(warps(c8)[0])
                if ws not in seen: seen.add(ws); TK[f'{n}.L{last}.E{len(added)}'] = c8
        T1 = dict(T1, **TK); pairs = [f'{n}={n}' for n in TK]
    if pairs and pairs[0].startswith('tierMX:'):
        # tierMX:<route>:<start><gap>:<kill>[:<top>[:<lasts>]], e.g. tierMX:S6:a1gs:m:RL:36,37,38,39 (tier_mx)
        f = pairs[0].split(':')[1:]
        TK = tier_mx(f[0], f[1][:2], f[1][2:], f[2], f[3] if len(f) > 3 else 'RL',
                     tuple(int(v) for v in f[4].split(',')) if len(f) > 4 else (36, 37, 38, 39))
        T1 = dict(T1, **TK); pairs = [f'{n}={n}' for n in TK]
    if pairs and pairs[0].startswith('tierGEN:'):
        # tierGEN:<tag>:<rows>:<sweeps>:<start><gap>:<kill>:<lasts>[:p2]   (gen_codes)  e.g.
        # tierGEN:D6:25,23,21,19,17,15:*:n2g0:k:37,38,39:p2   sweeps: one entry for all rows or one a row, separated by
        # '/', each '*' (all eight) or names joined by '+'
        f = pairs[0].split(':')[1:]; rows = [int(v) for v in f[1].split(',')]
        al = [list(SWEEPS8) if a == '*' else a.split('+') for a in f[2].split('/')]
        if len(al) == 1: al = al * len(rows)
        TK = gen_codes(f[0], rows, al, f[3][:-2], f[3][-2:], f[4], tuple(int(v) for v in f[5].split(',')), 2 if f[6:] == ['p2'] else None)
        T1 = dict(T1, **TK); pairs = [f'{n}={n}' for n in TK]
    if pairs == ['tier1']:
        seen = set(); pairs = [f'{n}={n}' for n, c in T1.items() if not (c in seen or seen.add(c))]
    with open(out, 'w') as f, open(out + '.codes', 'w') as fc:
        for p in pairs:
            n, _, code = p.partition('='); base, _, cut = code.partition('/')
            if cut and base in T1:      # TIERNAME/n: the first n places of a tier-1 code (the star-count scan)
                t = T1[base].split(); code = ' '.join([x for x in t if x == 'auto'] + [x for x in t if x != 'auto'][:int(cut)])
            code = T1.get(code, FAMILY.get(code, code)); fc.write(f'{n}\t{code}\n')
            w, auto, places = warps(code); f.write(f'{n} {warp_string(w) or "-"}\n')
    print(f'{len(pairs)} trials -> {out}')


def score_line(o, x_reach=232.5 * 16):
    """one LOCK_TRIALS line with "cross" events (rules: 0 Goomba x >= 232.5, 1 icicle y < 12, 2 Goomba vy >= 3.2,
    3 star y < 16: its fall into the pen; a trial's updates are one more than a plain run's log has for the same state)
    -> [(drop, icicle update, nearest Goomba's offset, killed)], [pen phases as a plain run counts them]"""
    reach = {}; knock = {}; drops = []; pen = {}
    for pos, rule, serial, x, y, vx, vy in o.get('cross', []):
        if rule == 0: reach.setdefault(serial, pos)
        elif rule == 1 and abs(x / 16 - 232.5) < 0.6: drops.append(pos)
        elif rule == 2 and x / 16 > 230: knock.setdefault(serial, pos)
        elif rule == 3 and pos < 12234 and 212 < x / 16 < 215: pen.setdefault(serial, pos)
    out = []
    for k, t0 in enumerate(sorted(drops), 1):
        c = sorted((abs(t - t0 - 15), t - t0, s) for s, t in reach.items() if -40 <= t - t0 <= 60)
        out.append((k, t0, c[0][1] if c else None, bool(c) and c[0][2] in knock))
    return out, sorted(pen.values())


def cmd_score(path):
    for l in open(path):
        o = json.loads(l)
        if 'fail' in o: print(o['name'], 'FAILED', o['fail']); continue
        sc, pen = score_line(o)
        ok = [off is not None and (kill or 14 <= off <= 17) for k, t0, off, kill in sc]
        n = next((i for i, v in enumerate(ok) if not v), len(ok))
        print(f"{o['name']:22s} {o.get('ms', 0) / 1000:5.1f} s  {len(pen):2d} stars in the pen  passes {n} of {len(sc)}: ",
              '  '.join(f'{off:+d}{"K" if kill else ""}' if off is not None else 'none' for k, t0, off, kill in sc))


def cmd_passes(paths, deep=None, trials=None, out=None, alarm=None):
    """a search batch (its trials stop at the first missed drop): how many codes pass 0, 1, 2, ... drops in a row from
    the first; every code that passes three or more, with its offsets; with deep, trials and out, the trial lines of
    the codes that pass `deep` or more (to run them through all 60 drops).  Exit status 3 if a code passes `alarm`."""
    cnt = collections.Counter(); best = []; seen = set(); fails = 0; top = 0
    for p in paths:
        if not os.path.exists(p): continue
        for l in open(p):
            try: o = json.loads(l)
            except ValueError: continue
            if 'fail' in o: fails += o.get('lost', 1); continue
            if o['name'] in seen: continue
            seen.add(o['name']); sc, pen = score_line(o)
            ok = [off is not None and (kill or 14 <= off <= 17) for k, t0, off, kill in sc]
            m = next((i for i, v in enumerate(ok) if not v), len(ok)); cnt[m] += 1; top = max(top, m)
            if m >= 3: best.append((m, o['name'], len(pen), sc, o.get('end')))
    print(f"{' '.join(os.path.basename(os.path.dirname(p)) for p in paths)}: {len(seen)} codes" + (f', {fails} lost in failed children' if fails else '')
          + '; drops passed in a row from the first: ' + ', '.join(f'{m}: {c}' for m, c in sorted(cnt.items())))
    for m, name, npen, sc, end in sorted(best, key=lambda b: (-b[0], b[1])):
        print(f'  {name}  {npen} stars in the pen, passes {m} of {len(sc)} (to {end}): '
              + ' '.join(f'{off:+d}{"K" if kill else ""}' if off is not None else 'none' for k, t0, off, kill in sc))
    if deep is not None and trials and out:
        want = {b[1] for b in best if b[0] >= deep}
        with open(out, 'w') as f: f.writelines(l for l in open(trials) if l.strip() and l.split()[0] in want)
        print(f'  {len(want)} codes pass {deep} or more -> {out}')
    if alarm is not None and top >= alarm: raise SystemExit(3)


def cmd_audit(trials, results, ref_trials, ref_results):
    """the codes of one batch whose warp lists are also in another batch: are their lines the same, event for event,
    up to where the shorter one stops?  (A tree batch or one with the early stop against an ordinary batch.)"""
    byws = {}; ref = {}; pair = {}
    for l in open(ref_trials):
        if l.strip(): n, ws = l.split(None, 1); byws.setdefault(ws.strip(), n)
    for l in open(ref_results):
        o = json.loads(l)
        if 'fail' not in o: ref.setdefault(o['name'], o)
    for l in open(trials):
        if l.strip():
            n, ws = l.split(None, 1)
            if ws.strip() in byws: pair[n] = byws[ws.strip()]
    same = diff = 0
    for l in open(results):
        o = json.loads(l)
        if 'fail' in o or o['name'] not in pair or pair[o['name']] not in ref: continue
        b = ref[pair[o['name']]]; end = min(o['end'], b['end'])
        eq = all([e for e in o.get(k, []) if e[0] <= end] == [e for e in b.get(k, []) if e[0] <= end] for k in ('cross', 'die', 'snap'))
        same += eq; diff += not eq
        if not eq: print('  DIFFERENT:', o['name'], 'against', pair[o['name']])
    print(f'{len(pair)} codes in both trial files; {same} lines the same up to the shorter end, {diff} different')


def cmd_missing(trials, results, out):
    done = set()
    if os.path.exists(results):
        for l in open(results):
            try: o = json.loads(l)
            except ValueError: continue
            if 'fail' not in o: done.add(o['name'])
    lines = [l for l in open(trials) if l.strip()]; left = [l for l in lines if l.split()[0] not in done]
    with open(out, 'w') as f: f.writelines(left)
    print(f'{len(left)} of {len(lines)} trials without a result -> {out}')


def main():
    a = sys.argv[1:]
    def opt(n, d=None):
        if n in a: i = a.index(n); v = a[i + 1]; del a[i:i + 2]; return v
        return d
    end = int(opt('--end', 13400)); left = tuple(int(v) for v in opt('--left', '').split(',') if v)
    if not a: raise SystemExit(__doc__)
    c = a[0]
    if c == 'plan': cmd_plan(FAMILY.get(a[1], ' '.join(a[1:])))
    elif c == 'run': cmd_run(a[1], FAMILY.get(a[2], ' '.join(a[2:])), end, left)
    elif c == 'check': [cmd_check(r) for r in a[1:]]
    elif c == 'family': cmd_family(a[1:])
    elif c == 'trials': cmd_trials(a[1], a[2:])
    elif c == 'score': cmd_score(a[1])
    elif c == 'missing': cmd_missing(a[1], a[2], a[3])
    elif c == 'audit': cmd_audit(a[1], a[2], a[3], a[4])
    elif c == 'passes':
        deep, tr, out, al = opt('--deep'), opt('--trials'), opt('--out'), opt('--alarm')
        cmd_passes(a[1:], int(deep) if deep else None, tr, out, int(al) if al else None)
    else: raise SystemExit(__doc__)


if __name__ == '__main__':
    main()

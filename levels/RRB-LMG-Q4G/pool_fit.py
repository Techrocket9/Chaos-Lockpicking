#!/usr/bin/env python3
"""RRB-LMG-Q4G: every trial batch pooled (extracted/levels/RRB-LMG-Q4G/runs/tr_*/trials.jsonl), read as one sample.

A trial is one code run in the trial loop (warp_codes.md). For each: the stars that fell into the pen before it opened
(12,233), the stars that came down the shaft after that ("late": they fall straight onto the seesaw's left arm), whether
the roof's coin blaster was off (a name K.<..> or B.<..>, or a "kill@" in the code), and the offset of the nearest
Goomba at each of the first eight drops (a kill needs 14 or 15, 16 or 17 with LEFT: "the window").

Usage (from the repo root):  .venv/bin/python -I levels/RRB-LMG-Q4G/pool_fit.py <command>
  counts    by blaster and stars in the pen: codes in the window at drops 1..8 and the median offsets
  hist      by blaster and star band: the offsets at drops 1..8 in bins of three (the branches)
  exact     drops 1 and 2: the offsets 8..32 one by one, by stars in the pen (the floor at 14 / 15)
  given     the later drops for the codes that pass drop 1, and drops 1 and 2
  far       the Dry Bones at the far end early against passing drop 1 (trials with snapshots)
  late      by stars on time + late stars: the same table as counts
  best      the codes with the most drops in the window
  travel    each block's travel time (star appears -> falls into the pen) from every trial whose stars can be matched
            to its code one for one; how many codes a plain table (block, pass, blaster) gets wholly right
POOL_SKIP=tr_a,tr_b leaves those batches out (one still running, say); POOL_ONLY=tr_a,tr_b reads only those.
"""
import sys, os, json, glob, statistics, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools'))
import warp_code as W
import db_ratchet as D

RUNS = 'extracted/levels/RRB-LMG-Q4G/runs'
SCRATCH = 'extracted/levels/RRB-LMG-Q4G/scratch_spring'
OFF_RUNS = ('tr_full_kill_auto', 'tr_full_kill_noauto')      # run by trialsB.sh: the knock-off is in the base run; elsewhere it is a kill@ in the code
TRAPPED = {(25, 229), (25, 231), (25, 233)}      # with the blaster standing these three stay on the roof


def known_codes():
    codes = {}
    for p in glob.glob(SCRATCH + '/*.codes'):
        for l in open(p):
            if '\t' in l:
                n, c = l.rstrip('\n').split('\t', 1); codes.setdefault(n, c)
    return codes


def load():
    """one dict per trial: run, name, off, n (stars in the pen at 12,233), pen, late [(update, x)], d (offsets), k
    (kills), r {update: Dry Bones' distance from the pivot} when the trial has snapshots, code, entries {serial: update}"""
    codes = known_codes(); rows = []
    skip = set(filter(None, os.environ.get('POOL_SKIP', '').split(','))); only = set(filter(None, os.environ.get('POOL_ONLY', '').split(',')))
    for p in sorted(glob.glob(RUNS + '/tr_*/trials.jsonl')):
        run = p.split('/')[-2]
        if run in skip or (only and run not in only): continue
        for l in open(p):
            o = json.loads(l)
            if 'fail' in o: continue
            sc, pen = W.score_line(o)
            if not sc: continue
            name = o['name']; code = codes.get(name) or codes.get(name[2:] if name.startswith(('K.', 'B.')) else name)
            late = {}; ent = {}
            for pos, rule, serial, x, y, vx, vy in o.get('cross', []):
                if rule == 3 and 212 < x / 16 < 215:
                    ent.setdefault(serial, pos)
                    if pos >= 12234: late.setdefault(serial, (pos, round(x / 16, 2)))
            off = name.startswith(('K.', 'B.')) or run in OFF_RUNS or bool(code and 'kill@' in code)
            rows.append(dict(run=run, name=name, off=off, n=len(pen), pen=pen, late=sorted(late.values()), code=code, entries=ent,
                             d=[x[2] for x in sc[:8]], k=[x[3] for x in sc[:8]], t0=[x[1] for x in sc[:8]],
                             r={pos: D.radius(x, y) for pos, serial, prof, x, y in o.get('snap', []) if prof == 162}))
    return rows


def win(r, d): return len(r['d']) > d and r['d'][d] is not None and 14 <= r['d'][d] <= 17
def world(off): return 'BLASTER OFF' if off else 'BLASTER STANDING'
def far_by(r, lim): return any(p <= lim and q >= 5.8 for p, q in r['r'].items())


def table(groups):
    print('        codes | in the window at drops 1..8        | median offset at drops 1..8')
    for lab, g in groups:
        if len(g) < 3: continue
        med = []
        for d in range(8):
            v = [r['d'][d] for r in g if len(r['d']) > d and r['d'][d] is not None]
            med.append(f'{statistics.median(v):+4.0f}' if v else '   .')
        print(f'  {lab:>7s} {len(g):4d} | ' + ' '.join(f'{sum(win(r, d) for r in g):3d}' for d in range(8)) + ' | ' + ' '.join(med))


def cmd_counts(rows):
    for off in (False, True):
        g = [r for r in rows if r['off'] == off]; print(world(off), len(g), '(by stars in the pen at 12,233)')
        table([(str(n), [r for r in g if r['n'] == n]) for n in sorted({r['n'] for r in g})])


def cmd_late(rows):
    for off in (False, True):
        g = [r for r in rows if r['off'] == off and r['late']]; print(world(off), len(g), 'codes with late stars (stars on time + late)')
        table([(f'{a}+{b}', [r for r in g if (r['n'], len(r['late'])) == (a, b)]) for a, b in sorted({(r['n'], len(r['late'])) for r in g})])
    print('late stars come down the shaft at', sorted(collections.Counter((p // 100) * 100 for r in rows for p, x in r['late']).items()))


def hist_line(g, d, edges, step):
    v = [r['d'][d] for r in g if len(r['d']) > d and r['d'][d] is not None]
    c = collections.Counter((x - edges[0]) // step for x in v if edges[0] <= x < edges[-1] + step)
    return f'{len(v):4d} ' + ' '.join(f'{c.get(i, 0):3d}' for i in range(len(edges)))


def cmd_hist(rows):
    edges = list(range(-40, 70, 3))
    for off, lo, hi in ((False, 28, 30), (False, 31, 33), (False, 34, 38), (True, 29, 33), (True, 34, 38)):
        g = [r for r in rows if r['off'] == off and lo <= r['n'] <= hi]
        print(world(off), f'{lo}..{hi} stars: {len(g)} codes; offsets in bins of 3 (the window is the bin +14 and the first value of +17)')
        print('          ' + ' '.join(f'{e:+3d}' for e in edges))
        for d in range(8): print(f'   d{d + 1} ' + hist_line(g, d, edges, 3))


def cmd_exact(rows):
    for off in (False, True):
        for d in (0, 1):
            print(world(off), 'drop', d + 1, ': codes at each offset 8..32, by stars in the pen | kills at 14, 15, 16, 17')
            print('           ' + ' '.join(f'{v:3d}' for v in range(8, 33)))
            for n in range(24, 41):
                g = [r for r in rows if r['off'] == off and r['n'] == n and len(r['d']) > d and r['d'][d] is not None]
                if len(g) < 5: continue
                c = collections.Counter(r['d'][d] for r in g); kk = collections.Counter(r['d'][d] for r in g if r['k'][d])
                print(f'  {n:2d} {len(g):4d} | ' + ' '.join(f'{c.get(v, 0):3d}' for v in range(8, 33)) + ' | ' + ' '.join(str(kk.get(v, 0)) for v in (14, 15, 16, 17)))


def cmd_given(rows):
    edges = list(range(-31, 44, 3))
    for off in (False, True):
        for cond, lab in (((0,), 'pass drop 1'), ((0, 1), 'pass drops 1 and 2')):
            g = [r for r in rows if r['off'] == off and all(win(r, d) for d in cond)]
            print(world(off), ':', len(g), 'codes', lab, '; stars', dict(sorted(collections.Counter(r['n'] for r in g).items())))
            print('          ' + ' '.join(f'{e:+3d}' for e in edges) + '   in the window')
            for d in range(1, 8):
                if d not in cond: print(f'   d{d + 1} ' + hist_line(g, d, edges, 3) + f'   {sum(win(r, d) for r in g)}')


def cmd_far(rows):
    rows = [r for r in rows if r['r']]
    print(len(rows), 'trials with snapshots of the Dry Bones (r >= 5.8 is the far end)')
    for off in (False, True):
        print(world(off), ': stars, codes | far by 12,950, by drop 3 (13,361), by drop 6 (14,258) | pass drop 1 | pass drop 1 and far by drop 3 | drop 3 in the window, of those far by then | drop 6 the same')
        for n in range(20, 41):
            g = [r for r in rows if r['off'] == off and r['n'] == n]
            if len(g) < 5: continue
            f3 = [r for r in g if far_by(r, 13361)]; f6 = [r for r in g if far_by(r, 14258)]; w1 = [r for r in g if win(r, 0)]
            print(f'  {n:2d} {len(g):4d} | {sum(far_by(r, 12950) for r in g):3d} {len(f3):3d} {len(f6):3d} | {len(w1):3d} | {sum(far_by(r, 13361) for r in w1):3d} | '
                  f'{sum(win(r, 2) for r in f3):3d}/{len(f3):3d} | {sum(win(r, 5) for r in f6):3d}/{len(f6):3d}')
    g = [r for r in rows if r['off']]
    table([('far<12950', [r for r in g if far_by(r, 12950)]), ('far<13361', [r for r in g if far_by(r, 13361) and not far_by(r, 12950)]),
           ('never', [r for r in g if not far_by(r, 14800)])])


def cmd_best(rows):
    def ok(r, d): return len(r['d']) > d and r['d'][d] is not None and (14 <= r['d'][d] <= 17 or r['k'][d])
    b = [(next((d for d in range(8) if not ok(r, d)), 8), sum(ok(r, d) for d in range(8)), r) for r in rows]
    print('in a row from the first:', sorted(collections.Counter(x[0] for x in b).items()))
    print('of the first eight:', sorted(collections.Counter(x[1] for x in b).items()))
    for x in sorted(b, key=lambda x: (-x[0], -x[1]))[:8] + sorted(b, key=lambda x: (-x[1], -x[0]))[:10]:
        r = x[2]; print(f"  in a row {x[0]}, of eight {x[1]}: {r['run']} {r['name']} {r['n']} + {len(r['late'])} late, {'off' if r['off'] else 'stand'}: "
                        + ' '.join(f"{v:+d}{'K' if k else ''}" if v is not None else 'none' for v, k in zip(r['d'], r['k'])))


def journeys(rows):
    """-> {(row, col): [(pass, travel, world, run, name)]}, [per code: [(block, pass, world, travel)]], why not matched"""
    obs = collections.defaultdict(list); per = []; why = collections.Counter()
    for t in rows:
        if not t['code']: why['no code on file'] += 1; continue
        try: auto, places = W.parse(t['code'])
        except SystemExit: why['code not parsed'] += 1; continue
        if any(c == 235 for r, c, k in places): why['eighth spring'] += 1; continue
        kl = W.kills(t['code']); w = 'kill' if kl else 'off' if t['off'] else 'stand'
        exp = ([(17, 218, 0, 2034)] if auto else []) + [(r, c, k, W.appear_time(r, c, k)) for r, c, k in places]
        if w == 'stand': exp = [e for e in exp if (e[0], e[1]) not in TRAPPED]
        got = [t['entries'][s] for s in sorted(t['entries'])]          # serial order is the order of release
        if len(got) != len(exp): why[f'{len(got) - len(exp):+d} stars'] += 1; continue
        code = []
        for (r, c, k, at), e in zip(exp, got): obs[(r, c)].append((k, e - at, w, t['run'], t['name'])); code.append(((r, c), k, w, e - at))
        per.append(code)
    return obs, per, why


def cmd_travel(rows):
    obs, per, why = journeys(rows)
    print('codes matched star for star:', len(per), '; not matched:', dict(why))
    print('travel = update the star falls into the pen (a trial\'s count) - update it appears (warp_code.appear_time)')
    tab = collections.defaultdict(collections.Counter)
    for b, v in obs.items():
        for k, tr, w, run, name in v:
            if w != 'kill': tab[(b, k, w)][tr] += 1
    for b in sorted(obs):
        c = collections.Counter((tr, w) for k, tr, w, run, name in obs[b])
        print(f'  ({b[1]},{b[0] + 1}): ' + ', '.join(f'{tr} {w} x{n}' for (tr, w), n in sorted(c.items())))
    print('by pass (blaster standing; off where no standing code has it), for the blocks whose time changes with the pass:')
    for b in sorted(obs):
        vals = [(tab.get((b, k, 'stand')) or tab.get((b, k, 'off')) or collections.Counter()).most_common(1) for k in range(40)]
        if len({v[0][0] for v in vals if v}) > 1: print(f'  ({b[1]},{b[0] + 1}) ' + ''.join(f'{v[0][0]:5d}' if v else '    .' for v in vals))
    maj = {q: c.most_common(1)[0][0] for q, c in tab.items()}
    miss = collections.Counter(sum(1 for b, k, w, tr in code if maj[(b, k, w)] != tr) for code in per if all(w != 'kill' for b, k, w, tr in code))
    print('a plain table (block, pass, blaster) against the codes without a knock-off: stars off the table per code', sorted(miss.items()))
    print('cells with more than one value (a bump under a passing star, or a knock-off):', sum(1 for c in tab.values() if len(c) > 1), 'of', len(tab))


if __name__ == '__main__':
    a = sys.argv[1:]
    cmds = {'counts': cmd_counts, 'hist': cmd_hist, 'exact': cmd_exact, 'given': cmd_given, 'far': cmd_far, 'late': cmd_late, 'best': cmd_best, 'travel': cmd_travel}
    if len(a) != 1 or a[0] not in cmds: raise SystemExit(__doc__)
    cmds[a[0]](load())

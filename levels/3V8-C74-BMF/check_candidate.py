#!/usr/bin/env python3
"""check_candidate.py <mask hex> [...]: run inputs through the game and say what they do to the lock.

    .venv/bin/python -I levels/3V8-C74-BMF/check_candidate.py 08801004a1

For each input (game instances at background priority, about two minutes each): the parachute Bob-ombs' deaths up to
update 4,951 (the last on which the chamber moves on the standard route; a death after the P-switch fires counts
too), the ones knocked away by a blast (counted, no explosion), the tiles the explosions are centred in, how many of
the 13 lit tiles those free and which stay, what a wait in the chamber would add, and whether an early explosion
reaches a coin. 13 freed with five counted is a win; confirm a win with a full normal run before calling it one.

The random generator (2026-11-17). A loose coin draws from the gameplay generator, whose state when the chamber
starts depends on Mario's walk: one draw for every update he walks, and a block hit costs eight walking updates and
adds four draws. On the plain route (hold right, hold left, jump under the chosen blocks without stopping) an input
with n blocks arrives at k = 46 - 4 n draws from the trial server's own state. So the input is run as name@k in the
trial server when k >= 0 (up to 11 blocks); with more blocks the trial server cannot go back, and an input that
uses the generator is then played from the course start instead (make_pad.py's plain route). For a coin input the
states k + 1, 3, 8, 21 (Mario walking that many updates more) are run as well.
"""
import json, math, os, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); P = os.path.dirname(os.path.dirname(H))
sys.path.insert(0, f'{P}/tools'); sys.path.insert(0, H)
from read_live import records
L = f'{P}/extracted/levels/3V8-C74-BMF'
LIT = [(3, 88), (5, 90), (4, 91), (4, 93), (4, 95), (5, 96), (7, 96), (9, 96), (18, 84), (18, 86), (18, 88), (19, 86), (23, 86)]
COINS = LIT + [(5, 88), (20, 85)]
def near(t, c): return abs(t[0] - c[0]) + abs(t[1] - c[1]) <= 2
def centre(x, y): return (math.floor(x / 16), math.floor((y + 8) / 16))
def knocked(live, serials, died, end):
    """Parachute Bob-ombs knocked away by another's explosion up to update `end`: {serial: update}. Such a one never
    reaches the death function and does not explode, but the course's counter counts it (run ko_0000f20226). In the
    live log: +0x520 bit 10 on a Bob-omb that has no death record."""
    ko = {}
    try:
        for pos, px, py, count, a in records(live):
            if pos > end: break
            for r in a[a['prof'] == 136]:
                s = int(r['serial'])
                if s in serials and int(r['w520']) >> 10 & 1 and s not in died and s not in ko: ko[s] = pos
    except OSError: pass
    return ko
def judge(die, live, serials, end):
    """die: (update, serial, x, y) of the parachute Bob-ombs. Returns the deaths up to end, their centres, the lit
    tiles freed, the knock-outs, and the deaths after end."""
    d = [x for x in die if 2197 < x[0] <= end]; cs = [centre(x[2], x[3]) for x in d]
    fr = [t for t in LIT if any(near(t, c) for c in cs)]
    return d, cs, fr, knocked(live, serials, {x[1] for x in die}, end), [x for x in die if x[0] > end]
def server(tag, names):
    subprocess.run([sys.executable, '-I', f'{H}/oracle.py', tag, '--env', 'LOCK_TRIAL_TICKS=3280', '--env', 'LOCK_TRIAL_TAKE_LOCKS=1'] + names, cwd=P, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try: r = json.load(open(f'{L}/runs/{tag}_trace/results.json'))
    except OSError: r = {}
    out = {}
    for n in names:
        q = r.get(n)
        if not q or 'die' not in q: out[n] = None; continue
        end = min(q.get('end', 4946), 4951)
        out[n] = judge([(x[0], x[1], x[3], x[4]) for x in q['die'] if x[2] == 136], f'{L}/runs/{tag}_trace/{n}.live', set(range(221, 226)), end)
    return out
def played(name, m):
    """The plain route from the course start (about two and a half minutes): the same judgement from die.txt and the
    live log. The parachute Bob-ombs are the five Bob-ombs first seen from 2,250 to 2,300."""
    import make_pad
    import search
    R = f'{L}/runs/play_{name}'; search.local_dir(R)
    open(f'{R}/run.pad', 'w').write(make_pad.build(springs=[4 + i for i in range(19) if m >> i & 1], pswitches=[4 + i for i in range(19) if m >> (19 + i) & 1], pipe_b=5440, pipe_c=None, end=5600))
    env = dict(os.environ, TITLE_MOD=f'{L}/title_mod', LOCK_HIDE_TITLE='1', QOS='background', TRACE_LEN='0x240', LOCK_DIE_OUT=f'{R}/die.txt', LOCK_LIVE_OUT=f'{R}/live.bin', LOCK_LIVE_FROM='2190')
    subprocess.run(['sh', f'{P}/recomp/run_course.sh', R, f'{R}/run.pad'], cwd=P, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    ser = set()
    try:
        for pos, px, py, count, a in records(f'{R}/live.bin'):
            if pos > 2300: break
            if pos >= 2250: ser |= {int(r['serial']) for r in a[a['prof'] == 136] if float(r['y']) > 97 * 16}
        die = [(int(v[0]), int(v[1]), float(v[3]), float(v[4])) for v in (l.split() for l in open(f'{R}/die.txt')) if v[2] == '136' and int(v[1]) in ser]
    except OSError: return None
    return judge(die, f'{R}/live.bin', ser, 4951) if len(ser) == 5 else None
def show(tagline, j):
    d, cs, fr, ko, late = j; nd = len(d) + len(ko)
    print(tagline + ':', [(x[0], x[1], c) for x, c in zip(d, cs)])
    if ko: print('  knocked away by a blast (counted by the counter, no explosion of their own): serial and update', sorted(ko.items()))
    lt = [x[0] for x in d if x[0] > 4930]
    print(f'  {len(d)} crushed' + (f' ({len(lt)} after the flip, on {lt})' if lt else '') + f', {nd} counted by update 4951, {len(fr)} of 13 lit tiles freed; missing', [t for t in LIT if t not in fr])
    if late:
        cs2 = cs + [centre(x[2], x[3]) for x in late]; fr2 = [t for t in LIT if any(near(t, c) for c in cs2)]
        print(f'  IF MARIO WAITS: further deaths on {[x[0] for x in late]} (centres {cs2[len(cs):]}): {nd + len(late)} counted, {len(fr2)} of 13 lit' +
              ('; THAT WOULD BE A WIN, to be confirmed with a full run that waits' if nd + len(late) == 5 and len(fr2) == 13 else ''))
    return nd, len(fr)
for name in sys.argv[1:]:
    m = int(name, 16); name = '%010x' % m; tag = 'cand_' + name; n = bin(m).count('1'); k0 = 152 - 4 * n   # (acc15, 2026-11-23: was 46 - 4 n, the fork's place; CH_RNG0 = name@0 is 106 draws after the fork)
    print(name, 'springs', [4 + i for i in range(19) if m >> i & 1], 'P-switches', [4 + i for i in range(19) if m >> (19 + i) & 1], f'({n} blocks; the plain route starts the chamber at generator state k = {k0})')
    prim = name if k0 <= 0 else f'{name}@{k0}'
    j = server(tag, [prim])[prim]
    if j is None:   # a forked trial can hang on a guest mutex (the fork hang, recomp/patches/lockhook.c): once more, freshly booted
        print('  the trial server gave nothing; trying once more in a new one')
        j = server(tag + '_retry', [prim])[prim]
    if j is None: print('  no result from the trial server'); continue
    nd, nf = show('  deaths (update, serial, centre tile)' + (f' at generator state @{max(k0, 0)}' if k0 else ''), j)
    d, cs = j[0], j[1]
    early = [(x[0], c) for x, c in zip(d, cs) if x[0] < 4930 and any(near(t, c) for t in COINS)]
    print('  early explosions reaching a coin (random generator):', early or 'none')
    if early and k0 < 0:
        print(f'  THE TRIAL SERVER CANNOT START FROM k = {k0}: the result above is for k = 0, which Mario reaches by walking {-k0} updates more than the plain route. The plain route, played:')
        jp = played(name, m)
        if jp is None: print('  the played run gave no result')
        else: nd, nf = show('  PLAYED, plain route: deaths (update, serial, centre tile)', jp)
    elif early:
        ks = [k0 + 1, k0 + 3, k0 + 8, k0 + 21]; r2 = server(tag + '_rng', [f'{name}@{k}' for k in ks]); same = 0
        for k in ks:
            q = r2.get(f'{name}@{k}')
            if q is None: print(f'  generator state @{k}: no result'); continue
            dq, cq, fq, kq, _ = q; nq = len(dq) + len(kq)
            eq = [(x[0], x[1]) for x in dq] == [(x[0], x[1]) for x in d] and cq == cs and sorted(kq) == sorted(j[3]); same += eq
            print(f'  generator state @{k} ({k - k0} more walking updates): {nq} counted ({len(kq)} knocked away), {len(fq)} of 13 lit' + (' (the same deaths)' if eq else f'; DIFFERENT: {[(x[0], x[1], c) for x, c in zip(dq, cq)]}') +
                  ('; WIN IN THE TRIAL SERVER from this state' if nq == 5 and len(fq) == 13 else f'; would end at {11 + len(fq)}/24' if nq == 5 else ''))
        print(f'  the same from {same} of {len(ks)} later generator states')
    print('  ' + ('WIN IN THE TRIAL SERVER: confirm with a full run' if nd == 5 and nf == 13 else f'counter would end at {11 + nf}/24' if nd == 5 else f'not all five counted: would end at {6 + nd + nf}/24'))

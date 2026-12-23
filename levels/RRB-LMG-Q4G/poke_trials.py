#!/usr/bin/env python3
"""Trial files for the same-code perturbation tests (structure.md): one code, run again and again with one actor's
state changed a little at one update ("poke" entries of the trial hook, build/smm2_rrb6).

Usage: poke_trials.py seesaw <codes file> <code name>[,<code name>...] > trials.txt
       poke_trials.py star <codes file> <code name> <serial>[,<serial>...] > trials.txt
       poke_trials.py moves <codes file> <code name>[,...] <trials.jsonl with the <k>.base lines> [stars a code] > trials.txt
moves: the smallest changes of the key, made by setting one star's state while it is in the pen (mid-air, away from
the walls) to the state a star of another phase has at that moment: its clock one update late or early (c+1, c-1:
the same path, one update behind or ahead), its place 1 or 6 px further right or left at the same height (x+1, x-1,
x+6, x-6), one star late and another early (bal), a star put exactly on another's state (tw: they must then stay
together for good), and a star set to its own state (id: must change nothing).
       poke_trials.py pairs <codes file> <code name>[,...] <trials.jsonl with the <k>.base lines> [pairs a code] > trials.txt
pairs: changes of two stars made to cancel (structure.md, "A tool-assisted key"). Star B is first set onto star A's
path one update behind it (pb: the pair's base) or exactly onto it (tb); then the two are moved apart by the same
amount: pd = A one update ahead and B two behind (the two clocks e, e + 1 become e - 1, e + 2), pw = two ahead and
three behind. Controls: pa (A ahead only; against tb it is the twins moved one ahead and one behind), pl (B behind
only), px (A and B exchanged: must be pb again).
       poke_trials.py release <codes file> <code name> <trials.jsonl with its 0.base line> > trials.txt
release: every star that came down the shaft is set to another of the 462 pen phases (trial r<late>: its clock
<late> updates late), so that all 462 are seen at the release; and trials r<late>.d<px>: the same, and <px> to
the right of that phase's place (states off the shaft's family), set long before the release.
A codes file is a trial file of plain codes ("name warp-list" lines, warp_code.py trials). Names made here:
<k>.base, <k>.s<update>.<delta> (the seesaw's speed, +0x840, float added), <k>.a<update>.<units> (its angle, +0x844
and its copy +0x848, binary-angle units added: 11,930,465 a degree), <k>.y<update>.<serial>.<px> (a star's height).
"""
import sys
S_TIMES = [12460, 12650, 12900, 13400, 14300, 16100, 19050, 23000]
S_DELTAS = ['1e-6', '-1e-6', '1e-4', '1e-2']
A_TIMES = [12650, 13400, 16100]
A_DELTAS = [2000, 200000, 20000000]
Y_TIMES = [12700, 16100]
def codes(path):
    return dict(l.split(None, 1) for l in open(path) if l.strip())
X_OFF, Y_OFF, V_OFF = ('230', '310'), ('234', '314'), ('240', '564')     # place (and its copy), the fall speed (and its copy)
PX_OFF, PY_OFF = '304', '308'                                            # the place one update before
def moves(k, base, row, nstars, pairs=False):
    import os, numpy as np
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from star_pen import step, WL, WR, FLOOR
    f32 = np.float32
    ent = {}
    for pos, rule, serial, x, y, vx, vy in row['cross']:
        if rule == 3 and pos < 12234 and 212 < x / 16 < 215 and serial not in ent: ent[serial] = (pos, x, y, vx, vy)
    T0, T1 = 12040, 12205
    traj = {}                                   # serial -> {update (the trial's count): (x, y, vx, vy)}
    for s_, (pos, x, y, vx, vy) in ent.items():
        st = (f32(x), f32(y), f32(vx), f32(vy)); tr = {}
        for t in range(pos, T1 + 6):
            if t >= T0 - 6: tr[t] = st
            st = step(*st)
        traj[s_] = tr
    def clear(s_, n, span=5):                   # mid-air and away from the walls from n - span to n + span
        v0 = traj[s_][n][2]
        return all(traj[s_][t][2] == v0 and WL + 11 <= traj[s_][t][0] <= WR - 11 and traj[s_][t][1] >= FLOOR + 6 for t in range(n - span, n + span + 1))
    def where(s_, also=None):
        for n in range(T0, T1):
            if clear(s_, n) and (also is None or (clear(also, n) and traj[also][n][2] == traj[s_][n][2])): return n
        return None
    def put(s_, n, now, before):                # the star's state set before update n: (x, y, vy) and its place one update earlier
        r = lambda v: repr(float(f32(v)))
        e = [f'{n}:P:244:{s_}:{o}:F:{r(now[0])}' for o in X_OFF] + [f'{n}:P:244:{s_}:{PX_OFF}:F:{r(before[0])}']
        e += [f'{n}:P:244:{s_}:{o}:F:{r(now[1])}' for o in Y_OFF] + [f'{n}:P:244:{s_}:{PY_OFF}:F:{r(before[1])}']
        e += [f'{n}:P:244:{s_}:{o}:F:{r(now[3])}' for o in V_OFF]
        return e
    def shifted(st, d): return (f32(st[0] + f32(d)), st[1], st[2], st[3])
    def move(s_, kind, n):
        tr = traj[s_]
        if kind == 'id': return put(s_, n, tr[n], tr[n - 1])
        if kind == 'c+1': return put(s_, n, tr[n - 1], tr[n - 2])
        if kind == 'c-1': return put(s_, n, tr[n + 1], tr[n])
        d = int(kind[1:]); return put(s_, n, shifted(tr[n], d), shifted(tr[n - 1], d))
    sers = sorted(s_ for s_ in ent if where(s_) is not None)
    if pairs:
        out = [(f'{k}.base', [])]; used = set(); got = []
        def free(s_, n, lo, hi):                # in flight, not turning and 3 px from the walls from n + lo to n + hi
            v0 = traj[s_][n][2]
            return all(traj[s_][t][2] == v0 and WL + 3 <= traj[s_][t][0] <= WR - 3 and traj[s_][t][1] >= FLOOR + 6 for t in range(n + lo, n + hi + 1))
        def wide(a_, b_):                       # an update where A's path from 5 behind to 3 ahead can be used, and B is free, same direction
            for n in range(T0 + 2, T1 - 2):
                if free(a_, n, -5, 3) and free(b_, n, -2, 2) and traj[a_][n][2] == traj[b_][n][2]: return n
            return None
        for i in range(len(sers)):              # A's spread over the entries; B the next star that can be set onto A's path
            a_ = sers[(i * 5) % len(sers)]
            if a_ in used: continue
            for b_ in sers:
                if b_ in used or b_ == a_: continue
                n = wide(a_, b_)
                if n is None: continue
                used |= {a_, b_}; got.append((a_, b_, n)); break
            if len(got) >= nstars: break
        for a_, b_, n in got:
            A = traj[a_]; tag = f'{a_}.{b_}'
            on = lambda s_, d: put(s_, n, A[n - d], A[n - d - 1])          # star s_ set onto A's path, d updates behind A
            out.append((f'{k}.pb.{tag}', on(b_, 1)))
            out.append((f'{k}.pd.{tag}', on(a_, -1) + on(b_, 2)))
            out.append((f'{k}.pw.{tag}', on(a_, -2) + on(b_, 3)))
            out.append((f'{k}.pa.{tag}', on(a_, -1) + on(b_, 1)))
            out.append((f'{k}.pl.{tag}', on(b_, 2)))
            out.append((f'{k}.tb.{tag}', on(b_, 0)))
        if got:
            a_, b_, n = got[0]; A = traj[a_]
            out.append((f'{k}.px.{a_}.{b_}', put(a_, n, A[n - 1], A[n - 2]) + put(b_, n, A[n], A[n - 1])))
        sys.stderr.write(f'code {k}: {len(ent)} stars in the pen, {len(sers)} usable, pairs {got}\n')
        for name, pk in out: print(name, ','.join([base] + pk))
        return
    pick = [sers[int(round(i * (len(sers) - 1) / (nstars - 1)))] for i in range(nstars)]
    out = [(f'{k}.base', [])]
    a = pick[0]; out.append((f'{k}.id.{a}', move(a, 'id', where(a))))
    tw = next(((a_, b_, where(a_, b_)) for a_ in sers for b_ in sers if a_ != b_ and where(a_, b_) is not None
               and traj[a_][12200][:2] != traj[b_][12200][:2]), None)
    if tw:
        a_, b_, n = tw; out.append((f'{k}.tw.{a_}.{b_}', put(a_, n, traj[b_][n], traj[b_][n - 1])))
    for s_ in pick:
        for kind in ('c+1', 'c-1', 'x+1', 'x-1', 'x+6', 'x-6'): out.append((f'{k}.{kind}.{s_}', move(s_, kind, where(s_))))
    for i in range(3):
        a_, b_ = pick[i], pick[-1 - i]
        out.append((f'{k}.bal.{a_}.{b_}', move(a_, 'c+1', where(a_)) + move(b_, 'c-1', where(b_))))
    sys.stderr.write(f'code {k}: {len(ent)} stars in the pen, {len(sers)} usable, moved {pick}, twin {tw}\n')
    for name, pk in out: print(name, ','.join([base] + pk))
def release(base, row):
    import os, numpy as np
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from star_pen import step, WL, WR, FLOOR, ENTRY
    f32 = np.float32
    G = [tuple(f32(v) for v in ENTRY)]
    for _ in range(1400): G.append(step(*G[-1]))
    g = lambda n: G[n] if n < 924 else G[462 + n % 462]          # a shaft star's state n updates after its entry
    ent = {}
    for pos, rule, serial, x, y, vx, vy in row['cross']:
        if rule == 3 and pos < 12234 and 212 < x / 16 < 215 and serial not in ent and abs(x - 3404.1) < 0.01 and vx == -1: ent[serial] = pos
    last = max(ent.values())
    def ok(n, d=0):                              # in flight, away from walls and floor, for three updates either side
        v0 = g(n)[2]
        return n >= 60 and all(g(t)[2] == v0 and WL + 4 <= float(g(t)[0]) + min(d, 0) and float(g(t)[0]) + max(d, 0) <= WR - 4 and g(t)[1] >= FLOOR + 6 for t in range(n - 3, n + 4))
    def one(s_, late, d, lo, hi):
        e = ent[s_]
        for n in range(lo, hi):
            if ok(n - e) and ok(n - e - late, d) and g(n - e)[2] == g(n - e - late)[2]:
                a, b = g(n - e - late), g(n - e - late - 1)
                r = lambda v: repr(float(f32(v)))
                return ([f'{n}:P:244:{s_}:{o}:F:{r(a[0] + f32(d))}' for o in X_OFF] + [f'{n}:P:244:{s_}:{PX_OFF}:F:{r(b[0] + f32(d))}']
                        + [f'{n}:P:244:{s_}:{o}:F:{r(a[1])}' for o in Y_OFF] + [f'{n}:P:244:{s_}:{PY_OFF}:F:{r(b[1])}']
                        + [f'{n}:P:244:{s_}:{o}:F:{r(a[3])}' for o in V_OFF])
        return None
    print('0.base', base)
    seen = set(); lates = []
    while len(seen) < 462 and len(lates) < 60:      # the clock shifts that show the most phases not yet seen
        best = max((l for l in range(462) if l not in lates and not 17 < l % 66 < 49),      # (a star is not turned round)
                   key=lambda l: len({(ent[s_] + l) % 462 for s_ in ent} - seen))
        lates.append(best); seen |= {(ent[s_] + best) % 462 for s_ in ent}
    n = 0
    for late in lates:
        pk = [x for s_ in sorted(ent) for x in (one(s_, late, 0, 12040, 12205) or [])]; n += len(pk) // 8
        print(f'0.r{late}', ','.join([base] + pk))
    for d in (1, 2, 3, 4, 5):
        for late in (0, 73, 146, 210, 276, 396):
            pk = [x for s_ in sorted(ent) for x in (one(s_, late, d, last + 120, last + 320) or [])]
            print(f'0.r{late}.d{d}', ','.join([base] + pk))
    sys.stderr.write(f'{len(ent)} shaft stars (entries {min(ent.values())}..{last}), {len(lates)} clock shifts showing {len(seen)} of 462 phases, {n} stars set\n')
def main():
    mode, path, names = sys.argv[1], sys.argv[2], sys.argv[3].split(',')
    cs = codes(path)
    if mode == 'release':
        import json
        rows = {}
        for l in open(sys.argv[4]):
            r = json.loads(l); rows[r['name']] = r
        release(cs[names[0]].strip(), rows['2.base' if '2.base' in rows and len(sys.argv) > 5 else '0.base']); return
    if mode in ('moves', 'pairs'):
        import json
        rows = {}
        for l in open(sys.argv[4]):
            r = json.loads(l); rows[r['name']] = r
        for k, nm in enumerate(names): moves(k, cs[nm].strip(), rows[f'{k}.base'], int(sys.argv[5]) if len(sys.argv) > 5 else 6, mode == 'pairs')
        return
    for k, nm in enumerate(names):
        base = cs[nm].strip()
        out = [(f'{k}.base', [])]
        if mode == 'seesaw':
            for t in S_TIMES:
                for d in S_DELTAS: out.append((f'{k}.s{t}.{d}', [f'{t}:P:24:0:840:f:{d}']))
            for t in A_TIMES:
                for d in A_DELTAS: out.append((f'{k}.a{t}.{d}', [f'{t}:P:24:0:844:i:{d}', f'{t}:P:24:0:848:i:{d}']))
        else:
            for ser in sys.argv[4].split(','):
                for t in Y_TIMES:
                    for d in ('4', '-4'):
                        out.append((f'{k}.y{t}.{ser}.{d}', [f'{t}:P:244:{ser}:{o}:f:{d}' for o in ('234', '308', '314')]))
        for name, pk in out: print(name, ','.join([base] + pk))
main()

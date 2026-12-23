#!/usr/bin/env python3
"""RRB-LMG-Q4G: full-length trials (all 60 drops) against the stored times, by the slow variables of the machine.

A full-length trial line (trials.sh with 28,100 ticks, SNAP=162:12300:50:356, CROSS with 95:x:3504 as rule 4; see
warp_codes.md, "State of the batches") has every Goomba's passing of x 219 and of x 232.5, the 60 drops, the kills,
the pen entries and the Dry Bones every 50 updates. From those, per code: the stars in the pen, the blaster's state
(a name "K.<code>" or "B.<code>" was run from the blaster-off base), each drop's offset, each Goomba's travel from x 219 to x 232.5
less 95 (the stretch, as stages.py has it), and the Dry Bones' distance from the pivot (r) through the run.

Usage (repo root): .venv/bin/python -I levels/RRB-LMG-Q4G/full_fit.py <command> <trials.jsonl>...
  codes     one line per code: stars, blaster, drops in the window (14..17) of the 60, the longest run of them from
            drop 1, mean stretch of the targets, sd of (stretch - required), correlation with the required times,
            when the Dry Bones is first at the far end (r >= 5.8)
  classes   the same, averaged by blaster state and stars in the pen (bands of three)
  drops     per drop 1..60: codes in the window / codes, median offset, by blaster state and star band
  curve     mean stretch by the lift's phase, per class, against the required curve (lift_db.py)
  far       per class: how many codes have the Dry Bones at the far end by drop 1, 3, 6, 10, 20, 40, 60
  state     per drop 1..60: codes in the window / codes and the median offset by where the Dry Bones is when the
            target passes x 219 (near: r < 3.9, mid: 3.9..5.8, far: 5.8 or more), all codes together
  like      the stored times' likelihood by class and by the Dry Bones' place: every crossing of every code goes
            into a cell (class, place, lift phase in eight bins); a stored time's chance in a cell is the share of the
            cell's stretches within the window of it (-1..+2), smoothed.  Printed: per class, the log-likelihood of
            the 60 times with the place fixed (near, mid, far) and with the best place at each drop (changes cost
            LIKE_SWITCH log-units each, default 1.5), and that best history; then the same per drop
"""
import os, sys, json, math, statistics
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, 'tools'); sys.path.insert(0, HERE)
import numpy as np
import warp_code as W
import stages  # noqa: E402

LIFT0, LIFT, NB = 12393, 426, 8
HITS = stages.HITS
# the target Goomba of each drop is fired at a fixed update (the same in every run; stages.required on any full run)
FIRED = [12515, 12785, 13060, 13359, 13657, 13956, 14231, 14530, 14829, 15104]   # the first ten; the rest from REQ below
REQ = [178, 161, 198, 199, 162, 199, 193, 155, 214, 174, 176, 195, 190, 178, 196, 160, 175, 208, 183, 195, 175, 198, 178,
       201, 207, 184, 170, 230, 184, 159, 198, 186, 168, 193, 189, 174, 194, 189, 183, 178, 200, 173, 165, 210, 171, 176,
       195, 185, 172, 210, 181, 164, 212, 182, 169, 192, 196, 192, 199, 191]
# required arrival at x 232.5: the icicle leaves at hit + 42 (a trial's label is one more), a kill at offset 15
NEED = [h + 42 + 15 for h in HITS]                       # plain-run updates
T219 = [n - 95 - r for n, r in zip(NEED, REQ)]           # the update the target passes x 219 (fired + 23), plain


def radius(x, y): return math.hypot(x / 16 - 218.5, y / 16 - 3.5)


def load(paths):
    out = []
    for p in paths:
        for l in open(p):
            o = json.loads(l)
            if 'fail' in o: continue
            sc, pen = W.score_line(o)
            t219 = {}; t232 = {}
            for pos, rule, serial, x, y, vx, vy in o.get('cross', []):
                if rule == 4: t219.setdefault(serial, pos)
                elif rule == 0: t232.setdefault(serial, pos)
            # targets: the Goomba passing x 219 at the fixed update (trial labels are one more than a plain run's)
            st = []
            for k in range(60):                      # the Goomba passing x 219 nearest the fixed update, within 8
                c = sorted((abs(t - T219[k] - 1), s) for s, t in t219.items() if abs(t - T219[k] - 1) <= 8)
                s = c[0][1] if c else None
                st.append(float(t232[s] - (T219[k] + 1) - 95) if s is not None and s in t232 else float('nan'))
            r = {pos: radius(x, y) for pos, serial, prof, x, y in o.get('snap', []) if prof == 162}
            out.append(dict(name=o['name'], off=o['name'].startswith(('K.', 'B.')), n=len(pen), drops=sc, stretch=np.array(st), r=r,
                            end=o.get('end', 0), goombas=len(t232)))
    return out


def far_at(t):
    return next((p for p in sorted(t['r']) if t['r'][p] >= 5.8), None)


def r_at(t, pos):
    k = [p for p in t['r'] if p <= pos]
    return t['r'][max(k)] if k else float('nan')


def stats(t):
    offs = [d[2] for d in t['drops']]
    win = [o is not None and 14 <= o <= 17 for o in offs]
    lead = next((i for i, w in enumerate(win) if not w), len(win))
    s = t['stretch'][:len(offs)]; rq = np.array(REQ[:len(s)], float); ok = ~np.isnan(s)
    d = s[ok] - rq[ok]
    return dict(nd=len(offs), win=sum(win), lead=lead, mean=float(np.mean(s[ok])) if ok.any() else float('nan'),
                sd=float(d.std()) if ok.sum() > 2 else float('nan'),
                corr=float(np.corrcoef(s[ok], rq[ok])[0, 1]) if ok.sum() > 2 else float('nan'), far=far_at(t), nok=int(ok.sum()))


def band(n): return 3 * ((n - 1) // 3) + 1          # 28..30 -> 28, 31..33 -> 31


def classes(data):
    c = {}
    for t in data: c.setdefault((t['off'], band(t['n'])), []).append(t)
    return sorted(c.items())


def cname(k): return f"{'off  ' if k[0] else 'stand'} {k[1]:2d}..{k[1] + 2:2d}"


def cmd_codes(data):
    print('code, stars, blaster, drops in the window / drops, in a row from drop 1, mean target stretch (required 186.0), sd of stretch - required, correlation, Dry Bones far from')
    for t in sorted(data, key=lambda t: (t['off'], t['n'], t['name'])):
        s = stats(t)
        print(f"{t['name']:24s} {t['n']:2d} {'off  ' if t['off'] else 'stand'} {s['win']:2d}/{s['nd']:2d} {s['lead']:2d}  {s['mean']:6.1f} {s['sd']:5.1f} {s['corr']:+.2f}  {s['far'] if s['far'] else '-'}")


def cmd_classes(data):
    print('class: codes; drops in the window per code (mean, most); mean target stretch (required 186.0); sd of stretch - required; correlation with the required times; Dry Bones far by drop 3 / 10 / 60')
    for k, g in classes(data):
        S = [stats(t) for t in g]
        far = [sum(1 for s in S if s['far'] and s['far'] <= lim) for lim in (13361, 15400, 30100)]
        print(f"  {cname(k)}: {len(g):3d} codes  {np.mean([s['win'] for s in S]):5.2f} (most {max(s['win'] for s in S)}) of {S[0]['nd']}   "
              f"{np.nanmean([s['mean'] for s in S]):6.1f}  {np.nanmean([s['sd'] for s in S]):5.1f}  {np.nanmean([s['corr'] for s in S]):+.2f}   far {far[0]}/{far[1]}/{far[2]}")


def cmd_drops(data):
    C = classes(data)
    print('drop | ' + ' | '.join(f'{cname(k):>13s}' for k, g in C))
    nd = max(len(t['drops']) for t in data)
    for d in range(nd):
        cells = []
        for k, g in C:
            v = [t['drops'][d][2] for t in g if len(t['drops']) > d and t['drops'][d][2] is not None]
            cells.append(f'{sum(14 <= q <= 17 for q in v):2d}/{len(v):2d} {statistics.median(v):+4.0f}' if v else '      .     ')
        print(f' {d + 1:3d} | ' + ' | '.join(f'{c:>13s}' for c in cells))


def cmd_curve(data):
    ph = [(t - LIFT0) % LIFT for t in T219]
    def cur(P, T):
        return [np.nanmean([t for p, t in zip(P, T) if b * LIFT / NB <= p < (b + 1) * LIFT / NB and not np.isnan(t)] or [np.nan]) for b in range(NB)]
    print(f'{"lift phase from":22s}' + ' '.join(f'{int(b * LIFT / NB):6d}' for b in range(NB)) + '    mean   rms difference from required')
    rq = cur(ph, REQ)
    print(f'{"required":22s}' + ' '.join(f'{m:6.1f}' for m in rq) + f'  {np.mean(REQ):6.1f}')
    for k, g in classes(data):
        for name, sel in (('', None), (' near', False), (' far', True)):
            P = []; T = []
            for t in g:
                for i in range(min(60, len(t['stretch']))):
                    if np.isnan(t['stretch'][i]): continue
                    isfar = r_at(t, T219[i]) >= 4.8
                    if sel is None or sel == isfar: P.append(ph[i]); T.append(t['stretch'][i])
            if len(T) < 40: continue
            c = cur(P, T)
            print(f'{cname(k) + name + " (" + str(len(T)) + ")":22s}' + ' '.join(f'{m:6.1f}' for m in c) + f'  {np.mean(T):6.1f}  {np.sqrt(np.nanmean((np.array(c) - np.array(rq)) ** 2)):5.1f}')


def cmd_far(data):
    lims = [(1, 12796), (3, 13361), (6, 14258), (10, 15400), (20, 18350), (40, 24160), (60, 30100)]
    print('class: codes; Dry Bones at the far end (r >= 5.8) by drop ' + ', '.join(str(d) for d, _ in lims))
    for k, g in classes(data):
        f = [far_at(t) for t in g]
        print(f'  {cname(k)}: {len(g):3d}  ' + ' '.join(f'{sum(1 for q in f if q and q <= lim):3d}' for _, lim in lims))


PLACES = ('near', 'mid', 'far')


def place(r): return 0 if not r >= 3.9 else 1 if r < 5.8 else 2


def cmd_state(data):
    print('drop (required stretch, lift phase) | in the window / codes, median offset: Dry Bones near | mid | far')
    for d in range(60):
        cells = []
        for pl in range(3):
            v = [t['drops'][d][2] for t in data if len(t['drops']) > d and t['drops'][d][2] is not None and place(r_at(t, T219[d])) == pl]
            cells.append(f'{sum(14 <= q <= 17 for q in v):3d}/{len(v):3d} {statistics.median(v):+4.0f}' if v else '      .     ')
        print(f' {d + 1:3d} ({REQ[d]:3d}, {(T219[d] - LIFT0) % LIFT:3d}) | ' + ' | '.join(f'{c:>13s}' for c in cells))


def cmd_like(data, wide=None):
    sw = float(os.environ.get('LIKE_SWITCH', '1.5'))
    ph = [int(((t - LIFT0) % LIFT) * NB / LIFT) for t in T219]
    groups = classes(data) + [((None, 0), data)]
    print(f'log-likelihood of the 60 stored times (chance of the window at each drop; blind chance is {60 * math.log(4 / 149.5):.1f}, one in 12 a drop is {60 * math.log(1 / 12):.1f})')
    print('class: codes | Dry Bones near, mid, far throughout | best place drop by drop | that history (n near, m mid, F far)')
    table = {}
    for k, g in groups:
        cell = {}
        for t in g:
            for i in range(min(60, len(t['stretch']))):
                if not np.isnan(t['stretch'][i]): cell.setdefault((place(r_at(t, T219[i])), ph[i]), []).append(t['stretch'][i])
        def chance(i, pl):
            v = np.array(cell.get((pl, ph[i]), []))
            if len(v) < 8: return None
            hit = np.sum((v >= REQ[i] - 1) & (v <= REQ[i] + 2))          # the window: offsets 14..17
            return (hit + 0.5) / (len(v) + 6.0)                           # smoothed towards one in 12
        L = [[chance(i, pl) for pl in range(3)] for i in range(60)]
        fixed = [sum(math.log(L[i][pl]) for i in range(60)) if all(L[i][pl] for i in range(60)) else None for pl in range(3)]
        # the best history: Viterbi over the three places, sw log-units a change; a cell too thin counts as one in 30
        lg = [[math.log(q) if q else math.log(1 / 30) for q in row] for row in L]
        best = [lg[0][:]]; back = []
        for i in range(1, 60):
            row = []; bk = []
            for pl in range(3):
                c = [best[-1][q] - (sw if q != pl else 0) for q in range(3)]; j = int(np.argmax(c)); row.append(c[j] + lg[i][pl]); bk.append(j)
            best.append(row); back.append(bk)
        j = int(np.argmax(best[-1])); path = [j]
        for bk in reversed(back): j = bk[j]; path.append(j)
        path.reverse()
        name = 'all codes        ' if k[0] is None else cname(k)
        print(f"  {name}: {len(g):3d} | " + ' '.join(f'{f:7.1f}' if f is not None else '      .' for f in fixed) + f" | {max(best[-1]):7.1f} | " + ''.join('nmF'[q] for q in path))
        table[k] = (lg, path)
    if os.environ.get('LIKE_LOO'):
        # the yardstick: each code's own 60 stretches scored the same way against the rest of its class (its real
        # Dry Bones history, no smoothing of the history), and the stored times scored with the place left out
        print('yardstick: a member code scored against the rest of its class (place as it was) | the stored times, place left out')
        for k, g in groups:
            if len(g) < 4: continue
            def cells(members, by_place=True):
                c = {}
                for t in members:
                    for i in range(min(60, len(t['stretch']))):
                        if not np.isnan(t['stretch'][i]): c.setdefault((place(r_at(t, T219[i])) if by_place else 0, ph[i]), []).append(t['stretch'][i])
                return c
            def score(c, want, places):
                tot = 0.0
                for i in range(60):
                    if want[i] is None or np.isnan(want[i]): tot += math.log(1 / 12); continue
                    v = np.array(c.get((places[i], ph[i]), []))
                    if len(v) < 8: tot += math.log(1 / 30); continue
                    tot += math.log((np.sum((v >= want[i] - 1) & (v <= want[i] + 2)) + 0.5) / (len(v) + 6.0))
                return tot
            own = []; flat = []
            for t in g:
                rest = [u for u in g if u is not t]
                want = [t['stretch'][i] if i < len(t['stretch']) else None for i in range(60)]
                own.append(score(cells(rest), want, [place(r_at(t, T219[i])) for i in range(60)]))
                flat.append(score(cells(rest, False), want, [0] * 60))
            req_flat = score(cells(g, False), REQ, [0] * 60)
            name = 'all codes        ' if k[0] is None else cname(k)
            print(f"  {name}: {len(g):3d} | members {np.mean(own):7.1f} (sd {np.std(own):4.1f}, {min(own):.0f}..{max(own):.0f}) | place left out: members {np.mean(flat):7.1f} (sd {np.std(flat):4.1f}, {min(flat):.0f}..{max(flat):.0f}), stored times {req_flat:7.1f}")
    if os.environ.get('LIKE_DROPS'):
        print('per drop, all codes: chance of the window with the Dry Bones near, mid, far (cells of fewer than 8 crossings left out)')
        lg, path = table[(None, 0)]
        for i in range(60): print(f' {i + 1:3d} ({REQ[i]:3d}, phase bin {ph[i]}) ' + ' '.join(f'{math.exp(q):5.2f}' for q in lg[i]) + '  ' + 'nmF'[path[i]])


if __name__ == '__main__':
    a = sys.argv[1:]
    if len(a) < 2: raise SystemExit(__doc__)
    D = load(a[1:])
    {'codes': cmd_codes, 'classes': cmd_classes, 'drops': cmd_drops, 'curve': cmd_curve, 'far': cmd_far, 'state': cmd_state, 'like': cmd_like}[a[0]](D)

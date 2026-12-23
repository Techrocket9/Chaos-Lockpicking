#!/usr/bin/env python3
"""RRB-LMG-Q4G: what stars do to the seesaw's angle and to the Goombas' stretch times, measured from runs
(star_effects.md).

Usage (repo root, .venv/bin/python -I levels/RRB-LMG-Q4G/star_effects.py ...); <run> is a run folder with live.bin
(LOCK_LIVE_OUT, from 1900) and, for the angle, mem.bin (LOCK_MEM_OUT with LOCK_MEM_IDS including 24):
  stars <run>...                each star: release, pen entry (x 212.49..214.51, y 13.0..15.54), pen phase (mod 462),
                                and its position and velocity at 12,233
  add <zero> <X> <Y> <XY>       additivity: angle differences against the zero run by window, and per Goomba the
                                stretch-time differences dX, dY, dXY and the residual dXY - dX - dY
  pair <A> <B>                  how two runs separate: angle difference by window, stretch times per Goomba
  kills <run>...                Goomba deaths (die.txt, profile 95) with drop, Goomba, offset and the last updates;
                                then the offsets (Goomba reaches x 232.5 minus icicle leaves y 12) seen over all runs
  near <run>...                 every passing at offset 8..24: Goomba relative to the icicle on the fall's last updates
The angle is the seesaw's +0x844 (binary angle; degrees here, + = left arm down). A stretch time is the updates a
Goomba takes from x 219 to x 225 (stages.py). Goombas are numbered from 0 in firing order.
A run can be given as "<live run>,<mem run>" when the two logs are in different folders of the same input (cell1,mem0
and stars3,mem3: the mem runs stop at 14,000).
"""
import os, sys, struct, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, 'tools'); sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, '..', '3V8-C74-BMF'))
import numpy as np
import read_live, stages, memtrace  # noqa: E402

PEN = (212.49, 214.51, 13.0, 15.54)
WIN = [(12230, 12280)] + [(a, a + 20) for a in range(12280, 12600, 20)] + [(a, a + 100) for a in range(12600, 14000, 100)] + \
      [(a, a + 500) for a in range(14000, 30000, 500)]


def deg(u): u = int(u) & 0xffffffff; return (u - (1 << 32) if u & 0x80000000 else u) * 360.0 / 2 ** 32


def angles(run):
    """{update: angle in degrees} from mem.bin (the seesaw's record of each update)."""
    A = memtrace.load(os.path.join(mem_dir(run), 'mem.bin'))
    S = [a for a in A.values() if a.prof == 24][0]
    u = S.u32(0x844).astype(np.int64); u[u >= 2 ** 31] -= 2 ** 32
    return {S.first + i: v * 360.0 / 2 ** 32 for i, v in enumerate(u)}


def name_of(run): return '+'.join(os.path.basename(r.rstrip('/')) for r in dict.fromkeys(run.split(',')))
def live_dir(run): return run.split(',')[0]
def mem_dir(run): return run.split(',')[-1]


def stars(run):
    st = {}
    for pos, px, py, c, a in read_live.records(os.path.join(live_dir(run), 'live.bin')):
        for r in a:
            if r['prof'] != 244: continue
            s = int(r['serial']); x = float(r['x']) / 16; y = float(r['y']) / 16
            e = st.setdefault(s, dict(rel=pos, x0=x, y0=y, pen=None, at=None))
            if e['pen'] is None and PEN[0] <= x <= PEN[1] and PEN[2] <= y <= PEN[3]: e['pen'] = pos
            if pos == 12233: e['at'] = (float(r['x']), float(r['y']), float(r['vx']), float(r['vy']))
    return st


def stretch(run):
    rows, _ = stages.load(live_dir(run))
    return [(r[2] - r[1]) if r[1] is not None and r[2] is not None else None for r in rows], rows


def window_stats(series, lo, hi):
    v = [series[t] for t in range(lo, hi) if t in series]
    return (np.mean(np.abs(v)), np.max(np.abs(v))) if v else (None, None)


def cmd_stars(runs):
    for run in runs:
        print(name_of(run))
        for s, e in sorted(stars(run).items(), key=lambda q: (q[1]['rel'], q[1]['x0'])):
            at = e['at']; ats = f"({at[0]/16:.4f}, {at[1]/16:.4f}) v ({at[2]}, {at[3]})" if at else 'not seen at 12233'
            pen = e['pen']
            print(f"  serial {s:4d} block ({e['x0'] - 0.5:.0f},{e['y0']:.0f}) released {e['rel']} pen {pen} "
                  f"(journey {pen - e['rel'] if pen else '-'}, phase {pen % 462 if pen else '-'}) at 12233 {ats}")


def cmd_add(z, x, y, xy):
    names = [name_of(r) for r in (z, x, y, xy)]
    print('runs: zero %s, X %s, Y %s, X+Y %s' % tuple(names))
    th = [angles(r) for r in (z, x, y, xy)]
    common = sorted(set(th[0]) & set(th[1]) & set(th[2]) & set(th[3]))
    print(f'angle (degrees), updates {common[0]}..{common[-1]} common to all four dumps')
    dX = {t: th[1][t] - th[0][t] for t in common}; dY = {t: th[2][t] - th[0][t] for t in common}
    dXY = {t: th[3][t] - th[0][t] for t in common}; res = {t: dXY[t] - dX[t] - dY[t] for t in common}
    first = {k: next((t for t in common if abs(v[t]) > 0), None) for k, v in (('X', dX), ('Y', dY), ('X+Y', dXY))}
    print('  first update with a difference from zero stars:', first)
    for thr in (1e-4, 1e-3, 0.01, 0.1, 1.0):
        t = next((t for t in common if abs(res[t]) > thr), None)
        print(f'  first update with |dXY - dX - dY| > {thr:g} deg: {t}' + (f' (there dX {dX[t]:+.5f} dY {dY[t]:+.5f} dXY {dXY[t]:+.5f})' if t else ''))
    print('  window        mean|dX|  mean|dY| mean|dXY|  mean|res|  max|res|  mean|res|/mean|dXY|')
    for lo, hi in WIN:
        if lo > common[-1]: break
        a = [window_stats(v, lo, hi) for v in (dX, dY, dXY, res)]
        if a[0][0] is None: continue
        rel = a[3][0] / a[2][0] if a[2][0] else float('nan')
        print(f'  {lo:5d}..{hi - 1:5d} {a[0][0]:9.4f} {a[1][0]:9.4f} {a[2][0]:9.4f} {a[3][0]:10.5f} {a[3][1]:9.4f}  {rel:6.3f}')
    s = [stretch(r)[0] for r in (z, x, y, xy)]
    print('stretch times (x 219 -> 225), per Goomba: zero, dX, dY, dXY, residual dXY - dX - dY')
    n = min(len(v) for v in s); line = []
    for j in range(n):
        if None in (s[0][j], s[1][j], s[2][j], s[3][j]): continue
        a, b, c, d = s[0][j], s[1][j] - s[0][j], s[2][j] - s[0][j], s[3][j] - s[0][j]
        line.append((j, a, b, c, d, d - b - c))
    for q in line[:24]: print('  Goomba %3d: %3d  %+4d %+4d %+4d  res %+4d' % q)
    r = np.array([q[5] for q in line])
    for a0, a1 in ((0, 4), (4, 8), (8, 16), (16, 40), (40, 120)):
        m = r[[a0 <= q[0] < a1 for q in line]]
        if len(m): print(f'  Goombas {a0}..{a1 - 1}: residual 0 for {np.sum(m == 0)} of {len(m)}, |residual| <= 2 for {np.sum(np.abs(m) <= 2)}, mean |residual| {np.mean(np.abs(m)):.1f}')


def cmd_pair(a, b):
    na, nb = name_of(a), name_of(b)
    print(f'runs: A {na}, B {nb}')
    if os.path.exists(os.path.join(mem_dir(a), 'mem.bin')) and os.path.exists(os.path.join(mem_dir(b), 'mem.bin')):
        ta, tb = angles(a), angles(b); common = sorted(set(ta) & set(tb))
        d = {t: ta[t] - tb[t] for t in common}
        f = next((t for t in common if d[t] != 0), None)
        print(f'  angle: first update that differs {f}')
        for thr in (1e-3, 0.01, 0.1, 1.0, 10.0):
            t = next((t for t in common if abs(d[t]) > thr), None); print(f'  first |A - B| > {thr:g} deg: {t}')
        print('  window       mean|A-B|  max|A-B|   (deg)')
        for lo, hi in WIN:
            m = window_stats(d, lo, hi)
            if m[0] is not None: print(f'  {lo:5d}..{hi - 1:5d} {m[0]:9.4f} {m[1]:9.4f}')
    sa, ra = stretch(a); sb, rb = stretch(b)
    print('  stretch times per Goomba (A, B, A - B):')
    n = min(len(sa), len(sb)); diffs = []
    for j in range(n):
        if sa[j] is None or sb[j] is None: continue
        diffs.append((j, sa[j], sb[j], sa[j] - sb[j]))
    for q in diffs[:24]: print('   Goomba %3d: %3d %3d  %+4d' % q)
    fd = next((q for q in diffs if q[3]), None); print('  first Goomba whose stretch differs:', fd)
    dd = np.array([q[3] for q in diffs])
    for a0, a1 in ((0, 8), (8, 20), (20, 40), (40, 80), (80, 120)):
        m = dd[[a0 <= q[0] < a1 for q in diffs]]
        if len(m): print(f'  Goombas {a0}..{a1 - 1}: equal {np.sum(m == 0)} of {len(m)}, mean |A - B| {np.mean(np.abs(m)):.1f}, max {np.max(np.abs(m))}')


def track(run):
    """Goombas {serial: [(pos, x, y, vx, vy)]}, icicles at the drop column {serial: [...]}, from 12,230."""
    g = collections.defaultdict(list); ice = collections.defaultdict(list)
    for pos, px, py, c, a in read_live.records(os.path.join(live_dir(run), 'live.bin')):
        if pos < 12230: continue
        for r in a:
            p = int(r['prof']); q = (pos, float(r['x']) / 16, float(r['y']) / 16, float(r['vx']) / 16, float(r['vy']) / 16)
            if p == 95: g[int(r['serial'])].append(q)
            elif p == 47 and abs(q[1] - 232.5) < 0.6: ice[int(r['serial'])].append(q)
    return g, ice


def drops(ice):
    """[(update the icicle first is below y 12, serial)] in time order"""
    out = []
    for s, t in ice.items():
        for i in range(1, len(t)):
            if t[i - 1][2] >= 12.0 and t[i][2] < 12.0: out.append((t[i][0], s))
    return sorted(out)


def reach(t, x=232.5):
    """the first update a Goomba's x is >= x; None if never (then estimated from its last two updates, as a float)"""
    for q in t:
        if q[1] >= x: return q[0], False
    if len(t) >= 2 and t[-1][1] > t[-2][1]:
        return t[-1][0] + (x - t[-1][1]) / (t[-1][1] - t[-2][1]), True
    return None, True


def knocks(g):
    """{serial: update} for each Goomba knocked by the icicle: the update its vy first is > 0.2 tile at x > 230 (the
    defeated hop, v (0.0938, 0.2285) tile/update, after which it falls through the floor and leaves the level).
    The enemy death hook (LOCK_DIE_OUT) does not see this kill."""
    out = {}
    for s, t in g.items():
        q = next((q for q in t if q[4] > 0.2 and q[1] > 230), None)
        if q: out[s] = q[0]
    return out


def passings(run):
    """[(run name, drop k (1-based), icicle leave update, Goomba index, offset, estimated?, knocked at or None, g, ice)]
    for every Goomba and drop with offset -40..60"""
    g, ice = track(run); dr = drops(ice); order = sorted(g, key=lambda s: g[s][0][0]); kn = knocks(g); out = []
    for k, (t0, si) in enumerate(dr):
        for j, s in enumerate(order):
            r, est = reach(g[s])
            if r is None or not -40 <= r - t0 <= 60: continue
            out.append((name_of(run), k + 1, t0, j, r - t0, est, kn.get(s), g[s], ice[si]))
    return out, g, kn, dr, order


def cmd_kills(runs):
    seen = collections.Counter(); killed = collections.Counter(); kill_list = []
    for run in runs:
        ps, g, kn, dr, order = passings(run)
        die = 0; p = os.path.join(live_dir(run), 'die.txt')
        for l in open(p) if os.path.exists(p) else []:
            if int(l.split()[2]) == 95: die += 1
        print(f'{name_of(run)}: {len(order)} Goombas, {len(dr)} drops, {len(kn)} Goombas knocked by the icicle '
              f'({die} Goomba lines in die.txt)')
        for name, k, t0, j, off, est, kt, gt, it in ps:
            key = round(off) if not est else round(off, 1)
            (killed if kt else seen)[key] += 1
            if not kt: continue
            kill_list.append(off)
            print(f'  kill at {kt}: drop {k} (icicle leaves {t0}), Goomba {j}, offset {off}')
            gq = {q[0]: q for q in gt}; iq = {q[0]: q for q in it}
            fmt = lambda q: f'({q[1]:.4f}, {q[2]:.4f}) v ({q[3]:+.4f}, {q[4]:+.4f})' if q else '-'
            for t in range(kt - 3, kt + 1):
                print(f'    {t}: Goomba {fmt(gq.get(t))}  icicle {fmt(iq.get(t))}')
    print('offsets (Goomba reaches x 232.5 minus icicle leaves y 12), -40..60, over all runs: offset: passings without a kill [kills]')
    for o in sorted(set(seen) | set(killed), key=float):
        print(f'  {o}: {seen[o]}' + (f'  [{killed[o]} killed]' if killed[o] else ''))
    miss = [o for o in range(-10, 41) if seen[o] == 0 and killed[o] == 0]
    print('integer offsets in -10..40 that never occurred:', miss)
    print('kills by offset:', sorted(collections.Counter(kill_list).items()))


def cmd_near(runs):
    """Every passing with offset 12..18: the Goomba's place relative to the icicle on the fall's last updates
    (dx = Goomba x - icicle x, dy = icicle y - Goomba y, both feet, tiles; the Goomba's position of the update before,
    which is what its update starts from), and the update it was knocked, if it was."""
    print('run       drop Goomba offset | t - leave: dx, dy(Goomba of t - 1, icicle of t) for t = leave + 16 .. 20 | knocked at leave +')
    for run in runs:
        ps = passings(run)[0]
        for name, k, t0, j, off, est, kt, gt, it in ps:
            if not 12 <= off <= 18: continue
            gq = {q[0]: q for q in gt}; iq = {q[0]: q for q in it}; cells = []
            for t in range(t0 + 16, t0 + 21):
                if t - 1 in gq and t in iq: cells.append(f'{gq[t - 1][1] - iq[t][1]:.4f},{iq[t][2] - gq[t - 1][2]:.4f}')
                else: cells.append('-')
            print(f'{name:9s} {k:4d} {j:6d} {off:6}{"e" if est else " "}| ' + ' '.join(cells) + (f' | {kt - t0}' if kt else ' |'))


if __name__ == '__main__':
    c, args = sys.argv[1], sys.argv[2:]
    {'stars': lambda: cmd_stars(args), 'add': lambda: cmd_add(*args), 'pair': lambda: cmd_pair(*args),
     'kills': lambda: cmd_kills(args), 'near': lambda: cmd_near(args)}[c]()

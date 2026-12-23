#!/usr/bin/env python3
"""RRB-LMG-Q4G: the output machine with many stars (many_stars.md).

Usage (repo root, .venv/bin/python -I levels/RRB-LMG-Q4G/many_stars.py ...); <run> is a run folder with live.bin
(LOCK_LIVE_OUT from 1900, LOCK_LIVE_IDS=95,47,162,244) and mem.bin (LOCK_MEM_OUT, LOCK_MEM_IDS=24,
LOCK_MEM_LIST=24:6f0), as made by the command in many_stars.md; "<live run>,<mem run>" as in star_effects.py.
  pads                      write the inputs of many_stars.md into levels/RRB-LMG-Q4G/ (stars16*.pad, stars32*.pad)
  stars <run>...            every star: block, release (first update seen), pen entry, journey, pen phase (mod 462),
                            whether it is in the pen at 12,233 and still alive at the end; then the journey time of each
                            block over all runs given (is it a function of the block alone?)
  seesaw <run>...           from 12,234: the angle's range, histogram, share of updates at rest (speed 0) and at either
                            limit (+-45 degrees), and every star landing on the arm (rider list) or elsewhere
  goombas <run>...          Goombas fired, drops, the four stages of each Goomba's trip, stretch statistics (all, the
                            odd ones = targets, Goombas 0 and 1, lag-1 correlation of the targets), the targets'
                            stretch minus the required one, kills and their offsets
  pair <A> <B>              how two runs separate: first update the seesaw angles differ, by 0.1, 1, 10 degrees; mean
                            |difference| per 500 updates; stretch difference per Goomba; identical Goombas and drops
  table                     the pair numbers for the few-star pairs of star_effects.md and the many-star pairs here,
                            one line each
Angles are the seesaw's +0x844 in degrees (+ = left arm down). Goombas are numbered from 0 in firing order.
"""
import os, sys, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, 'tools'); sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, '..', '3V8-C74-BMF'))
import numpy as np
import read_live, stages, star_effects as se, memtrace  # noqa: E402

RUNS = 'extracted/levels/RRB-LMG-Q4G/runs'
END = 31500
LIM = 0x20000000                     # +-45 degrees, the seesaw's clamp


# ---- the inputs ---------------------------------------------------------------------------------------------------
def _reps(n, skip=()):
    """n times: jump (one update of A) while walking right, then 8 updates of RIGHT: one ?-block every 9 updates."""
    out = []
    for i in range(n): out += [(9, 'RIGHT')] if i in skip else [(1, 'RIGHT A'), (8, 'RIGHT')]
    return out


def _total(s): return sum(c for c, _ in s)


def _until(s, t, b):
    n = t - _total(s); assert n >= 0, (t, _total(s))
    if n: s.append((n, b))
    return s


def build(row15=True, t17=2210, dep=2284, t15=2932, skip15=()):
    """The pad as a list of (count, buttons).
    Row 17 (blocks of row 18): Mario rests at x 218.8 by ~1,980; from 1,990 he walks right and jumps every 9 updates,
    which hits (218..226, 18), crosses the vine at x 227 without jumping, and hits (228..233, 18); (234, 18) is hit by a
    standing jump at the wall at update t17. He leaves the wall at dep (to keep the springs, period 256, where they
    were on the walk of star_effects.md, dep must be 2,284 + a multiple of 256) and walks left off x 217.6 to row 15.
    Row 15 (blocks of row 16), only with row15: walking right from dep + 398 with the same jumps hits (218..226, 16),
    crosses the vine at 227, hits (228..233, 16), lets go after the last jump and stops at x 234.84; a standing jump at
    t15 + (dep - 2,284) hits (234, 16); then right to the waiting spot (235.5, 14). skip15: jumps of row 15 left out
    (index 5 is the one that hits (222, 16)).
    Without row15 Mario walks straight along row 15 to the waiting spot, as in stars219_230_231.pad.
    A jump bumps its block, and a bump moves stars that are passing over that block at the time: t17 = 2,210 bumps
    the star of (233, 18), t15 = 2,932 those of (228..233, 16) (many_stars.md)."""
    s = [(30, '-'), (1916, 'RIGHT'), (44, '-')] + _reps(13) + [(18, 'RIGHT')] + _reps(7, skip=(6,))
    _until(s, t17, 'RIGHT'); s += [(1, 'RIGHT A')]
    _until(s, dep, 'RIGHT'); s += [(260, 'LEFT'), (8, 'RIGHT'), (130, '-')]
    if row15:
        s += [(24, 'RIGHT')] + _reps(11, skip=skip15) + [(4, 'RIGHT')] + _reps(7, skip=[i - 11 for i in skip15])
        s = s[:-1]; _until(s, t15 + dep - 2284, '-'); s += [(1, 'A'), (20, '-'), (200, 'RIGHT')]
    else:
        s += [(320, 'RIGHT')]
    return _until(s, END, '-')


PADS = {'stars16': dict(row15=False), 'stars16_late234': dict(row15=False, t17=2466, dep=2540),
        'stars16_late234b': dict(row15=False, t17=2722, dep=2796),
        'stars32': dict(), 'stars32_no222': dict(skip15=(5,)),
        'stars32c': dict(t15=3762), 'stars32c_late234': dict(t15=4018)}


def cmd_pads():
    for name, kw in PADS.items():
        p = os.path.join(HERE, name + '.pad')
        with open(p, 'w') as f:
            for c, b in build(**kw): f.write(f'{c} {b}\n')
        print('wrote', p)


# ---- stars --------------------------------------------------------------------------------------------------------
def star_table(run):
    """[(serial, block, release, pen entry, at 12233 in the pen?, last update seen)] in release order"""
    out = []; last = {}; end = 0
    for pos, px, py, c, a in read_live.records(os.path.join(se.live_dir(run), 'live.bin')):
        end = pos
        for r in a:
            if r['prof'] == 244: last[int(r['serial'])] = pos
    for s, e in se.stars(run).items():
        blk = (int(round(e['x0'] - 0.5)), int(round(e['y0'])))
        inpen = e['at'] is not None and se.PEN[0] <= e['at'][0] / 16 <= se.PEN[1] and se.PEN[2] <= e['at'][1] / 16 <= se.PEN[3]
        out.append((s, blk, e['rel'], e['pen'], inpen, last[s], end))
    return sorted(out, key=lambda q: (q[2], q[1]))


def cmd_stars(runs):
    jt = collections.defaultdict(dict)
    for run in runs:
        t = star_table(run); n = se.name_of(run)
        ph = sorted(q[3] % 462 for q in t if q[3])
        print(f'{n}: {len(t)} stars; in the pen at 12,233: {sum(q[4] for q in t)}; last pen entry {max((q[3] or 0) for q in t)}; '
              f'alive at the end: {sum(q[5] == q[6] for q in t)}')
        print('  block     release  pen entry  journey  phase  at 12233')
        for s, blk, rel, pen, inpen, last, end in t:
            jt[blk][n] = (rel, pen - rel if pen else None)
            print(f'  ({blk[0]},{blk[1]})  {rel:7d}  {pen if pen else "-":>9}  {pen - rel if pen else "-":>7}  {pen % 462 if pen else "-":>5}  '
                  f'{"pen" if inpen else "NOT IN PEN"}' + ('' if last == end else f'  (gone after {last})'))
        print('  phases, sorted:', ph)
        gaps = np.diff(ph + [ph[0] + 462]) if ph else []
        print(f'  distinct phases {len(set(ph))}; largest gap between neighbouring phases {max(gaps) if len(ph) else "-"}')
    print('journey time (pen entry - release) of each block, per run (release in brackets):')
    for blk in sorted(jt):
        print(f'  ({blk[0]},{blk[1]}): ' + '  '.join(f'{n} {j} [{r}]' for n, (r, j) in jt[blk].items()))


# ---- the seesaw ---------------------------------------------------------------------------------------------------
class Mem:
    def __init__(self, run):
        self.A = memtrace.load(os.path.join(se.mem_dir(run), 'mem.bin'))
        self.ss = [s for s, a in self.A.items() if a.prof == 24][0]
        self.S = self.A[self.ss]; self.R = self.A.get(self.ss | 0x80000000)
        u = self.S.u32(0x844).astype(np.int64); u[u >= 2 ** 31] -= 2 ** 32
        self.t = np.arange(self.S.first, self.S.first + len(u)); self.raw = u
        self.ang = u * 360.0 / 2 ** 32; self.spd = self.S.f32(0x840)

    def riders(self, t):
        if self.R is None or not (self.R.first <= t < self.R.first + len(self.R.mem)): return set()
        return {int(v) for v in self.R.at(t)[:256].view('<u4') if v}


def landings(run, mem, t0=12234):
    """[(update, serial, x, y, on the arm?)] for every star landing (vy from < 0 to >= 0) from t0"""
    prev = {}; out = []
    for pos, px, py, c, a in read_live.records(os.path.join(se.live_dir(run), 'live.bin')):
        if pos < t0 - 1: continue
        for r in a:
            if r['prof'] != 244: continue
            s = int(r['serial']); vy = float(r['vy'])
            if s in prev and prev[s] < 0 <= vy and pos >= t0:
                on = any(s in mem.riders(q) for q in (pos - 1, pos, pos + 1))
                out.append((pos, s, float(r['x']) / 16, float(r['y']) / 16, on))
            prev[s] = vy
    return out


def seesaw_stats(run, t0=12234):
    m = Mem(run); k = m.t >= t0; a = m.ang[k]; raw = m.raw[k]; sp = m.spd[k]
    d = dict(n=len(a), lo=a.min(), hi=a.max(), mean=a.mean(), sd=a.std(), rest=np.mean(sp == 0),
             pos45=np.mean(raw >= LIM), neg45=np.mean(raw <= -LIM), last=int(m.t[-1]),
             hist=np.histogram(a, bins=np.arange(-45, 46, 10))[0] / len(a), leftdown=np.mean(a > 20))
    L = landings(run, m, t0)
    d['land'] = len(L); d['on'] = sum(q[4] for q in L)
    d['ground'] = sum((not q[4]) and abs(q[3] - 2.0) < 0.05 for q in L)
    d['ys'] = collections.Counter(round(q[3], 1) for q in L if not q[4]).most_common(5)
    nst = len({q[1] for q in L}); d['nst'] = nst
    return d


def cmd_seesaw(runs):
    bins = ' '.join(f'{b:+d}..' for b in range(-45, 45, 10))
    print(f'run: updates; angle min max mean sd; at rest; at -45; at +45; >+20 (left arm down); hist (share of updates, '
          f'bins {bins}); star landings: all, on the arm, on the ground (y 2.0), others by y')
    for run in runs:
        d = seesaw_stats(run)
        print(f'{se.name_of(run)}: {d["n"]} updates (to {d["last"]}); angle {d["lo"]:+.1f} {d["hi"]:+.1f} mean {d["mean"]:+.1f} sd {d["sd"]:.1f}; '
              f'rest {d["rest"]:.1%}; -45 {d["neg45"]:.1%}; +45 {d["pos45"]:.1%}; >+20 {d["leftdown"]:.1%}')
        print('   hist ' + ' '.join(f'{v:.3f}' for v in d['hist']))
        per = d['land'] / max(1, d['nst'])
        print(f'   landings {d["land"]} by {d["nst"]} stars ({per:.0f} each), on the arm {d["on"]} ({d["on"] / max(1, d["land"]):.1%}), '
              f'on the ground {d["ground"]} ({d["ground"] / max(1, d["land"]):.1%}); other off-arm y: {d["ys"]}')


# ---- Goombas ------------------------------------------------------------------------------------------------------
def corr1(v):
    v = np.asarray(v, float); return float(np.corrcoef(v[:-1], v[1:])[0, 1]) if len(v) > 2 else float('nan')


def goomba_stats(run):
    rows, _ = stages.load(se.live_dir(run))
    full = [r for r in rows if None not in r]
    st = {k: [r[k + 1] - r[k] for r in full] for k in range(4)}
    s = [(r[2] - r[1]) if r[1] is not None and r[2] is not None else None for r in rows]
    odd = [s[j] for j in range(1, len(s), 2) if s[j] is not None]
    req = stages.required(rows)
    dev = [s[j] - t for _, j, t in req if s[j] is not None]
    ps, g, kn, dr, order = se.passings(run)
    kills = [(k, j, off) for name, k, t0, j, off, est, kt, gt, it in ps if kt]
    return dict(n=len(rows), drops=len(dr), st=st, s=s, odd=odd, dev=dev, kills=kills, rows=rows, req=req, ps=ps)


def cmd_goombas(runs):
    R = None
    for run in runs:
        d = goomba_stats(run); R = R or d['req']
        st = d['st']; s = [v for v in d['s'] if v is not None]
        fx = ' '.join(f'{nm} {np.mean(np.array(st[k]) == v):.0%}' for k, (nm, v) in enumerate((('fired->219=23', 23), (None, None), ('225->227=53', 53), ('227->232.5=42', 42))) if nm)
        print(f'{se.name_of(run)}: {d["n"]} Goombas, {d["drops"]} drops; fixed stages: {fx}')
        print(f'   stretch (219->225): all mean {np.mean(s):.1f} sd {np.std(s):.1f} [{min(s)}..{max(s)}]; targets (odd) mean {np.mean(d["odd"]):.1f} '
              f'sd {np.std(d["odd"]):.1f} lag-1 corr {corr1(d["odd"]):+.2f}; Goomba 0 {d["s"][0]}, Goomba 1 {d["s"][1]}')
        dev = np.array(d['dev'])
        print(f'   target minus required: mean {dev.mean():+.1f} sd {dev.std():.1f}; equal or one less (a kill) {np.sum((dev == 0) | (dev == -1))} of {len(dev)}')
        print(f'   kills {len(d["kills"])}: ' + ', '.join(f'drop {k} Goomba {j} offset {o}' for k, j, o in d['kills']))
        print('   first 12 stretch times:', d['s'][:12])
    req = [t for _, _, t in R]
    print(f'required (60): mean {np.mean(req):.1f} sd {np.std(req):.1f} lag-1 corr {corr1(req):+.2f}; Goomba 1 needs {req[0]}')


# ---- pairs --------------------------------------------------------------------------------------------------------
def pair_stats(a, b):
    ma, mb = Mem(a), Mem(b)
    lo = max(ma.t[0], mb.t[0]); hi = min(ma.t[-1], mb.t[-1])
    da = ma.ang[(ma.t >= lo) & (ma.t <= hi)]; db = mb.ang[(mb.t >= lo) & (mb.t <= hi)]; t = np.arange(lo, hi + 1)
    d = np.abs(da - db)
    first = {thr: (int(t[np.argmax(d > thr)]) if np.any(d > thr) else None) for thr in (0, 0.1, 1, 10)}
    win = [(w, float(d[(t >= w) & (t < w + 500)].mean())) for w in range(12000, END, 500) if np.any((t >= w) & (t < w + 500))]
    same = np.mean(d == 0)
    ga, gb = goomba_stats(a), goomba_stats(b)
    n = min(len(ga['rows']), len(gb['rows']))
    sd = [(j, ga['s'][j] - gb['s'][j]) for j in range(n) if ga['s'][j] is not None and gb['s'][j] is not None]
    ident = sum(ga['rows'][j][1:] == gb['rows'][j][1:] for j in range(n))
    oa = {k: off for name, k, t0, j, off, est, kt, gt, it in ga['ps'] if j % 2 == 1}
    ob = {k: off for name, k, t0, j, off, est, kt, gt, it in gb['ps'] if j % 2 == 1}
    dsame = sum(1 for k in range(1, 61) if k in oa and k in ob and oa[k] == ob[k])
    return dict(first=first, win=win, same=same, sd=sd, ident=ident, n=n, dsame=dsame, lo=lo, hi=hi,
                ka=len(ga['kills']), kb=len(gb['kills']))


def cmd_pair(a, b):
    p = pair_stats(a, b)
    print(f'A {se.name_of(a)}, B {se.name_of(b)}: seesaw angles compared over {p["lo"]}..{p["hi"]}')
    print('  first update with |A - B| > 0 / 0.1 / 1 / 10 degrees:', ' / '.join(str(p['first'][k]) for k in (0, 0.1, 1, 10)))
    print(f'  angles bit-identical on {p["same"]:.1%} of the updates')
    print('  mean |A - B| per 500 updates:', ' '.join(f'{w}:{v:.2f}' for w, v in p['win']))
    sd = p['sd']
    print('  stretch A - B per Goomba:', ' '.join(f'{j}:{v:+d}' for j, v in sd[:40]))
    for a0, a1 in ((0, 8), (8, 20), (20, 40), (40, 80), (80, 122)):
        m = np.array([v for j, v in sd if a0 <= j < a1])
        if len(m): print(f'   Goombas {a0}..{a1 - 1}: equal {np.sum(m == 0)} of {len(m)}, mean |A - B| {np.mean(np.abs(m)):.1f}, max {np.max(np.abs(m))}')
    print(f'  Goombas identical (same update at x 219, 225, 227, 232.5): {p["ident"]} of {p["n"]}; '
          f'drops whose target has the same offset: {p["dsame"]} of 60; kills A {p["ka"]}, B {p["kb"]}')


PAIRS = [('1 vs 1: a vs b', 'f218', 'f219'), ('2 vs 1: {a,b} vs {a}', 'f218_219', 'f218'),
         ('2 vs 1: {a,b} vs {b}', 'f218_219', 'f219'), ('3 vs 2: {b,c,d} vs {c,d}', 'f219_230_231', 'f230_231'),
         ('16: (234,18) +256', 'ms16_late', 'ms16_late234b'),
         ('16: (233,18) and (234,18) moved', 'ms16', 'ms16_late'),
         ('32: (234,16) +256 (pen +247)', 'ms32c', 'ms32c_late'),
         ('32 vs 31: (222,16) left out', 'ms32', 'ms32_no222'),
         ('100: (234,16) +256 (more_stars.md)', 'ms100', 'ms100_twin')]


def cmd_table():
    print('pair | first diff, >0.1, >1, >10 deg | mean |d| 12.0-12.5k 12.5-13k 13-14k 14-16k 16-20k 20-31.5k | '
          'equal stretches G0-7, 8-39, 40+ | identical Goombas | same-offset drops | kills A B')
    for lab, a, b in PAIRS:
        a, b = os.path.join(RUNS, a), os.path.join(RUNS, b)
        if not (os.path.exists(os.path.join(a, 'mem.bin')) and os.path.exists(os.path.join(b, 'mem.bin'))): continue
        p = pair_stats(a, b); w = dict(p['win'])
        grp = lambda lo, hi: np.mean([w[k] for k in w if lo <= k < hi]) if any(lo <= k < hi for k in w) else float('nan')
        sd = p['sd']; eq = lambda lo, hi: f"{sum(1 for j, v in sd if lo <= j < hi and v == 0)}/{sum(1 for j, v in sd if lo <= j < hi)}"
        f = p['first']
        print(f'{lab:28s} | {f[0]} {f[0.1]} {f[1]} {f[10]} | {grp(12000, 12500):.2f} {grp(12500, 13000):.2f} {grp(13000, 14000):.1f} '
              f'{grp(14000, 16000):.1f} {grp(16000, 20000):.1f} {grp(20000, 32000):.1f} | {eq(0, 8)} {eq(8, 40)} {eq(40, 122)} | '
              f'{p["ident"]}/{p["n"]} | {p["dsame"]}/60 | {p["ka"]} {p["kb"]}')


if __name__ == '__main__':
    c, args = sys.argv[1], sys.argv[2:]
    {'pads': cmd_pads, 'stars': lambda: cmd_stars(args), 'seesaw': lambda: cmd_seesaw(args),
     'goombas': lambda: cmd_goombas(args), 'pair': lambda: cmd_pair(*args), 'table': cmd_table}[c]()

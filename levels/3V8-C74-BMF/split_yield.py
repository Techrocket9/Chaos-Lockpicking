#!/usr/bin/env python3
"""split_yield.py: which splits (K blocks, S of them springs) of the search are worth the GPU's time
(README "2026-12-12: what to queue next").

A win needs five explosions in the right places: three on the left (the eight left lit tiles), one centred on (18,86)
(the four round it) and one within reach of (23,86). The search's logs hold too few near-wins to compare splits (255
inputs with the other twelve tiles freed in 1.4 billion), so each split is rated by a PRODUCT MODEL instead: take
every Bob-omb's fate in a few ten thousand random inputs of the split (split_sample.c), treat the five Bob-ombs'
fates as independent, and compute the chance that their blasts together free all 13 tiles (inclusion-exclusion over
the tiles, exact in whole numbers). The model is checked against the search itself on the classes that need four
well-placed explosions (so every such trial is in the logs, which keep four or five dead):
    V1  the other twelve freed      (three left + (18,86))
    V2  the left eight + (23,86)    (three left + the right wall)
    V4  the left eight + any tile on the right
and against the samples' own two- and three-explosion classes.

Speed: the GPU's rate without the early stop is fitted from run m41's TIME lines (a time per trial linear in the
P-switch and spring counts), times the early stop's saving of updates measured in the samples (split_sample's stop
update), times the one factor that makes (12,4) come out at its measured 1,588 a second.

Inputs, all under extracted/levels/3V8-C74-BMF/simwork/queue (git-ignored):
    outs/m38 .. m42/out_*.txt   the search's output files:  ssh PC 'cd chaoslock && tar -czf - m38/out_*.txt ...' | tar -xzf -
    tally_ks_m38 .. m41.txt     dlog_tally_ks.c over each run folder's dlog_*.txt
    fates/s_<K>_<S>_<seed>.txt  split_sample <trials> <seed> <K> <S>  (S = -1: all inputs of K blocks)
Use:  python3 -I levels/3V8-C74-BMF/split_yield.py            the tables
      python3 -I levels/3V8-C74-BMF/split_yield.py --sample cells.txt   run split_sample on the cells of a file ("K S" a
                                                                 line), six processes x 4,000 trials a cell at background priority
"""
import sys, os, re, glob, collections, subprocess, time, random
from math import comb, sqrt
Q = 'extracted/levels/3V8-C74-BMF/simwork/queue'
COIN = [(3, 88), (4, 91), (4, 93), (4, 95), (5, 90), (5, 96), (7, 96), (9, 96), (18, 84), (18, 86), (18, 88), (19, 86), (23, 86)]
ALL, O12, L8, R4, B, RIGHT = 0x1fff, 0xfff, 0xff, 0xf00, 0x1000, 0x1f00
pc = lambda x: bin(x).count('1')
def freed(tile): return sum(1 << i for i, c in enumerate(COIN) if abs(c[0] - tile[0]) + abs(c[1] - tile[1]) <= 2)
def full(K, S): return comb(19, S) * comb(19, K - S)

# ---- the search's own files ------------------------------------------------------------------------------------
def read_outs():
    """per file: run, gpu/cpu, K, S, inputs done, median TIME rate and how many TIME lines"""
    out = []
    for f in sorted(glob.glob(f'{Q}/outs/m*/out_*.txt')):
        run = f.split('/')[-2]; name = os.path.basename(f); t = open(f, errors='replace').read()
        en = re.search(r'ENUM (\d+) blocks: (\d+) inputs, this run index (\d+) to (\d+)', t)
        if not en: continue
        sp = re.search(r'SPLIT (\d+) springs', t); nx = re.findall(r'^NEXT enum=\d+ first=(\d+)', t, re.M)
        pr = re.findall(r'^PROGRESS (\d+) trials', t, re.M)
        rates = sorted(float(x) for x in re.findall(r'^TIME batch \d+ trials [\d.]+ s, ([\d.]+) a second', t, re.M))
        out.append(dict(run=run, gpu=name.startswith('out_gpu'), K=int(en[1]), S=int(sp[1]) if sp else None,
                        done=(int(nx[-1]) - int(en[3])) if nx else (int(pr[-1]) if pr else 0),
                        rate=rates[len(rates) // 2] if rates else None, nrate=len(rates)))
    return out
def searched(outs):
    """inputs judged per split in runs m38..m41 (the tallies' runs); 0..9 blocks are whole"""
    N = collections.Counter()
    for o in outs:
        if o['run'] != 'm42' and o['S'] is not None: N[(o['K'], o['S'])] += o['done']
    for K in range(10):
        for S in range(K + 1): N[(K, S)] = full(K, S)
    return N
def observed():
    T = collections.defaultdict(collections.Counter)
    for run in ('m38', 'm39', 'm40', 'm41'):
        for ln in open(f'{Q}/tally_ks_{run}.txt'):
            K, S, d, f, c = ln.split(); f = int(f, 16); c = int(c); r = T[(int(K), int(S))]
            if int(d) not in (4, 5): continue
            if f & O12 == O12: r['V1'] += c
            if f & (L8 | B) == (L8 | B): r['V2'] += c
            if f & L8 == L8 and f & RIGHT: r['V4'] += c
            if f == ALL: r['win'] += c
    return T

# ---- the samples and the product model ------------------------------------------------------------------------
def load(K, S):
    slots = [collections.Counter() for _ in range(5)]; trials = []; upd_full = upd_stop = nstop = 0
    for p in sorted(glob.glob(f'{Q}/fates/s_{K}_{S}_*.txt')):
        for ln in open(p):
            f = ln.split()
            if len(f) != 25 or int(f[1], 16) >> 16 & 1: continue          # a cut line, or the model gave up
            Fs = []
            for i in range(5):
                st, x, y = int(f[2 + 4 * i]), float(f[4 + 4 * i]), float(f[5 + 4 * i])
                Fs.append(freed((int(x // 16), int((y + 8) // 16))) if st == 2 else 0)
            trials.append(tuple(Fs)); hl, t0, t1 = int(f[22]), int(f[23]), int(f[24])
            upd_full += t1 - t0; upd_stop += (hl if hl else t1) - t0; nstop += hl > 0
    return trials, upd_full, upd_stop, nstop
def zeta(cnt):
    """z[U] = how many of a slot's fates free no tile of U (cnt: freed set -> count)"""
    z = [0] * 8192
    for F, c in cnt.items(): z[ALL & ~F] += c          # F is a subset of the complement of U  <=>  U is a subset of ~F
    for b in range(13):
        bit = 1 << b
        for U in range(8192):
            if not U & bit: z[U] += z[U | bit]         # sum over supersets: z[U] = sum of cnt[F] with ~F a superset of U
    return z
def sup(zs, T, avoid=0):
    """n^5 x P(the union of the five slots' freed sets holds T and no slot frees a tile of avoid), whole numbers"""
    bits = [b for b in range(13) if T >> b & 1]; tot = 0
    for k in range(1 << len(bits)):
        U = avoid; s = 1
        for j, b in enumerate(bits):
            if k >> j & 1: U |= 1 << b; s = -s
        p = s
        for z in zs: p *= z[U]
        tot += p
    return tot
def model(trials):
    n = len(trials); zs = [zeta(collections.Counter(t[i] for t in trials)) for i in range(5)]; d = float(n) ** 5
    r = dict(win=sup(zs, ALL) / d, V1=sup(zs, O12) / d, V2=sup(zs, L8 | B) / d, L8=sup(zs, L8) / d, R4B=sup(zs, R4 | B) / d)
    r['V4'] = r['L8'] - sup(zs, L8, RIGHT) / d
    return r
def sample_classes(trials):
    c = collections.Counter()
    for t in trials:
        u = t[0] | t[1] | t[2] | t[3] | t[4]
        c['L8'] += u & L8 == L8; c['R4B'] += u & (R4 | B) == (R4 | B); c['B'] += bool(u & B); c['R4'] += u & R4 == R4
        c['crushed'] += sum(1 for F in t if F)                   # crushed where the blast frees a lit tile
    return c

# ---- the GPU's rate --------------------------------------------------------------------------------------------
def solve(A, y):
    """least squares by the normal equations (a handful of unknowns)"""
    m = len(A[0]); M = [[sum(a[i] * a[j] for a in A) for j in range(m)] + [sum(a[i] * v for a, v in zip(A, y))] for i in range(m)]
    for i in range(m):
        p = max(range(i, m), key=lambda r: abs(M[r][i])); M[i], M[p] = M[p], M[i]
        for r in range(m):
            if r != i:
                f = M[r][i] / M[i][i]; M[r] = [a - f * b for a, b in zip(M[r], M[i])]
    return [M[i][m] / M[i][i] for i in range(m)]
def time_fit(outs):
    """ms a trial without the early stop, run m41's GPU files with 5 or more TIME lines: a + b P + c S + d P^2"""
    pts = [(o['K'], o['S'], 1000 / o['rate'], o['nrate']) for o in outs if o['run'] == 'm41' and o['gpu'] and o['S'] is not None and o['nrate'] >= 5]
    A = []; y = []
    for K, S, ms, w in pts:
        for _ in range(1 + min(w, 400) // 50): A.append([1, K - S, S, (K - S) ** 2]); y.append(ms)
    co = solve(A, y)
    return (lambda K, S: co[0] + co[1] * (K - S) + co[2] * S + co[3] * (K - S) ** 2), co, pts

def sample(cells):
    Bn = f'{Q}/../odds/split_sample'; os.makedirs(f'{Q}/fates', exist_ok=True)
    for ln in open(cells):
        v = ln.split('#')[0].split()
        if not v: continue
        K, S = int(v[0]), int(v[1])
        if glob.glob(f'{Q}/fates/s_{K}_{S}_*.txt'): continue
        t = time.time(); ps = [subprocess.Popen(['taskpolicy', '-b', 'nice', '-n', '19', Bn, '4000', str(1000 * (K * 40 + S + 1) + p), str(K), str(S)], stdout=open(f'{Q}/fates/s_{K}_{S}_{1000 * (K * 40 + S + 1) + p}.txt', 'w')) for p in range(6)]
        print(K, S, [p.wait() for p in ps], int(time.time() - t), 's', flush=True)

def main():
    if len(sys.argv) > 2 and sys.argv[1] == '--sample': return sample(sys.argv[2])
    outs = read_outs(); N = searched(outs); obs = observed(); tfit, co, pts = time_fit(outs)
    print(f'GPU ms a trial without the early stop = {co[0]:.4f} + {co[1]:.4f} P + {co[2]:.4f} S + {co[3]:.5f} P^2   (m41, {len(pts)} files)')
    print('   worst misfits:', ', '.join(f'({K},{S}) {1000 / ms:.0f} a second, fit {1000 / tfit(K, S):.0f}' for K, S, ms, w in sorted(pts, key=lambda p: -abs(p[2] / tfit(p[0], p[1]) - 1))[:4]))
    cells = sorted({tuple(int(x) for x in os.path.basename(p).split('_')[1:3]) for p in glob.glob(f'{Q}/fates/s_*.txt')})
    R = {}
    for K, S in cells:
        tr, uf, us, ns = load(K, S)
        if len(tr) < 10000: continue
        rg = random.Random(K * 100 + S); bs = [model(rg.choices(tr, k=len(tr)))['win'] for _ in range(8)]; mb = sum(bs) / 8
        R[(K, S)] = dict(n=len(tr), m=model(tr), c=sample_classes(tr), gain=uf / us, stop=ns / len(tr), err=sqrt(sum((b - mb) ** 2 for b in bs) / 7))   # err: the model win's spread over 8 resamplings of the trials
    if (12, 4) not in R: print('no sample of (12,4) yet: no speeds'); eta = 0
    else: eta = 1588.0 / (1000 / tfit(12, 4) * R[(12, 4)]['gain'])
    print(f'early stop on the GPU: the measured 1,588 a second at (12,4) is {eta:.3f} of (rate without it x updates saved)')
    print('\n== the model against the samples themselves (classes of two and three explosions) ==')
    print('  K  S   trials | left eight: seen, model x n | (18,86) four + (23,86): seen, model x n | crushed on a lit tile a Bob-omb | (23,86) a trial | (18,86)x4 a trial')
    tl = tm = rl = rm = 0
    for (K, S), r in sorted(R.items()):
        n, m, c = r['n'], r['m'], r['c']; tl += c['L8']; tm += m['L8'] * n; rl += c['R4B']; rm += m['R4B'] * n
        print(f"  {K:2d} {S:2d} {n:7d} | {c['L8']:4d} {m['L8'] * n:7.2f} | {c['R4B']:4d} {m['R4B'] * n:7.2f} | {c['crushed'] / n / 5:.3%} | {c['B'] / n:.3%} | {c['R4'] / n:.3%}")
    print(f'  all cells: left eight seen {tl}, model {tm:.1f} (x {tl / tm:.2f}); (18,86)+(23,86) seen {rl}, model {rm:.1f} (x {rl / rm:.2f})')
    print('\n== the model against the search (classes of four explosions; runs m38..m41) ==')
    print('  K  S    searched |  V1 seen  model | V2 seen  model | V4 seen  model')
    S1 = collections.Counter()
    for (K, S), r in sorted(R.items()):
        n = sum(N[(K, s)] for s in range(K + 1)) if S < 0 else N[(K, S)]
        if n < 5e6: continue
        o = collections.Counter()
        for s in (range(K + 1) if S < 0 else [S]): o.update(obs[(K, s)])
        m = r['m']; print(f"  {K:2d} {S:2d} {n:>11,} | {o['V1']:5d} {m['V1'] * n:7.1f} | {o['V2']:5d} {m['V2'] * n:7.1f} | {o['V4']:5d} {m['V4'] * n:7.1f}")
        for k in ('V1', 'V2', 'V4'): S1[k + 'o'] += o[k]; S1[k + 'm'] += m[k] * n
    for k in ('V1', 'V2', 'V4'):
        if S1[k + 'm']: print(f"  {k}: seen {S1[k + 'o']}, model {S1[k + 'm']:.0f}: seen / model = {S1[k + 'o'] / S1[k + 'm']:.2f}")
    kap = (S1['V1o'] + S1['V2o']) / (S1['V1m'] + S1['V2m']) if S1['V1m'] else 1.0
    print(f'  calibration used below: wins = model x {kap:.2f} (V1 and V2 together)')
    print('\n== every sampled split: wins a billion inputs, the GPU\'s rate, wins a GPU-day ==')
    print('  K  S      inputs | model win/1e9 (+-)  x cal | stopped  updates saved | GPU a second | days for all | wins a GPU-day (+-) | wins in all | searched')
    rows = []
    for (K, S), r in R.items():
        if S < 0: continue
        w = r['m']['win'] * kap; rate = 1000 / tfit(K, S) * r['gain'] * eta; n = full(K, S)
        rows.append((w * rate * 86400, K, S, n, r, w, rate))
    for wd, K, S, n, r, w, rate in sorted(rows, reverse=True):
        print(f"  {K:2d} {S:2d} {n:>13,} | {r['m']['win'] * 1e9:6.2f} {r['err'] * 1e9:5.2f} {w * 1e9:6.2f} | {r['stop']:6.1%} x {r['gain']:.2f} | {rate:6.0f} | {n / rate / 86400:7.2f} | {wd:.3f} {wd * r['err'] / r['m']['win']:.3f} | {w * n:6.3f} | {min(1, N[(K, S)] / n):.0%}")
if __name__ == '__main__': main()

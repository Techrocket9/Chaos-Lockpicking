"""dup_report.py: which game-checked near-misses repeat, and why (2026-12-04; README "the duplicate near-misses
looked at again").

  python3 -I levels/3V8-C74-BMF/dup_report.py log [candidates_log.txt]
      the whole game-check log: inputs checked more than once (and whether the checks agree), groups of different
      inputs with the same deaths to the serial and update (and how their masks differ), the commonest death-tile sets
  python3 -I levels/3V8-C74-BMF/dup_report.py gen <out dir> [n] [seed]
      inputs for `sim/merge_probe.c pair`: for 11 blocks with 8 springs, 12 with 2 and 14 with 3, n inputs with
      spring x 9 and not x 15 (and the same for x 14 / x 16), each against the swap, at the plain route's state
  python3 -I levels/3V8-C74-BMF/dup_report.py pairs <merge_probe pair output>...
      per kind of input and swap: how often the two end with the same deaths and places, and on which update they merge

Bits: 0..18 springs x 4..22, 19..37 P-switches x 4..22 (spring x 9 is bit 5, x 15 bit 11).
"""
import ast, collections, itertools, os, random, re, sys

LOG = 'extracted/levels/3V8-C74-BMF/simwork/coord/candidates_log.txt'

def parse_log(path):
    recs, cur = [], None
    for ln in open(path):
        ln = ln.rstrip('\n')
        if re.match(r'^20\d\d-\d\d-\d\d \d\d:\d\d$', ln):
            cur = {'time': ln, 'lines': []}; recs.append(cur); continue
        if cur is None: continue
        m = re.match(r'^([0-9a-f]{10}) springs (\[[^\]]*\]) P-switches (\[[^\]]*\])(.*)$', ln)
        if m and 'mask' not in cur:
            k = re.search(r'generator state k = (\d+)', m[4])
            cur.update(mask=m[1], springs=ast.literal_eval(m[2]), pswitches=ast.literal_eval(m[3]), k=int(k[1]) if k else None)
            continue
        cur['lines'].append(ln)
    out = []
    for r in recs:
        if 'mask' not in r: continue
        t = '\n'.join(r['lines'])
        d = re.search(r'deaths \(update, serial, centre tile\)[^:]*: (\[.*\])', t)
        if not d: continue
        ka = re.search(r'knocked away by a blast[^\[]*(\[.*\])', t)
        last = [x for x in r['lines'] if x.strip()]
        v = re.search(r'(\d+)/24', last[-1]) if last else None
        out.append(dict(time=r['time'], mask=r['mask'], k=r['k'], springs=r['springs'], pswitches=r['pswitches'],
                        deaths=ast.literal_eval(d[1]), knocked=ast.literal_eval(ka[1]) if ka else [], end=int(v[1]) if v else None))
    return out

def log_report(path):
    R = parse_log(path)
    by = collections.defaultdict(list)
    for r in R: by[r['mask']].append(r)
    print(f'{len(R)} checks with deaths, {len(by)} distinct inputs')
    def sig(r): return (tuple(sorted((d[0], tuple(d[2])) for d in r['deaths'])), r['end'])
    rep = {m: v for m, v in by.items() if len(v) > 1}
    print(f'inputs checked more than once: {len(rep)}, all checks agreeing: {sum(1 for v in rep.values() if len({sig(r) for r in v}) == 1)}')
    m23 = [m for m, v in by.items() if any(r['end'] == 23 for r in v)]
    print(f'inputs ever at 23/24: {len(m23)}, of them checked more than once: {sum(1 for m in m23 if len(by[m]) > 1)}')
    last = {}
    for r in R: last[(r['mask'], r['k'])] = r
    def exact(r): return (tuple(sorted((d[0], d[1], tuple(d[2])) for d in r['deaths'])), tuple(sorted(tuple(x) for x in r['knocked'])))
    def items(r): return frozenset([('s', x) for x in r['springs']] + [('p', x) for x in r['pswitches']])
    g = collections.defaultdict(dict)
    for (m, k), r in last.items(): g[(k, exact(r))][m] = r
    rel, ng = collections.Counter(), 0
    for v in g.values():
        if len(v) < 2: continue
        ng += 1
        for a, b in itertools.combinations(sorted(v), 2):
            A, B = items(v[a]), items(v[b]); oa, ob = sorted(A - B), sorted(B - A)
            if len(oa) == 1 and len(ob) == 1: rel[f'swap {oa[0][0]}{oa[0][1]} <-> {ob[0][0]}{ob[0][1]}'] += 1
            elif len(oa) + len(ob) == 1: rel[f'idle {(oa + ob)[0][0]}{(oa + ob)[0][1]}'] += 1
            else: rel[f'-{len(oa)} / +{len(ob)} blocks'] += 1
    print(f'\ngroups of different inputs with the same deaths (serial, update, tile) at the same start state: {ng}')
    for k, c in rel.most_common(12): print(f'  {c:4d} pairs  {k}')
    tiles = collections.Counter(tuple(sorted(tuple(d[2]) for d in r['deaths'])) for r in last.values())
    print('\ncommonest death-tile sets (checks):')
    for s, c in tiles.most_common(6): print(f'  {c:4d}  {s}')

CATS = [(14, 3), (11, 8), (12, 2)]   # this order reproduces simwork/sym2/ctx_*.in (seed 20261204)
PAIRS = [(9, 15), (14, 16)]

def gen(out, n=400, seed=20261204):
    rnd = random.Random(seed); os.makedirs(out, exist_ok=True); lines = []
    for K, ns in CATS:
        for a, b in PAIRS:
            for _ in range(n):
                while True:
                    sp = rnd.sample(range(19), ns)
                    if a - 4 in sp and b - 4 not in sp: break
                m = sum(1 << s for s in sp) | sum(1 << (19 + p) for p in rnd.sample(range(19), K - ns))
                lines.append('%010x %010x %d\n' % (m, m & ~(1 << (a - 4)) | 1 << (b - 4), 152 - 4 * K))
    for p in range(2):
        with open(os.path.join(out, f'ctx_{p}.in'), 'w') as f: f.writelines(lines[p::2])
    print(len(lines), 'pairs in', out)

def pairs(files):
    g = collections.defaultdict(list)
    for fn in files:
        for ln in open(fn):
            m = re.match(r'([0-9a-f]{10}) ([0-9a-f]{10}) (\d+) last=(\d+) same=(\d) resA=(\w+) resB=(\w+)', ln)
            if not m: continue
            a, b = int(m[1], 16), int(m[2], 16); d = a ^ b
            key = (bin(a).count('1'), bin(a & 0x7ffff).count('1'), f'x {(d & a).bit_length() + 3} -> x {(d & b).bit_length() + 3}')
            g[key].append((int(m[4]), int(m[5]), m[6] == m[7]))
    for key in sorted(g):
        v = g[key]; n = len(v); s = sum(x[1] for x in v); w = sum(x[2] for x in v)
        mu = collections.Counter(x[0] for x in v if x[1] and x[0] < 4900)
        f = key[1] * (19 - key[1]) / 342
        print(f'{key[0]:2d} blocks, {key[1]} springs, spring {key[2]}: {n} inputs; same deaths and places {s} ({100 * s / n:.0f}%), '
              f'same result word {w} ({100 * w / n:.0f}%); merged {sum(mu.values())}, on {dict(mu.most_common(3))}; '
              f'share of all trials that are copies if the swap side is deferred: {100 * f * s / n:.1f}%')

if __name__ == '__main__':
    if len(sys.argv) < 2: print(__doc__); sys.exit(2)
    c = sys.argv[1]
    if c == 'log': log_report(sys.argv[2] if len(sys.argv) > 2 else LOG)
    elif c == 'gen': gen(sys.argv[2], *(int(x) for x in sys.argv[3:5]))
    elif c == 'pairs': pairs(sys.argv[2:])
    else: print(__doc__); sys.exit(2)

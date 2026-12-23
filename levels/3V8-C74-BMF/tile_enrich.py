"""tile_enrich.py <out files...>: which blocks go with freeing one lit tile, from `chs_cpu one` output lines
("<mask> freed XXXX (n of 13) dead D ..."). For a target (by default the hard tile (23,86), bit 12 of `freed`) it prints,
per block and per pair of blocks, how much more often the target happens with it than without (the lift, worked out
inside each stratum of block count and spring count and then pooled, so that springs, which are rarer, are not
favoured just by being in the 3-spring stratum), and the share of target trials that have it (the coverage). The
search gain of trying the inputs with a block first is coverage / (share of inputs with it).
  python3 -I levels/3V8-C74-BMF/tile_enrich.py extracted/levels/3V8-C74-BMF/simwork/tile23/out_*.txt
Targets: T1 = the tile freed; T3 = five dead and the tile freed; T2 = that and at least 11 of 13 lit (what a win needs;
about one input in a million, so a random sample of this size has none: T3 is its measurable stand-in)."""
import sys, re, itertools
from collections import defaultdict
BIT = 12   # (23,86) in the order of LIT: (3,88) (5,90) (4,91) (4,93) (4,95) (5,96) (7,96) (9,96) (18,84) (18,86) (18,88) (19,86) (23,86)
def name(b): return 'spring x%d' % (b + 4) if b < 19 else 'P-sw x%d' % (b - 15)
rows = []
for fn in sys.argv[1:]:
    for ln in open(fn):
        m = re.match(r'([0-9a-f]{10}) freed ([0-9a-f]{4}) \((\d+) of 13\) dead (\d)', ln)
        if not m or 'GAVE UP' in ln: continue
        mask, fr, n, d = int(m[1], 16), int(m[2], 16), int(m[3]), int(m[4])
        rows.append((mask, (bin(mask).count('1'), bin(mask & 0x7ffff).count('1')), fr >> BIT & 1, fr >> BIT & 1 and d == 5 and n >= 11, fr >> BIT & 1 and d == 5))
print(len(rows), 'trials;', sum(r[2] for r in rows), 'free the tile (T1);', sum(r[3] for r in rows), 'also five dead and 11+ lit (T2);', sum(r[4] for r in rows), 'five dead and the tile (T3)')
strata = defaultdict(list)
for r in rows: strata[r[1]].append(r)
for st in sorted(strata): print('  stratum %d blocks %d springs: %d trials, T1 %.2f%%, T2 %.3f%%' % (st + (len(strata[st]),
      100 * sum(r[2] for r in strata[st]) / len(strata[st]), 100 * sum(r[3] for r in strata[st]) / len(strata[st]))))
def lift(test, ti):
    """pooled lift (Mantel-Haenszel risk ratio) of target ti for inputs where test(mask), the coverage, and the share"""
    num = den = 0.0; cov = tot = has = 0
    for st, rs in strata.items():
        a = sum(1 for r in rs if test(r[0]) and r[ti]); n1 = sum(1 for r in rs if test(r[0]))
        c = sum(1 for r in rs if not test(r[0]) and r[ti]); n0 = len(rs) - n1; N = len(rs)
        num += a * n0 / N; den += c * n1 / N; cov += a; tot += a + c; has += n1
    return (num / den if den else float('inf')), (cov / tot if tot else 0), has / len(rows), cov
for ti, tn in ((2, 'T1: the tile freed'), (4, 'T3: five dead and the tile freed'), (3, 'T2: five dead, the tile freed, 11+ lit')):
    if not sum(r[ti] for r in rows): print('\n' + tn + ': no trials'); continue
    print('\n' + tn)
    L = sorted(((lift(lambda m, b=b: m >> b & 1, ti), b) for b in range(38)), key=lambda x: -x[0][0])
    print('  most helpful blocks (lift, coverage of the target, share of inputs, search gain if tried first):')
    for (l, c, s, k), b in L[:8]: print('    %-12s lift %5.2f  cover %4.0f%% (%d)  share %4.0f%%  gain %.2f' % (name(b), l, 100 * c, k, 100 * s, c / s if s else 0))
    print('  most harmful:')
    for (l, c, s, k), b in L[-6:]: print('    %-12s lift %5.2f  cover %4.0f%% (%d)  share %4.0f%%' % (name(b), l, 100 * c, k, 100 * s))
    P = []
    for b1, b2 in itertools.combinations(range(38), 2):
        (l, c, s, k) = lift(lambda m, b1=b1, b2=b2: m >> b1 & 1 and m >> b2 & 1, ti)
        if k >= 15: P.append((c / s if s else 0, l, c, s, k, b1, b2))
    P.sort(reverse=True)
    print('  best pairs by search gain (at least 15 target trials):')
    for g, l, c, s, k, b1, b2 in P[:8]: print('    %-12s + %-12s lift %5.2f  cover %4.0f%% (%d)  share %5.1f%%  gain %.2f' % (name(b1), name(b2), l, 100 * c, k, 100 * s, g))

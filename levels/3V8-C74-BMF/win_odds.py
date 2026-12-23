"""win_odds.py <tally.txt> <trials>: from dlog_tally.c's tally of a run, how the last lit tile (23,86) depends on the
other twelve, which tile the 12-of-13 trials miss, and the per-input chance of a win (README "Is the last tile shut
out?", 2026-12-06). <trials>: the run's trials, the sum of the last PROGRESS line of each out_*.txt (595,449,696 for m41
that day). Bits of the freed word: 0..7 the left tiles, 8..11 the four round (18,86), 12 (23,86)."""
import sys, collections
T = collections.Counter()   # (dead, freed) -> count, all K
for ln in open(sys.argv[1]):
    K, d, g, l, f, c = ln.split(); T[(int(d), int(f, 16))] += int(c)
N = int(sys.argv[2])
names = ['(3,88)', '(4,91)', '(4,93)', '(4,95)', '(5,90)', '(5,96)', '(7,96)', '(9,96)', '(18,84)', '(18,86)', '(18,88)', '(19,86)', '(23,86)']
pc = lambda x: bin(x).count('1')
for d in (5, 4):
    tot = sum(c for (dd, f), c in T.items() if dd == d)
    print(f'\n== {d} dead: {tot:,} trials ({tot / N:.2%} of all)')
    miss = collections.Counter()
    for (dd, f), c in T.items():
        if dd == d and pc(f) == 12: miss[names[(0x1fff & ~f).bit_length() - 1]] += c
    print('  12 of 13 freed, missing tile:', dict(miss.most_common()))
    marg = [sum(c for (dd, f), c in T.items() if dd == d and f >> b & 1) / tot for b in range(13)]
    print('  each tile freed:', ' '.join(f'{names[b]} {marg[b]:.2%}' for b in range(13)))
    # (23,86) against how much of the rest is freed
    print('  P((23,86) freed | number of the other 12 freed):')
    for k in range(4, 13):
        a = sum(c for (dd, f), c in T.items() if dd == d and pc(f & 0xfff) == k); b = sum(c for (dd, f), c in T.items() if dd == d and pc(f & 0xfff) == k and f >> 12 & 1)
        if a: print(f'    {k:2d} others: {b:>9,} of {a:>11,}  {b / a:.3%}')
    L8 = 0xff; R4 = 0xf00
    print('  left 8 vs right block:')
    for lab, cond in (('left 8 all', lambda f: f & L8 == L8), ('right 4 (18,8x) all', lambda f: f & R4 == R4), ('left 8 and right 4', lambda f: f & 0xfff == 0xfff), ('any', lambda f: True)):
        a = sum(c for (dd, f), c in T.items() if dd == d and cond(f)); b = sum(c for (dd, f), c in T.items() if dd == d and cond(f) and f >> 12 & 1)
        print(f'    {lab:22s} {a:>11,}   with (23,86) {b:>9,}  {b / a if a else 0:.3%}')

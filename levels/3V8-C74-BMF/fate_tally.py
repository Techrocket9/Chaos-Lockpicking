#!/usr/bin/env python3
"""fate_tally.py: read fate_sample's output (every Bob-omb's fate in random trials) for the question why the fifth
Bob-omb misses (23,86) when the other four free the other twelve lit tiles (README, 2026-12-11).

For each trial and each Bob-omb taken as "the fifth": R = it is crushed with its centre within reach of (23,86)
(|dx| + |dy| <= 2), and O = how many of the other twelve lit tiles the other four free. Prints the base rates of each
fate, R by time (early: before the flip) and place, and R against O: if the fifth's chance of R does not fall as O
rises, a win's chance is (inputs where four free all twelve) x (base rate of R).
  python3 -I levels/3V8-C74-BMF/fate_tally.py extracted/levels/3V8-C74-BMF/simwork/odds/fates_*.txt
"""
import collections, sys
COIN = [(3, 88), (4, 91), (4, 93), (4, 95), (5, 90), (5, 96), (7, 96), (9, 96), (18, 84), (18, 86), (18, 88), (19, 86), (23, 86), (5, 88), (20, 85)]
FLIP = 4931   # dump label of the flip (the game log's 4,930)
def freed(tile):
    return sum(1 << i for i, c in enumerate(COIN[:13]) if abs(c[0] - tile[0]) + abs(c[1] - tile[1]) <= 2)
C = collections.Counter
n = 0; fate = C(); rwhen = C(); rtile = C(); byO = collections.defaultdict(C); bad = 0; anyR = 0; byK = collections.defaultdict(C)
dep = collections.defaultdict(C); gave = 0
for path in sys.argv[1:]:
    for ln in open(path):
        f = ln.split()
        if len(f) != 22: continue
        res = int(f[1], 16)
        if res >> 16 & 1: gave += 1; continue
        K = bin(int(f[0], 16)).count('1')
        B = []
        for i in range(5):
            st, t, x, y = int(f[2 + 4 * i]), int(f[3 + 4 * i]), float(f[4 + 4 * i]), float(f[5 + 4 * i])
            tile = (int(x // 16), int((y + 8) // 16)) if st == 2 else None
            B.append((st, t, tile, freed(tile) if tile else 0))
        n += 1
        if (sum(b[3] for b in B) and 0) or (__import__('functools').reduce(lambda a, b: a | b[3], B, 0) != res & 0x1fff): bad += 1
        Rs = [b[0] == 2 and b[3] >> 12 & 1 for b in B]
        anyR += any(Rs); byK[K]['n'] += 1; byK[K]['R'] += any(Rs)
        byK[K]['dead'] += sum(b[0] != 1 for b in B); byK[K]['early'] += sum(b[0] == 2 and b[1] < FLIP for b in B)
        for i, b in enumerate(B):
            st, t, tile, fr = b
            kind = 'alive' if st == 1 else 'knocked out' if st == 3 else ('crushed early' if t < FLIP else 'crushed at the flip' if t == FLIP else 'crushed after the flip')
            fate[kind] += 1
            if Rs[i]:
                rwhen['early' if t < FLIP else 'flip' if t == FLIP else 'late'] += 1; rtile[(tile, 'early' if t < FLIP else 'flip')] += 1
            O = 0
            for j, o in enumerate(B):
                if j != i: O |= o[3]
            O = bin(O & 0xfff).count('1')
            byO[O]['n'] += 1; byO[O]['R'] += Rs[i]; byO[O]['Re'] += Rs[i] and t < FLIP; byO[O]['dead'] += st != 1
            # what the others look like when this one is R (early), against all
            oth = [o for j, o in enumerate(B) if j != i]
            key = 'R early' if Rs[i] and t < FLIP else 'R flip' if Rs[i] else 'not R'
            dep[key]['n'] += 1
            dep[key]['others knocked out'] += sum(o[0] == 3 for o in oth)
            dep[key]['others crushed early'] += sum(o[0] == 2 and o[1] < FLIP for o in oth)
            dep[key]['others crushed at flip'] += sum(o[0] == 2 and o[1] >= FLIP for o in oth)
            dep[key]['others centred (18,86)'] += sum(o[2] == (18, 86) for o in oth)
            dep[key]['others freeing a left tile'] += sum(bool(o[3] & 0xff) for o in oth)
print(f'{n} trials ({gave} more gave up); deaths disagree with the result word in {bad}')
tot = 5 * n
print('one Bob-omb\'s fate:', ', '.join(f'{k} {100 * v / tot:.2f}%' for k, v in fate.most_common()))
r = sum(rwhen.values()) / tot
print(f'R (crushed within reach of (23,86)): {sum(rwhen.values())} of {tot} Bob-ombs = {100 * r:.3f}% each; by time {dict(rwhen)}; some R in {100 * anyR / n:.2f}% of trials')
print('R by centre tile:', ', '.join(f'{k[0]} {k[1]} {v}' for k, v in rtile.most_common(14)))
print('by blocks K: ' + '; '.join(f'K={K}: {c["n"]} trials, R in {100 * c["R"] / c["n"]:.2f}%, dead per trial {c["dead"] / c["n"]:.2f}, early crushes per trial {c["early"] / c["n"]:.2f}' for K, c in sorted(byK.items())))
print('\nthe fifth\'s chance of R against the other twelve tiles the other four free (O):')
print('  O   Bob-ombs      R      %     (early R %)   fifth dead %')
for O in sorted(byO):
    c = byO[O]
    print(f' {O:2d} {c["n"]:9d} {c["R"]:7d}  {100 * c["R"] / c["n"]:6.3f}   {100 * c["Re"] / c["n"]:6.3f}        {100 * c["dead"] / c["n"]:5.1f}')
print('\nthe other four, per Bob-omb, by what the fifth did:')
for key in ('not R', 'R early', 'R flip'):
    c = dep[key]
    if c['n']: print(f'  fifth {key:8s} ({c["n"]}): ' + ', '.join(f'{k} {v / (4 * c["n"]):.4f}' for k, v in c.items() if k != 'n'))

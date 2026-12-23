"""sym_probe.py: is the chamber's result unchanged by some changes of the input (an exploitable symmetry or redundancy)?

  python3 -I levels/3V8-C74-BMF/sym_probe.py gen <good masks file> <out dir> [n_random] [seed]
  python3 -I levels/3V8-C74-BMF/sym_probe.py report <out dir>

`gen` writes in_*.txt for `chs_cpu one` (run at the plain route's state of each input's own block count, as a player
would): for n_random random 11-block inputs (2 or 3 springs, the search's current mix) every one-block removal and one
random same-kind swap per hit block; for each "good" input (game-checked 22/24 and 23/24, and the search's NEAR lines)
every removal and every same-kind swap. `report` compares each variant's result word (freed tiles and dead count) with
its base's: the share of removals and swaps that leave it unchanged, by block, overall and for non-trivial bases
(three or more dead, or four or more lit), and the swap pairs that most often leave it unchanged.
Bits: 0..18 springs x 4..22, 19..37 P-switches x 4..22."""
import sys, os, re, random, itertools
from collections import defaultdict

def name(b): return 'spring x%d' % (b + 4) if b < 19 else 'P-sw x%d' % (b - 15)
def bits(m): return [b for b in range(38) if m >> b & 1]

def gen(goodfile, out, n_random=3000, seed=2511251):
    rnd = random.Random(seed)
    good = sorted({int(l.split()[0], 16) for l in open(goodfile) if re.match(r'[0-9a-f]{10}\b', l)})
    bases, lines = [], set()
    for _ in range(n_random):
        s = rnd.choice((2, 3))
        m = sum(1 << b for b in rnd.sample(range(19), s)) | sum(1 << b for b in rnd.sample(range(19, 38), 11 - s))
        bases.append(('R', m))
    bases += [('G', m) for m in good]
    for kind, m in bases:
        lines.add(m)
        for b in bits(m):
            lines.add(m & ~(1 << b))
            same = [c for c in (range(19) if b < 19 else range(19, 38)) if not m >> c & 1]
            for c in (same if kind == 'G' else [rnd.choice(same)]):
                lines.add(m & ~(1 << b) | 1 << c)
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, 'bases.txt'), 'w') as f:
        for kind, m in bases: f.write('%s %010x\n' % (kind, m))
    L = sorted(lines); P = 3
    for p in range(P):
        with open(os.path.join(out, 'in_%d.txt' % p), 'w') as f:
            for m in L[p::P]: f.write('%010x\n' % m)
    print(len(bases), 'bases,', len(L), 'trials in', P, 'parts')

def report(out):
    res = {}
    for fn in os.listdir(out):
        if fn.startswith('out_'):
            for ln in open(os.path.join(out, fn)):
                m = re.match(r'([0-9a-f]{10}) freed ([0-9a-f]{4}) \((\d+) of 13\) dead (\d)', ln)
                if m: res[int(m[1], 16)] = (m[2], int(m[3]), int(m[4]), 'random' in ln)
    bases = [(l.split()[0], int(l.split()[1], 16)) for l in open(os.path.join(out, 'bases.txt'))]
    print(len(res), 'results')
    for kind, label in (('R', 'random 11-block inputs'), ('G', 'good inputs (22/24, 23/24 and NEAR lines)')):
        for filt, fl in ((lambda r: True, 'all'), (lambda r: r[2] >= 3 or r[1] >= 4, 'non-trivial (3+ dead or 4+ lit)')):
            rem = [0, 0]; sw = [0, 0]; per = defaultdict(lambda: [0, 0]); pair = defaultdict(lambda: [0, 0])
            nb = dup = 0; coinfree = [0, 0]
            for k, m in bases:
                if k != kind or m not in res or not filt(res[m]): continue
                r0 = res[m][:3]; nb += 1; anyd = False
                for b in bits(m):
                    v = m & ~(1 << b)
                    if v in res:
                        same = res[v][:3] == r0; rem[0] += same; rem[1] += 1; per[b][0] += same; per[b][1] += 1; anyd |= same
                        cf = not res[m][3]; coinfree[0] += same and cf; coinfree[1] += cf
                    for c in (range(19) if b < 19 else range(19, 38)):
                        v = m & ~(1 << b) | 1 << c
                        if c != b and not m >> c & 1 and v in res:
                            same = res[v][:3] == r0; sw[0] += same; sw[1] += 1
                            key = (min(b, c), max(b, c)); pair[key][0] += same; pair[key][1] += 1
                dup += anyd
            if not nb: continue
            print('\n%s, %s: %d bases' % (label, fl, nb))
            print('  removing one block leaves the result word unchanged: %d of %d (%.1f%%); bases with at least one such'
                  ' removal (a repeat of a 10-block input): %d (%.1f%%)' % (rem[0], rem[1], 100 * rem[0] / max(rem[1], 1), dup, 100 * dup / nb))
            print('  swapping a block for another of its kind leaves it unchanged: %d of %d (%.1f%%)' % (sw[0], sw[1], 100 * sw[0] / max(sw[1], 1)))
            top = sorted(per.items(), key=lambda x: -x[1][0] / max(x[1][1], 1))
            print('  removal unchanged, by block (highest):', ', '.join('%s %.0f%% (%d)' % (name(b), 100 * a / n, n) for b, (a, n) in top[:8] if n))
            print('  lowest:', ', '.join('%s %.0f%% (%d)' % (name(b), 100 * a / n, n) for b, (a, n) in top[-5:] if n))
            tp = sorted(((a / n, a, n, k) for k, (a, n) in pair.items() if n >= 8), reverse=True)[:8]
            if tp: print('  swap pairs most often equivalent (at least 8 tries):', ', '.join('%s<->%s %d/%d' % (name(k[0]), name(k[1]), a, n) for f, a, n, k in tp))

if __name__ == '__main__':
    if sys.argv[1] == 'gen': gen(sys.argv[2], sys.argv[3], *(int(x) for x in sys.argv[4:6]))
    else: report(sys.argv[2])

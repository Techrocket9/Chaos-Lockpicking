#!/usr/bin/env python3
"""Check round-bit runs (courses r0000..r1111 of microcourse.py) against the predicted exits.
Usage: python3 -I research/secure_hash/tools/roundbit_check.py NAME [NAME ...]
For each column of each run: where the probe was predicted to end (build/micro/NAME.expect: column's left tile and
L or R), which bin it was seen in (colour blobs on the bins' row in the screenshots), and the first screenshot
that shows it there. A probe seen in neither bin by the end of the run is reported as 'none'."""
import sys, os, re
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
from track import blobs
BUILD = os.path.join(HERE, '..', 'build')
if __name__ == '__main__':
    ok = bad = 0
    for name in sys.argv[1:]:
        d = os.path.join(BUILD, 'runs', name)
        exp = dict(v.split(':') for v in open(os.path.join(BUILD, 'micro', name + '.expect')).read().split())
        shots = sorted(int(m.group(1)) for f in os.listdir(d) if (m := re.match(r'recomp_frame_(\d+)\.png', f)))
        bits = name[1:]
        for k, (e, want) in enumerate(sorted(exp.items(), key=lambda t: int(t[0]))):
            e = int(e); seen = {'L': None, 'R': None}
            for s in shots:
                if s < 300: continue
                for side, (x0, x1) in (('L', (e - 2, e + 2)), ('R', (e + 3, e + 7))):
                    if seen[side] is None and blobs(d, s, 5, 'goomba', x0, x1): seen[side] = s
            got = ''.join(sd for sd in 'LR' if seen[sd] is not None) or 'none'
            first = min((v for v in seen.values() if v is not None), default=None)
            good = got == want; ok += good; bad += not good
            a, b, c, dd = (int(ch) for ch in bits)
            print(f'{name} a b c d k = {a} {b} {c} {dd} {k}: Simon bit {(a & b) ^ c ^ dd ^ k}, predicted {want}, seen {got}'
                  f'{"" if first is None else f" (first at update {first})"}  {"ok" if good else "MISMATCH"}')
    print(f'{ok} as predicted, {bad} not')

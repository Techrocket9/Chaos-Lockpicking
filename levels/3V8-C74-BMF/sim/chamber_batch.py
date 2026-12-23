#!/usr/bin/env python3
"""Makes chamber_batch.c's input from batch/enum5.trials.jsonl: one line per input,
"<mask> <n> (<update> <serial> <x> <y>)*" with the parachute Bob-ombs' deaths (profile 136; updates as the log gives
them, one less than the dump's label). Usage (repo root):
  python3 -I levels/3V8-C74-BMF/sim/chamber_batch.py [N [skip [min_deaths]]] | extracted/levels/3V8-C74-BMF/simwork/chamber/chamber_batch [-q]
min_deaths: only inputs where the game kills at least that many parachute Bob-ombs (the ones a win needs).
Environment: CHB_FILE (default batch/enum5.trials.jsonl), CHB_MINB / CHB_MAXB (blocks hit, inclusive); trials that
ended before 4,931 (their "end") are skipped.
chamber_batch prints the exact rate by the game's deaths and by the number of blocks hit as well."""
import sys, json, os
N = int(sys.argv[1]) if len(sys.argv) > 1 else 10**9
skip = int(sys.argv[2]) if len(sys.argv) > 2 else 0
mind = int(sys.argv[3]) if len(sys.argv) > 3 else 0
k = 0
minb = int(os.environ.get('CHB_MINB', '0')); maxb = int(os.environ.get('CHB_MAXB', '38'))
for l in open(os.environ.get('CHB_FILE', 'extracted/levels/3V8-C74-BMF/batch/enum5.trials.jsonl')):
    d = json.loads(l)
    if '@' in d['name'] or '~' in d['name']: continue
    if d.get('end', 4946) < 4931 or 'fail' in d: continue
    if not (minb <= bin(int(d['name'], 16)).count('1') <= maxb): continue
    if mind and sum(1 for x in d['die'] if x[2] == 136) < mind: continue
    k += 1
    if k <= skip: continue
    ds = [x for x in d['die'] if x[2] == 136]
    print(d['name'], len(ds), *(f'{x[0]} {x[1]} {x[3]!r} {x[4]!r}' for x in ds))
    if k >= skip + N: break

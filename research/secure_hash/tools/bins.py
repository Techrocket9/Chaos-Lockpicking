#!/usr/bin/env python3
"""Count walkers in bins from a run's screenshots (colour blobs, see track.py).
Usage: python3 -I research/secure_hash/tools/bins.py RUNDIR ROW KIND X0 X1 [X0 X1 ...]
Each X0 X1 pair is one bin (tiles, X1 exclusive; keep walls out of the range, they match the Goomba colour).
Prints the count in every bin for every tenth screenshot and the largest count seen in the last quarter of the run.
Walkers that overlap count as one, so the largest count is a lower bound."""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from track import blobs
if __name__ == '__main__':
    d, row, kind = sys.argv[1], int(sys.argv[2]), sys.argv[3]
    r = [int(v) for v in sys.argv[4:]]; bins = list(zip(r[0::2], r[1::2]))
    shots = sorted(int(m.group(1)) for f in os.listdir(d) if (m := re.match(r'recomp_frame_(\d+)\.png', f)))
    best = [0] * len(bins); line = []
    for i, s in enumerate(shots):
        late = i >= len(shots) * 3 // 4
        if not (late or i % 10 == 0): continue
        c = [len(blobs(d, s, row, kind, x0, x1)) for x0, x1 in bins]
        if late: best = [max(a, b) for a, b in zip(best, c)]
        if i % 10 == 0: line.append(f'{s}:' + '/'.join(map(str, c)))
    print(os.path.basename(os.path.normpath(d)), ' '.join(line))
    print('   most seen late in the run:', '  '.join(f'tiles {x0}..{x1 - 1}: {b}' for (x0, x1), b in zip(bins, best)))

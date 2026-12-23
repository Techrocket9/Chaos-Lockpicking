#!/usr/bin/env python3
"""check_pad_order.py <run folder>: did a played run hit the blocks in the order its pad was made for?

    .venv/bin/python -I levels/3V8-C74-BMF/check_pad_order.py extracted/levels/3V8-C74-BMF/runs/<name>

The folder holds run.pad and run.pad.hits (make_pad.py --spring-order / --pswitch-order), trace.bin and live.bin
(recomp/run_course.sh with LOCK_LIVE_OUT=<folder>/live.bin LOCK_LIVE_FROM=2190). Checks: Mario's x at every hit
against the pad's expectation, and the items' serials at 2,190: the order of the serials within each kind must be the
order asked for, with the items on the right blocks (springs wait at row 124, P-switches at row 122).
"""
import os, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); P = os.path.dirname(os.path.dirname(H)); sys.path.insert(0, f'{P}/tools')
from read_live import records
R = sys.argv[1]
hits = [(int(a), w, int(t), float(x)) for a, w, t, x in (l.split() for l in open(f'{R}/run.pad.hits'))]
tr = {}
for l in subprocess.run([sys.executable, '-I', f'{P}/tools/read_trace.py', f'{R}/trace.bin', '1'], capture_output=True, text=True).stdout.split('\n'):
    p = l.split()
    if len(p) > 8 and p[0].isdigit(): tr[int(p[0])] = float(p[6])
worst = max(abs(tr[a] - x) for a, w, t, x in hits); ok = worst < 0.02
print(f'Mario at the {len(hits)} hits: furthest from the pad\'s plan {worst:.3f} px', '' if ok else '  <-- NOT AS PLANNED')
items = {}
for pos, px, py, count, a in records(f'{R}/live.bin'):
    for r in a:
        if int(r['prof']) in (48, 49) and float(r['y']) / 16 > 110: items[int(r['serial'])] = ('S' if int(r['prof']) == 48 else 'P', int(float(r['x']) // 16))
    break
got = [(w, t) for s, (w, t) in sorted(items.items())]; want = [(w, t) for a, w, t, x in hits]
print('items by serial:', ' '.join(f'{w}{t}' for w, t in got)); print('asked for:      ', ' '.join(f'{w}{t}' for w, t in want))
print('ORDER AS ASKED' if got == want and ok else 'ORDER OR HITS DIFFER')

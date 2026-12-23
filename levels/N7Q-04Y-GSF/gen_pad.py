#!/usr/bin/env python3
"""Make a pad script for the lock: the (warp-assisted) approach, then one 60-update window per note-block bounce.

Usage: gen_pad.py <bits> <out.pad> [total updates after approach, default 11000]
<bits>: string of 0/1, one per bounce in order; 1 = hold DOWN (duck, no RNG draw), 0 = nothing (the bounce draws once).
Missing bits are 0. With approach_warp.pad the first bounce lands at pad position 563 and then every 60 (measured in
the no-duck run); window k is [533+60k, 593+60k).
"""
import sys
APPROACH = [l for l in open(__file__.rsplit('/', 1)[0] + '/approach_warp.pad').read().split('\n') if l][:-2]
def pad(bits, total=11000):
    n0 = sum(int(l.split()[0]) for l in APPROACH)      # 403 updates of approach before DOWN on the pipe
    # keep the approach's own "120 DOWN" pipe entry, then idle until the first window
    lines = APPROACH + ['120 DOWN']; pos = n0 + 120
    first = 533
    assert pos <= first; lines.append(f'{first-pos} -'); pos = first
    k = 0
    while pos < n0 + total:
        b = bits[k] if k < len(bits) else '0'
        lines.append('60 DOWN' if b == '1' else '60 -'); pos += 60; k += 1
    return '\n'.join(lines) + '\n'
if __name__ == '__main__':
    open(sys.argv[2], 'w').write(pad(sys.argv[1], int(sys.argv[3]) if len(sys.argv) > 3 else 11000))

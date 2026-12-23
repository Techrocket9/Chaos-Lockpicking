#!/usr/bin/env python3
"""The ON/OFF state over a run, read from the colour of one tile in each screenshot (title screen, 1920x1080, 80 px
per tile): an ON/OFF switch is red while ON and blue while OFF.
Usage: python3 -I research/secure_hash/tools/switch_log.py RUNDIR TX TY
Prints every change of colour with the two screenshots it fell between, then the gaps between changes."""
import sys, os, re, subprocess, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from shot_state import png, mean
if __name__ == '__main__':
    d, tx, ty = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]); tmp = tempfile.mkdtemp()
    shots = sorted(int(m.group(1)) for f in os.listdir(d) if (m := re.match(r'recomp_frame_(\d+)\.png', f)))
    last = None; prev = None; changes = []
    for k in shots:
        out = os.path.join(tmp, 't.png')
        subprocess.run(['sips', '-c', '80', '80', '--cropOffset', str(1080 - 80 * (ty + 1)), str(80 * tx),
                        os.path.join(d, f'recomp_frame_{k}.png'), '--out', out], check=True, capture_output=True)
        img = png(out); votes = {'red': 0, 'blue': 0}       # the corners: the middle holds the white lettering
        for x, y in ((12, 12), (68, 12), (12, 68), (68, 68)):
            r, g, bl = mean(img, x, y, 6)
            if r > bl + 60: votes['red'] += 1
            elif bl > r + 60: votes['blue'] += 1
        c = 'red' if votes['red'] >= 2 and votes['red'] > votes['blue'] else 'blue' if votes['blue'] >= 2 else 'empty'
        if last is not None and c != last and c != 'empty':
            changes.append((prev, k, c)); print(f'{last:>5s} -> {c:<5s} between updates {prev} and {k}')
        if c != 'empty': last = c; prev = k
    print(f'{len(changes)} changes; first screenshot {shots[0]}, last {shots[-1]}')
    if len(changes) > 1: print('gaps:', ' '.join(str(b[1] - a[1]) for a, b in zip(changes, changes[1:])))

#!/usr/bin/env python3
"""Track coloured actors along one tile row in a run's screenshots (title screen, 1920x1080, 80 px per tile).
Usage: python3 -I research/secure_hash/tools/track.py RUNDIR ROW [shell|goomba] [x0 x1]
Prints, per screenshot, the x position in tiles of each blob of the actor's colour in that row, and a straight-line
fit of speed for the first blob between direction changes. Positions are good to about 0.1 tile."""
import sys, os, re, subprocess, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from shot_state import png
KINDS = {'shell': lambda r, g, b: 32 <= r < 80 and 32 <= g < 72 and 64 <= b < 140 and b > g + 12,   # Buzzy shell: navy
         'goomba': lambda r, g, b: 100 <= r < 224 and 64 <= g < 128 and 32 <= b < 96 and r > g + 30}   # Goomba: brown
def blobs(d, shot, row, kind, x0, x1):
    y = int(1080 - (row + 1) * 80); x = x0 * 80; w = (x1 - x0) * 80; out = os.path.join(tempfile.gettempdir(), f'trk_{os.getpid()}.png')
    subprocess.run(['sips', '-c', '80', str(w), '--cropOffset', str(y), str(x), os.path.join(d, f'recomp_frame_{shot}.png'), '--out', out], check=True, capture_output=True)
    iw, ih, bpp, rows = png(out); test = KINDS[kind]; cols = []
    for cx in range(0, iw, 2):
        n = sum(1 for ry in range(10, ih - 4, 3) if test(*rows[ry][cx * bpp:cx * bpp + 3]))
        cols.append(n >= 4)
    res = []; start = None
    for i, c in enumerate(cols + [False]):
        if c and start is None: start = i
        if not c and start is not None:
            if i - start >= 8: res.append(x0 + (start + i) / 80)       # (columns are 2 px: centre = (start+i)/2*2/80)
            start = None
    return res
if __name__ == '__main__':
    d, row = sys.argv[1], int(sys.argv[2]); kind = sys.argv[3] if len(sys.argv) > 3 else 'shell'
    x0, x1 = (int(sys.argv[4]), int(sys.argv[5])) if len(sys.argv) > 5 else (9, 23)
    shots = sorted(int(m.group(1)) for f in os.listdir(d) if (m := re.match(r'recomp_frame_(\d+)\.png', f)))
    track = []
    for s in shots:
        b = blobs(d, s, row, kind, x0, x1); track.append((s, b))
        print(f'{s:5d}  ' + '  '.join(f'{v:6.2f}' for v in b))
    # speed of the first blob over each monotonic run of at least 4 samples
    seq = [(s, b[0]) for s, b in track if len(b) == 1]; run = []
    def fit(run):
        if len(run) >= 4:
            n = len(run); mx = sum(p[0] for p in run) / n; my = sum(p[1] for p in run) / n
            k = sum((p[0] - mx) * (p[1] - my) for p in run) / sum((p[0] - mx) ** 2 for p in run)
            print(f'  updates {run[0][0]}..{run[-1][0]}: {k * 16:+.3f} px per update ({abs(1 / k):.1f} updates per tile)')
    for p in seq:
        if len(run) >= 2 and ((p[1] - run[-1][1]) * (run[-1][1] - run[-2][1]) < 0 or p[0] - run[-1][0] > 40): fit(run); run = []
        run.append(p)
    fit(run)

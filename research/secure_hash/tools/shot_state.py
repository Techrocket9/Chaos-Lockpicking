#!/usr/bin/env python3
"""Read the ON/OFF state from a run's screenshots without an image library: crop with sips, decode the small PNG with
zlib, and classify the colour at given points. Written for the toggle1 course (switch and two dotted-line blocks at
fixed screen positions on the title screen, 1920x1080 captures).
Usage: python3 -I research/secure_hash/tools/shot_state.py research/secure_hash/build/runs/toggle1"""
import sys, os, re, struct, zlib, subprocess, tempfile
CROP = (700, 740, 620, 200)                     # x, y, w, h in the 1920x1080 frame
POINTS = {'switch': (57, 125), 'blue block': (380, 60), 'red block': (539, 60)}   # centres inside the crop
def png(path):
    d = open(path, 'rb').read(); assert d[:8] == b'\x89PNG\r\n\x1a\n'; o = 8; idat = b''
    while o < len(d):
        n, t = struct.unpack_from('>I4s', d, o); body = d[o + 8:o + 8 + n]; o += 12 + n
        if t == b'IHDR': w, h, depth, ctype, _, _, inter = struct.unpack('>IIBBBBB', body)
        elif t == b'IDAT': idat += body
    assert depth == 8 and inter == 0 and ctype in (2, 6), (depth, ctype, inter)
    bpp = 4 if ctype == 6 else 3; raw = zlib.decompress(idat); stride = w * bpp; rows = []; prev = bytearray(stride)
    for y in range(h):
        f = raw[y * (stride + 1)]; cur = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = cur[i - bpp] if i >= bpp else 0; b = prev[i]; c = prev[i - bpp] if i >= bpp else 0
            if f == 1: cur[i] = (cur[i] + a) & 255
            elif f == 2: cur[i] = (cur[i] + b) & 255
            elif f == 3: cur[i] = (cur[i] + (a + b) // 2) & 255
            elif f == 4:
                p = a + b - c; pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                cur[i] = (cur[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(cur); prev = cur
    return w, h, bpp, rows
def mean(img, cx, cy, r=10):
    w, h, bpp, rows = img; s = [0, 0, 0]; n = 0
    for y in range(cy - r, cy + r + 1):
        for x in range(cx - r, cx + r + 1):
            for k in range(3): s[k] += rows[y][x * bpp + k]
            n += 1
    return tuple(v // n for v in s)
def colour(rgb):
    r, g, b = rgb
    if r > 150 and r > 1.5 * b and r > 1.3 * g: return 'red'
    if b > 130 and b > 1.3 * r and b >= g: return 'blue'
    return 'empty'
if __name__ == '__main__':
    d = sys.argv[1]; tmp = tempfile.mkdtemp()
    shots = sorted(int(m.group(1)) for f in os.listdir(d) if (m := re.match(r'recomp_frame_(\d+)\.png', f)))
    print('update  ' + '  '.join(f'{k:>18s}' for k in POINTS))
    for k in shots:
        out = os.path.join(tmp, f'{k}.png'); x, y, w, h = CROP
        subprocess.run(['sips', '-c', str(h), str(w), '--cropOffset', str(y), str(x), os.path.join(d, f'recomp_frame_{k}.png'),
                        '--out', out], check=True, capture_output=True)
        img = png(out)
        cols = [mean(img, *p) for p in POINTS.values()]
        print(f'{k:6d}  ' + '  '.join(f'{colour(c):>5s} {str(c):>12s}' for c in cols))

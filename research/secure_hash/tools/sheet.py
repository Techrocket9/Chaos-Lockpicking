#!/usr/bin/env python3
"""Contact sheets from a run's screenshots, without an image library (sips crops and shrinks, this decodes and tiles).
Usage: python3 -I research/secure_hash/tools/sheet.py RUNDIR [x y w h] [shrink] [columns] [per sheet]
Defaults suit the title screen at 1920x1080 (80 px per tile): the strip of rows 1.5 to 8, columns 7 to 24.
Writes RUNDIR/sheet_<n>.png; frames run left to right, top to bottom, in update order; prints which updates are on
each sheet. A white bar separates frames."""
import sys, os, re, struct, zlib, subprocess, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from shot_state import png
def encode(w, h, rows):
    raw = b''.join(b'\0' + bytes(r) for r in rows)
    def chunk(t, b): return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b))
    return b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b'')
def main(d, box=(560, 120, 1360, 520), shrink=4, cols=4, per=32):
    shots = sorted(int(m.group(1)) for f in os.listdir(d) if (m := re.match(r'recomp_frame_(\d+)\.png', f)))
    tmp = tempfile.mkdtemp(); x, y, w, h = box; tw, th = w // shrink, h // shrink; gap = 3
    for s in range(0, len(shots), per):
        part = shots[s:s + per]; nrow = (len(part) + cols - 1) // cols
        W, H = cols * (tw + gap), nrow * (th + gap); sheet = [bytearray(b'\xff' * (3 * W)) for _ in range(H)]
        for k, u in enumerate(part):
            out = os.path.join(tmp, f'{u}.png')
            subprocess.run(['sips', '-c', str(h), str(w), '--cropOffset', str(y), str(x), os.path.join(d, f'recomp_frame_{u}.png'), '--out', out], check=True, capture_output=True)
            subprocess.run(['sips', '-z', str(th), str(tw), out], check=True, capture_output=True)
            iw, ih, bpp, rows = png(out); ox, oy = (k % cols) * (tw + gap), (k // cols) * (th + gap)
            for r in range(min(ih, th)):
                row = rows[r]
                if bpp == 4: row = bytearray(b for i in range(0, len(row), 4) for b in row[i:i + 3])
                sheet[oy + r][3 * ox:3 * ox + 3 * min(iw, tw)] = row[:3 * min(iw, tw)]
        name = os.path.join(d, f'sheet_{s // per}.png'); open(name, 'wb').write(encode(W, H, sheet))
        print(name, f'{W}x{H}', 'updates', part)
if __name__ == '__main__':
    a = sys.argv[2:]
    box = tuple(map(int, a[:4])) if len(a) >= 4 else (560, 120, 1360, 520)
    rest = a[4:] if len(a) >= 4 else a
    main(sys.argv[1], box, *(int(v) for v in rest))

#!/usr/bin/env python3
"""Write claw_tables.h: the two lookup tables the claw's swing uses (sead's sine/cosine table and its arctangent
table). Both are plain mathematics, so they are computed here, and compared with the game image when it is there.

Usage (repo root): .venv/bin/python -I levels/3V8-C74-BMF/sim/claw_tables_gen.py
  sine table, main+0x23385b8 (v3.0.3): 256 rows {sin, next sin - sin, cos, next cos - cos} for angle i/256 turn;
    the values that are zero in exact arithmetic are stored as 0.
  arctangent table, main+0x23395c8: 129 rows {u32 trunc(atan(k/128) / 2pi * 2^32), float(next - this)}.
"""
import os, struct, math
import numpy as np
H = os.path.dirname(os.path.abspath(__file__))
i = np.arange(257)
s = np.sin(i * (2 * np.pi / 256)); c = np.cos(i * (2 * np.pi / 256))
s[[0, 128, 256]] = 0.0; c[[64, 192]] = 0.0
sn = np.zeros((256, 4), np.float32)
sn[:, 0] = s[:256]; sn[:, 1] = (s[1:] - s[:-1]); sn[:, 2] = c[:256]; sn[:, 3] = (c[1:] - c[:-1])
k = np.arange(130)
base = np.floor(np.arctan(k / 128.0) / (2 * np.pi) * 2.0 ** 32).astype(np.int64)
at_b = base[:129].astype(np.uint32); at_s = (base[1:] - base[:-1]).astype(np.float32)
img = os.path.join(H, '..', '..', '..', 'extracted', 'v3.0.3', 'main.elfless.bin')
if os.path.exists(img):
    d = open(img, 'rb').read()
    g = np.frombuffer(d, '<u4', 256 * 4, 0x23385b8).reshape(256, 4)
    ok1 = np.array_equal(g, sn.view('<u4'))
    ga = np.frombuffer(d, '<u4', 129 * 2, 0x23395c8).reshape(129, 2)
    ok2 = np.array_equal(ga[:, 0], at_b) and np.array_equal(ga[:, 1], at_s.view('<u4'))
    print('sine table equals the game image:', ok1, '| arctangent table equals the game image:', ok2)
    if not (ok1 and ok2): raise SystemExit('tables differ from the game image: not written')
else:
    print('game image not found: tables not compared')
def fl(v):
    t = '%.9g' % float(v)          # 9 significant digits give back the same float32
    assert np.float32(t) == np.float32(v)
    return t + ('f' if ('.' in t or 'e' in t) else '.0f')
with open(os.path.join(H, 'claw_tables.h'), 'w') as f:
    f.write('/* Made by claw_tables_gen.py. sead sine/cosine and arctangent tables (see that script). */\n')
    f.write('#ifndef CLAW_TABLES_H\n#define CLAW_TABLES_H\n#include <stdint.h>\n')
    f.write('static const float claw_sin_tbl[256][4] = {\n')
    for r in sn: f.write('  {' + ', '.join(fl(v) for v in r) + '},\n')
    f.write('};\nstatic const uint32_t claw_atan_base[129] = {\n')
    for j in range(0, 129, 8): f.write('  ' + ', '.join(f'{int(v)}u' for v in at_b[j:j + 8]) + ',\n')
    f.write('};\nstatic const float claw_atan_slope[129] = {\n')
    for j in range(0, 129, 8): f.write('  ' + ', '.join(fl(v) for v in at_s[j:j + 8]) + ',\n')
    f.write('};\n#endif\n')
print('wrote claw_tables.h')

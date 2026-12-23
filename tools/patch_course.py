#!/usr/bin/env python3
"""Write an edited copy of a decrypted course with fields of single objects changed (for experiments, never for upload).

Usage: patch_course.py in.decrypted.bin out.decrypted.bin AREA:INDEX:FIELD=VALUE[,FIELD=VALUE...] ...
AREA is main or sub, INDEX the object's number as tools/parse_course.py prints it ('# 75').
Fields: x, y (tiles, as parse_course.py prints them), w, h, fl, cfl, ext (hex allowed), id, cid, link.
Example: patch_course.py c.bin doorstart.bin main:75:x=5,y=2      (move a door next to the start)
"""
import sys, struct
FIELDS = {'w': (0x0A, 'B'), 'h': (0x0B, 'B'), 'fl': (0x0C, 'I'), 'cfl': (0x10, 'I'), 'ext': (0x14, 'I'),
          'id': (0x18, 'h'), 'cid': (0x1A, 'h'), 'link': (0x1C, 'h')}
d = bytearray(open(sys.argv[1], 'rb').read())
for spec in sys.argv[3:]:
    area, idx, sets = spec.split(':'); idx = int(idx)
    base = 0x200 if area == 'main' else 0x2E0E0
    n, = struct.unpack_from('<i', d, base + 0x1C); assert 0 <= idx < n, f'{area} has {n} objects'
    o = base + 0x48 + idx * 0x20
    for s in sets.split(','):
        k, v = s.split('=')
        if k in ('x', 'y'): struct.pack_into('<i', d, o + (0 if k == 'x' else 4), round(float(v) * 160) + 80)
        else: off, fmt = FIELDS[k]; struct.pack_into('<' + fmt, d, o + off, int(v, 0))
    print(f'{area} #{idx}: {sets}')
open(sys.argv[2], 'wb').write(d)

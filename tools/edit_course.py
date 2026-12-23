#!/usr/bin/env python3
"""Write an edited copy of a decrypted course with some object ids removed (for experiments, never for upload).

Usage: edit_course.py in.decrypted.bin out.decrypted.bin [main:ID,ID,...] [sub:ID,ID,...]
Example: edit_course.py c.bin easy.bin main:24 sub:24,43,60   (drop fire bars, spikes, the lava bubble)
"""
import sys, struct
d = bytearray(open(sys.argv[1], 'rb').read())
for spec in sys.argv[3:]:
    area, ids = spec.split(':'); ids = {int(x) for x in ids.split(',')}
    base = 0x200 if area == 'main' else 0x2E0E0
    n, = struct.unpack_from('<i', d, base+0x1C)
    objs = [bytes(d[base+0x48+i*0x20: base+0x48+(i+1)*0x20]) for i in range(n)]
    keep = [o for o in objs if struct.unpack_from('<h', o, 0x18)[0] not in ids]
    blob = b''.join(keep) + bytes(0x20*(n-len(keep)))
    d[base+0x48: base+0x48+n*0x20] = blob
    struct.pack_into('<i', d, base+0x1C, len(keep))
    print(f'{area}: removed {n-len(keep)} objects, {len(keep)} left')
open(sys.argv[2], 'wb').write(d)

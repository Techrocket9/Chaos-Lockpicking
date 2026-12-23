#!/usr/bin/env python3
"""Read a LOCK_ACT_OUT file into arrays. load(path) -> dict(pos, px, py, btn, actor[n,16], vt, x, y, f58, f518)."""
import sys, numpy as np
def load(path):
    d = open(path, 'rb').read(); n = int.from_bytes(d[20:24], 'little')
    rec = np.dtype([('pos', '<i8'), ('px', '<f4'), ('py', '<f4'), ('btn', '<u4'), ('n', '<u4'),
                    ('a', [('ptr', '<u8'), ('vt', '<u8'), ('x', '<f4'), ('y', '<f4'), ('f58', '<u4'), ('f518', '<u4')], n)])
    return np.frombuffer(d[:len(d)//rec.itemsize*rec.itemsize], dtype=rec)
if __name__ == '__main__':
    r = load(sys.argv[1]); print(len(r), 'records, pos', r['pos'][0], '..', r['pos'][-1], 'actors', r['n'][0])

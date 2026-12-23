#!/usr/bin/env python3
"""The seesaw's angle, speed, torque sum and acceleration per update, from a LOCK_MEM_OUT dump or a trial's .fld file.

Importable: mem_series(run) -> dict(pos, ang (degrees), spd, L, acc)   from runs/<run>/mem.bin (cached in struct/)
            fld_series(path) -> pos, ang (degrees), spd                 from a LOCK_TRIAL_FIELDS file "24:844,24:840"
                                                                        (pos as a trial counts: a poke "at N" changes the
                                                                        state of row N, and row N + 1 is the first after it)
Usage: struct_seesaw.py <run> [first last]     a table of the angle every 5 updates
"""
import sys, os, struct, numpy as np
DEG = 360.0 / 2**32
def mem_series(run):
    cache = f'extracted/levels/RRB-LMG-Q4G/struct/{run}.seesaw.npz'
    if os.path.exists(cache): return dict(np.load(cache))
    d = open(f'extracted/levels/RRB-LMG-Q4G/runs/{run}/mem.bin', 'rb').read(); o = 0
    pos = []; ang = []; spd = []; L = []; acc = []
    while o + 24 <= len(d):
        p, addr, ser, prof, n = struct.unpack_from('<qQIHH', d, o); o += 24
        if o + n > len(d): break
        if prof == 24 and n >= 0x850:
            pos.append(p); ang.append(struct.unpack_from('<i', d, o + 0x844)[0]); spd.append(struct.unpack_from('<f', d, o + 0x840)[0])
            L.append(struct.unpack_from('<f', d, o + 0x84c)[0]); acc.append(struct.unpack_from('<f', d, o + 0x83c)[0])
        o += n
    out = dict(pos=np.array(pos), ang=np.array(ang, np.int64) * DEG, spd=np.array(spd, np.float32), L=np.array(L, np.float32), acc=np.array(acc, np.float32))
    np.savez_compressed(cache, **out)
    return out
def fld_series(path):
    d = open(path, 'rb').read()
    first, nf, n = struct.unpack_from('<qII', d, 0)
    a = np.frombuffer(d, '<u4', n * nf, 16).reshape(n, nf)
    return first + np.arange(n), a[:, 0].astype(np.int32).astype(np.int64) * DEG, a[:, 1].copy().view(np.float32)
if __name__ == '__main__':
    s = mem_series(sys.argv[1]); a, b = (int(v) for v in sys.argv[2:4]) if len(sys.argv) > 3 else (12230, 13000)
    m = (s['pos'] >= a) & (s['pos'] <= b)
    for p, g, v, l, ac in list(zip(s['pos'][m], s['ang'][m], s['spd'][m], s['L'][m], s['acc'][m]))[::5]:
        print(f'{p} {g:8.3f} {v:9.5f} {l:8.1f} {ac:9.5f}')

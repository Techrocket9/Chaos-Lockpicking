#!/usr/bin/env python3
"""Read a trial's memory dump (LOCK_TRIAL_DUMP, see recomp/patches/lockhook.c): each chosen actor's first bytes
after every update.

load(path) -> {serial: Actor}; Actor has .prof, .addr, .first (update of row 0), .mem (uint8 array [updates, n]),
.f32(off), .u32(off), .i32(off), .u16(off), .u8(off), .u64(off) -> one value per update, and .at(update) -> row.
As a script: memtrace.py <file.mem> <serial> [from to] lists the 4-byte words of that actor that change in the range.
"""
import sys, struct, collections
import numpy as np
class Actor:
    def __init__(self, prof, addr, first, mem): self.prof, self.addr, self.first, self.mem = prof, addr, first, mem
    def _v(self, off, dt): return self.mem[:, off:off + np.dtype(dt).itemsize].copy().view(dt)[:, 0]
    def f32(self, off): return self._v(off, '<f4')
    def u32(self, off): return self._v(off, '<u4')
    def i32(self, off): return self._v(off, '<i4')
    def u16(self, off): return self._v(off, '<u2')
    def u64(self, off): return self._v(off, '<u8')
    def u8(self, off): return self.mem[:, off]
    def at(self, update): return self.mem[update - self.first]
def load(path):
    d = np.fromfile(path, dtype=np.uint8); o = 0; rows = collections.defaultdict(list); meta = {}
    n = len(d); buf = d.tobytes()
    while o + 24 <= n:
        pos, addr, serial, prof, ln = struct.unpack_from('<qQIHH', buf, o); o += 24
        rows[serial].append((pos, o)); meta[serial] = (prof, addr, ln); o += ln
    out = {}
    for s, v in rows.items():
        prof, addr, ln = meta[s]; first = v[0][0]
        mem = np.stack([d[q:q + ln] for _, q in v])
        out[s] = Actor(prof, addr, first, mem)
    return out
if __name__ == '__main__':
    A = load(sys.argv[1]); a = A[int(sys.argv[2])]
    lo = int(sys.argv[3]) - a.first if len(sys.argv) > 3 else 0; hi = int(sys.argv[4]) - a.first if len(sys.argv) > 4 else len(a.mem)
    m = a.mem[lo:hi]; w = m[:, :m.shape[1] // 4 * 4].copy().view('<u4')
    print(f'serial {sys.argv[2]} profile {a.prof} at {a.addr:#x}, updates {a.first + lo}..{a.first + hi - 1}')
    for i in range(w.shape[1]):
        col = w[:, i]; nd = len(np.unique(col))
        if nd > 1:
            f = col.view('<f4'); isf = np.all(np.isfinite(f)) and np.all((np.abs(f) < 1e7) & ((np.abs(f) > 1e-6) | (col == 0) | (col == 0x80000000)))
            ch = int(np.count_nonzero(col[1:] != col[:-1]))
            show = ' '.join(f'{x:.5g}' for x in f[:6]) if isf else ' '.join(f'{x:#x}' for x in col[:6])
            print(f'+{i * 4:#05x} distinct {nd:5d} changes {ch:5d} {"f" if isf else "x"}  {show}')

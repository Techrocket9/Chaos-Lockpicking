#!/usr/bin/env python3
"""Read a guest heap dump made in a trial (LOCK_TRIAL_HEAPDUMP, recomp/patches/lockhook.c).

    from read_heapdump import Heap
    h = Heap(path); h.u64(addr); h.u32(addr); h.f32(addr); h.read(addr, n); h.has(addr)
The file is records {u64 guest address, u64 length} + bytes: every mapped page of the guest heap and of the modules'
data after one update of one trial. Guest addresses are the game's own (main is at 0x7000000000 in v3.0.3's recomp),
so pointers read out of an actor dump can be followed here. As a script: read_heapdump.py <file> [<hex addr> [n]]
lists the mapped runs, or prints n (default 0x100) bytes at an address as hex words and floats.
"""
import sys, struct, mmap, bisect
class Heap:
    def __init__(self, path):
        self.f = open(path, 'rb'); self.m = mmap.mmap(self.f.fileno(), 0, access=mmap.ACCESS_READ)
        self.runs = []; o = 0; n = len(self.m)
        while o + 16 <= n:
            a, l = struct.unpack_from('<QQ', self.m, o); self.runs.append((a, l, o + 16)); o += 16 + l
        self.runs.sort(); self.starts = [r[0] for r in self.runs]
    def _at(self, addr, n):
        i = bisect.bisect_right(self.starts, addr) - 1
        if i < 0: return None
        a, l, o = self.runs[i]
        return o + (addr - a) if addr + n <= a + l else None
    def has(self, addr, n=1): return self._at(addr, n) is not None
    def read(self, addr, n):
        o = self._at(addr, n)
        if o is None: raise KeyError(f'{addr:#x} (+{n:#x}) is not in the dump')
        return self.m[o:o + n]
    def u64(self, a): return struct.unpack('<Q', self.read(a, 8))[0]
    def u32(self, a): return struct.unpack('<I', self.read(a, 4))[0]
    def i32(self, a): return struct.unpack('<i', self.read(a, 4))[0]
    def u16(self, a): return struct.unpack('<H', self.read(a, 2))[0]
    def u8(self, a): return self.read(a, 1)[0]
    def f32(self, a): return struct.unpack('<f', self.read(a, 4))[0]
if __name__ == '__main__':
    h = Heap(sys.argv[1])
    if len(sys.argv) < 3:
        print(f'{len(h.runs)} runs, {sum(r[1] for r in h.runs) / 1048576:.0f} MB')
        for a, l, _ in h.runs[:40]: print(f'{a:#x} +{l:#x}')
    else:
        a = int(sys.argv[2], 16); n = int(sys.argv[3], 0) if len(sys.argv) > 3 else 0x100
        for o in range(0, n, 16):
            b = h.read(a + o, 16); w = struct.unpack('<4I', b); f = struct.unpack('<4f', b)
            print(f'{a + o:#x}: ' + ' '.join(f'{x:08x}' for x in w) + '   ' + ' '.join(f'{x:.6g}' for x in f))

#!/usr/bin/env python3
"""Find where a function of one game version lives in another, by its instruction skeleton.

Usage: .venv/bin/python -I research/secure_hash/tools/match_fn.py v1.0.0 0xADDR [v3.0.3] [N]
Takes N instructions (default 24) at ADDR in the first version, masks what a rebuild changes (branch targets, page
addresses, load/store and add/sub immediates) and lists every place in the other version's text with the same
skeleton. One hit is a good match; none means the code changed (try a smaller N or an address further in).
"""
import sys, os, numpy as np
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..')
TEXT = {'v1.0.0': 0x17d2000, 'v3.0.3': 0x1cbb000}
def words(v): return np.frombuffer(open(os.path.join(R, 'extracted', v, 'main.elfless.bin'), 'rb').read()[:TEXT[v]], dtype='<u4')
def mask(w):
    w = int(w)
    if (w & 0x7C000000) == 0x14000000: return 0xFC000000              # b, bl
    if (w & 0x9F000000) == 0x90000000: return 0x9F00001F              # adrp
    if (w & 0xFF000010) == 0x54000000: return 0xFF00001F              # b.cond
    if (w & 0x7E000000) == 0x34000000: return 0xFF00001F              # cbz, cbnz
    if (w & 0x7E000000) == 0x36000000: return 0xFFF8001F              # tbz, tbnz
    if (w & 0x3B000000) == 0x39000000: return 0xFFC003FF              # ldr/str (unsigned offset)
    if (w & 0x3A000000) == 0x28000000: return 0xFFC07FFF              # ldp/stp
    if (w & 0x1F000000) == 0x11000000: return 0xFFC003FF              # add/sub immediate
    if (w & 0x3B200C00) == 0x38000000: return 0xFFE00FFF              # ldur/stur
    if (w & 0x3B000000) == 0x18000000: return 0xFF00001F              # ldr literal
    return 0xFFFFFFFF
def match(v1, addr, v2, n):
    a = words(v1); b = words(v2); i0 = addr // 4
    hit = np.ones(len(b) - n, dtype=bool)
    for k in range(n):
        m = mask(a[i0 + k])
        hit &= (b[k:len(b) - n + k] & m) == (int(a[i0 + k]) & m)
    return [int(i) * 4 for i in np.nonzero(hit)[0]]
if __name__ == '__main__':
    v1, addr = sys.argv[1], int(sys.argv[2], 16)
    v2 = sys.argv[3] if len(sys.argv) > 3 else 'v3.0.3'; n = int(sys.argv[4]) if len(sys.argv) > 4 else 24
    hits = match(v1, addr, v2, n)
    print(f'{v1} {addr:#x} -> {v2}: ' + (', '.join(hex(h) for h in hits[:8]) or 'no match') + (f' (+{len(hits)-8} more)' if len(hits) > 8 else ''))

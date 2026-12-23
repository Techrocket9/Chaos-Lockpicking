#!/usr/bin/env python3
"""Unpack the game's program file (exefs/main, an NSO) into one flat image laid out as in memory, and find things in it.

Usage: python3 -I re/nso.py <exefs/main> <out.elfless.bin>     prints the text size, rodata, data and bss as hex
Import: unpack(bytes) -> (image, segments, bss). Only the Python library is used.
"""
import hashlib, struct, sys
def lz4_block(src, size):
    out = bytearray(); i = 0; n = len(src)
    while i < n:
        t = src[i]; i += 1; k = t >> 4
        if k == 15:
            while True:
                b = src[i]; i += 1; k += b
                if b != 255: break
        out += src[i:i + k]; i += k
        if i >= n: break
        off = src[i] | src[i + 1] << 8; i += 2; k = (t & 15) + 4
        if t & 15 == 15:
            while True:
                b = src[i]; i += 1; k += b
                if b != 255: break
        p = len(out) - off
        if off >= k: out += out[p:p + k]
        else: s = bytes(out[p:]); out += (s * (k // off + 1))[:k]
    if len(out) != size: raise ValueError(f'unpacked {len(out)} bytes, expected {size}')
    return bytes(out)
def unpack(d):
    if d[:4] != b'NSO0': raise ValueError('not an NSO file (exefs/main starts with NSO0)')
    flags, = struct.unpack_from('<I', d, 0xC); segs = [struct.unpack_from('<III', d, 0x10 + i * 0x10) for i in range(3)]   # file offset, memory offset, size
    packed = struct.unpack_from('<III', d, 0x60); bss, = struct.unpack_from('<I', d, 0x3C); img = bytearray(segs[2][1] + segs[2][2])
    for i, (fo, mo, sz) in enumerate(segs):
        raw = d[fo:fo + packed[i]]; seg = lz4_block(raw, sz) if flags >> i & 1 else raw
        if hashlib.sha256(seg).digest() != d[0xA0 + i * 0x20:0xC0 + i * 0x20]: raise ValueError(f'segment {i} does not match its checksum')
        img[mo:mo + sz] = seg
    return bytes(img), segs, bss
if __name__ == '__main__':
    if len(sys.argv) != 3: sys.exit(__doc__)
    img, s, bss = unpack(open(sys.argv[1], 'rb').read()); open(sys.argv[2], 'wb').write(img); print(hex(s[0][2]), hex(s[1][1]), hex(s[2][1]), hex(bss))

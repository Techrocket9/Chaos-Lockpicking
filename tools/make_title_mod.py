#!/usr/bin/env python3
"""Make a smm2recomp mod folder whose ten title-screen courses are one given encrypted course (.bcd).

Usage: make_title_mod.py <romfs dir> <course_data.bcd> <out mod dir>
The title archives are Yaz0(SARC{title_course_data_NN.bcd}); the .bcd inside has the same 0x5C000 size as any course,
so it is overwritten in place and the archive re-wrapped with a literal-only Yaz0 stream. Run the game with
RECOMP_MOD_DIR=<out mod dir>; the course is then playable on the title screen.
"""
import sys, os, struct
def yaz0_dec(d):
    assert d[:4] == b'Yaz0'; n, = struct.unpack_from('>I', d, 4); out = bytearray(); i = 16
    while len(out) < n:
        flags = d[i]; i += 1
        for b in range(8):
            if len(out) >= n: break
            if flags & (0x80 >> b): out.append(d[i]); i += 1
            else:
                v = (d[i] << 8) | d[i+1]; i += 2
                ln = v >> 12
                if ln == 0: ln = d[i] + 0x12; i += 1
                else: ln += 2
                st = len(out) - (v & 0xFFF) - 1
                for k in range(ln): out.append(out[st+k])
    return bytes(out)
def yaz0_enc_literal(d):
    out = bytearray(b'Yaz0' + struct.pack('>I', len(d)) + bytes(8))
    for i in range(0, len(d), 8): out += b'\xff' + d[i:i+8]
    return bytes(out)
romfs, bcdp, outd = sys.argv[1:4]
bcd = open(bcdp, 'rb').read(); assert len(bcd) == 0x5C000
os.makedirs(os.path.join(outd, 'romfs', 'Course'), exist_ok=True)
for n in range(10):
    name = f'title_course_data_{n:02d}.szs'
    sarc = bytearray(yaz0_dec(open(os.path.join(romfs, 'Course', name), 'rb').read()))
    assert sarc[:4] == b'SARC'
    data_off, = struct.unpack_from('<I', sarc, 0x0C)
    assert sarc[0x14:0x18] == b'SFAT'; nfiles, = struct.unpack_from('<H', sarc, 0x1A); assert nfiles == 1
    s, e = struct.unpack_from('<II', sarc, 0x20 + 8)
    assert e - s == 0x5C000, (e - s)
    sarc[data_off+s:data_off+e] = bcd
    open(os.path.join(outd, 'romfs', 'Course', name), 'wb').write(yaz0_enc_literal(bytes(sarc)))
print('wrote 10 title courses to', outd)

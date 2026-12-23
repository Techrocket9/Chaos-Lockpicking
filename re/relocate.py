#!/usr/bin/env python3
"""Apply R_AARCH64_RELATIVE relocations (base 0) to a flat NSO image so vtables hold real pointers.
Usage: relocate.py main.elfless.bin   (rewrites in place; idempotent)"""
import sys, struct
p = sys.argv[1]; d = bytearray(open(p, 'rb').read())
mod, = struct.unpack_from('<I', d, 4); assert d[mod:mod+4] == b'MOD0'
dyn = mod + struct.unpack_from('<i', d, mod+4)[0]
tags = {}
while True:
    t, v = struct.unpack_from('<QQ', d, dyn); dyn += 16
    if t == 0: break
    tags[t] = v
rela, relasz = tags[7], tags[8]; n = 0; other = 0
for o in range(rela, rela+relasz, 24):
    off, info, add = struct.unpack_from('<QQq', d, o)
    if info & 0xFFFFFFFF == 0x403: struct.pack_into('<Q', d, off, add); n += 1
    else: other += 1
open(p, 'wb').write(d); print(f'{n} relative relocs applied, {other} other; symtab {tags.get(6,0):#x} strtab {tags.get(5,0):#x}')

#!/usr/bin/env python3
"""Print the entry address of the function containing each ADDR (offsets into main.elfless.bin; SMM2VER picks the
version, default v3.0.3). Walks back to a stack-allocating prologue that follows a ret, an unconditional branch or
padding. Usage: SMM2VER=v3.0.3 .venv/bin/python -I research/secure_hash/tools/fstart.py 0xADDR [0xADDR...]"""
import sys, os, struct, capstone
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..')
img = open(os.path.join(R, 'extracted', os.environ.get('SMM2VER', 'v3.0.3'), 'main.elfless.bin'), 'rb').read()
md = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_ARM)
def fstart(a, limit=0x20000):
    p = a & ~3
    while p > max(0, a - limit):
        w0, = struct.unpack_from('<I', img, p - 4)
        ends = w0 == 0xD65F03C0 or w0 == 0 or (w0 & 0xFC000000) == 0x14000000 or w0 == 0xD4200000
        if ends:
            i = next(md.disasm(img[p:p + 4], p), None)
            if i and ((i.mnemonic == 'sub' and i.op_str.startswith('sp, sp')) or
                      (i.mnemonic in ('stp', 'str') and 'sp, #-' in i.op_str)):
                return p
        p -= 4
    return None
if __name__ == '__main__':
    for s in sys.argv[1:]:
        f = fstart(int(s, 16)); print(s, '->', hex(f) if f is not None else 'not found')

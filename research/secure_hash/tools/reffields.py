#!/usr/bin/env python3
"""For a global pointer in main (v3.0.3 by default), list which fields of the pointed-to object each referencing
site touches. Usage:  SMM2VER=v3.0.3 .venv/bin/python -I research/secure_hash/tools/reffields.py 0xGLOBAL [window]

It follows the register that receives the pointer for `window` instructions (default 48), stopping when the register
is overwritten (or, for caller-saved registers, at the next call), and records every load/store through it.
Read-only: uses extracted/<ver>/main.elfless.bin and xrefs.npz like re/tool.py.
"""
import sys, os, re, struct, collections
import numpy as np, capstone
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..')
V = os.environ.get('SMM2VER', 'v3.0.3')
img = open(os.path.join(R, 'extracted', V, 'main.elfless.bin'), 'rb').read()
X = np.load(os.path.join(R, 'extracted', V, 'xrefs.npz'))
md = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_ARM)
def func_start(a):
    p = a & ~3
    while p > 0:
        w, = struct.unpack_from('<I', img, p - 4)
        if w == 0xD65F03C0 or (w & 0xFC000000) == 0x14000000 or w == 0 or w == 0xD4200000: return p
        p -= 4
    return 0
MEM = re.compile(r'\[(\w+)(?:, #(-?0x[0-9a-f]+|-?\d+))?\]')
def follow(site, window, lo):
    """site is the adrp; the pointer is taken by the first `ldr xN, [adrp reg, #lo]` (or `add`) within 6 instructions."""
    ins = list(md.disasm(img[site:site + 4 * (window + 8)], site))
    if not ins or ins[0].mnemonic != 'adrp': return None, []
    areg = ins[0].op_str.split(',')[0].strip(); k = None
    for j, i in enumerate(ins[1:7], 1):
        m = MEM.search(i.op_str)
        if i.mnemonic == 'ldr' and m and m.group(1) == areg and int(m.group(2) or '0', 0) == lo: k = j; direct = False; break
        if i.mnemonic == 'add' and i.op_str.replace(' ', '').endswith(f'{areg},#{lo:#x}'): k = j; direct = True; break
    if k is None: return None, []
    reg = ins[k].op_str.split(',')[0].strip(); out = []
    for i in ins[k + 1:k + 1 + window]:
        ops = i.op_str
        m = MEM.search(ops)
        if m and m.group(1) == reg:
            out.append((i.address, i.mnemonic, int(m.group(2), 0) if m.group(2) else 0, ops))
        dst = ops.split(',')[0].strip()
        wr = i.mnemonic not in ('str', 'strb', 'strh', 'stp', 'stur', 'sturb', 'sturh', 'cmp', 'cbz', 'cbnz', 'tbz', 'tbnz', 'tst')
        if wr and (dst == reg or dst == 'w' + reg[1:]): break
        if i.mnemonic in ('bl', 'blr') and int(reg[1:]) < 19: break
        if i.mnemonic in ('ret', 'b', 'br'): break
    return reg + (' (address of global)' if direct else ''), out
if __name__ == '__main__':
    g = int(sys.argv[1], 16); window = int(sys.argv[2]) if len(sys.argv) > 2 else 48
    sites = sorted(int(s) for s in X['ref_src'][X['ref_dst'] == g])
    hist = collections.Counter(); rows = []
    for s in sites:
        reg, acc = follow(s, window, g & 0xfff)
        for a, mn, off, ops in acc: hist[(('W ' if mn.startswith('st') else 'R ') + mn, off)] += 1
        rows.append((s, reg, acc))
    print(f'{len(sites)} reference sites to {g:#x}\n\nfield histogram (kind, offset): count')
    for (k, off), n in sorted(hist.items(), key=lambda t: (t[0][1], t[0][0])): print(f'  +{off:#06x} {k:8s} x{n}')
    print('\nper site:')
    for s, reg, acc in rows:
        print(f'{s:#9x} (func ~{func_start(s):#x}) {reg}: ' + ', '.join(f'{mn} +{off:#x}@{a:#x}' for a, mn, off, ops in acc))

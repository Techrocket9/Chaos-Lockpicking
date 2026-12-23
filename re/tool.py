#!/usr/bin/env python3
"""RE helpers for the decompressed NSO image (addresses are image-relative).

  tool.py dis ADDR [N]        disassemble N instructions (default: to first ret after ADDR)
  tool.py func ADDR           disassemble the function containing/starting at ADDR (until next prologue-ish boundary)
  tool.py xref ADDR           list BL/B/data references to ADDR
  tool.py str TEXT            find string addresses (exact, NUL-terminated) and their refs
  tool.py callers ADDR        function starts (heuristic) of code calling ADDR
"""
import sys, os, struct, numpy as np, capstone
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'extracted', os.environ.get('SMM2VER', 'v1.0.0'))
img = open(os.path.join(D, 'main.elfless.bin'), 'rb').read()
X = None
RO = {'v1.0.0': 0x17d2000, 'v3.0.3': 0x1cbb000}[os.environ.get('SMM2VER', 'v1.0.0')]
def xr():
    global X
    if X is None: X = np.load(os.path.join(D, 'xrefs.npz'))
    return X
md = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_ARM)
def cstr(a):
    e = img.find(b'\0', a, a+200)
    s = img[a:e]
    try:
        t = s.decode('utf-8')
        if len(t) >= 3 and t.isprintable(): return t
    except Exception: pass
def annotate(ins_list):
    regs = {}
    for i in ins_list:
        note = ''
        if i.mnemonic == 'adrp':
            r, v = i.op_str.split(', '); regs[r] = int(v.lstrip('#'), 16)
        elif i.mnemonic in ('add', 'ldr', 'ldrb', 'ldrh', 'ldrsw', 'str', 'strb', 'strh'):
            ops = i.op_str.replace('[', '').replace(']', '').replace('!', '').split(', ')
            if len(ops) == 3 and ops[1] in regs and ops[2].startswith('#'):
                try:
                    t = regs[ops[1]] + int(ops[2][1:], 16)
                    note = f'  ; {t:#x}'
                    s = cstr(t) if t < len(img) else None
                    if s: note += f' "{s}"'
                    elif i.mnemonic == 'ldr' and ops[0][0] == 's' and t+4 <= len(img): note += f' f={struct.unpack_from("<f", img, t)[0]:g}'
                    elif t+8 <= len(img) and i.mnemonic.startswith('ld'): note += f' [{struct.unpack_from("<Q", img, t)[0]:#x}]'
                except ValueError: pass
        yield f'{i.address:#9x}: {i.mnemonic:7s} {i.op_str}{note}'
def dis(a, n=None, stop_ret=True):
    out = []
    for i in md.disasm(img[a:a+(n*4 if n else 0x4000)], a):
        out.append(i)
        if n is None and i.mnemonic == 'ret': break
    return out
def func_start(a):
    # walk back to a 'stp x29, x30' / 'sub sp' after a ret/b boundary (heuristic)
    p = a & ~3
    while p > 0:
        w, = struct.unpack_from('<I', img, p-4)
        if w == 0xD65F03C0 or (w & 0xFC000000) == 0x14000000 or w == 0 or w == 0xD4200000:  # ret / b / pad / brk
            return p
        p -= 4
    return 0
if __name__ == '__main__':
    c = sys.argv[1]
    if c == 'dis':
        a = int(sys.argv[2], 16); n = int(sys.argv[3]) if len(sys.argv) > 3 else None
        print('\n'.join(annotate(dis(a, n))))
    elif c == 'func':
        a = func_start(int(sys.argv[2], 16)); out = []
        # disassemble until a ret/b followed by something that looks like a new prologue; simple: until ret then stop if next is not reachable... use: stop at first ret whose address is beyond all forward branch targets seen
        maxt = a
        for i in md.disasm(img[a:a+0x20000], a):
            out.append(i)
            if i.mnemonic.startswith('b.') or i.mnemonic in ('cbz', 'cbnz', 'tbz', 'tbnz', 'b'):
                try:
                    t = int(i.op_str.split('#')[-1], 16)
                    if a <= t < a+0x20000 and (i.mnemonic != 'b' or abs(t-i.address) < 0x4000) : maxt = max(maxt, t)
                except ValueError: pass
            if i.mnemonic in ('ret', 'b', 'br') and i.address >= maxt: break
        print('\n'.join(annotate(out)))
    elif c in ('xref', 'callers'):
        a = int(sys.argv[2], 16); x = xr(); res = []
        for k in ('bl', 'b', 'ref'):
            for s in x[k+'_src'][x[k+'_dst'] == a]: res.append((int(s), k))
        # also 8-byte pointers in data (absolute pointers are stored relative-to-0 in this image pre-relocation)
        if c == 'xref':
            for s, k in sorted(res): print(f'{s:#x} {k}  (func ~{func_start(s):#x})')
            q = struct.pack("<Q", a); p = RO
            while True:
                p = img.find(q, p)
                if p < 0: break
                if p % 8 == 0: print(f'{p:#x} ptr')
                p += 1
        else:
            for f in sorted({func_start(s) for s, k in res}): print(f'{f:#x}')
    elif c == 'str':
        q = sys.argv[2].encode()+b'\0'; p = 0
        while True:
            p = img.find(q, p)
            if p < 0: break
            if img[p-1] == 0:
                x = xr(); srcs = x['ref_src'][x['ref_dst'] == p]
                print(f'{p:#x}:', ' '.join(f'{int(s):#x}' for s in srcs))
                qq = struct.pack('<Q', p); pp = 0
                while True:
                    pp = img.find(qq, pp)
                    if pp < 0: break
                    print(f'   ptr at {pp:#x}'); pp += 1
            p += 1
    elif c == 'vt':
        # dump 8-byte pointers around ADDR: tool.py vt ADDR [before] [after]
        a = int(sys.argv[2], 16); b = int(sys.argv[3]) if len(sys.argv) > 3 else 0; n = int(sys.argv[4]) if len(sys.argv) > 4 else 40
        for p in range(a-8*b, a+8*n, 8):
            v, = struct.unpack_from('<Q', img, p)
            s = cstr(v) if RO <= v < len(img) else None
            print(f'{p:#x} [{(p-a)//8:+d}]: {v:#x}' + (f' "{s}"' if s else ''))

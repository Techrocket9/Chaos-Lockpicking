#!/usr/bin/env python3
"""The portable model against the original ../locksim.c, on random inputs and on the inputs that open the lock.
Usage (repo root): python3 -I levels/N7Q-04Y-GSF/portable/test.py [tries]"""
import ctypes as C, os, re, subprocess, sys, tempfile
P = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))); sys.path.insert(0, f'{P}/tools'); import compute
n = int(sys.argv[1]) if len(sys.argv) > 1 else 20000; L = f'{P}/levels/N7Q-04Y-GSF'; d = tempfile.mkdtemp()
open(f'{d}/ref.c', 'w').write(f'#define LOCKSIM_LIB\n#include "{L}/locksim.c"\n' + '''
void ref(const uint32_t *in, int n, uint32_t *out) { init_stream(); KILL_EXT = 1; for (int i = 0; i < n; i++) { uint8_t b[NBITS]; for (int k = 0; k < NBITS; k++) b[k] = in[i * 5 + (k >> 5)] >> (k & 31) & 1;
  Lock s; memset(&s, 0, sizeof s); lock_init(&s); lock_run(&s, b, EVENT); uint32_t c = 0; for (int j = 0; j < 16; j++) c += kill_cell(&s.m[j]); out[i] = c; } }''')
subprocess.run(compute.compiler() + ['-O2', '-ffp-contract=off', '-shared', '-fPIC', '-w', '-o', f'{d}/ref.so', f'{d}/ref.c'], check=True)
src = compute.model_source(f'{L}/portable/lock.c'); cpu = compute.Cpu(src); devs = [cpu] + [compute.Gpu(g, src) for g in compute.gpus()]
ins = [cpu.input(i) for i in range(n)]
bits = [l.split()[-1] for l in open(f'{L}/gpu/solutions.txt') if re.search(r'\b[01]{160}\b', l)]
ins += [[sum((b[w * 32 + k] == '1') << k for k in range(32)) for w in range(5)] for b in bits]
a = (C.c_uint32 * (len(ins) * 5))(*[w for i in ins for w in i]); out = (C.c_uint32 * len(ins))(); C.CDLL(f'{d}/ref.so').ref(a, len(ins), out); ref = list(out); bad = 0
for v in devs: r = v.batch(0, len(ins), inputs=ins); k = sum(x != y for x, y in zip(r, ref)); bad += k; print(f'{v.name}: {len(ins) - k} of {len(ins)} as locksim.c; found inputs score {r[n:]} (in the game: 15, the one that opens it, and 14)'); bad += r[n:] != [15, 14]
sys.exit(bad > 0)

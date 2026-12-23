#!/usr/bin/env python3
"""Check crush.h against the game: 400 trials with the Bob-ombs' memory around the P-switch update.

Usage (repo root): .venv/bin/python -I levels/3V8-C74-BMF/sim/crush_check.py
Builds a small C program around crush.h, feeds it every Bob-omb alive on the dump's update 4,931 (newest first, with
the coins left by earlier explosions) and compares who is crushed with the trial's death list.
"""
import sys, os, json, struct, subprocess, tempfile
H = os.path.dirname(os.path.abspath(__file__)); P = os.path.dirname(os.path.dirname(os.path.dirname(H)))
sys.path.insert(0, os.path.dirname(H)); import memtrace
L = f'{P}/extracted/levels/3V8-C74-BMF'
src = r'''#include <stdio.h>
#include "crush.h"
int main(void) { unsigned coins = CR_ALL; char op; float x, y; int ok = 0, bad = 0, real;
    while (scanf(" %c", &op) == 1) {
        if (op == 'N') coins = CR_ALL;                                             /* new trial */
        else if (op == 'E') { scanf("%f %f", &x, &y); coins = cr_blast(x, y, coins); }   /* an earlier explosion */
        else if (op == 'B') { scanf("%a %a %d", &x, &y, &real); int hit = cr_hit(x, y, coins, 8.0f);
            if (hit == real) ok++; else { bad++; if (bad < 10) printf("mismatch at %.3f %.3f: model %d game %d\n", x, y, hit, real); }
            if (real) coins = cr_blast(x, y, coins); }
    }
    printf("crush.h: %d Bob-ombs agree, %d differ\n", ok, bad); return bad != 0; }'''
d = tempfile.mkdtemp(); open(f'{d}/t.c', 'w').write(src)
subprocess.check_call(['cc', '-O2', '-ffp-contract=off', f'-I{H}', '-o', f'{d}/t', f'{d}/t.c'])
lines = []
for ln in open(f'{L}/batch/crush.trials.jsonl'):
    try: t = json.loads(ln)
    except ValueError: continue
    if 'fail' in t or '@' in t['name']: continue
    try: A = memtrace.load(f"{L}/runs/crush_trace/{t['name']}.mem")
    except Exception: continue
    lines.append('N')
    for dd in sorted(x for x in t['die'] if x[2] == 136 and 2300 < x[0] < 4930): lines.append(f'E {dd[3]!r} {dd[4]!r}')
    dead = {x[1]: (x[3], x[4]) for x in t['die'] if x[2] == 136 and x[0] == 4930}
    for s in sorted(A, reverse=True):
        a = A[s]
        if a.prof != 136 or a.first > 4929 or a.first + len(a.mem) - 1 < 4931: continue
        x, y = struct.unpack_from('<2f', a.at(4931), 0x230)
        if s in dead: x, y = dead[s]
        lines.append(f'B {float(x).hex()} {float(y).hex()} {int(s in dead)}')
print(subprocess.run([f'{d}/t'], input='\n'.join(lines), capture_output=True, text=True).stdout.strip())

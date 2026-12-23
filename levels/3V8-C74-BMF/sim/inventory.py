#!/usr/bin/env python3
"""The function inventory of the chamber simulator: every game function entered inside an update of a chamber actor,
and whether the model accounts for it.

Usage (repo root): python3 -I levels/3V8-C74-BMF/sim/inventory.py [init]
  init   (re)build sim/functions.tsv from the game's function-entry counts (runs/ref_trace/fn<profile>.txt and
         runs/prof1_trace/fn136.txt, made with oracle.py --fnprof), keeping every status already in the file
  set ADDR STATUS NOTE   set one function's status and note (locked, so several workers can use it at once)
  list SUBSTRING [STATUS]   the functions of the subsystems whose name contains SUBSTRING, most entered first
  (none) print the coverage per subsystem: functions and share of entries that are ported, irrelevant, or unread

functions.tsv, one line per function: main offset, subsystem, entries (all profiles), profiles, status, note.
Status: `ported` (the model does what it does, from its code: say where in the note), `irrelevant` (it cannot change
what the model keeps: presentation, sound, effects, debug; say why), `unread` (nobody has read it), `partial` (read,
only some paths ported: say which are missing). A function is not `ported` because the checkers pass: it is `ported`
when its code has been read and every path it can take here is in the model or listed as missing.
"""
import sys, os, glob, collections
H = os.path.dirname(os.path.abspath(__file__)); P = os.path.dirname(os.path.dirname(os.path.dirname(H)))
L = f'{P}/extracted/levels/3V8-C74-BMF/runs'; TSV = f'{H}/functions.tsv'
SUB = [(0x250000, 0x2a0000, 'engine: lists, heaps, math'), (0xd50000, 0xd90000, 'actor base and collision object glue'), (0xda0000, 0xdc0000, 'managers'),
       (0xe19000, 0xe34000, 'course collision query'), (0xe34000, 0xe70000, 'area'), (0x1050000, 0x1060000, 'enemy states'),
       (0x1070000, 0x1090000, 'enemy collision object, Bob-omb'), (0x11d0000, 0x1220000, 'model, animation, hit callbacks'),
       (0x1286000, 0x12a8000, 'enemy base'), (0x135a000, 0x1380000, 'item base'), (0x1380000, 0x13a0000, 'blocks'),
       (0x13b0000, 0x13c0000, 'spring'), (0x13d0000, 0x13e0000, 'carrier'), (0x13e0000, 0x13f0000, 'claw, P-switch'), (0x1ca0000, 0x1cc0000, 'sead math')]
def sub(a):
    for lo, hi, n in SUB:
        if lo <= a < hi: return n
    return 'other'
def load():
    rows = {}
    if os.path.exists(TSV):
        for ln in open(TSV):
            f = ln.rstrip('\n').split('\t')
            if len(f) >= 6 and f[0].startswith('0x'): rows[int(f[0], 16)] = f
    return rows
if len(sys.argv) > 1 and sys.argv[1] == 'init':
    cnt = collections.Counter(); prof = collections.defaultdict(set)
    for f in glob.glob(f'{L}/ref_trace/fn*.txt') + [f'{L}/prof1_trace/fn136.txt']:
        p = os.path.basename(f)[2:-4]
        for ln in open(f):
            a, c = ln.split(); a = int(a, 16) - 0x7000000000; cnt[a] += int(c); prof[a].add(p)
    old = load()
    with open(TSV, 'w') as o:
        o.write('# main offset\tsubsystem\tentries\tprofiles\tstatus\tnote\n')
        for a in sorted(cnt):
            st, note = (old[a][4], old[a][5]) if a in old else ('unread', '')
            o.write(f'{a:#x}\t{sub(a)}\t{cnt[a]}\t{",".join(sorted(prof[a], key=int))}\t{st}\t{note}\n')
    print(len(cnt), 'functions written to', TSV)
if len(sys.argv) > 4 and sys.argv[1] == 'set':
    import fcntl
    assert sys.argv[3] in ('ported', 'partial', 'irrelevant', 'unread'), 'status: ported | partial | irrelevant | unread'
    with open(TSV + '.lock', 'w') as lk:
        fcntl.flock(lk, fcntl.LOCK_EX); a = int(sys.argv[2], 16); lines = open(TSV).read().split('\n'); hit = 0
        for i, ln in enumerate(lines):
            f = ln.split('\t')
            if len(f) >= 6 and f[0].startswith('0x') and int(f[0], 16) == a: f[4] = sys.argv[3]; f[5] = ' '.join(sys.argv[4:]).replace('\t', ' '); lines[i] = '\t'.join(f[:6]); hit = 1
        if not hit: lines.insert(len(lines) - 1, f'{a:#x}\t{sub(a)}\t0\t-\t{sys.argv[3]}\t' + ' '.join(sys.argv[4:]))   # (a function the counts did not list)
        open(TSV, 'w').write('\n'.join(lines))
    sys.exit(0)
if len(sys.argv) > 2 and sys.argv[1] == 'list':
    for a, f in sorted(load().items(), key=lambda kv: -int(kv[1][2])):
        if sys.argv[2] in f[1] and (len(sys.argv) < 4 or f[4] == sys.argv[3]): print('\t'.join(f))
    sys.exit(0)
rows = load(); agg = collections.defaultdict(lambda: collections.Counter()); ent = collections.defaultdict(lambda: collections.Counter())
for a, f in rows.items(): agg[f[1]][f[4]] += 1; ent[f[1]][f[4]] += int(f[2])
print(f'{"subsystem":40s} {"functions":>9s}  ported  partial  irrelevant  unread   unread share of entries')
for s in sorted(agg, key=lambda s: -sum(ent[s].values())):
    n = sum(agg[s].values()); e = sum(ent[s].values())
    print(f'{s:40s} {n:9d}  {agg[s]["ported"]:6d}  {agg[s]["partial"]:7d}  {agg[s]["irrelevant"]:10d}  {agg[s]["unread"]:6d}   {100 * ent[s]["unread"] / max(1, e):5.1f}%')

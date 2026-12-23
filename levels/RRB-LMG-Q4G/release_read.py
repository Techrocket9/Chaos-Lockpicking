#!/usr/bin/env python3
"""Read a release-map batch (poke_trials.py release; structure.md): how a star of each of the 462 pen phases comes
out under the pen, from its first crossing below y 200 px (rule 6) and below y 150 px (rule 7: under the pen and its
blocks, above anything the arm reaches), both after 12,200.

Usage: release_read.py <run name>
A phase is the star's entry update mod 462 as a trial counts it (one more than a plain run's log). Printed: whether
a phase always comes out the same way, how many different ways out the 462 phases have, the phases that share one,
when and where the stars come out, and for the states set off the shaft's family (d px to the right of a phase's
place) whether they come out as some phase of the family does.
"""
import sys, json, collections
def main():
    run = sys.argv[1]; R = f'extracted/levels/RRB-LMG-Q4G/runs/{run}'
    rows = {}
    for l in open(R + '/trials.jsonl'):
        r = json.loads(l); rows[r['name']] = r
    b = rows['0.base']; ent = {}
    for pos, rule, serial, x, y, vx, vy in b['cross']:
        if rule == 3 and pos < 12234 and 212 < x / 16 < 215 and serial not in ent and abs(x - 3404.1) < 0.01 and vx == -1: ent[serial] = pos
    def out(r, rule):
        o = {}
        for c in r['cross']:
            if c[1] == rule and c[0] > 12200 and c[2] not in o: o[c[2]] = (c[0], round(c[3], 2), int(c[5]), round(c[4], 4))
        return o
    same = out(rows['0.r0'], 7) == out(b, 7) and out(rows['0.r0'], 6) == out(b, 6)
    print('every star set to its own state (r0): comes out as in the unchanged run:', same)
    on = collections.defaultdict(set); on6 = collections.defaultdict(set); off = collections.defaultdict(list); nset = 0
    for name, r in rows.items():
        parts = name.split('.')
        if parts[1] == 'base' or 'fail' in r: continue
        late = int(parts[1][1:]); d = int(parts[2][1:]) if len(parts) > 2 else 0
        o7, o6 = out(r, 7), out(r, 6)
        moved = {int(e.split(':')[3]) for e in open(f'extracted/levels/RRB-LMG-Q4G/struct/t_{run}.txt').read().split(name + ' ', 1)[1].split('\n', 1)[0].split(',') if ':P:244:' in e}
        for s_ in moved:
            ph = (ent[s_] + late) % 462
            if s_ not in o7: continue
            if d == 0: on[ph].add(o7[s_]); on6[ph].add(o6.get(s_)); nset += 1
            else: off[d].append((ph, o7[s_]))
    multi = {ph: v for ph, v in on.items() if len(v) > 1}
    print(f'shaft family: {nset} stars set, {len(on)} of 462 phases seen; phases that came out in more than one way: {len(multi)}')
    ways = collections.defaultdict(list)
    for ph, v in on.items():
        for a in v: ways[a].append(ph)
    print(f'different ways out (update, x, direction, height at the crossing of y 150): {len(ways)}')
    shared = {a: sorted(v) for a, v in ways.items() if len(v) > 1}
    print(f'ways out shared by more than one phase: {len(shared)}, holding {sum(len(v) for v in shared.values())} phases')
    for a, v in sorted(shared.items())[:40]: print('   ', a, 'phases', v, 'apart', [(q - v[0]) % 462 for q in v[1:]])
    ways6 = collections.defaultdict(set)
    for ph, v in on6.items():
        for a in v: ways6[a].add(ph)
    print(f'at the crossing of y 200 already: {len(ways6)} different ways, {sum(1 for v in ways6.values() if len(v) > 1)} shared')
    ts = collections.Counter(a[0] for a in ways); xs = collections.Counter((a[1], a[2]) for a in ways)
    print('updates of the crossing of y 150:', min(ts), '..', max(ts), '| by update:', ' '.join(f'{t}:{n}' for t, n in sorted(ts.items())))
    print('places:', len(xs), 'of the 98 a star on the arm has; heights at the crossing:', sorted(collections.Counter(a[3] for a in ways).items())[:12])
    fam = set(ways)
    for d in sorted(off):
        v = off[d]; hit = sum(a in fam for ph, a in v)
        print(f'{d} px to the right of a phase\'s place: {len(v)} stars set, {hit} come out as some phase of the family does, {len({a for ph, a in v})} different ways out; as the phase itself: {sum(a in on.get(ph, ()) for ph, a in v)}, as the phase one later: {sum(a in on.get((ph + 1) % 462, ()) for ph, a in v)}, one earlier: {sum(a in on.get((ph - 1) % 462, ()) for ph, a in v)}')
main()

#!/usr/bin/env python3
"""hopeless_cmp.py OLD.txt NEW.txt [...more pairs]: chsearch outputs of the same inputs (dump=) from a build without the
early stop and one with it (-DCH_HOPELESS=1). Every input must have the same result word, or be stopped in the new build
(bit 20) with an old word that is no win and was in fact hopeless (the lit tiles it left need more explosions than it had
Bob-ombs left, hopeless.h), and a stopped word that is a prefix of the old one (its tiles and count within the old).
Prints the counts and how many NEAR / NEAR4 / WIN / RNGWIN lines each side printed. Run: python3 -I hopeless_cmp.py a b"""
import re, sys, os
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, 'hopeless.h')).read()
NEED = [int(v) for v in re.findall(r'\d+', src[src.index('{'):src.index('}')])]
assert len(NEED) == 8192
def words(p):
    out, lines = [], {'NEAR': 0, 'NEAR4': 0, 'WIN': 0, 'RNGWIN': 0}
    for ln in open(p):
        f = ln.split()
        if not f: continue
        if f[0] == 'R': out.append((f[1], int(f[2], 16)))
        elif f[0] in lines: lines[f[0]] += 1
    return out, lines
def pc(v): return bin(v).count('1')
tot = {'inputs': 0, 'same': 0, 'stopped': 0, 'bad': 0, 'stopped_old_near': 0, 'stopped_old_near4': 0, 'stopped_old_gave': 0, 'stopped_old_dead5': 0}
lt = {}
args = sys.argv[1:]
for a, b in zip(args[0::2], args[1::2]):
    wa, la = words(a); wb, lb = words(b)
    assert [m for m, _ in wa] == [m for m, _ in wb], (a, b)
    for k in la: lt.setdefault(k, [0, 0]); lt[k][0] += la[k]; lt[k][1] += lb[k]
    for (m, o), (_, n) in zip(wa, wb):
        tot['inputs'] += 1
        if o == n: tot['same'] += 1; continue
        ok = bool(n & 0x100000) and not (o & 0x100000)
        of, od, nf, nd = o & 0x1fff, o >> 13 & 7, n & 0x1fff, n >> 13 & 7
        ok = ok and not (od == 5 and of == 0x1fff)                      # the old word is no win
        ok = ok and NEED[~of & 0x1fff] > 5 - od                         # the old word was hopeless
        ok = ok and NEED[~nf & 0x1fff] > 5 - nd                         # and so was the new one at its stop
        ok = ok and (nf & ~of) == 0 and nd <= od                        # the new one is a prefix of the old run
        if ok:
            tot['stopped'] += 1
            if o >> 16 & 1: tot['stopped_old_gave'] += 1
            elif od == 5 and pc(of) >= 11: tot['stopped_old_near'] += 1
            elif od == 4 and pc(of) >= 12: tot['stopped_old_near4'] += 1
            if od == 5: tot['stopped_old_dead5'] += 1
        else:
            tot['bad'] += 1
            if tot['bad'] <= 20: print('BAD', m, '%05x' % o, '%05x' % n)
print(' '.join('%s %d' % kv for kv in tot.items()))
print('lines old/new: ' + ', '.join('%s %d/%d' % (k, v[0], v[1]) for k, v in lt.items()))
sys.exit(1 if tot['bad'] else 0)

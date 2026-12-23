#!/usr/bin/env python3
"""sim_vs_game.py: does the game confirm what the simulator said about each near-miss it reported?

Reads the search's candidate lines (candidates_seen_m38.txt: NEAR = five dead and 11 or 12 of 13 lit tiles freed,
NEAR4 = four dead and 12 freed, each with the freed set as 13 bits) and the game checks of them (candidates_log.txt,
the latest check of each input at the plain route's start state k = 152 - 4n), and prints:
  - simulator (dead, tiles freed) against the game's (crushed, counted, tiles freed), and how often they agree;
  - the same split by whether the simulator says the last tile (23,86) is freed (bit 12 of the freed set; the bit
    for each tile is read off the agreeing 12-of-13 cases);
  - how often (23,86) goes when 11 and when all 12 of the other tiles are freed with five dead.
What it cannot show: an input the game would clear and the simulator rates low (those are never checked).
  python3 -I levels/3V8-C74-BMF/sim_vs_game.py
"""
import ast, collections, re
L = 'extracted/levels/3V8-C74-BMF/simwork/coord/'
sim = {}
for ln in open(L + 'candidates_seen_m38.txt'):
    f = ln.split()
    if len(f) < 4 or f[0] not in ('NEAR', 'NEAR4', 'WIN', 'RNGWIN'): continue
    m = re.search(r'\((\d+) of 13\)', ln)
    sim[f[1]] = (4 if f[0] == 'NEAR4' else 5, int(m[1]) if m else None, f[3])
recs, cur = [], None
for ln in open(L + 'candidates_log.txt'):
    ln = ln.rstrip('\n')
    if re.match(r'^20\d\d-\d\d-\d\d \d\d:\d\d$', ln): cur = {'time': ln, 'lines': []}; recs.append(cur); continue
    if cur is not None: cur['lines'].append(ln)
game = {}
for r in recs:
    if not r['lines']: continue
    h = re.match(r'^([0-9a-f]{10}) springs (\[[^\]]*\]) P-switches (\[[^\]]*\]).*?(?:generator state k = (\d+))?\)?$', r['lines'][0])
    if not h: continue
    n = bin(int(h[1], 16)).count('1')
    k = re.search(r'generator state k = (\d+)', r['lines'][0])
    if not k or int(k[1]) != 152 - 4 * n: continue
    c = next((re.search(r'(\d) crushed, (\d) counted by update \d+, (\d+) of 13 lit tiles freed; missing (\[.*?\])\s*$', x) or
              re.search(r'(\d) crushed, (\d) counted by update \d+, (\d+) of 13 lit tiles freed()', x) for x in r['lines'][1:] if 'lit tiles freed' in x), None)
    if not c: continue
    game[h[1]] = (int(c[1]), int(c[2]), int(c[3]), c[4], r['time'])   # the latest check wins
both = [m for m in sim if m in game]
print(len(sim), 'sim candidates,', len(game), 'game checks at the plain state,', len(both), 'in both')
T = collections.Counter()
for m in both:
    sd, sn, _ = sim[m]; gc, gn, gl, miss, _ = game[m]
    T[(sd, sn, gc, gn, gl)] += 1
print('sim (dead, freed) -> game (crushed, counted, lit): n')
for k, v in sorted(T.items(), key=lambda kv: -kv[1]): print(' ', k[:2], '->', k[2:], v)
agree = sum(v for k, v in T.items() if k[1] == k[4] and k[0] == k[3])
print('agree on (counted dead, tiles):', agree, 'of', len(both), '= %.1f%%' % (100 * agree / len(both)))
# where they differ: which way
up = sum(v for k, v in T.items() if k[4] > k[1]); dn = sum(v for k, v in T.items() if k[4] < k[1])
print('game freed more tiles than the sim said:', up, '; fewer:', dn)
for sdn in ((5, 12), (5, 11), (4, 12)):
    tot = sum(v for k, v in T.items() if k[:2] == sdn); ok = sum(v for k, v in T.items() if k[:2] == sdn and k[4] == sdn[1] and k[3] == sdn[0])
    print('sim', sdn, ':', ok, 'of', tot, 'the same in the game')
bit = {}
for m in both:
    sd, sn, hx = sim[m]; gc, gn, gl, miss, _ = game[m]
    if sn == 12 and gl == 12 and miss:
        z = [b for b in range(13) if not int(hx, 16) >> b & 1]; t = ast.literal_eval(miss)
        if len(z) == 1 and len(t) == 1: bit.setdefault(z[0], collections.Counter())[tuple(t[0])] += 1
print('bit -> tile (from agreeing 12-of-13 cases):', {b: dict(c) for b, c in sorted(bit.items())})
b23 = next((b for b, c in bit.items() if (23, 86) in c), None)
rows = collections.Counter()
for m in both:
    sd, sn, hx = sim[m]; gc, gn, gl, miss, _ = game[m]
    s23 = bool(int(hx, 16) >> b23 & 1)
    g23 = (23, 86) not in [tuple(x) for x in ast.literal_eval(miss)] if miss else None
    same = (sn == gl and sd == gn)
    rows[(sd, sn, s23, same, g23 if same else None)] += 1
print('sim (dead, freed, says (23,86) freed) -> same in game?, game has (23,86) freed: n')
for k, v in sorted(rows.items()): print(' ', k, v)
for s23 in (True, False):
    tot = sum(v for k, v in rows.items() if k[2] == s23); ok = sum(v for k, v in rows.items() if k[2] == s23 and k[3])
    print('sim says (23,86)', 'freed' if s23 else 'not freed', ':', ok, 'of', tot, 'confirmed = %.1f%%' % (100 * ok / max(tot, 1)))
n11 = sum(v for k, v in rows.items() if k[0] == 5 and ((k[1] == 12 and k[2]) or (k[1] == 11 and not k[2])))
w11 = sum(v for k, v in rows.items() if k[0] == 5 and k[1] == 12 and k[2])
n12 = sum(v for k, v in rows.items() if k[0] == 5 and k[1] == 12 and not k[2])
print(f'five dead, 11 of the other twelve freed: (23,86) goes in {w11} of {n11} = {100 * w11 / n11:.2f}% (simulator)')
print(f'five dead, all twelve others freed: {n12} inputs, none with (23,86) (a win would be one)')

#!/usr/bin/env python3
"""Timeline of one traced run of RRB-LMG-Q4G, from its LOCK_LIVE_OUT file (and LOCK_DIE_OUT, if beside it).

Usage (repo root): .venv/bin/python -I levels/RRB-LMG-Q4G/timeline.py extracted/levels/RRB-LMG-Q4G/runs/<run> [-v]
Prints the stars released, the switch hits, and for each icicle drop the Goombas nearest to the icicle column when
the icicle passes the cloud's height, with how many updates early (-) or late (+) each crossed x = 232.5.
Profile ids (v3.0.3): 244 star, 95 Goomba, 47 icicle, 15 ON/OFF switch being hit, 24 seesaw, 162 Dry Bones.
Importable: load(run) -> dict.
"""
import sys, os, collections
sys.path.insert(0, 'tools')
import read_live
ICE_X, CLOUD_TOP = 232.5 * 16, 11.0 * 16
def load(run):
    stars, goom, ice, hits, mario = {}, {}, [], [], {}
    seen = set()
    for pos, px, py, cnt, a in read_live.records(os.path.join(run, 'live.bin')):
        mario[pos] = (px, py)
        for r in a:
            p = int(r['prof']); s = int(r['serial'])
            if p == 15 and s not in seen: seen.add(s); hits.append(pos)
            elif p == 244: stars.setdefault(s, []).append((pos, float(r['x']), float(r['y'])))
            elif p == 95: goom.setdefault(s, []).append((pos, float(r['x']), float(r['y'])))
            elif p == 47 and abs(float(r['x']) - ICE_X) < 1: ice.append((pos, s, float(r['y'])))
    # icicle drops: the update its y first leaves 12.0 downward, and the update it first is at or below the cloud's top
    drops = []; cur = None
    for i in range(1, len(ice)):
        pos, s, y = ice[i]; ppos, ps, py_ = ice[i - 1]
        if s == ps and py_ >= 12 * 16 and y < 12 * 16: cur = dict(start=pos, serial=s, at_cloud=None, last=pos, ylast=y)
        if cur and s == cur['serial'] and y < 12 * 16:
            cur['last'] = pos; cur['ylast'] = y
            if cur['at_cloud'] is None and y <= CLOUD_TOP: cur['at_cloud'] = pos
        if cur and (s != cur['serial'] or y >= 12 * 16) and cur['last'] < pos: drops.append(cur); cur = None
    if cur: drops.append(cur)
    cross = {}                                   # Goomba serial -> update it first has x >= the icicle column, and its y there
    for s, t in goom.items():
        for pos, x, y in t:
            if x >= ICE_X: cross[s] = (pos, y); break
    deaths = []
    dp = os.path.join(run, 'die.txt')
    if os.path.exists(dp):
        for l in open(dp):
            f = l.split()
            if int(f[2]) == 95: deaths.append((int(f[0]), int(f[1]), float(f[3]) / 16, float(f[4]) / 16, f[5], f[6], f[8], f[9]))
    return dict(stars=stars, goombas=goom, drops=drops, hits=hits, cross=cross, deaths=deaths, mario=mario)
if __name__ == '__main__':
    d = load(sys.argv[1]); v = '-v' in sys.argv
    print(f"stars {len(d['stars'])}: " + ' '.join(f"{t[0][0]}@({t[0][1]/16:.1f},{t[0][2]/16:.1f})" for t in d['stars'].values()))
    h = d['hits']; print(f"switch hits {len(h)} (pairs {len(h)//2}); first of each pair: {h[0::2]}")
    print(f"Goombas {len(d['goombas'])}, crossing the icicle column {len(d['cross'])}, deaths {len(d['deaths'])}: {d['deaths']}")
    print(f"icicle drops {len(d['drops'])}")
    cr = sorted((p, s, y) for s, (p, y) in d['cross'].items())
    hist = collections.Counter()
    for k, dr in enumerate(d['drops']):
        t = dr['at_cloud'] or dr['last']
        near = sorted(cr, key=lambda c: abs(c[0] - t))[:2]
        best = near[0][0] - t; hist[max(-30, min(30, best))] += 1
        if v or k < 12:
            print(f"  drop {k + 1:2d}: leaves {dr['start']} at cloud height {dr['at_cloud']} gone after {dr['last']} (y {dr['ylast']/16:.2f});"
                  f" nearest Goomba crossings {[(c[0] - t, c[1], round(c[2]/16, 2)) for c in sorted(near)]}")
    print('nearest crossing minus icicle-at-cloud, updates (clipped to +-30):', sorted(hist.items()))

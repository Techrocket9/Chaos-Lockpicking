#!/usr/bin/env python3
"""RRB-LMG-Q4G: Mario's inputs in the cell, the random seed, and the bypass probes (cell_inputs.md).

Usage (repo root, .venv/bin/python -I levels/RRB-LMG-Q4G/cell_inputs.py ...):
  drops <run> [<ref run>]        the update the icicle leaves y 12 for each switch hit of `stages.HITS`, Mario's first
                                 update below x 234.5 after the hit, and the difference to the reference run (cell1)
  phases <run> <ref run>         the same delays grouped by the phase of Mario's LEFT jitter at the hit, and the rule
  mario <run> <from> <to>        Mario's position each update
  same <run> <ref run> [<to>]    first update where any Goomba (by firing order), the Dry Bones, the icicle or Mario
                                 differs between two runs' live logs (to the last bit of the logged floats)
  pad <out> <base pad> <cut> <segments>   write a pad: <base pad> up to update <cut>, then segments "N BUTTONS;N -;..."
                                 (the base pad's tail is dropped; '-' pads up to the base's total length if the
                                 segments end early)
Live logs come from LOCK_LIVE_OUT (positions in px, 16 per tile).
"""
import sys, os, collections
sys.path.insert(0, 'tools'); sys.path.insert(0, 'levels/RRB-LMG-Q4G')
import read_live
from stages import HITS
ICE_X = 232.5 * 16
def load(run, profs=(95, 47, 162)):
    """{'mario': {pos: (x, y)}, 95: {(index by first appearance): {pos: (x, y)}}, 47: [(pos, serial, x, y)], 162: {...}}"""
    out = dict(mario={}, ice=[], goom=collections.OrderedDict(), dry={})
    order = {}
    for pos, px, py, cnt, a in read_live.records(os.path.join(run, 'live.bin')):
        out['mario'][pos] = (px, py)
        for r in a:
            p = int(r['prof']); s = int(r['serial']); x = float(r['x']); y = float(r['y'])
            if p == 95:
                if s not in order: order[s] = len(order)
                out['goom'].setdefault(order[s], {})[pos] = (x, y)
            elif p == 47 and abs(x - ICE_X) < 9: out['ice'].append((pos, s, x, y))
            elif p == 162: out['dry'][pos] = (x, y)
    return out
def ice_leaves(d):
    """updates at which an icicle at the drop column first has y below 12 (left its place)"""
    last = {}; out = []
    for pos, s, x, y in d['ice']:
        if s in last and last[s] >= 12 * 16 and y < 12 * 16: out.append(pos)
        last[s] = y
    return out
def first_below(d, h, x=234.5, span=60):
    for p in range(h, h + span):
        m = d['mario'].get(p)
        if m and m[0] < x * 16: return p
    return None
def drops(run, ref=None):
    d = load(run); r = load(ref) if ref else None
    L = ice_leaves(d); RL = ice_leaves(r) if r else []
    print(f'{run}: {len(L)} icicle leavings logged')
    cnt = collections.Counter()
    for i, h in enumerate(HITS):
        lv = next((p for p in L if h < p < h + 120), None)
        rl = next((p for p in RL if h < p < h + 120), None) if r else None
        fb = first_below(d, h)
        mh = d['mario'].get(h); mh = f'{mh[0]/16:.4f}' if mh else '-'
        diff = (lv - rl) if (lv is not None and rl is not None) else None
        cnt[diff] += 1
        print(f'  drop {i+1:2d} hit {h}: Mario x at hit {mh}, first < 234.5 at hit+{fb - h if fb else None}, '
              f'icicle leaves {lv} (hit+{lv - h if lv else None})' + (f', ref {rl}, diff {diff}' if r else ''))
    if r: print('  diffs:', sorted(cnt.items(), key=lambda q: (q[0] is None, q[0])))
def phases(run, ref):
    """each drop's delay against ref, grouped by Mario's x over the six updates up to the hit (the LEFT jitter's
    phase), and the rule for LEFT held through: on time iff (hit - previous hit) % 6 == 0"""
    d = load(run); r = load(ref); L = ice_leaves(d); RL = ice_leaves(r); m = d['mario']
    tab = collections.defaultdict(list)
    for i, h in enumerate(HITS):
        lv = next((p for p in L if h < p < h + 120), None); rl = next((p for p in RL if h < p < h + 120), None)
        if h - 6 not in m or lv is None or rl is None: continue
        seq = tuple(round((m[p][0] / 16 - 235) * 1e4) for p in range(h - 5, h + 1))
        tab[seq].append((i + 1, lv - rl))
    for k in sorted(tab): print(' x - 235 (1e-4 tile) over hit-5..hit', k, dict(collections.Counter(q[1] for q in tab[k])), [q[0] for q in tab[k]])
    print('rule (LEFT held through), drops on time:', [i + 1 for i in range(1, 60) if (HITS[i] - HITS[i - 1]) % 6 == 0])
def mario(run, a, b):
    d = load(run); a = int(a); b = int(b)
    for p in range(a, b + 1):
        m = d['mario'].get(p)
        if m: print(p, f'{m[0]/16:.4f} {m[1]/16:.4f}')
def same(run, ref, to=None):
    d = load(run); r = load(ref)
    lo = max(min(d['mario']), min(r['mario'])); hi = min(max(d['mario']), max(r['mario']))
    if to: hi = min(hi, int(to))
    print(f'comparing updates {lo}..{hi}; Goombas {len(d["goom"])} vs {len(r["goom"])}')
    first = {}
    for k in set(d['goom']) | set(r['goom']):
        a = d['goom'].get(k, {}); b = r['goom'].get(k, {})
        for p in range(lo, hi + 1):
            if a.get(p) != b.get(p): first[f'Goomba {k}'] = p; break
    for name, a, b in (('Dry Bones', d['dry'], r['dry']), ('Mario', d['mario'], r['mario'])):
        for p in range(lo, hi + 1):
            if a.get(p) != b.get(p): first[name] = p; break
    ia = [q for q in d['ice'] if lo <= q[0] <= hi]; ib = [q for q in r['ice'] if lo <= q[0] <= hi]
    ia = {q[0]: q[2:] for q in ia}; ib = {q[0]: q[2:] for q in ib}
    for p in range(lo, hi + 1):
        if ia.get(p) != ib.get(p): first['icicle'] = p; break
    if not first: print('identical (Goombas, Dry Bones, icicle, Mario)')
    for k, p in sorted(first.items(), key=lambda q: q[1]): print(f'  {k}: first differs at {p}')
def pad(out, base, cut, segs):
    rows = [l.split() for l in open(base) if l.strip()]
    total = sum(int(r[0]) for r in rows); cut = int(cut)
    res = []; t = 0
    for r in rows:
        n = int(r[0])
        if t + n >= cut: res.append([str(cut - t)] + r[1:]); t = cut; break
        res.append(r); t += n
    for s in segs.split(';'):
        s = s.split()
        if s: res.append(s); t += int(s[0])
    if t < total: res.append([str(total - t), '-'])
    open(out, 'w').write(''.join(' '.join(r) + '\n' for r in res if int(r[0]) > 0))
if __name__ == '__main__':
    c = sys.argv[1]; a = sys.argv[2:]
    {'drops': drops, 'phases': phases, 'mario': mario, 'same': same, 'pad': pad}[c](*a)

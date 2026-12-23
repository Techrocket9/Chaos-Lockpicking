#!/usr/bin/env python3
"""Solids-only ASCII map of RRB-LMG-Q4G's sub area (tools/course_map.py hides ground under semisolid backdrops).

Usage (repo root): python3 -I levels/RRB-LMG-Q4G/machine_map.py [x0 x1 y0 y1] [tracks]
'#' ground, '=' hard, 'H' brick, 'Q' ?-block (star), 'd' donut, 'N' note, 'c' cloud, 'O' ON/OFF, 'Y' P-block,
':' dotted-line block, 'X' spike trap, 'B' blaster, 'A' cannon, 'U' bumper, 'W' thwomp, 'M' muncher, '^' hidden block,
'<' '>' 'v' 'n' one-way wall (the side it lets things out of... as stored, unchecked), 'S' steep slope box,
'C' conveyor, 'Z' diagonal conveyor box, 'R' seesaw, 'L' lift, 'D' door, 'p' pipe, 'I' icicle (falling), 'i' icicle (fixed),
'_' top row of a semisolid or mushroom platform (only where nothing else is), '|' vine (only where nothing else is),
'T' spring, 'o' coin, 'b' Bob-omb, 'y' Dry Bones, 'P' P-switch.  With "tracks": track pieces instead of backdrops.
Every object is drawn from its stored y as its bottom row (checked in the game for the cannons, the Thwomp and the
blasters); a later object overwrites an earlier one in the same tile (the P-blocks hide the Thwomp's lower row).
Stored x is the middle of the box for most objects, but the middle of the LEFT tile for conveyors (53, 94) and
steep slopes (88): checked against screenshots 2026-12-03 for the two conveyors (233..236 row 0, 236..239 row 9),
the diagonal conveyor, the slope at (235..237, 17..18) and the two under the seesaw's right arm (218..221 falling to
the right, 221..225 rising); the other slopes are drawn by the same rule, unchecked. The backdrops (14, 16) are
stored the same way, by the middle of their LEFT tile (checked 2026-12-05 against screenshots: the semisolid #680
shows at x 219..223 and the mushroom platform #418 at 224..228, both in row 13). A top row hidden under another
object is not shown: the cap of the second mushroom platform (#855, x 224..228, row 14) lies in the star room's floor
and is the floor under the donut (227, 14). Not shown at all: where in its 2x2 box a one-way wall's bar is
(about a quarter tile in from the side its arrows point to), and that a bumper is a disc of about 2.75 tiles in its
3x3 box. Icicles are one tile wide and two high (stored y is the bottom row).
"""
import sys, struct
sys.path.insert(0, 'tools')
import course_map as cm
PATH = 'levels/RRB-LMG-Q4G/course/course_data.decrypted.bin'
SOL = {4: 'H', 5: 'Q', 6: '=', 21: 'd', 23: 'N', 22: 'c', 99: 'O', 79: 'Y', 100: ':', 43: 'X', 13: 'B', 47: 'A',
       82: 'U', 12: 'W', 57: 'M', 29: '^', 88: 'S', 53: 'C', 94: 'Z', 91: 'R', 11: 'L', 55: 'D', 10: 'T', 8: 'o',
       15: 'b', 46: 'y', 18: 'P', 66: None, 9: 'p'}
def icicles(area='sub'):
    d = open(PATH, 'rb').read(); base = 0x200 if area == 'main' else 0x2E0E0
    n, = struct.unpack_from('<i', d, base + 0x44)
    return [tuple(d[base + 0x2CC74 + i * 4: base + 0x2CC74 + i * 4 + 3]) for i in range(n)]
def build(with_tracks=False):
    objs, ground, tracks, W, H = cm.load(PATH, 'sub')
    G = {}
    for o in objs:                                   # backdrops first: only their top row
        if o['id'] in (16, 14):
            w, h = max(1, o['w']), max(1, o['h']); lx, by = round(o['x'] - 0.5), round(o['y'] - 0.5)
            for dx in range(w): G[(lx + dx, by + h - 1)] = '_'
    for o in objs:
        if o['id'] == 64:
            for dy in range(o['h']): G[(round(o['x'] - .5), round(o['y'] - .5) + dy)] = '|'
    for p in ground: G[p] = '#'
    for o in objs:
        s = SOL.get(o['id'])
        if o['id'] == 67: s = {0x000000: '>', 0x400000: 'v', 0x800000: '<', 0xC00000: 'n'}.get(o['fl'] & 0xC00000, '?')
        if not s: continue
        w, h = max(1, o['w']), max(1, o['h']); lx, by = round(o['x'] - w / 2), round(o['y'] - 0.5)
        if o['id'] in (53, 94, 88): lx = round(o['x'] - 0.5)
        if o['id'] == 9: lx, by, w, h = round(o['x'] - 1.5), round(o['y'] - 0.5), 2, 2
        for dx in range(w):
            for dy in range(h): G[(lx + dx, by + dy)] = s
    for x, y, t in icicles():
        G[(x, y)] = G[(x, y + 1)] = 'Ii'[t]
    if with_tracks:
        TG = {0: '-', 1: '!', 2: '\\', 3: '/', 4: '(', 5: ')', 6: '(', 7: ')'}
        for t in tracks: G[(t[2] + 1, t[3] + 1)] = '@' if t[1] & 1 else TG.get(t[4], '+')
    return G, W, H
if __name__ == '__main__':
    a = [v for v in sys.argv[1:] if v != 'tracks']
    G, W, H = build('tracks' in sys.argv)
    x0, x1, y0, y1 = [int(v) for v in a[:4]] if len(a) >= 4 else (204, 240, 0, 27)
    for y in range(y1 - 1, y0 - 1, -1): print(f'{y:3d} ' + ''.join(G.get((x, y), '.') for x in range(x0, x1)))
    print('    ' + ''.join(str(x // 10 % 10) if x % 10 == 0 else ' ' for x in range(x0, x1)))
    print('    ' + ''.join(str(x % 10) for x in range(x0, x1)))

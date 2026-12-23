#!/usr/bin/env python3
"""ASCII map of one area of a decrypted SMM2 course (top row first), with objects and tracks.

Usage: course_map.py course.decrypted.bin main|sub [x0 x1 y0 y1]
Ground '#'. Tracks: '-' horizontal, '!' vertical, '\\' '/' diagonal, '(' ')' curves, '@' a piece that carries an
object (track entries are drawn one tile up and right of their stored x, y, which is where objects on them sit).
Objects use SYM below ('%' = no letter of its own). Under the map: what each sign stands for, where every '%' is, and tiles
that hold two objects or more (the map shows only the last of them; something hidden in a block is often the point). Object boxes: left = x/160 - w/2, bottom = y/160 - 0.5; pipes are
anchored at their base and extend in their direction (flags & 0x60: 0x00 right, 0x20 left, 0x40 up, 0x60 down).
Checked against recomp screenshots for 3V8-C74-BMF's sub-area; other object kinds may sit a tile off.
Semisolid and mushroom platforms (16, 14) are stored by the middle of their LEFT tile (checked 2026-12-05 against
screenshots of RRB-LMG-Q4G's sub-area; before that they were drawn by the middle rule, half their width too far left).
Importable: load(path, area) -> (objects, ground, tracks, width, height), grid(...) -> str.
"""
import sys, struct
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from smm2_names import obj
SYM = {0: 'g', 1: 'k', 4: 'H', 5: 'Q', 6: '=', 8: 'o', 9: 'p', 10: 'T', 11: 'L', 12: 'W', 13: 'C', 14: 'm', 15: 'b',
       16: 's', 18: 'P', 22: 'c', 23: 'N', 29: '?', 33: 'u', 41: 'B', 43: '^', 54: 'F', 55: 'D', 57: 'M', 60: 'l',
       63: 'I', 66: '>', 67: '|', 68: '*', 79: 'Y', 83: 'K', 99: 'O', 100: ':', 105: 'J'}
def load(path, area):
    d = open(path, 'rb').read(); base = 0x200 if area == 'main' else 0x2E0E0
    nobj, = struct.unpack_from('<i', d, base + 0x1C); nground, ntrack = struct.unpack_from('<2i', d, base + 0x3C)
    right, top = struct.unpack_from('<2i', d, base + 8)
    objs = []
    for i in range(nobj):
        x, y, unk, w, h, fl, cfl, ext, oid, cid, lid, sid = struct.unpack_from('<iihBBIIIhhhh', d, base + 0x48 + i * 0x20)
        objs.append(dict(i=i, x=x / 160, y=y / 160, w=w, h=h, fl=fl, cfl=cfl, id=oid, cid=cid, lid=lid, ext=ext))
    ground = {(g[0], g[1]): g[2] for g in (struct.unpack_from('<BBH', d, base + 0x247A4 + i * 4) for i in range(nground))}
    # track entry: u16 ?, u8 flags (1 = carries an object), u8 x, u8 y, u8 type, u16 link id, u16 k0, u16 k1
    tracks = [struct.unpack_from('<HBBBBHHH', d, base + 0x28624 + i * 12) for i in range(ntrack)]
    return objs, ground, tracks, right // 16, top // 16
def notes(objs, x0=0, x1=10**6, y0=0, y1=10**6):
    seen = [(round(o['x'] - 0.5), round(o['y'] - 0.5), o) for o in objs]; seen = [t for t in seen if x0 <= t[0] < x1 and y0 <= t[1] < y1]
    ids = sorted({o['id'] for _, _, o in seen}); out = ['signs: # ground, ' + ', '.join(f"{SYM[i]} {obj(i)}" for i in ids if i in SYM)]
    for i in ids:
        at = [f'({x},{y})' for x, y, o in seen if o['id'] == i]
        if i not in SYM: out.append(f"  % {obj(i)}: {len(at)}, at {' '.join(at[:12])}{' ...' if len(at) > 12 else ''}")
    tiles = {}
    for x, y, o in seen:
        if max(o['w'], 1) == 1 and max(o['h'], 1) == 1: tiles.setdefault((x, y), []).append(o['id'])
    pairs = {}
    for t, v in sorted(tiles.items()):
        if len(v) > 1: pairs.setdefault(' + '.join(obj(i) for i in sorted(v)), []).append(t)
    if pairs: out.append('several objects on one tile:')
    for k, v in sorted(pairs.items(), key=lambda kv: -len(kv[1])): out.append(f"  {k}: {len(v)}, at {' '.join(f'({x},{y})' for x, y in v[:12])}{' ...' if len(v) > 12 else ''}")
    return '\n'.join(out)
def grid(objs, ground, tracks, W, H, x0=0, x1=None, y0=0, y1=None):
    x1 = W if x1 is None else x1; y1 = H if y1 is None else y1
    G = {p: '#' for p in ground}
    TG = {0: '-', 1: '!', 2: '\\', 3: '/', 4: '(', 5: ')', 6: '(', 7: ')'}
    for t in tracks: G[(t[2] + 1, t[3] + 1)] = '@' if t[1] & 1 else TG.get(t[4], '+')
    for o in sorted(objs, key=lambda o: o['id'] != 16):          # semisolids first, so things on them show
        w, h = max(1, o['w']), max(1, o['h'])
        lx, by = round(o['x'] - w / 2), round(o['y'] - 0.5)
        if o['id'] in (14, 16): lx = round(o['x'] - 0.5)         # stored x is the middle of the left tile
        if o['id'] == 9:
            dr = o['fl'] & 0x60; ax, ay = round(o['x'] - 1.5), round(o['y'] - 0.5)
            if dr == 0x40: lx, by, w = ax, ay, 2
            elif dr == 0x60: lx, by, w = ax, ay - h + 1, 2
            elif dr == 0x20: lx, by, w, h = ax - h + 1, ay, h, 2
            else: lx, by, w, h = ax, ay, h, 2
        for dx in range(w):
            for dy in range(h): G[(lx + dx, by + dy)] = SYM.get(o['id'], '%')
    out = [f'{y:3d} ' + ''.join(G.get((x, y), '.') for x in range(x0, x1)) for y in range(y1 - 1, y0 - 1, -1)]
    out.append('    ' + ''.join(str(x // 100 % 10) if x % 10 == 0 else ' ' for x in range(x0, x1)))
    out.append('    ' + ''.join(str(x // 10 % 10) if x % 10 == 0 else ' ' for x in range(x0, x1)))
    out.append('    ' + ''.join(str(x % 10) for x in range(x0, x1)))
    return '\n'.join(out)
if __name__ == '__main__':
    objs, ground, tracks, W, H = load(sys.argv[1], sys.argv[2])
    print(f'area {sys.argv[2]}: {W}x{H} tiles')
    box = [int(v) for v in sys.argv[3:7]]
    print(grid(objs, ground, tracks, W, H, *box)); print(notes(objs, *box))

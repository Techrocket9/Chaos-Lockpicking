#!/usr/bin/env python3
"""RRB-LMG-Q4G: the maker's deleted first upload of "F" (TG3-PP3-W3G, 2026-09-12) against the live one (2026-09-18).

Usage (repo root): python3 -I levels/RRB-LMG-Q4G/versions.py [header|diff|map|text]   (default: all four)
  header  the course header fields of both files (timer, clear-check tries and time, dates)
  diff    objects of the sub-area that are in only one version, by object id, corridor (x < 208) and machine apart,
          and the machine-side ones listed; the other tables by count
  map     the two machines side by side (machine_map.py's legend; 'G' is a grinder, old version only)
  text    the corridor's block text in both versions
Both files are in the level's folder: course_TG3-PP3-W3G/ (from the Wizulus mirror, which still serves the deleted
course; CMAC and CRC check out) and course/.  Objects are compared without their link fields.
"""
import os, sys, struct, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, 'tools'); sys.path.insert(0, HERE)
OLD = 'levels/RRB-LMG-Q4G/course_TG3-PP3-W3G/course_data.decrypted.bin'
NEW = 'levels/RRB-LMG-Q4G/course/course_data.decrypted.bin'
SUB = 0x2E0E0
TABLES = (('sounds', 0x14548, 300, 4), ('ground', 0x247A4, 4000, 4), ('rails', 0x28624, 1500, 0xC), ('icicles', 0x2CC74, 300, 4))


def objs(D, base=SUB):
    n, = struct.unpack_from('<i', D, base + 0x1C); out = []
    for i in range(n):
        x, y, unk, w, h, fl, cfl, ext, oid, cid, lid, sid = struct.unpack_from('<iihBBIIIhhhh', D, base + 0x48 + i * 0x20)
        out.append((oid, (x - 80) / 160, (y - 80) / 160, w, h, fl, cid, cfl, ext))
    return out


def cmd_header(A, B):
    for nm, D in (('old', A), ('new', B)):
        y, mo, d, hh, mi = struct.unpack_from('<HBBBB', D, 8)
        print(f'{nm}: timer {struct.unpack_from("<h", D, 4)[0]}, clear condition x{struct.unpack_from("<H", D, 6)[0]}, saved {y}-{mo:02d}-{d:02d} {hh:02d}:{mi:02d}, '
              f'clear-check tries {struct.unpack_from("<I", D, 0x1C)[0]}, clear-check time {struct.unpack_from("<I", D, 0x20)[0]} ms, '
              f'creation id {struct.unpack_from("<I", D, 0x24)[0]:#x}, name {D[0xF4:0xF4 + 0x42].decode("utf-16le").split(chr(0))[0]!r}')
    print('main area identical:', A[0x200:0x200 + 0x2DEE0] == B[0x200:0x200 + 0x2DEE0])


def cmd_diff(A, B):
    ca, cb = collections.Counter(objs(A)), collections.Counter(objs(B))
    oa, ob = sorted((ca - cb).elements()), sorted((cb - ca).elements())
    print(f'sub-area objects: old {sum(ca.values())}, new {sum(cb.values())}, in both {sum((ca & cb).values())}, only old {len(oa)}, only new {len(ob)}')
    for nm, L in (('only old', oa), ('only new', ob)):
        for reg, f in (('corridor', lambda k: k[1] < 208), ('machine', lambda k: k[1] >= 208)):
            c = collections.Counter(k[0] for k in L if f(k))
            print(f'  {nm}, {reg}: ' + ', '.join(f'id {i} x{n}' for i, n in sorted(c.items())))
    for label, off, n, sz in TABLES:
        ea = collections.Counter(A[SUB + off + i * sz: SUB + off + (i + 1) * sz] for i in range(n)); eb = collections.Counter(B[SUB + off + i * sz: SUB + off + (i + 1) * sz] for i in range(n))
        z = bytes(sz); ea.pop(z, None); eb.pop(z, None)
        print(f'  {label}: old {sum(ea.values())}, new {sum(eb.values())}, only old {sum((ea - eb).values())}, only new {sum((eb - ea).values())}')
    print('machine side (x >= 208), id (x, y) w x h flags child:')
    for nm, L in (('old', oa), ('new', ob)):
        for k in L:
            if k[1] >= 208: print(f'  {nm}: id {k[0]:3d} ({k[1]:5.1f}, {k[2]:4.1f}) {k[3]}x{k[4]} fl {k[5]:#010x} child {k[6]}')


def cmd_map(A, B):
    import machine_map as mm
    mm.SOL = dict(mm.SOL); mm.SOL[68] = 'G'
    def render(path):
        mm.PATH = path; G, W, H = mm.build(False)
        return [f'{y:3d} ' + ''.join(G.get((x, y), '.') for x in range(204, 240)) for y in range(26, -1, -1)]
    print('     old (TG3-PP3-W3G)                        new (RRB-LMG-Q4G)')
    for a, b in zip(render(OLD), render(NEW)): print(a + '   ' + b)
    print('     456789012345678901234567890123456789       456789012345678901234567890123456789')


def cmd_text(A, B):
    for nm, D in (('old', A), ('new', B)):
        G = {(round(k[1]), round(k[2])) for k in objs(D) if k[1] < 208 and k[0] == 6}
        print(nm)
        for x0 in (0, 104):
            for y in range(23, 17, -1): print('  ' + ''.join('#' if (x, y) in G else ' ' for x in range(x0, x0 + 104)).rstrip())


if __name__ == '__main__':
    A, B = open(OLD, 'rb').read(), open(NEW, 'rb').read()
    for c in (sys.argv[1:] or ['header', 'diff', 'map', 'text']):
        {'header': cmd_header, 'diff': cmd_diff, 'map': cmd_map, 'text': cmd_text}[c](A, B); print()

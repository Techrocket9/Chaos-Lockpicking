#!/usr/bin/env python3
"""Print an ASCII map of the lock region of N7Q-04Y-GSF's main area (tiles x 44..73, y 0..18, top row first).
Usage: lockmap.py [course.decrypted.bin]. Also importable: load() -> (objects, ground set, rails)."""
import sys, struct
SYM = {1: 'k', 4: 'H', 9: 'p', 11: 'S', 13: '>', 15: 'b', 16: 'd', 18: 'P', 22: 'O', 23: 'N', 24: '~', 33: 'c',
       39: 'M', 55: 'D', 57: 'F', 67: '|', 79: 'B', 99: 'X', 100: ':'}
def load(path='levels/N7Q-04Y-GSF/course/course_data.decrypted.bin', base=0x200):
    d = open(path, 'rb').read()
    nobj, = struct.unpack_from('<i', d, base + 0x1C); nground, nrail = struct.unpack_from('<2i', d, base + 0x3C)
    objs = []
    for i in range(nobj):
        x, y, unk, w, h, fl, cfl, ext, oid, cid, lid, sid = struct.unpack_from('<iihBBIIIhhhh', d, base + 0x48 + i * 0x20)
        objs.append(dict(x=(x - 80) / 160, y=(y - 80) / 160, w=w, h=h, fl=fl, id=oid, cid=cid, cfl=cfl, ext=ext))
    ground = {(g[0], g[1]): g[2] for g in (struct.unpack_from('<BBH', d, base + 0x247A4 + i * 4) for i in range(nground))}
    rails = [struct.unpack_from('<HBBBBH', d, base + 0x28624 + i * 12) for i in range(nrail)]
    return objs, ground, rails
if __name__ == '__main__':
    objs, ground, rails = load(*sys.argv[1:2])
    for y in range(18, -1, -1):
        row = ''
        for x in range(44, 74):
            c = '#' if (x, y) in ground else '.'
            for o in objs:
                if o['x'] <= x < o['x'] + max(1, o['w']) and o['y'] <= y < o['y'] + max(1, o['h']) and o['id'] not in (9,):
                    c = SYM.get(o['id'], '?')
            row += c
        print(f'{y:2d} {row}')
    print('   ' + ''.join(str(x % 10) for x in range(44, 74)))
    print('one-way walls (id 67):', sorted((o['x'], o['y'], hex(o['fl'])) for o in objs if o['id'] == 67))
    print('rails in region:', [r for r in rails if 44 <= r[1] <= 73][:200])

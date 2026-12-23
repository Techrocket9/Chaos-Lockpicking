#!/usr/bin/env python3
"""Use one of the game's own built-in courses as a micro-course, to tell a problem in a generated course from a
limit of the title-screen path.

  python3 -I research/secure_hash/tools/builtin_micro.py find ID [STYLE]     built-ins whose main area holds part ID
  python3 -I research/secure_hash/tools/builtin_micro.py export NAME OUT [UPDATES] [keep=ID,ID,...] [view=X0,X1]
        NAME as printed by find (e.g. lesson_044.szs[0]); writes build/micro/OUT.* for run_micro.sh.
        keep=...  drop every main-area part whose id is not listed (ground stays)
        view=...  drop every main-area part whose tile x is outside X0..X1
"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
sys.path.insert(0, HERE)
import course


def builtins():
    course._load_yaz0()
    for name, plain in course._builtin_courses(REPO):
        yield name, course.Course(plain)


if __name__ == '__main__':
    a = sys.argv[1:]
    if len(a) >= 2 and a[0] == 'find':
        want = int(a[1]); style = a[2] if len(a) > 2 else None
        for name, c in builtins():
            hits = [o for o in c.main.objects if o.id == want]
            if hits and (style is None or c.style == style):
                xs = sorted(o.tile[0] for o in hits)
                print(f'{name:22s} {c.style} {c.name!r:30s} {len(c.main.objects):4d} parts, {len(hits):3d} of id {want}, '
                      f'first at tile x {xs[0]:g}, flags {sorted({hex(o.flags) for o in hits})}')
    elif len(a) >= 3 and a[0] == 'export':
        name, out = a[1], a[2]; n = 300; keep = None; view = None
        for v in a[3:]:
            if v.startswith('keep='): keep = {int(s) for s in v[5:].split(',')}
            elif v.startswith('view='): view = tuple(float(s) for s in v[5:].split(','))
            else: n = int(v)
        c = dict(builtins())[name]
        if keep is not None: c.main.objects = [o for o in c.main.objects if o.id in keep]
        if view is not None: c.main.objects = [o for o in c.main.objects if view[0] <= o.tile[0] <= view[1]]
        plain = c.packed()
        sys.path.insert(0, os.path.join(REPO, 'tools'))
        from smm2_course_crypt import encrypt, decrypt
        bcd = encrypt(plain); back, info = decrypt(bcd); assert back == plain and info['cmac_ok'] and info['crc_ok']
        stem = os.path.join(HERE, '..', 'build', 'micro', out)
        open(stem + '.decrypted.bin', 'wb').write(plain); open(stem + '.bcd', 'wb').write(bcd)
        open(stem + '.pad', 'w').write(f'{n} -\n'); open(stem + '.shots', 'w').write('0,30,60,120\n')
        open(stem + '.txt', 'w').write(f'{out}: built-in {name} ({c.style}, {c.name!r}), {len(c.main.objects)} parts kept\n')
        print('wrote', os.path.normpath(stem) + '.*', f'({len(c.main.objects)} main-area parts)')
    else:
        print(__doc__)

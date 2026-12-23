#!/usr/bin/env python3
"""How the game's own 180 built-in courses store a part: every distinct (flags, child id, child flags, w, h) for
the given object ids, with counts, styles and one example course. A guide to legal flag combinations when
generating courses.   Usage: python3 -I research/secure_hash/tools/corpus.py ID [ID...]   (ids: see
tools/smm2_names.py; with no ids, a table of how often each id occurs)"""
import sys, os, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import course as C
def main(ids):
    repo = C._load_yaz0(); rows = collections.defaultdict(lambda: [0, set(), None]); total = collections.Counter()
    for name, raw in C._builtin_courses(repo):
        c = C.Course(raw)
        for an, a in (('main', c.main), ('sub', c.sub)):
            for o in a.objects:
                total[o.id] += 1
                if o.id in ids:
                    r = rows[(o.id, o.flags, o.cid, o.cflags if o.cid >= 0 else 0, o.w, o.h, o.ext if o.id in (53, 59) else 0)]
                    r[0] += 1; r[1].add(c.style); r[2] = r[2] or f'{name} {an} tile {o.tile}'
    if not ids:
        print(' '.join(f'{i}:{n}' for i, n in sorted(total.items()))); return
    for k, (n, styles, ex) in sorted(rows.items()):
        print(f'id {k[0]:3d} flags {k[1]:#010x} child {k[2]:3d} cflags {k[3]:#010x} {k[4]}x{k[5]} ext {k[6]:#x}  x{n:<4d} {"/".join(sorted(styles))}  e.g. {ex}')
if __name__ == '__main__':
    main({int(a) for a in sys.argv[1:]})

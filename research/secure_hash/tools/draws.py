#!/usr/bin/env python3
"""Summarise the main area's generator draws in a micro-course run (LOCK_RNG_OUT file, 80-byte records).
Usage: python3 -I research/secure_hash/tools/draws.py RUNDIR [more RUNDIRs]
The main area's generator is the one whose first logged state is the default [1, 0x6C078967, 0x714ACB41, 0x48077044].
If no generator starts from it the game refused the course and showed its blank one. Prints calls per site and the
updates on which actors were created (site main+0x128712c, first of three creation draws)."""
import sys, os, struct, collections
REC = struct.Struct('<qQQ4I5Q'); MAIN = 0x7000000000; DEFAULT = (1, 0x6C078967, 0x714ACB41, 0x48077044)
CREATE = 0x128712c


def load(path):
    b = open(path, 'rb').read()
    return [REC.unpack_from(b, o) for o in range(0, len(b) - REC.size + 1, REC.size)]


def main_area(recs):
    """Records of the generator object whose first draw (at pos >= 0) started from the default state."""
    first = {}
    for r in recs:
        if r[0] >= 0 and r[2] not in first: first[r[2]] = r[3:7]
    objs = [o for o, s in first.items() if s == DEFAULT]
    return [r for r in recs if r[0] >= 0 and r[2] in objs], len(objs)


def summary(d):
    recs = load(os.path.join(d, 'rng.bin')); m, n = main_area(recs)
    print(f'{d}: {len(recs)} draws logged, {n} default-state generator(s), {len(m)} draws on it')
    if not m:
        print('   BLANK COURSE: no default-state generator drew (the game refused the course)'); return None
    sites = collections.Counter(r[1] - MAIN for r in m)
    for s, k in sites.most_common(12):
        pp = [r[0] for r in m if r[1] - MAIN == s]
        print(f'   main+{s:#x}: {k:5d} draws, updates {min(pp)}..{max(pp)}')
    made = collections.Counter(r[0] for r in m if r[1] - MAIN == CREATE)
    ups = sorted(made)
    print('   creations (update: how many):', ' '.join(f'{u}:{made[u]}' if made[u] > 1 else str(u) for u in ups))
    if len(ups) > 2: print('   gaps:', ' '.join(str(b - a) for a, b in zip(ups, ups[1:])))
    return m


if __name__ == '__main__':
    for d in sys.argv[1:]: summary(d)

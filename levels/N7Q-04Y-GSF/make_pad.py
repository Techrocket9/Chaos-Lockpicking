#!/usr/bin/env python3
"""Turn a schedule of bounce draws into a pad script for the lock (after the warp-assisted approach).

Usage: make_pad.py <out.pad> <update> <update> ...      (the updates on which a bounce must draw, e.g. from locksteer)
       make_pad.py <out.pad> @file                      (a file holding the updates, whitespace separated)
       make_pad.py <out.pad> --shift=N @file            (arrive in the lock N updates later; the whole schedule moves)
       make_pad.py <out.txt> --table @file              (a readable per-bounce list instead of a pad script)

Measured on 2026-11-11 (runs cal1, cal2; AGENTS.md "Mario's side"):
- Mario touches the note block ("contact"), and 7 updates later the bounce draws unless DOWN is held through it.
- With nothing pressed the next contact is 60 updates later. One 1-update press of A at contact+d moves it: GAP below.
- The first contact is at update 556 (draw on 563).
So the script is a chain of contacts; each is either a drawing one (nothing held) or a ducked one (DOWN from 4 before
to 12 after contact), and each interval has at most one A press. After the event Mario takes the door and walks left.
"""
import sys

FIRST_CONTACT, DRAW_AFTER, EVENT = 556, 7, 10105
# gap between contacts -> offset of the A press after the first contact (None: no press)
GAP = {60: None, 57: 15, 58: 20, 59: 23, 61: 26, 62: 27, 64: 29, 65: 30, 66: 31, 67: 32, 69: 33, 70: 34, 71: 35, 73: 36, 75: 37,
       77: 38, 79: 39, 81: 40, 85: 41, 89: 43, 90: 46, 87: 51, 86: 52, 84: 53, 82: 55, 80: 56, 78: 57, 76: 58}
DUCK = (-4, 12)             # DOWN held over [contact-4, contact+12)


def split(total):
    """Gaps from GAP summing to total with as few swim presses as possible (then as few bounces). None if impossible."""
    best = {0: (0, 0, [])}
    for t in range(1, total + 1):
        cand = None
        for g in GAP:
            if g <= t and (t - g) in best:
                p, n, l = best[t - g]
                c = (p + (g != 60), n + 1, l + [g])
                if cand is None or c[:2] < cand[:2]: cand = c
        if cand is not None: best[t] = cand
    return best[total][2] if total in best else None


def contacts_for(draws):
    """[(contact update, draws?, gap to the next contact)] covering every requested draw, ducking all others."""
    want = [d - DRAW_AFTER for d in draws]
    assert all(b > a for a, b in zip(want, want[1:])), 'updates must increase'
    assert not want or want[0] >= FIRST_CONTACT
    stops = [FIRST_CONTACT] + [w for w in want if w != FIRST_CONTACT]
    out = []
    for a, b in zip(stops, stops[1:]):
        gaps = split(b - a)
        if gaps is None: raise SystemExit(f'cannot make a gap of {b - a} updates (contacts {a} -> {b})')
        t = a
        for i, g in enumerate(gaps):
            out.append((t, (t in want), g)); t += g
    t = stops[-1]
    while t < EVENT + 200:                      # plain ducked bounces until well past the event
        out.append((t, t in want, 60)); t += 60
    return out


def build(draws, approach, total=11400, shift=0):
    """shift: arrive in the lock that many updates later (idle before the last pipe); the schedule moves with it."""
    total += shift
    held = [set() for _ in range(total)]
    pos = 0
    for line in approach:
        n, b = line.split(None, 1)
        for i in range(int(n)):
            if b.strip() != '-': held[pos + i].update(b.split())
        pos += int(n)
    if shift:                                   # insert the idle updates just before the final '120 DOWN' of the approach
        cut = pos - 120
        held[cut:cut] = [set() for _ in range(shift)]; del held[total:]
    for c, draw, gap in contacts_for(draws):
        c += shift
        # (a button on script line position i is what the game sees on update i + 1, hence the - 1)
        if not draw:
            for t in range(c + DUCK[0] - 1, c + DUCK[1] - 1): held[t].add('DOWN')
        d = GAP[gap]
        if d is not None: held[c + d - 1].add('A')
    E = EVENT + shift
    for t in range(E + 200, total): held[t].discard('DOWN')
    for t in range(E + 230, E + 430): held[t].add('UP')                  # the door (works while bouncing)
    for t in range(E + 500, E + 1000):                                   # walk left to the goal pole, hopping onto it
        held[t].add('LEFT')
        if t >= E + 560 and (t - E - 560) % 50 < 25: held[t].add('A')
    lines, i = [], 0
    while i < total:
        j = i
        while j < total and held[j] == held[i]: j += 1
        lines.append(f"{j - i} {' '.join(sorted(held[i])) if held[i] else '-'}")
        i = j
    return '\n'.join(lines) + '\n'


def table(draws, arrival=468):
    """Human-readable list of what Mario does at each note-block contact up to the event (updates relative to
    arriving in the lock, i.e. to coming out of the last pipe)."""
    out = ['# contact = Mario touches the note block; times are updates (1/60 s) after he arrives in the lock',
           '# no. contact  at-contact        then']
    n = 0
    for c, draw, gap in contacts_for(draws):
        if c >= EVENT: break
        n += 1
        d = GAP[gap]
        out.append(f'{n:4d} {c - arrival:7d}  {"bounce normally" if draw else "duck (hold DOWN)":16s}  ' +
                   (f'tap swim (A) {d} updates after contact; next contact {gap} later' if d is not None else 'nothing; next contact 60 later'))
    out.append(f'# the on/off event fires {EVENT - arrival} updates after arrival; then take the door (UP) and jump onto the goal pole')
    return '\n'.join(out) + '\n'


if __name__ == '__main__':
    out, args = sys.argv[1], sys.argv[2:]
    shift = 0
    if args and args[0] == '--table':            # make_pad.py <out.txt> --table @file: the per-bounce list instead of a pad script
        args = args[1:]
        if args and args[0].startswith('@'): args = open(args[0][1:]).read().split()
        open(out, 'w').write(table([int(a) for a in args])); sys.exit(0)
    if args and args[0].startswith('--shift='): shift = int(args[0][8:]); args = args[1:]
    if args and args[0].startswith('@'): args = open(args[0][1:]).read().split()
    draws = [int(a) for a in args]
    here = __file__.rsplit('/', 1)[0] if '/' in __file__ else '.'
    approach = [l for l in open(here + '/approach_warp.pad').read().split('\n') if l][:-2] + ['120 DOWN']
    open(out, 'w').write(build(draws, approach, shift=shift))
    cs = contacts_for(draws)
    print(f'{len(draws)} drawing bounces, {sum(1 for c in cs if not c[1] and c[0] < EVENT)} ducked, {sum(1 for c in cs if GAP[c[2]] is not None and c[0] < EVENT)} swim presses')

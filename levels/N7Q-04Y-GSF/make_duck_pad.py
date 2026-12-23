#!/usr/bin/env python3
"""Pad script for a hand-playable (duck or not) input to the lock, on the real route (approach_real.pad).

Usage: make_duck_pad.py <out.pad> <ducks>            ducks: one character per note-block bounce, first bounce first,
       make_duck_pad.py <out.pad> @file               1 = duck (hold DOWN), 0 = bounce normally; 160 bounces
       make_duck_pad.py <out.txt> --table <ducks>     a readable list of the bounces instead of a pad script
       options before <ducks>: --hold=A:B   DOWN is held from A updates before each ducked contact to B after (default 30:30,
                                            the whole bounce; the game only needs it on some update of contact..contact+6)

No swim presses at all: every bounce is 60 updates after the last. With approach_real.pad Mario arrives in the lock
on update 927 and first touches the note block on 1015; a bounce that is not ducked draws on contact + 7. Everything
in the lock is 459 updates later than in the warp-approach numbering used by locksim.py and locksteer (ARRIVAL 468).
"""
import sys

ARRIVAL, FIRST_CONTACT, PERIOD, DRAW_AFTER = 927, 1015, 60, 7
EVENT = ARRIVAL + 9637                       # 10564; the on/off event (10105 in warp-approach numbering)
WARP_SHIFT = ARRIVAL - 468


def draws_warp(ducks):
    """The bounce-draw updates in warp-approach numbering (what locksim.py --skips takes)."""
    return [FIRST_CONTACT + PERIOD * k + DRAW_AFTER - WARP_SHIFT for k, c in enumerate(ducks) if c == '0']


def build(ducks, approach, hold=(30, 30), total=11380):
    held = [set() for _ in range(total)]
    pos = 0
    for line in approach:
        n, b = line.split(None, 1)
        for i in range(int(n)):
            if b.strip() != '-': held[pos + i].update(b.split())
        pos += int(n)
    for k, c in enumerate(ducks):
        if c != '1': continue
        t = FIRST_CONTACT + PERIOD * k
        # (a button on script position i is what the game sees on update i + 1, hence the - 1)
        for u in range(t - hold[0] - 1, t + hold[1] - 1):
            assert u >= pos, 'duck overlaps the approach'
            held[u].add('DOWN')
    for t in range(EVENT + 230, EVENT + 430): held[t].add('UP')          # the door (works while bouncing)
    for t in range(EVENT + 500, total):                                  # walk left to the goal pole, hopping onto it
        held[t].add('LEFT')
        if t >= EVENT + 560 and (t - EVENT - 560) % 50 < 25: held[t].add('A')
    lines, i = [], 0
    while i < total:
        j = i
        while j < total and held[j] == held[i]: j += 1
        lines.append(f"{j - i} {' '.join(sorted(held[i])) if held[i] else '-'}")
        i = j
    return '\n'.join(lines) + '\n'


def table(ducks):
    out = ['# One line per note-block bounce. Mario lands on the block every 60 updates (once a second).',
           '# "seconds" is the time of the landing, counted from the moment he comes out of the last pipe.',
           '# no.  seconds  what to do']
    for k, c in enumerate(ducks):
        t = (FIRST_CONTACT + PERIOD * k - ARRIVAL) / 60
        out.append(f'{k + 1:4d}  {t:7.2f}  {"DUCK (hold DOWN through the landing)" if c == "1" else "bounce (DOWN released)"}')
    out.append(f'# the switch fires {(EVENT - ARRIVAL) / 60:.1f} s after arrival; when the counter reads 15/15 hold UP for the door')
    out += ['#', '# The same input as runs: hold DOWN through that many landings in a row, or keep it released for that many.',
            '# from  to    landings  what to do']
    k = 0
    while k < len(ducks):
        j = k
        while j < len(ducks) and ducks[j] == ducks[k]: j += 1
        out.append(f'{k + 1:5d} {j:4d}  {j - k:8d}  {"DUCK (DOWN held)" if ducks[k] == "1" else "bounce (DOWN released)"}')
        k = j
    return '\n'.join(out) + '\n'


if __name__ == '__main__':
    out, args = sys.argv[1], sys.argv[2:]
    hold, want_table = (30, 30), False
    while args and args[0].startswith('--'):
        if args[0] == '--table': want_table = True
        elif args[0].startswith('--hold='): hold = tuple(int(x) for x in args[0][7:].split(':'))
        else: raise SystemExit('unknown option ' + args[0])
        args = args[1:]
    ducks = ''.join(open(args[0][1:]).read().split()) if args[0].startswith('@') else args[0]
    assert set(ducks) <= {'0', '1'}, 'ducks must be 0s and 1s'
    if want_table:
        open(out, 'w').write(table(ducks)); sys.exit(0)
    here = __file__.rsplit('/', 1)[0] if '/' in __file__ else '.'
    approach = [l for l in open(here + '/approach_real.pad').read().split('\n') if l]
    open(out, 'w').write(build(ducks, approach, hold))
    print(f'{len(ducks)} bounces: {ducks.count("0")} normal, {ducks.count("1")} ducked; DOWN held {hold[0]} before to {hold[1]} after each ducked landing')
    print('draws (warp-approach numbering):', ' '.join(str(d) for d in draws_warp(ducks)))

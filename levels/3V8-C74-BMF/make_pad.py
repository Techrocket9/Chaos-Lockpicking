#!/usr/bin/env python3
"""Write a pad script for 3V8-C74-BMF: the fixed route plus a choice of ?-blocks to hit.

Usage: make_pad.py out.pad [--springs 4,7,22] [--pswitches 5,6] [--pipe-b 4940] [--pipe-c 5320 | --no-pipe-c]
                           [--end 5800] [--delay 0]
Blocks are named by their tile x, 4..22 ("all" for all 19). Springs are the row above Mario's first pass (hit while
walking right on row 122), P-switches the row above his second pass (walking left on row 120). Each hit is a 2-update
A press timed for when Mario's centre is under the block's centre (within 0.6 px; table below, read off run scan1).
--pipe-b: script position where RIGHT starts in the landing cell (the floor opens at 4,930; 4,940 is the earliest
that works). --pipe-c: where RIGHT starts in front of pipe C; --no-pipe-c leaves Mario there to the end.
--delay N: Mario waits N more updates in the start pocket, so both corridor passes and every hit come N later.
--spring-order 12,11,7 --pswitch-order 10,16: hit these blocks in exactly this order instead (the order the items are
created in is an input of the lock: actors of one kind update newest first). Mario walks back as needed and hits
every block while moving in the corridor's own direction; the hits the pad expects (update, S/P, tile x, his x) are
written to <out>.hits, and check_pad_order.py compares a run's trace and live log with them.
Importable: build(springs, pswitches, pipe_b, pipe_c, end) -> the pad text.
"""
import sys
# update at which Mario's x is nearest the block's centre (a press on script position u-1 starts the jump on u)
SPRING_AT = {4: 324, 5: 335, 6: 345, 7: 356, 8: 367, 9: 377, 10: 388, 11: 399, 12: 409, 13: 420, 14: 431, 15: 441,
             16: 452, 17: 463, 18: 473, 19: 484, 20: 495, 21: 505, 22: 516}
PSWITCH_AT = {4: 791, 5: 780, 6: 769, 7: 759, 8: 748, 9: 737, 10: 727, 11: 716, 12: 705, 13: 695, 14: 684, 15: 673,
              16: 663, 17: 652, 18: 641, 19: 631, 20: 620, 21: 609, 22: 599}
ROUTE = [(30, ''), (33, 'RIGHT'), (40, ''), (80, 'DOWN'), (100, ''), (260, 'RIGHT'), (20, ''), (320, 'LEFT')]
def build(springs=(), pswitches=(), pipe_b=4940, pipe_c=5320, end=5800, delay=0):
    b = []
    for i, (n, name) in enumerate(ROUTE): b += [name] * (n + (delay if i == 4 else 0))
    b += [''] * (end - len(b))
    for at in [SPRING_AT[k] for k in springs] + [PSWITCH_AT[k] for k in pswitches]:
        for i in (at + delay - 1, at + delay): b[i] = (b[i] + ' A').strip()
    for at in (pipe_b, pipe_c):
        if at is not None and at + 40 <= len(b):   # (a pad that ends earlier just stops)
            for i in range(at, at + 40): b[i] = 'RIGHT'
    out = []; i = 0
    while i < len(b):
        j = i
        while j < len(b) and b[j] == b[i]: j += 1
        out.append(f"{j - i} {b[i] or '-'}"); i = j
    return '\n'.join(out) + '\n'
# ---- any hit order (2026-11-16) ----
# Mario's walk in the two corridors, float for float (checked against the traces of runs full23_0086090588,
# order_x2 and order_x3: 0.000 px over 46, 67 and 164 updates): with a direction held, the speed changes by 0.1 a
# update against the motion or while it is at most 0.5, else by 0.03, up to 1.5; the step from update u to u + 1
# uses the pad's position u - 1. A block is hit by A on positions at - 1 and at, `at` the update Mario's centre is
# nearest the block's centre; the hit does not change his horizontal motion, but for about seven updates after it a
# change of direction is ignored (so none is asked for until position at + 9).
import struct
def _f(v): return struct.unpack('f', struct.pack('f', v))[0]
def _walk(x, v, d):
    if d:
        if v * d < 0 or abs(v) <= 0.5: v = _f(v + _f(0.1) * d)
        else:
            v = _f(v + _f(0.03) * d)
            if abs(v) > 1.5: v = 1.5 * d
    return _f(x + v), v
def _pass(order, x, u, std, exit_x):
    """One corridor from rest at update u (the first command is position u - 1): hit the blocks of `order` (tile x) in
    that order, each while moving in the corridor's own direction `std` (+1 right, -1 left), then walk out past
    exit_x. Returns the commands {position: direction}, the hits [(at, tile x, Mario's x)] and the update at which
    exit_x is passed."""
    v = 0.0; cmd = {}; hits = []; d = std; hold = -1
    def step(dd):
        nonlocal x, v, u
        if u - 1 <= hold: dd = cmd.get(u - 2, std)        # no change of direction right after a hit
        cmd[u - 1] = dd; x, v = _walk(x, v, dd); u += 1
    for t in order:
        c = 16.0 * t + 8.0
        if (c - x) * std < 2.0 or d != std:               # behind us: go back past it by 12 px, then turn
            d = -std
            while (x - (c - 12.0 * std)) * std > 0: step(d)
            d = std
            while v * std <= 0: step(d)
        while True:                                        # walk on until the next step would take us further from c
            nx, _ = _walk(x, v, std)
            if abs(nx - c) >= abs(x - c) and (x - c) * std > -1.0: break
            step(std)
        hits.append((u, t, x)); hold = u + 9
    while (x - exit_x) * std < 0: step(std)
    return cmd, hits, u
def build_order(spring_order=(), pswitch_order=(), pipe_b=4940, pipe_c=5320, end=5800):
    """The pad for hitting the springs in `spring_order` and then the P-switches in `pswitch_order` (tile x, in the
    order wanted). Also returns the hits (update, 'S'/'P', tile x, Mario's expected x) for checking a run's trace."""
    b = []
    for n, name in ROUTE[:5]: b += [name] * n            # to position 283, where RIGHT starts (x 32.00 at update 284)
    cmd, h1, u1 = _pass(list(spring_order), 32.0, 284, +1, 390.0)    # the standard route is at 390.05 on update 536
    d1 = u1 - 536
    b += [''] * (563 + d1 - len(b))
    for i, dd in cmd.items(): b[i] = 'RIGHT' if dd > 0 else 'LEFT'
    for i in range(u1 - 1, 543 + d1): b[i] = 'RIGHT'
    cmd, h2, u2 = _pass(list(pswitch_order), _f(392.1), 564 + d1, -1, 20.0)
    b += [''] * (u2 + 60 - len(b))
    for i, dd in cmd.items(): b[i] = 'LEFT' if dd < 0 else 'RIGHT'
    for i in range(u2 - 1, u2 + 60): b[i] = 'LEFT'       # on to the wall at x 8, as the standard route does
    assert len(b) < 2120, 'the walk takes too long: Mario must stand on (0,119) before the explosion on 2,197 (not every order can be walked in time)'
    b += [''] * (end - len(b))
    for at, t, x in h1 + h2:
        for i in (at - 1, at): b[i] = (b[i] + ' A').strip()
    for at in (pipe_b, pipe_c):
        if at is not None and at + 40 <= len(b):
            for i in range(at, at + 40): b[i] = 'RIGHT'
    out = []; i = 0
    while i < len(b):
        j = i
        while j < len(b) and b[j] == b[i]: j += 1
        out.append(f"{j - i} {b[i] or '-'}"); i = j
    return '\n'.join(out) + '\n', [(at, 'S', t, x) for at, t, x in h1] + [(at, 'P', t, x) for at, t, x in h2]
def blocks(s): return list(range(4, 23)) if s == 'all' else [int(v) for v in s.split(',') if v]
if __name__ == '__main__':
    a = sys.argv[2:]; kw = {}
    while a:
        k = a.pop(0)
        if k == '--springs': kw['springs'] = blocks(a.pop(0))
        elif k == '--pswitches': kw['pswitches'] = blocks(a.pop(0))
        elif k == '--pipe-b': kw['pipe_b'] = int(a.pop(0))
        elif k == '--pipe-c': kw['pipe_c'] = int(a.pop(0))
        elif k == '--no-pipe-c': kw['pipe_c'] = None
        elif k == '--end': kw['end'] = int(a.pop(0))
        elif k == '--delay': kw['delay'] = int(a.pop(0))
        elif k == '--spring-order': kw['spring_order'] = [int(v) for v in a.pop(0).split(',') if v]
        elif k == '--pswitch-order': kw['pswitch_order'] = [int(v) for v in a.pop(0).split(',') if v]
        else: sys.exit(f'unknown option {k}')
    if 'spring_order' in kw or 'pswitch_order' in kw:      # any hit order; the hits it expects go to <out>.hits
        for k in ('springs', 'pswitches', 'delay'): assert k not in kw, '--spring-order / --pswitch-order replace --springs / --pswitches'
        text, hits = build_order(**kw)
        open(sys.argv[1], 'w').write(text)
        open(sys.argv[1] + '.hits', 'w').write(''.join(f'{at} {w} {t} {x:.2f}\n' for at, w, t, x in hits))
    else: open(sys.argv[1], 'w').write(build(**kw))

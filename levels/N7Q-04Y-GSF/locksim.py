#!/usr/bin/env python3
"""Lean model of the N7Q-04Y-GSF lock: the area's sead::Random plus the 16 Magikoopas' timers. No game code.

Everything here was read out of SMM2 v3.0.3 (Magikoopa state functions main+0x11328c0..0x1134cf0) and checked
draw-for-draw against smm2recomp logs (see AGENTS.md, "Lean simulator"). Time is the pad-script position of
approach_warp.pad (Mario arrives in the lock at update T0 = 468; note-block bounces land at 563 + 60k).

  sim = Lock(bits)            bits[k] truthy = duck on bounce k (no draw), else the bounce draws once
  sim.run(until)              advance to update `until` (exclusive)
  sim.m[i]                    Magikoopa i: x, y (float32), phase, next (update of its next event), k, cand

Usage: locksim.py <bits> [until=10090]      prints each Magikoopa's position and phase at `until`
       locksim.py --check <run name>        compare the draw sequence with extracted/runs/<run>/rng.bin
       locksim.py --check-free <run name>   same, with the bounce updates taken from the log (swim-timed bounces)
       locksim.py --skips <update> ...      who dies when the bounces draw exactly on these updates
"""
import sys
import numpy as np

F = np.float32
T0 = 468                    # arrival: every Magikoopa initialises on this update
BOUNCE0, BOUNCE_DT = 563, 60
PERIODIC0, PERIODIC_DT = 615, 190   # some other actor draws 3 values on these updates (main+0x128712c..)
ANCHOR = (F(944.0), F(108.0))       # teleport targets are picked around this point (the camera centre)
XMIN_VALID = 816.0          # left edge of the grid: targets left of it are rejected (observed: <812 bad, >=820 good)
FLOORS = [F(v) for v in (16.0, 31.95, 47.95, 64.0, 80.0, 96.0, 112.0, 128.0, 143.95, 159.95, 176.0)]
WATER_Y = 40.0              # rows 1 and 2 are under water: slower shot animation there
SHOT, POST, PREPICK, HIDE, TELE, ATTACK = range(6)
PHASE = ['shot', 'post-shot', 'pre-pick', 'hide', 'teleport', 'attack-wait']


def f01(v):
    """sead::Random::getF32-style conversion used by the game: [0, 1)."""
    return F(np.uint32(v >> 9 | 0x3f800000).view(np.float32) - F(1))


class Rng:
    def __init__(self, s=(1, 0x6C078967, 0x714ACB41, 0x48077044)):
        self.s = list(s)

    def u32(self):
        x, y, z, w = self.s
        t = (x ^ (x << 11)) & 0xffffffff
        w2 = t ^ (t >> 8) ^ w ^ (w >> 19)
        self.s = [y, z, w, w2]
        return w2


class Kameck:
    __slots__ = 'x y k cand phase next visible enter'.split()


class Lock:
    def __init__(self, bits, spawn_x=None, log=None, skips=None):
        self.bits = bits
        self.skips = skips          # if given: the exact updates on which a bounce draws (overrides bits)
        self.rng = Rng()
        self.t = T0
        self.log = log              # optional list: (update, kind, actor or -1, value)
        self.m = []
        xs = spawn_x or [840, 856, 872, 888, 904, 920, 936, 952, 968, 984, 1016, 1032, 1048, 1064, 1080, 1112]
        for i in range(16):         # arrival update: actors run in creation order, 5 draws each
            a = Kameck(); self.m.append(a)
            a.x, a.y = F(xs[i]), F(16.0)
            for _ in range(3): self.draw('misc', i)
            a.k = int(f01(self.draw('init', i)) * F(9))
            a.cand = (a.x, a.y)
            a.enter = T0
            a.phase, a.next = SHOT, T0 + self.attack_wait(f01(self.draw('attack', i))) + 98
        for _ in range(105): self.draw("misc", -1)  # 35 other actors, 3 draws each
        self.t = T0 + 1

    def draw(self, kind, who):
        v = self.rng.u32()
        if self.log is not None: self.log.append((self.t, kind, who, v))
        return v

    @staticmethod
    def attack_wait(f):
        return int(F(30.0) * f + F(50.0))

    def pick(self, a, i, first=None, clamp_hi=False):
        """One teleport target: 4 draws (the retry loop passes its already-drawn first value)."""
        v1 = self.draw('pick', i) if first is None else first
        dk = F(a.k) * F(-16.0 if v1 & 1 else 16.0)
        pm = F(8.0 if self.draw('pick', i) & 1 else -8.0)
        jit = f01(self.draw('pick', i)) * F(8.0) + F(-4.0)
        h = max(F(-80.0), f01(self.draw('pick', i)) * F(160.0) + F(-80.0))
        if clamp_hi: h = min(F(80.0), h)
        a.k = a.k + 1 if a.k + 1 < 10 else 0
        return (F(ANCHOR[0] + dk + pm + jit), F(ANCHOR[1] + h))

    @staticmethod
    def land(c):
        """Where a target puts the Magikoopa: None if rejected, else (x, floor y)."""
        if c[0] < XMIN_VALID: return None
        ys = [f for f in FLOORS if f <= c[1]]
        return (c[0], ys[-1]) if ys else None

    def step_actor(self, i):
        a = self.m[i]; t = self.t
        low = a.y < WATER_Y
        if a.phase == SHOT:
            self.draw('angle', i)
            a.phase, a.next = POST, t + (46 if low else 30)
        elif a.phase == POST:
            f = f01(self.draw('post', i))
            a.phase, a.next = PREPICK, t + int(F(30.0) * f + F(30.0)) + 1
        elif a.phase == PREPICK:
            a.cand = self.pick(a, i)
            a.phase, a.next = HIDE, t + 10
        elif a.phase == HIDE:
            a.phase, a.next = TELE, t + 60 + (self.draw('hide', i) >> 28) - 1
        elif a.phase == TELE:
            pos, tries = self.land(a.cand), 0
            while pos is None:
                v = self.draw('retry', i); tries += 1
                if tries > 7:
                    a.k = (v * a.k) >> 32
                    a.next = t + 60 + (self.draw('refail', i) >> 28) - 1
                    return
                pos = self.land(self.pick(a, i, first=v, clamp_hi=True))
            a.x, a.y = pos
            a.cand = self.pick(a, i)
            a.phase, a.next = ATTACK, t + 10
        elif a.phase == ATTACK:
            f = f01(self.draw('attack', i))
            a.enter = t
            a.phase, a.next = SHOT, t + self.attack_wait(f) + (11 if low else 0)

    def step(self):
        t = self.t
        if self.skips is not None:
            if t in self.skips: self.draw('bounce', -1)
        elif t >= BOUNCE0 and (t - BOUNCE0) % BOUNCE_DT == 0:
            k = (t - BOUNCE0) // BOUNCE_DT
            if not (k < len(self.bits) and self.bits[k] in (1, '1', True)): self.draw('bounce', -1)
        if t >= PERIODIC0 and (t - PERIODIC0) % PERIODIC_DT == 0:
            for _ in range(3): self.draw('misc', -1)
        for i in range(15, -1, -1):
            if self.m[i].next == t: self.step_actor(i)
        self.t = t + 1

    def run(self, until):
        while self.t < until: self.step()
        return self


EVENT = 10105
BOB_CELLS = {(53, 2), (58, 4), (67, 5), (55, 7), (62, 7), (59, 8), (65, 8), (51, 9), (53, 10), (59, 10), (64, 10)}


def kill_kind(a):
    """Why the model expects a visible Magikoopa at this spot to die: 'cell' (a bob-omb's own cell), 'near' (same row
    within 13 px of a bob-omb, or dotted cells (59,4)/(55,8) that touch one; the wider zone seen in the game), or None."""
    x, y = float(a.x), float(a.y)
    cell = (int(x // 16), int(y / 16 + 0.5))
    if cell in BOB_CELLS: return 'cell'
    if cell in ((59, 4), (55, 8)): return 'near'
    for c, r in BOB_CELLS:
        if r == cell[1] and abs(x - (16 * c + 8)) <= 13.0: return 'near'
    return None


def kills(lock, wide=False):
    """Magikoopas the event kills: in the attack state (visible since at least 5 updates before the event) and standing
    in a bob-omb's cell, or with wide=True anywhere in the wider zone. Call with the lock run to EVENT.
    One whose next pick (the start of its vanish) falls on the event update itself is not killed: run hand1, Magikoopa 6,
    in bob-omb cell (59,10) with four others that died. One due to vanish 1 update later died (run b10106, Magikoopa 8)."""
    out = []
    for i, a in enumerate(lock.m):
        k = kill_kind(a)
        if a.phase == PREPICK and a.next <= EVENT: continue
        if a.phase in (SHOT, POST, PREPICK) and a.enter <= EVENT - 5 and (k == 'cell' or (wide and k)): out.append(i)
    return out


def check(run, until=10090, free=False):
    """Compare with a recomp log: every draw's update number and value must match."""
    import os; sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools'))
    import read_rng
    B = 0x7000000000
    r = read_rng.load(f'extracted/runs/{run}/rng.bin'); r = r[r['pos'] >= 0]
    L = r[r['obj'] == r['obj'][r['lr'] == B + 0x1134d18][0]]
    pad = open(f'extracted/runs/{run}/input.pad').read().split('\n')
    # recover the duck bits from the pad script: window k covers updates [533+60k, 593+60k)
    held, pos = [], 0
    for l in pad:
        if not l.strip(): continue
        n, b = l.split(None, 1); held += ['DOWN' in b] * int(n)
    bits = [held[BOUNCE0 + BOUNCE_DT * k] if BOUNCE0 + BOUNCE_DT * k < len(held) else False for k in range(400)]
    got = L[L['pos'] < until]
    skips = {int(p) for p in got['pos'][got['lr'] == B + 0x156e064]}     # bounce draws as the game made them
    log = []; Lock(bits, log=log, skips=skips if free else None).run(until)
    n = min(len(log), len(got))
    for j in range(n):
        s = [int(x) for x in got['s'][j]]; rg = Rng(s); v = rg.u32()
        if log[j][0] != int(got['pos'][j]) or log[j][3] != v:
            print(f'first mismatch at draw {j}: model {log[j]} vs game update {int(got["pos"][j])} site main+{int(got["lr"][j])-B:#x} value {v:#x}')
            for q in range(max(0, j - 6), min(n, j + 4)):
                print('   ', log[q], '|', int(got['pos'][q]), hex(int(got['lr'][q]) - B))
            return False
    print(f'{run}: {n} draws match up to update {until} (model made {len(log)}, game {len(got)})')
    return len(log) == len(got)


if __name__ == '__main__':
    if sys.argv[1] == '--skips':                      # locksim.py --skips <update> <update> ...: who dies with these bounce draws
        sk = {int(x) for x in sys.argv[2:]}
        lk = Lock(None, skips=sk).run(EVENT); strict, wide = kills(lk), kills(lk, True)
        for i, a in enumerate(lk.m):
            why = 'DIES (own cell)' if i in strict else 'DIES (wider zone)' if i in wide else ''
            print(f'{i:2d} x={float(a.x):8.2f} y={float(a.y):6.2f} tile=({float(a.x)/16:.2f},{float(a.y)/16:.2f}) {PHASE[a.phase]:11s} next={a.next} visible since {a.enter}  {why}')
        print(f'{len(wide)} of 16 die (15 needed); {len(strict)} of them in a bob-omb\'s own cell')
        sys.exit(0 if len(wide) >= 15 else 1)
    if sys.argv[1] in ('--check', '--check-free'):   # -free: take the bounce updates from the log (any input)
        sys.exit(0 if check(sys.argv[2], *(int(a) for a in sys.argv[3:4]), free=sys.argv[1] == '--check-free') else 1)
    until = int(sys.argv[2]) if len(sys.argv) > 2 else 10090
    s = Lock(sys.argv[1]).run(until)
    for i, a in enumerate(s.m):
        print(f'{i:2d} x={float(a.x):8.2f} y={float(a.y):6.2f} tile=({float(a.x)/16:.2f},{float(a.y)/16:.2f}) {PHASE[a.phase]:11s} next={a.next}')

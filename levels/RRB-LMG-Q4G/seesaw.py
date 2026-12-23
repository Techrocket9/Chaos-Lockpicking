#!/usr/bin/env python3
"""The seesaw (profile 24) of RRB-LMG-Q4G against its own memory dump (seesaw.md).

Reads a run's mem.bin (LOCK_MEM_OUT with LOCK_MEM_IDS=24,244,162,95, LOCK_MEM_LEN=0xc30, LOCK_MEM_LIST=24:6f0; the
format is levels/3V8-C74-BMF/memtrace.py's) and replays the seesaw's update (main+0x13d7d90, its torque mode, and the
angle step main+0x13d9950) in float32 from the dumped state and riders, update by update.
The seesaw's update of frame t sees the rider list and the riders' positions of the dump of t - 1. Which riders the
game counted as blocked (supported by something else; the collision ray is not modelled) is inferred each update from
the dumped torque sum +0x84c. Weights: Goomba 2, Dry Bones 1, star 2 (WEIGHTS="profile=w,..." overrides; LIST_LAG,
POS_LAG="profile=lag,..." change the timing, for checking it).

  seesaw.py <run> fields [from to]   the seesaw's words that change
  seesaw.py <run> law [from to]      one step from the dumped state each update: the torque sum (+0x84c), the
                                     angular acceleration (+0x83c), the speed (+0x840), the angle (+0x844); mismatches
  seesaw.py <run> free [from to]     the same, but carrying the model's own speed and angle forward (only the riders
                                     and the blocked set are taken from the dump): how long it stays on the game's angle
  seesaw.py <run> table [from to]    one line per update: angle (deg), speed, torque, riders (profile:serial@x)
  seesaw.py <run> landings [from to] each star landing (vy from < 0 to >= 0) with the seesaw's state around it
"""
import os, struct, sys
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '3V8-C74-BMF'))
import memtrace  # noqa: E402

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
IMG = open(os.path.join(ROOT, 'extracted', 'v3.0.3', 'main.elfless.bin'), 'rb').read()
VT_SEESAW = 0x2940888
F = np.float32
P24 = F(2.0 ** -24)


def tbl(off, n): return [struct.unpack_from('<4f', IMG, off + 16 * k) for k in range(n)]


SIN = [tuple(F(v) for v in r) for r in tbl(0x23385b8, 256)]                        # sin, dsin, cos, dcos per 1/256 turn
ATAN = [(struct.unpack_from('<I', IMG, 0x23395c8 + 8 * i)[0], F(struct.unpack_from('<f', IMG, 0x23395c8 + 8 * i + 4)[0]))
        for i in range(129)]


def atan_idx(t):            # main+0x27eed0: the binary angle (2^32 a turn) of a tangent t in [0, 1]
    t = F(t); i = int(np.trunc(t * F(128)))
    b, s = ATAN[i]
    return (b + int(np.trunc((t * F(128) - F(i)) * s))) & 0xffffffff


def sin_(a): r = SIN[a >> 24]; return F(r[0] + F(F(r[1] * F(a & 0xffffff)) * P24))
def cos_(a): r = SIN[a >> 24]; return F(r[2] + F(F(r[3] * F(a & 0xffffff)) * P24))
def s32(u): u &= 0xffffffff; return u - (1 << 32) if u & 0x80000000 else u
def deg(a): return s32(a) * 360.0 / 2 ** 32


def asin_idx(r):            # the binary's arcsine of r in [0, 1] (the torque's lever angle; main+0x13d8698..)
    r = F(r); q = F(np.sqrt(F(F(1) - F(r * r))))
    return (0x40000000 - atan_idx(F(q / r))) & 0xffffffff if r > F(0.70710677) else atan_idx(F(r / q))


def acos_step(v):           # main+0x13d9950's angle: acos(1 - v*v/128), v the speed (px of chord at radius 8)
    c = F(F(F(v * v) * F(-0.0078125)) + F(1))
    q = F(np.sqrt(F(F(1) - F(c * c))))
    if c >= 0:
        return atan_idx(F(q / c)) if c > F(0.70710677) else (0x40000000 - atan_idx(F(c / q))) & 0xffffffff
    if c < F(-0.70710677):
        return (0x80000000 - atan_idx(F(-q / c))) & 0xffffffff
    return (atan_idx(F(-c / q)) + 0x40000000) & 0xffffffff


def angle_step(speed, angle, prev, rate):
    """main+0x13d9950 (s0 = rate): returns (speed, angle). The launch table and +0xc19 it clears are not modelled."""
    w0 = acos_step(speed)
    if speed > 0:
        d = s32(angle - w0)
        if d > -0x20000001: new = d & 0xffffffff
        else:
            new = 0xe0000000
            if angle != 0xe0000000: speed = F(-(speed * rate))
    else:
        d = s32(angle + w0)
        if d < 0x20000001: new = d & 0xffffffff
        else:
            new = 0x20000000
            if angle != 0x20000000: speed = F(-(speed * rate))
    if new == prev and ((new == 0xe0000000 and speed > 0) or (new == 0x20000000 and speed < 0)): speed = F(0)
    return speed, new


def pushes(sx, sy, angle, riders):
    """Each rider's term of main+0x13d7d90's torque loop, in list order. riders: (x, y, weight) as the seesaw sees them
    (position plus the seesaw's own move this update, +0x830/+0x834, which is 0 here; an actor of the enemy class also
    gets +0x650 -> +0x1058 on its y, not modelled). The game adds a term to the loose sum, or to the blocked sum when the
    rider is not falling and a short ray down from its feet meets something other than the seesaw and itself."""
    px = F(sx + F(sin_(angle) * F(-8)))
    out = []
    for ax, ay, w in riders:
        ax, ay = F(ax), F(ay)
        dx, dy = F(sx - ax), F(sy - ay)
        d = max(F(np.sqrt(F(F(dx * dx) + F(dy * dy)))), F(8))
        tot = (asin_idx(F(F(8) / d)) + (-angle if s32(angle) >= 0 else angle)) & 0xffffffff
        sign = F(-1) if ax < px else F(1)
        out.append(F(d * F(F(sign * F(w)) * cos_(tot))))
    return out


def fsum(v):
    L = F(0)
    for x in v: L = F(L + x)
    return L


def split(p, target):
    """The subsets of the pushes p (kept in order) whose float sum is exactly target: [(loose mask, blocked sum)]."""
    out = []
    for m in range(1 << len(p)):
        if fsum([x for k, x in enumerate(p) if m >> k & 1]) == target:
            out.append((m, fsum([x for k, x in enumerate(p) if not m >> k & 1])))
    return out


def accelerate(L, B, speed, angle, size, top):
    """main+0x13d8908..0x13d8bf8 with no liquid: returns (speed, accel, braked) before the angle step, and the ease
    after it is done by step()."""
    P = F(B * L); aL, aB = abs(L), abs(B)
    w8 = P > 0 and aL < 15 and aL < aB
    if P < 0 or not (L > F(2 ** -23) or L < F(-2 ** -23) or F(B * F(s32(angle))) >= 0):
        w8 = w8 or aL < aB
    if w8: speed, acc = F(speed * F(-0.05)), F(0)     # the brake (+0xc18), then no acceleration: the decay below
    else: acc = F(0) if aL < 15 else L
    if acc > F(1e-5) or acc < F(-1e-5):
        acc = F(acc / F(F(F(size * size) * F(6)) * F(64)))
        if abs(acc) < F(0.0015): acc = F(0.0015) if acc >= 0 else F(-0.0015)
    else: acc = F(0)
    if acc > F(1e-4) or acc < F(-1e-4):
        s = F(acc + speed); s = top if s > top else s; s = -top if s < -top else s
    else: s = F(speed * F(0.95))
    return s, acc, w8


def step(speed, angle, L, size, top, B=F(0)):
    """One torque-mode update from (speed, angle) with torque sums L (loose) and B (blocked): (speed, angle, accel)."""
    prev = angle
    s, acc, braked = accelerate(L, B, speed, angle, size, top)
    s, a = angle_step(s, angle, prev, F(F(F(size + F(3)) * F(0.5)) / F(18)))
    if braked or acc > F(1e-4) or acc < F(-1e-4): return s, a, acc
    if abs(s) < F(0.00075) and abs(s32(a)) <= 0x16c16b: return F(0), 0, acc
    ease = F(F(min(F(abs(s32(a))), F(298261632.0)) / F(298261632.0)) * F(0.0025)); ease = max(ease, F(0.001))
    if a == 0:   # (the compatibility level's branch, main+0x2a692f8 +0x28 >= 4; taken as yes)
        p = F(s * ease)
        if p == 0 or p != p: return s, a, acc
        return (F(s - ease) if p > 0 else F(s + ease)), a, acc
    return (F(s + ease) if s32(a) >= 1 else F(s - ease)), a, acc


# ---- the dump ---------------------------------------------------------------------------------------------------
def order(path):
    """{update: [serial, ...]} in the order the records were written (the area's actor list)."""
    d = open(path, 'rb').read(); o = 0; out = {}
    while o + 24 <= len(d):
        pos, addr, serial, prof, ln = struct.unpack_from('<qQIHH', d, o); o += 24 + ln
        out.setdefault(pos, []).append(serial)
    return out


class Run:
    def __init__(self, run):
        self.path = os.path.join(run, 'mem.bin') if os.path.isdir(run) else run
        self.A = memtrace.load(self.path)
        self.ss = [s for s, a in self.A.items() if a.prof == 24][0]
        self.S = self.A[self.ss]; self.R = self.A[self.ss | 0x80000000]
        self.base = int(self.S.u64(0)[0]) - VT_SEESAW
        self.ord = order(self.path)
        self.f = {k: self.S.f32(k) for k in (0x230, 0x234, 0x838, 0x83c, 0x840, 0x84c, 0x8e0)}
        self.ang = self.S.u32(0x844)

    def has(self, s, t): a = self.A.get(s); return a is not None and a.first <= t < a.first + len(a.mem)  # noqa: E702
    def riders(self, t):
        """The serials on the seesaw's rider list (+0x6f0) in the dump of update t."""
        return [int(v) for v in self.R.at(t)[:256].view('<u4') if v] if self.has(self.ss | 0x80000000, t) else []

    def xy(self, s, t): return struct.unpack_from('<ff', self.A[s].at(t).tobytes(), 0x230)


def rng(r, args):
    lo = int(args[0]) if args else r.S.first + 1
    hi = int(args[1]) if len(args) > 1 else r.S.first + len(r.S.mem) - 1
    return lo, hi


def main():
    r = Run(sys.argv[1]); cmd = sys.argv[2]; lo, hi = rng(r, sys.argv[3:])
    S, f = r.S, r.f
    i0 = S.first
    if cmd == 'fields':
        sys.argv = ['memtrace', r.path, str(r.ss), str(lo), str(hi)]; memtrace_main(r)
        return
    print(f'seesaw serial {r.ss} at ({f[0x230][0] / 16:.3f}, {f[0x234][0] / 16:.3f}) tiles, size +0x838 {f[0x838][0]}, '
          f'top speed +0x8e0 {f[0x8e0][0]}; dump {S.first}..{S.first + len(S.mem) - 1}; main base {r.base:#x}')
    if cmd == 'table':
        for t in range(lo, hi + 1):
            i = t - i0; rid = r.riders(t)
            desc = ' '.join(f'{r.A[s].prof}:{s}@{struct.unpack_from("<f", r.A[s].at(t).tobytes(), 0x230)[0] / 16:.2f}' if r.has(s, t) else f'?:{s}' for s in rid)
            print(f'{t} {deg(int(r.ang[i])):9.4f} {f[0x840][i]:+.6f} acc {f[0x83c][i]:+.6f} L {f[0x84c][i]:+10.2f}  {desc}')
        return
    if cmd == 'landings':
        for s, a in r.A.items():
            if a.prof != 244: continue
            vy = a.f32(0x240)
            for j in range(1, len(vy)):
                t = a.first + j
                if lo <= t <= hi and vy[j - 1] < 0 <= vy[j]:
                    x, y = a.f32(0x230)[j] / 16, a.f32(0x234)[j] / 16
                    k = t - i0
                    print(f'{t} star {s} at ({x:.3f}, {y:.3f}) vy {vy[j - 1]:+.3f} -> {vy[j]:+.3f}; seesaw t-1..t+2 speed '
                          + ' '.join(f'{f[0x840][k + q]:+.5f}' for q in (-1, 0, 1, 2) if 0 <= k + q < len(S.mem))
                          + '; L ' + ' '.join(f'{f[0x84c][k + q]:+.1f}' for q in (-1, 0, 1, 2) if 0 <= k + q < len(S.mem))
                          + f'; on list {s in r.riders(t)}')
        return
    # law / free (see the header for the timing and the weights)
    size, top = f[0x838][0], f[0x8e0][0]
    ll = int(os.environ.get('LIST_LAG', '1'))
    PL = {95: 1, 162: 1, 244: 1}; W = {95: 2.0, 162: 1.0, 244: 2.0}
    PL.update({int(k): int(v) for k, v in (e.split('=') for e in os.environ.get('POS_LAG', '').split(',') if e)})
    W.update({int(k): float(v) for k, v in (e.split('=') for e in os.environ.get('WEIGHTS', '').split(',') if e)})
    bad = dict(L=0, acc=0, speed=0, angle=0); n = nblk = namb = 0
    sp, an = f[0x840][lo - i0 - 1], int(r.ang[lo - i0 - 1]); first_off = None; shown = 0
    for t in range(lo, hi + 1):
        i = t - i0; n += 1
        rid = [s for s in r.riders(t - ll) if r.has(s, t - PL.get(r.A[s].prof, 1))]
        rs = [r.xy(s, t - PL.get(r.A[s].prof, 1)) + (W.get(r.A[s].prof, 1.0),) for s in rid]
        ang_in = int(r.ang[i - 1]) if cmd == 'law' else an
        p = pushes(f[0x230][i], f[0x234][i], ang_in, rs)
        Lg = f[0x84c][i]
        sp_ = split(p, Lg) if cmd == 'law' else split(pushes(f[0x230][i], f[0x234][i], int(r.ang[i - 1]), rs), Lg)
        okL = bool(sp_)
        full = (1 << len(p)) - 1
        if sp_:
            m, B = max(sp_, key=lambda e: bin(e[0]).count('1'))     # (the most riders loose, when several fit)
            namb += len(sp_) > 1; nblk += m != full
        else: m, B = full, F(0)
        L = fsum([x for k, x in enumerate(p) if m >> k & 1]) if cmd == 'free' else Lg
        if cmd == 'free': B = fsum([x for k, x in enumerate(p) if not m >> k & 1])
        sp0, an0 = (f[0x840][i - 1], int(r.ang[i - 1])) if cmd == 'law' else (sp, an)
        s1, a1, acc = step(sp0, an0, L, size, top, B)
        ok = dict(L=okL, acc=acc == f[0x83c][i], speed=s1 == f[0x840][i], angle=a1 == int(r.ang[i]))
        for k, v in ok.items(): bad[k] += not v
        if not all(ok.values()) and (cmd == 'law' and shown < 25 or cmd == 'free' and first_off is None):
            shown += 1
            print(f'{t}: L {fsum(p)} vs {Lg} ({len(rid)} riders: ' + ' '.join(f'{r.A[s].prof}:{s}' for s in rid)
                  + f'); acc {acc} vs {f[0x83c][i]}; speed {s1} vs {f[0x840][i]}; angle {deg(a1):.5f} vs {deg(int(r.ang[i])):.5f}')
        if cmd == 'free':
            if a1 != int(r.ang[i]) and first_off is None: first_off = t
            sp, an = s1, a1
    print(f'{cmd} {lo}..{hi}: {n} updates; mismatches ' + ', '.join(f'{k} {v}' for k, v in bad.items())
          + f'; updates with a rider blocked {nblk}, with more than one fitting split {namb}'
          + (f'; first angle off at {first_off}' if cmd == 'free' else ''))


def memtrace_main(r):
    a = r.S; lo = int(sys.argv[3]) - a.first; hi = int(sys.argv[4]) - a.first
    m = a.mem[lo:hi]; w = m[:, :m.shape[1] // 4 * 4].copy().view('<u4')
    for i in range(w.shape[1]):
        col = w[:, i]; nd = len(np.unique(col))
        if nd > 1:
            fl = col.view('<f4'); ch = int(np.count_nonzero(col[1:] != col[:-1]))
            print(f'+{i * 4:#05x} distinct {nd:5d} changes {ch:5d}  first {col[0]:#010x} ({fl[0]:.6g})  min/max f {np.nanmin(fl):.6g} {np.nanmax(fl):.6g}')


if __name__ == '__main__':
    main()

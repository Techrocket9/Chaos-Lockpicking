#!/usr/bin/env python3
"""Build small test courses ("micro-courses") from nothing, for checking one game mechanism at a time.

  python3 -I research/secure_hash/tools/microcourse.py list
  python3 -I research/secure_hash/tools/microcourse.py toggle1      -> research/secure_hash/build/micro/toggle1.*

Each build writes, under research/secure_hash/build/micro/ (git-ignored):
  <name>.decrypted.bin   the course data            <name>.bcd   encrypted with this repo's tools/smm2_course_crypt.py
  <name>.pad             a pad script for the test  <name>.txt   an ASCII map and the part counts against the limits
  <name>.shots           updates at which a screenshot shows the result (for runs without the logging hook)

The header of a known-good uploaded course (N7Q-04Y-GSF, which the recomp's title-screen mod is known to load) is
the template; every part, ground tile and track is removed and the areas are resized. None of these courses has
been loaded in the game yet: that is the first game run of stage 1 (see ../simulator_plan.md).

Coordinates are tiles, x right, y up. Mario starts at tile (4, start_y) on the built-in start ground (columns 0-6,
rows below start_y). The editor never has parts in columns 0-6 below start_y + 3 or on the goal ground (the last ten
columns), so the builder refuses those tiles.
"""
import os, sys, collections
HERE = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
sys.path.insert(0, HERE)
from course import Course, Obj, DEFAULT_FLAGS

# object ids (the names: tools/smm2_names.py)
GOOMBA, KOOPA, BRICK, QUESTION, HARD, COIN, PIPE, SPRING, THWOMP, BLASTER, BOB_OMB = 0, 1, 4, 5, 6, 8, 9, 10, 12, 13, 15
P_SWITCH, POW, NOTE, BUZZY, CONVEYOR, TRACK, ONE_WAY, SKEWER = 18, 19, 23, 28, 53, 59, 67, 83
ON_OFF, DOTTED, P_BLOCK, DRY_BONES = 99, 100, 79, 46
ALT = 0x4                                      # "alternate form" flag bit (for a dotted-line block: the other colour)

# Editor part counters per area, from reference/smm2recomp/core/crates/editor/src/rules.rs (that project's reading of
# the v1.0.0 placement check; not checked here). Anything not listed counts as an enemy or gizmo.
POWER_UPS = {20, 33, 34, 35, 44, 75, 116}
BLOCKS = {4, 5, 6, 8, 21, 22, 23, 29, 43, 63, 100, 108, 110}
TERRAIN = {9, 14, 16, 17, 53, 64, 71, 87, 88, 94}
LIMITS = {'enemies and gizmos': 100, 'power-ups': 100, 'blocks and coins': 2000, 'terrain parts': 200,
          'signs and one-way walls': 100}
GLYPH = {PIPE: 'I', 46: 'y', 19: 'W', HARD: '#', ON_OFF: 'S', DOTTED: 'd', P_SWITCH: 'P', P_BLOCK: 'p', BRICK: 'B', NOTE: 'N', GOOMBA: 'g',
         KOOPA: 'k', BUZZY: 'z', BOB_OMB: 'o', ONE_WAY: '>', SPRING: 'j', COIN: 'c', QUESTION: '?', THWOMP: 'T',
         BLASTER: 'L', SKEWER: 'K', CONVEYOR: '~', 54: 'f'}


def counter(o):
    if o.id in POWER_UPS: return 'power-ups'
    if o.id in BLOCKS and not o.flags & (0x2 | 0x8000) and o.link < 0: return 'blocks and coins'
    if o.id in TERRAIN: return 'terrain parts'
    if o.id in (66, 67): return 'signs and one-way walls'
    return 'enemies and gizmos'


class Micro:
    """A one-area course under construction."""

    def __init__(self, name, width=48, style='WU', theme=0, timer=500, start_y=1):
        c = Course.load(os.path.join(REPO, 'levels', 'N7Q-04Y-GSF', 'course', 'course_data.decrypted.bin'))
        c.name, c.description, c.style = name, 'Chaos-Lockpicking test course', style
        c.timer, c.start_y, c.goal_y = timer, start_y, start_y
        c.goal_x = (width * 16 - 152) * 10 // 16          # tenths of a tile (format doc: (right - 152 px) * 10 / 16)
        c.condition_kind, c.condition, c.condition_amount = 0, 0, 0
        c.state = 0x1                                     # bit 0 must be set; not cleared, not uploaded, no sub-area
        c.tries, c.clear_time, c.upload = 0, 0xFFFFFFFF, 0
        c.autoscroll_speed = 0
        for a, w in ((c.main, width), (c.sub, 84)):       # (an unused sub-area is 84 tiles wide in real courses)
            a.objects, a.ground, a.tracks = [], [], []
            a.drop_unparsed()
            a.theme, a.autoscroll, a.boundary, a.orient, a.flags = theme, 0, 0, 0, 0
            a.liquid_end = a.liquid_mode = a.liquid_speed = a.liquid_start = 0
            a.right, a.top, a.left, a.bottom = w * 16, 27 * 16, 0, 0
        self.c, self.name, self.width, self.start_y, self.pad, self.shots = c, name, width, start_y, [], []

    def put(self, id, x, y, w=1, h=1, flags=DEFAULT_FLAGS, **kw):
        for tx in range(int(x), int(x) + w):
            for ty in range(int(y), int(y) + h):
                if tx <= 6 and ty < self.start_y + 3: raise ValueError(f'({tx},{ty}) is in the start zone')
                if tx >= self.width - 10 and ty < self.start_y: raise ValueError(f'({tx},{ty}) is in the goal ground')
                if not (0 <= tx < self.width and 0 <= ty < 27): raise ValueError(f'({tx},{ty}) is outside the area')
                if any(self.occupied(tx, ty)): raise ValueError(f'({tx},{ty}) already holds a part')
        o = Obj.at(id, x, y, w, h, flags=flags, **kw)
        if id == CONVEYOR:                 # a belt is stored at the centre of its LEFT-END tile (run m4x: a belt
            o.x = 160 * int(x) + 80        # written with the middle of its footprint was drawn four tiles to the
            o.footprint = (x, y, w, h)     # right and, where that overlapped other parts, the course was refused)
        self.c.main.objects.append(o); return o

    def occupied(self, tx, ty):
        for o in self.c.main.objects:
            if o.flags & 0x1 and o.id != PIPE: continue            # a part inside a pipe occupies no tile
            x0, y0, w, h = getattr(o, 'footprint', None) or (*o.tile, o.w, o.h)
            if x0 <= tx < x0 + w and y0 <= ty < y0 + h: yield o

    def pipe(self, x, y, length, direction='up', inside=None, colour=0, inside_flags=0x06000000):
        """A pipe whose tiles start at (x, y) (bottom-left tile of its 2 x length or length x 2 footprint), with an
        optional part that it keeps producing. Records follow the built-in courses: the pipe is stored at its base
        tile's centre with width 2 and height = length, flags 0x06000080 | direction | colour << 18; the part inside
        has flag 0x1, the same direction bits and the pipe's link id, and sits at the mouth."""
        d = {'right': 0x00, 'left': 0x20, 'up': 0x40, 'down': 0x60}[direction]
        horiz = direction in ('right', 'left'); fw, fh = (length, 2) if horiz else (2, length)
        for tx in range(x, x + fw):
            for ty in range(y, y + fh):
                if any(self.occupied(tx, ty)): raise ValueError(f'({tx},{ty}) already holds a part')
        base = {'up': (x, y), 'down': (x + 1, y + length - 1), 'right': (x, y + 1), 'left': (x + length - 1, y)}[direction]
        link = sum(1 for o in self.c.main.objects if o.id == PIPE)
        p = Obj(PIPE, 160 * base[0] + 80, 160 * base[1] + 80, 2, length, flags=0x06000080 | d | colour << 18, link=link)
        p.footprint = (x, y, fw, fh); self.c.main.objects.append(p)
        if inside is not None:
            L = 160 * length - 80
            dx, dy = {'up': (80, L), 'down': (-80, -L), 'right': (L, -80), 'left': (-L, 80)}[direction]
            self.c.main.objects.append(Obj(inside, p.x + dx, p.y + dy, 1, 1, flags=inside_flags | 0x1 | d, link=link))
        return p

    def row(self, id, x0, x1, y, **kw):
        for x in range(x0, x1 + 1): self.put(id, x, y, **kw)

    def col(self, id, x, y0, y1, **kw):
        for y in range(y0, y1 + 1): self.put(id, x, y, **kw)

    def press(self, n, *buttons):
        """n updates with these buttons held (none: nothing pressed)."""
        self.pad.append(f'{n} {" ".join(buttons) or "-"}')

    def now(self):
        return sum(int(l.split()[0]) for l in self.pad)

    def shot(self, after=0):
        """Ask for a screenshot `after` updates from the current end of the pad script."""
        self.shots.append(self.now() + after)

    def report(self):
        cnt = collections.Counter(counter(o) for o in self.c.main.objects)
        lines = [f'{self.name}: {self.width} x 27 tiles, style {self.c.style}, timer {self.c.timer}, '
                 f'{sum(int(l.split()[0]) for l in self.pad)} updates of pad script', '']
        top = max([self.start_y + 4] + [int(o.tile[1] + o.h) for o in self.c.main.objects])
        for ty in range(top, -1, -1):
            s = ''
            for tx in range(self.width):
                here = list(self.occupied(tx, ty))
                if here: s += ('D' if here[0].id == DOTTED and here[0].flags & ALT else GLYPH.get(here[0].id, '*'))
                elif tx <= 6 and ty < self.start_y: s += '='
                elif tx >= self.width - 10 and ty < self.start_y: s += '='
                elif (tx, ty) == (4, self.start_y): s += 'M'
                else: s += '.'
            lines.append(f'{ty:2d} {s}')
        lines.append('   ' + ''.join(str(x // 10 % 10) if x % 10 == 0 else ' ' for x in range(self.width)))
        lines.append('')
        for k, lim in LIMITS.items():
            lines.append(f'{k}: {cnt[k]} of {lim}' + ('   OVER THE LIMIT' if cnt[k] > lim else ''))
        if any(cnt[k] > lim for k, lim in LIMITS.items()): raise ValueError('part limit exceeded')
        return '\n'.join(lines) + '\n'

    def write(self):
        out = os.path.join(HERE, '..', 'build', 'micro'); os.makedirs(out, exist_ok=True)
        text = self.report(); plain = self.c.packed()
        sys.path.insert(0, os.path.join(REPO, 'tools'))                          # deliberate: this repo's own encryptor, unchanged
        from smm2_course_crypt import encrypt, decrypt
        bcd = encrypt(plain); back, info = decrypt(bcd)
        assert back == plain and info['cmac_ok'] and info['crc_ok']
        stem = os.path.join(out, self.name)
        open(stem + '.decrypted.bin', 'wb').write(plain); open(stem + '.bcd', 'wb').write(bcd)
        open(stem + '.pad', 'w').write('\n'.join(self.pad) + '\n'); open(stem + '.txt', 'w').write(text)
        open(stem + '.shots', 'w').write(','.join(map(str, self.shots)) + '\n')
        if getattr(self, 'expect', None):
            open(stem + '.expect', 'w').write(' '.join(f'{e}:{v}' for e, v in self.expect.items()) + '\n')
        print(text); print('wrote', os.path.normpath(stem) + '.{decrypted.bin,bcd,pad,shots,txt}')


# ---------------------------------------------------------------------------------------------------------------
def toggle1():
    """The global ON/OFF bit. Mario walks into a one-tile-high dead end under an ON/OFF switch and jumps at chosen
    updates. Stage 0 found in the v3.0.3 code that a hit only sets a request, that the request is applied once per
    update, and that a toggle starts a 15-update cooldown during which requests are thrown away. This course is the
    check of that reading in the running game: jumps closer together than 15 updates should not all toggle.
    Observers: one dotted-line block of each colour in view, to tie the state byte to what a block does.
    To read the result: the SIM_OUT log (recomp_hook/simhook.c) or screenshots at chosen updates."""
    m = Micro('toggle1', width=48)
    y = m.start_y
    m.row(HARD, 7, 37, y - 1)                  # floor to the right of the start ground (the goal ground follows)
    m.row(HARD, 7, 8, y + 1)                   # tunnel ceiling: one tile of headroom for small Mario
    m.put(ON_OFF, 9, y + 1)                    # the switch is the ceiling at the dead end
    m.put(HARD, 10, y + 1)
    m.put(HARD, 10, y)                         # dead end: Mario stops against this, under the switch
    m.col(HARD, 10, y + 2, y + 4)              # keep Mario from getting over the wall if a jump goes wrong
    m.put(DOTTED, 13, y + 2)                   # default flags: passable at the start in N7Q's lock
    m.put(DOTTED, 15, y + 2, flags=DEFAULT_FLAGS | ALT)   # the other colour
    m.put(HARD, 20, y)                         # a wall in case anything walks off
    m.press(150, 'RIGHT')                      # walk into the dead end (about 80 px; the rest is pushing the wall)
    m.press(30); m.shot(-1)                    # the state before any hit
    for gap in (40, 40, 30, 30, 20, 20, 16, 16, 15, 15, 14, 14, 12, 12, 10, 10, 8, 8, 8, 8):   # one-update jumps
        m.press(1, 'A'); m.shot(5); m.press(gap - 1)
    m.press(120); m.shot(-60)
    return m


def local1():
    """Launching and meeting, first look. Mario stands still; everything is read from screenshots every 15 updates.
    Bottom cell (rows 2 to 4): a Bill Blaster loaded with a Buzzy shell (as five built-in courses have it) at the
    right end, an ON/OFF switch as the left wall. Questions: does the blaster fire sliding shells and how often; how
    fast is a shell; does a shell hitting the switch toggle it; what happens when a returning shell meets the next.
    Upper cell (rows 5 to 6): two Goombas and a green Koopa in a closed corridor. Question: do walkers turn around
    when they meet. Dotted-line blocks of both colours at the top right show the ON/OFF state."""
    m = Micro('local1', width=48)
    m.row(HARD, 7, 37, 0)                                  # ground floor
    m.row(HARD, 8, 23, 2)                                  # floor of the shell cell
    m.put(ON_OFF, 8, 3)                                    # left wall: a switch
    m.put(HARD, 8, 4)
    m.put(BLASTER, 22, 3, 1, 2, cid=BUZZY, cflags=DEFAULT_FLAGS | ALT)   # muzzle on row 4; fires toward Mario
    m.put(HARD, 23, 3); m.put(HARD, 23, 4)
    m.row(HARD, 8, 23, 5)                                  # floor of the walker cell (also the shell cell's roof)
    m.put(HARD, 8, 6); m.put(HARD, 23, 6)
    m.put(HARD, 8, 7); m.put(HARD, 23, 7)
    m.put(GOOMBA, 11, 6); m.put(GOOMBA, 15, 6); m.put(KOOPA, 20, 6)
    m.put(DOTTED, 20, 12); m.put(DOTTED, 22, 12, flags=DEFAULT_FLAGS | ALT)
    for u in range(0, 900, 15): m.shots.append(u)
    m.press(900)
    return m


def _shell_cell(m, x_blaster=22, floor=2, red=False):
    """A closed corridor on `floor` with a shell-firing blaster at its right end. Returns the row shells slide on."""
    m.row(HARD, 8, 23, floor)
    m.put(BLASTER, x_blaster, floor + 1, 1, 2, flags=DEFAULT_FLAGS | (ALT if red else 0), cid=BUZZY, cflags=DEFAULT_FLAGS | ALT)
    m.put(HARD, x_blaster + 1, floor + 1); m.put(HARD, x_blaster + 1, floor + 2)
    return floor + 1


def local2():
    """Shell meets shell. Blaster A fires along the lower corridor (as in local1). Blaster B stands four tiles
    further left on an upper floor; its shell runs ahead of A's, drops through a hole at the left end, turns at the
    wall and meets A's shell head-on. Question: do two sliding shells destroy each other, bounce, or pass."""
    m = Micro('local2', width=48)
    m.row(HARD, 7, 37, 0)
    _shell_cell(m)                                         # floor row 2, blaster A at (22,3)
    m.col(HARD, 8, 3, 7)                                   # left wall of both levels
    m.row(HARD, 12, 19, 5)                                 # upper floor; the hole is columns 9 to 11
    m.put(BLASTER, 18, 6, 1, 2, cid=BUZZY, cflags=DEFAULT_FLAGS | ALT)
    m.put(HARD, 19, 6); m.put(HARD, 19, 7)
    m.shots = sorted(set(range(0, 140, 20)) | set(range(140, 320, 5)) | set(range(320, 700, 20)))
    m.press(700)
    return m


def local3():
    """Shell meets walkers. One shell (blaster at the right) in a closed corridor with a Goomba and a green Koopa.
    Question: does a sliding shell kill a walker and carry on."""
    m = Micro('local3', width=48)
    m.row(HARD, 7, 37, 0)
    row = _shell_cell(m)
    m.put(HARD, 8, row); m.put(HARD, 8, row + 1)
    m.put(GOOMBA, 16, row); m.put(KOOPA, 12, row)
    m.shots = sorted(set(range(0, 100, 20)) | set(range(100, 330, 5)) | set(range(330, 700, 30)))
    m.press(700)
    return m


def local4():
    """Pipes as token sources. Lower corridor: a pipe at the right end producing Goombas into a closed corridor
    (first delay, interval, how many stay alive). Upper corridor: the same pipe with a Goomba boxed in directly in
    front of its mouth. Question: does a part in front of the mouth stop the pipe from producing."""
    m = Micro('local4', width=48)
    m.row(HARD, 7, 37, 0)
    m.row(HARD, 8, 23, 2); m.put(HARD, 8, 3); m.put(HARD, 8, 4)
    m.pipe(21, 3, 2, 'left', inside=GOOMBA); m.put(HARD, 23, 3); m.put(HARD, 23, 4)
    m.row(HARD, 8, 23, 5)
    m.pipe(21, 6, 2, 'left', inside=GOOMBA); m.put(HARD, 23, 6); m.put(HARD, 23, 7)
    m.put(HARD, 19, 6); m.put(HARD, 19, 7); m.put(GOOMBA, 20, 6)      # the blocker, boxed in at the mouth
    m.put(HARD, 8, 6); m.put(HARD, 8, 7)
    m.shots = list(range(0, 1500, 25))
    m.press(1500)
    return m


def m1():
    """Source clocks: pipes of the three other colours, each holding a Goomba, each in its own pen. The draw log
    gives the exact update of every creation; the screenshots show which pen fills fastest."""
    m = Micro('m1', width=48)
    m.row(HARD, 7, 37, 0); m.row(HARD, 8, 23, 2)
    for x in (8, 13, 18, 23): m.col(HARD, x, 3, 6)
    for k, x in enumerate((10, 15, 20)): m.pipe(x, 3, 2, 'up', inside=GOOMBA, colour=k + 1)
    m.shots = list(range(0, 1200, 50)); m.press(1200)
    return m


def m1b():
    """Source clocks: local2 again with red Bill Blasters. Shell pairs destroy each other, so each blaster's
    re-fire times appear in the draw log."""
    m = Micro('m1b', width=48)
    m.row(HARD, 7, 37, 0)
    _shell_cell(m, red=True)
    m.col(HARD, 8, 3, 7); m.row(HARD, 12, 19, 5)
    m.put(BLASTER, 18, 6, 1, 2, flags=DEFAULT_FLAGS | ALT, cid=BUZZY, cflags=DEFAULT_FLAGS | ALT)
    m.put(HARD, 19, 6); m.put(HARD, 19, 7)
    m.shots = list(range(0, 700, 10)); m.press(700)
    return m


def m2():
    """Tokens that restore themselves, and one shell against many targets. Lower corridor: a shell against two Dry
    Bones (does the shell carry on; do they get up again, and when). Upper corridor: a shell against three Goombas
    in a row and then a big Goomba."""
    m = Micro('m2', width=48)
    m.row(HARD, 7, 37, 0)
    row = _shell_cell(m); m.put(HARD, 8, row); m.put(HARD, 8, row + 1)
    m.put(DRY_BONES, 12, row); m.put(DRY_BONES, 16, row)
    row = _shell_cell(m, floor=5); m.put(HARD, 8, row); m.put(HARD, 8, row + 1)
    m.put(GOOMBA, 17, row); m.put(GOOMBA, 15, row); m.put(GOOMBA, 13, row)
    m.put(GOOMBA, 10, row, 2, 2, flags=0x06004040)
    m.shots = sorted(set(range(0, 100, 25)) | set(range(100, 330, 5)) | set(range(330, 900, 10))); m.press(900)
    return m


def m3():
    """A broadcast: a shell runs into a POW block. Lower corridor: blaster, POW block as the left end. Upper
    corridor: three Goombas in a closed pen as witnesses. Question: does the hit set the POW off, and does that
    remove the Goombas in the other corridor."""
    m = Micro('m3', width=48)
    m.row(HARD, 7, 37, 0)
    row = _shell_cell(m); m.put(19, 9, row); m.put(HARD, 8, row); m.put(HARD, 8, row + 1)
    m.row(HARD, 8, 23, 5)
    for x in (8, 23): m.put(HARD, x, 6); m.put(HARD, x, 7)
    for x in (11, 14, 17): m.put(GOOMBA, x, 6)
    m.shots = sorted(set(range(0, 150, 25)) | set(range(150, 280, 5)) | set(range(280, 600, 20))); m.press(600)
    return m


def m4():
    """Carrier speed: a shell crossing a nine-tile conveyor belt, one belt of each stored direction flag (the fast
    kind, flags 0x06040040 and 0x06040048), against the 1.48 px per update measured on plain floor."""
    m = Micro('m4', width=48)
    m.row(HARD, 7, 37, 0)
    for floor, fl in ((2, 0x06040040), (5, 0x06040048)):
        m.row(HARD, 8, 9, floor); m.row(HARD, 19, 23, floor); m.put(CONVEYOR, 10, floor, 9, 1, flags=fl)
        m.put(BLASTER, 22, floor + 1, 1, 2, cid=BUZZY, cflags=DEFAULT_FLAGS | ALT)
        m.put(HARD, 23, floor + 1); m.put(HARD, 23, floor + 2); m.put(HARD, 8, floor + 1); m.put(HARD, 8, floor + 2)
    m.shots = sorted(set(range(0, 60, 20)) | set(range(60, 460, 5))); m.press(460)
    return m


def m5():
    """A broadcast with a radius: a shell runs into a walking bob-omb. Witnesses: five Goombas boxed in one by one
    in the corridor above. Question: does the bob-omb blow up, and which witnesses does the blast remove."""
    m = Micro('m5', width=48)
    m.row(HARD, 7, 37, 0)
    row = _shell_cell(m); m.put(HARD, 8, row); m.put(HARD, 8, row + 1)
    m.put(BOB_OMB, 14, row)
    m.row(HARD, 8, 23, 5)
    for x in (9, 11, 13, 15, 17, 19): m.put(HARD, x, 6)
    for x in (10, 12, 14, 16, 18): m.put(GOOMBA, x, 6)
    m.shots = sorted(set(range(0, 100, 25)) | set(range(100, 400, 5))); m.press(400)
    return m


def _belt_course(name, belts):
    """belts: per corridor (floor row), None or (x0, width, flags)."""
    m = Micro(name, width=48)
    m.row(HARD, 7, 37, 0)
    for floor, belt in zip((2, 5), belts):
        if belt:
            x0, w, fl = belt
            m.row(HARD, 8, x0 - 1, floor); m.row(HARD, x0 + w, 23, floor); m.put(CONVEYOR, x0, floor, w, 1, flags=fl)
        else:
            m.row(HARD, 8, 23, floor)
        m.put(BLASTER, 22, floor + 1, 1, 2, cid=BUZZY, cflags=DEFAULT_FLAGS | ALT)
        m.put(HARD, 23, floor + 1); m.put(HARD, 23, floor + 2); m.put(HARD, 8, floor + 1); m.put(HARD, 8, floor + 2)
    m.shots = sorted(set(range(0, 60, 20)) | set(range(60, 335, 5))); m.press(340)
    return m


def m4a():
    """m4 was refused by the game (it showed its blank course). One fast belt only, the other corridor plain."""
    return _belt_course('m4a', ((10, 9, 0x06040040), None))


def m4b():
    """Slow belts of both direction flags."""
    return _belt_course('m4b', ((10, 9, 0x06000040), (10, 9, 0x06000048)))


def m4c():
    """A five-tile slow belt, and a five-tile fast belt of the other direction flag."""
    return _belt_course('m4c', ((12, 5, 0x06000040), (12, 5, 0x06040048)))


def m4d():
    """Bisecting the refusal: the accepted course local3 plus one slow five-tile belt standing alone in the air."""
    m = local3(); m.name = 'm4d'; m.put(CONVEYOR, 28, 4, 5, 1); m.shots = [0, 30, 60]; m.pad = []; m.press(100)
    return m


def m4e():
    """Bisecting the refusal: nothing but one slow five-tile belt standing alone in the air."""
    m = Micro('m4e', width=48); m.put(CONVEYOR, 28, 4, 5, 1); m.shots = [0, 30, 60]; m.press(100)
    return m


def _bisect(name, belt, base=True, first=False, embed=None):
    """Bisecting the refusal of belt courses. base: start from the accepted course local3 (else only a floor row);
    belt: (x, y, width, flags) of a free-standing belt, or None; embed: (x0, width, flags) replaces part of local3's
    corridor floor (row 2) with a belt; first: move the belt record to the front of the part list."""
    if base and embed is None: m = local3(); m.name = name; m.c.name = name
    else:
        m = Micro(name, width=48); m.row(HARD, 7, 37, 0)
        if embed:
            x0, w, fl = embed
            m.row(HARD, 8, x0 - 1, 2); m.row(HARD, x0 + w, 23, 2); m.put(CONVEYOR, x0, 2, w, 1, flags=fl)
            m.put(BLASTER, 22, 3, 1, 2, cid=BUZZY, cflags=DEFAULT_FLAGS | ALT)
            m.put(HARD, 23, 3); m.put(HARD, 23, 4); m.put(HARD, 8, 3); m.put(HARD, 8, 4)
    if belt: m.put(CONVEYOR, belt[0], belt[1], belt[2], 1, flags=belt[3])
    if first: m.c.main.objects.insert(0, m.c.main.objects.pop())
    m.shots = [0, 30, 60] if not embed else sorted(set(range(0, 60, 20)) | set(range(60, 335, 5)))
    m.pad = []; m.press(100 if not embed else 340)
    return m


def m4f(): return _bisect('m4f', (28, 4, 5, 0x06000040), base=False)             # floor row + lone belt
def m4g(): return _bisect('m4g', (28, 4, 9, 0x06000040))                         # local3 + lone 9-wide belt
def m4h(): return _bisect('m4h', (12, 6, 5, 0x06000040))                         # local3 + lone belt on screen
def m4i(): return _bisect('m4i', None, embed=(12, 5, 0x06000040))                # one corridor, 5-wide belt in its floor
def m4j(): return _bisect('m4j', (28, 4, 5, 0x06000040), first=True)             # local3 + lone belt, belt record first


def _probe_course(name, koopa=True, colour=2):
    """A stored bit read without destroying it. A red Koopa (turns round at ledges) paces a platform; a pipe drops a
    Goomba on the platform's right part every so often. Walkers turn round when they meet, so with the Koopa there
    a Goomba should go back and fall off the right end, and without it walk on and fall off the left end. Two bins
    under the platform collect them. Questions: is that what happens, does the Koopa stay, does it work again for
    the next Goomba."""
    m = Micro(name, width=48)
    m.row(HARD, 7, 37, 0); m.row(HARD, 7, 23, 2)
    m.col(HARD, 7, 3, 4); m.col(HARD, 23, 3, 4); m.put(HARD, 15, 3)        # bins: tiles 8..14 and 16..22
    m.row(HARD, 11, 19, 5)                                                # the platform, a ledge at each end
    if koopa: m.put(KOOPA, 13, 6, flags=DEFAULT_FLAGS | ALT)
    m.pipe(17, 8, 2, 'down', inside=GOOMBA, colour=colour)
    m.shots = sorted(set(range(0, 30, 10)) | set(range(30, 330, 6)) | set(range(330, 960, 15))); m.press(960)
    return m


def m9():  return _probe_course('m9')
def m9b(): return _probe_course('m9b', koopa=False)


def m10():
    """A P switch pressed by something other than Mario. Three candidates, each with its own P switch: a sliding
    shell running into one from the side (bottom lane), a Goomba walking off a ledge onto one (middle left), a big
    Goomba doing the same (middle right). Three coins and three P-blocks at the top right show the P state."""
    m = Micro('m10', width=48)
    m.row(HARD, 7, 37, 0)
    m.row(HARD, 11, 23, 2); m.put(BLASTER, 22, 3, 1, 2, cid=BUZZY, cflags=DEFAULT_FLAGS | ALT)
    m.put(HARD, 23, 3); m.put(HARD, 23, 4); m.put(HARD, 11, 3); m.put(HARD, 11, 4); m.put(P_SWITCH, 12, 3)
    m.row(HARD, 8, 10, 6); m.put(HARD, 8, 7); m.put(HARD, 8, 8); m.put(P_SWITCH, 9, 7)      # landing pad, left
    m.row(HARD, 10, 12, 9); m.put(GOOMBA, 11, 10); m.put(HARD, 11, 7)                     # its ledge; pad closed at 11
    m.row(HARD, 14, 17, 6); m.put(HARD, 14, 7); m.put(HARD, 14, 8); m.put(P_SWITCH, 16, 7)  # landing pad, right
    m.row(HARD, 18, 20, 9); m.put(GOOMBA, 19, 10, 2, 2, flags=0x06004040)                 # its ledge, big Goomba
    m.put(HARD, 18, 7); m.put(HARD, 18, 8)                                                # pad closed at 18
    for x in (20, 21, 22): m.put(COIN, x, 12); m.put(P_BLOCK, x, 7)
    m.shots = sorted(set(range(0, 320, 8)) | set(range(320, 700, 20))); m.press(700)
    return m


def _witness(m, goomba=True, koopa=True):
    """Belt courses were only accepted with local3's Goomba and Koopa in them (runs m4d..m4j). Box one or both in on
    the ground floor, off screen to the right, where they are never loaded."""
    if goomba: m.put(HARD, 29, 1); m.put(GOOMBA, 30, 1); m.put(HARD, 31, 1)
    if koopa: m.put(HARD, 33, 1); m.put(KOOPA, 34, 1); m.put(HARD, 35, 1)
    return m


def m4k():
    """Sliding shells over fast belts of both direction flags, with a boxed Goomba (no Koopa) as witness."""
    return _witness(_belt_course('m4k', ((10, 9, 0x06040040), (10, 9, 0x06040048))), koopa=False)


def m4l():
    """Sliding shells over slow belts of both direction flags, with a boxed Koopa (no Goomba) as witness."""
    return _witness(_belt_course('m4l', ((10, 9, 0x06000040), (10, 9, 0x06000048))), goomba=False)


def m11():
    """Belts as carriers of parts that do not move by themselves, and the ON/OFF belt (flag 0x00400000; run m4x
    showed it red while ON, blue while OFF). Bottom lane: m6's shell and ON/OFF switch (toggles near updates 197
    and 468). Middle lane: a slow ON/OFF belt filling the lane between two walls, a Buzzy shell lying on it. Top
    lane: the same with a fast ON/OFF belt. Questions: how fast is a lying shell carried, and does it come back
    when the switch is hit."""
    m = Micro('m11', width=48)
    m.row(HARD, 7, 37, 0)
    row = _shell_cell(m); m.put(ON_OFF, 8, row); m.put(HARD, 8, row + 1)
    for floor, fl in ((5, 0x06400040), (8, 0x06440040)):
        m.put(CONVEYOR, 10, floor, 9, 1, flags=fl)
        for x in (9, 19): m.col(HARD, x, floor, floor + 2)
        m.put(BUZZY, 14, floor + 1, flags=DEFAULT_FLAGS | ALT)
    m.shots = sorted(set(range(0, 120, 4)) | set(range(120, 190, 10)) | set(range(190, 360, 4)) | set(range(360, 460, 10)) | set(range(460, 600, 4)))
    m.press(600)
    return m


def m4z():
    """Walkers on belts. Three lanes, each a nine-tile belt between two walls with one Goomba on it: a fast belt,
    a slow belt, and a fast belt with the other direction flag (0x8)."""
    m = Micro('m4z', width=48)
    m.row(HARD, 7, 37, 0)
    for floor, fl, gx in ((2, 0x06040040, 17), (5, 0x06000040, 17), (8, 0x06040048, 11)):
        m.put(CONVEYOR, 10, floor, 9, 1, flags=fl)
        for x in (9, 19): m.col(HARD, x, floor, floor + 2)
        m.put(GOOMBA, gx, floor + 1)
    m.shots = sorted(set(range(0, 200, 4)) | set(range(200, 500, 10))); m.press(500)
    return m


def _pen_pipe(m, x, r, colour):
    """An upward pipe holding a Goomba at tiles (x..x+1, r..r+1), on a floor of its own, walled in on both sides so
    its Goombas stay on top of it. Its clock (60, 120, 180 or 240 updates by colour) identifies it in the draw log."""
    if r > 1: m.row(HARD, x - 1, x + 2, r - 1)
    for wx in (x - 1, x + 2):
        for wy in range(r, r + 3):
            if not any(m.occupied(wx, wy)): m.put(HARD, wx, wy)
    m.pipe(x, r, 2, 'up', inside=GOOMBA, colour=colour)


# pipe colour codes by clock (run m1 for the intervals, m8 for red = 1, m9 for blue = 2; the others follow the
# clone's table)
RED60, YELLOW120, GREEN180, BLUE240 = 1, 3, 0, 2


def m12v():
    """How much of the field is live above the screen. Mario does not move, so the view is tiles 0..24 by 0..13.5.
    Four pipes inside the view's width but above it: red at rows 15-16, yellow at 18-19, green at 21-22, blue at
    24-25. The numbers of creations at updates 30, 90, 150, 210, 270 say which of them run."""
    m = Micro('m12v', width=48)
    m.row(HARD, 7, 37, 0)
    for x, r, c in ((8, 15, RED60), (12, 18, YELLOW120), (16, 21, GREEN180), (20, 24, BLUE240)): _pen_pipe(m, x, r, c)
    m.shots = [0, 100, 300]; m.press(620)
    return m


def m12h():
    """How much of the field is live beside the screen. Four pipes on the ground floor to the right of the view's
    edge (tile 24): red at tiles 25-26, yellow at 28-29, green at 31-32, blue at 34-35."""
    m = Micro('m12h', width=48)
    m.row(HARD, 7, 37, 0)
    for x, c in ((25, RED60), (28, YELLOW120), (31, GREEN180), (34, BLUE240)): _pen_pipe(m, x, 1, c)
    m.shots = [0, 100, 300]; m.press(620)
    return m


def m12b():
    """How much of the field is live, with placed walkers as probes (the pipes of m12v and m12h never ran). A part
    draws three values when it is created, so the number of creations at update 0 is the number of probes loaded.
    Beside the screen (view edge at tile 24): Goombas boxed in one by one at tiles 25, 26, ... 32, on two floors.
    Above it (view top at row 13.5): Dry Bones (four extra draws each, so they can be told apart) boxed in at rows
    14, 15, 16, 17, 18, 20, 22, 25."""
    m = Micro('m12b', width=48)
    m.row(HARD, 7, 37, 0); m.row(HARD, 24, 33, 2)
    for x in (24, 26, 28, 30, 32): m.put(HARD, x, 1)
    for x in (25, 27, 29, 31, 33): m.put(HARD, x, 3)
    for x in (25, 27, 29, 31): m.put(GOOMBA, x, 1)
    for x in (26, 28, 30, 32): m.put(GOOMBA, x, 3)
    for x, r in zip((8, 10, 12, 14, 16, 18, 20, 22), (14, 15, 16, 17, 18, 20, 22, 25)):
        m.put(HARD, x, r - 1)
        for wx in (x - 1, x + 1):
            if not any(m.occupied(wx, r)): m.put(HARD, wx, r)
        m.put(DRY_BONES, x, r)
    m.shots = [0, 60]; m.press(200)
    return m


def m12c():
    """Are parts above the screen running, or only loaded? Two things that show from the screen what happens out of
    sight: a Goomba on a ledge at row 20 that should walk off its left end and fall into view, and a Bill Blaster
    in a closed cell at row 20 whose first shell (update 59 if it is running) shows in the draw log. A second
    blaster stands just beside the screen, at tile 25 on the ground floor, also in a closed cell."""
    m = Micro('m12c', width=48)
    m.row(HARD, 7, 37, 0)
    m.row(HARD, 10, 12, 19); m.put(HARD, 13, 20); m.put(GOOMBA, 11, 20)
    m.row(HARD, 15, 20, 19); m.put(HARD, 15, 20); m.put(HARD, 15, 21); m.put(HARD, 20, 20); m.put(HARD, 20, 21)
    m.put(BLASTER, 19, 20, 1, 2, cid=BUZZY, cflags=DEFAULT_FLAGS | ALT)
    m.put(BLASTER, 25, 1, 1, 2, cid=BUZZY, cflags=DEFAULT_FLAGS | ALT)
    m.put(HARD, 26, 1); m.put(HARD, 26, 2); m.put(HARD, 21, 1); m.put(HARD, 21, 2)
    m.shots = list(range(0, 400, 10)); m.press(400)
    return m


def m0():
    """Is a course of blocks alone accepted? m4v1 without its belt: the floor row and local3's corridor, nothing
    else. (Four courses of blocks plus a free-standing belt were refused.)"""
    m = Micro('m0', width=48); m.row(HARD, 7, 37, 0)
    m.row(HARD, 8, 23, 2); m.put(HARD, 23, 3); m.put(HARD, 23, 4); m.put(HARD, 8, 3); m.put(HARD, 8, 4)
    m.shots = [0, 30, 60]; m.press(100)
    return m


def _other_side(name, shell=True):
    """The stored-bit read of m9 and m14 with the probe coming from the other side. A blue pipe drops a Goomba on a
    feeder ledge; it walks left to a wall, turns, walks right off the feeder and lands on the left part of the
    platform still walking right. With a lying shell on the platform it should be turned back and fall off the LEFT
    end; without, cross and fall off the RIGHT end. Together with m14 (probe from the right: shell -> right bin,
    none -> left bin) that makes the cell a swap of the probe's two rails when the bit is set."""
    m = Micro(name, width=48)
    m.row(HARD, 7, 37, 0); m.row(HARD, 7, 23, 2)
    m.col(HARD, 7, 3, 4); m.col(HARD, 23, 3, 4); m.put(HARD, 15, 3)        # bins: tiles 8..14 and 16..22
    m.row(HARD, 12, 17, 5)                                                # the platform
    if shell: m.put(BUZZY, 15, 6, flags=DEFAULT_FLAGS | ALT)
    m.row(HARD, 10, 12, 8); m.put(HARD, 9, 9); m.put(HARD, 9, 10)         # the feeder ledge and its end wall
    m.pipe(10, 11, 2, 'down', inside=GOOMBA, colour=BLUE240)
    m.shots = sorted(set(range(0, 30, 10)) | set(range(30, 420, 6)) | set(range(420, 760, 20))); m.press(760)
    return m


def m16():  return _other_side('m16')
def m16b(): return _other_side('m16b', shell=False)


def _belt_lane(m, floor, fl=0x06040040):
    """A nine-tile belt (tiles 10..18) filling a lane between two walls three tiles high."""
    m.put(CONVEYOR, 10, floor, 9, 1, flags=fl)
    for x in (9, 19): m.col(HARD, x, floor, floor + 2)


def m18():
    """Things that meet at the downstream end of a belt. Three fast belts running left, each a lane between walls.
    Bottom: a Goomba (ends pinned at the left wall) and, upstream of it, a lying shell. Middle: two lying shells.
    Top: a lying shell near the wall and a Goomba upstream of it. Questions: where does each come to rest; do
    lying shells queue up; does a carried shell stop at a pinned walker."""
    m = Micro('m18', width=48); m.row(HARD, 7, 37, 0)
    _belt_lane(m, 2); m.put(GOOMBA, 12, 3); m.put(BUZZY, 16, 3, flags=DEFAULT_FLAGS | ALT)
    _belt_lane(m, 5); m.put(BUZZY, 13, 6, flags=DEFAULT_FLAGS | ALT); m.put(BUZZY, 16, 6, flags=DEFAULT_FLAGS | ALT)
    _belt_lane(m, 8); m.put(BUZZY, 12, 9, flags=DEFAULT_FLAGS | ALT); m.put(GOOMBA, 16, 9)
    m.shots = sorted(set(range(0, 120, 4)) | set(range(120, 400, 20))); m.press(400)
    return m


def m19():
    """A red Koopa (which turns round at ledges) on a free-standing belt. Lower: a slow belt running left, Koopa on
    its right part. Upper: a fast belt running right, Koopa on its left part. Question: does the belt carry it off
    the end, which would be a way to move a stored red Koopa. Bins under the belts show where one lands."""
    m = Micro('m19', width=48)
    m.row(HARD, 7, 37, 0); m.row(HARD, 7, 23, 2)
    m.col(HARD, 7, 3, 4); m.col(HARD, 23, 3, 4); m.put(HARD, 14, 3)
    m.put(CONVEYOR, 12, 5, 5, 1, flags=0x06000040); m.put(KOOPA, 15, 6, flags=DEFAULT_FLAGS | ALT)
    m.put(CONVEYOR, 12, 9, 5, 1, flags=0x06040048); m.put(KOOPA, 13, 10, flags=DEFAULT_FLAGS | ALT)
    m.shots = list(range(0, 300, 6)); m.press(300)
    return m


def _clock(name, free):
    """A fast global clock: a shell dropped into a pit whose two walls are both ON/OFF switches, `free` tiles apart.
    It hits a switch every (free - 1) * 10.8 updates; hits less than 15 updates after a toggle are dropped. The
    shell comes from a blaster on a ledge to the right and slides over the right-hand switch into the pit. A blue
    and a red dotted-line block show the state."""
    m = Micro(name, width=48); m.row(HARD, 7, 37, 0)
    r = 9 + free                                                          # the right-hand switch
    m.row(HARD, 8, r, 2); m.put(ON_OFF, 8, 3); m.put(ON_OFF, r, 3)
    m.put(HARD, r + 1, 3); m.put(HARD, r + 2, 3)
    m.put(BLASTER, r + 2, 4, 1, 2, cid=BUZZY, cflags=DEFAULT_FLAGS | ALT); m.put(HARD, r + 3, 4); m.put(HARD, r + 3, 5)
    m.put(DOTTED, 20, 6); m.put(DOTTED, 21, 6, flags=DEFAULT_FLAGS | ALT)
    m.shots = sorted(set(range(0, 60, 20)) | set(range(60, 320, 2))); m.press(330)
    return m


def m20():  return _clock('m20', 3)
def m20b(): return _clock('m20b', 2)


def _write_back(name, shell=True):
    """Read a stored bit and write the answer as a new stored bit. The probe is a red Koopa from a blue pipe. Read
    cell (row 8): a slow belt running left, four plain tiles, a slow belt running right; the bit is a lying shell
    on the leftmost plain tile and the Koopa is set down two tiles to its right. With the shell the Koopa should
    be turned back, ride the right-hand belt off the end and land on a plain ledge platform below (row 4), where a
    red Koopa stays for good: the new stored bit. Without the shell it should ride the left-hand belt off the end
    into a walled pit on the ground. Also shows whether a pipe keeps more than one red Koopa alive."""
    m = Micro(name, width=48)
    m.row(HARD, 7, 37, 0)
    m.put(CONVEYOR, 9, 8, 3, 1, flags=0x06000040); m.row(HARD, 12, 15, 8); m.put(CONVEYOR, 16, 8, 3, 1, flags=0x06000048)
    if shell: m.put(BUZZY, 12, 9, flags=DEFAULT_FLAGS | ALT)
    m.pipe(13, 11, 2, 'down', inside=KOOPA, colour=BLUE240, inside_flags=0x06000004)
    m.row(HARD, 18, 22, 4)                                                 # the storage platform
    m.col(HARD, 7, 1, 2); m.col(HARD, 10, 1, 2)                            # the discard pit, tiles 8..9
    m.put(GOOMBA, 14, 1); m.put(HARD, 13, 1); m.put(HARD, 15, 1)           # a walker on screen from the start
    m.shots = sorted(set(range(0, 30, 10)) | set(range(30, 330, 6)) | set(range(330, 760, 15))); m.press(760)
    return m


def m21():  return _write_back('m21')
def m21b(): return _write_back('m21b', shell=False)


def _two_cells(name, b1, b2, gate):
    """Two read cells in a row, the bits being lying shells. A blue pipe sets a Goomba down on the upper cell (row
    8), right of where its shell would be, walking left. Under each end of that cell a short ledge with a wall
    catches the Goomba, turns it round and drops it on the lower cell (row 4) walking inward. Two bins on the
    ground collect what leaves the lower cell: left bin tiles 8 up to the divider, right bin from the divider on.

    gate 'xor': both catch ledges are there. A set bit turns the Goomba back and a clear one lets it pass, and
    each catch ledge reverses it once more, so it should end in the RIGHT bin when b1 XOR b2 = 0 and the LEFT bin
    when b1 XOR b2 = 1.
    gate 'and': only the right-hand catch ledge. A Goomba that passes the upper cell (b1 = 0) falls straight to the
    left bin; only one that was turned back reaches the lower cell, and it ends in the RIGHT bin only if that
    turns it back too. Right bin = b1 AND b2."""
    m = Micro(name, width=48)
    m.row(HARD, 7, 37, 0); m.col(HARD, 7, 1, 2); m.col(HARD, 23, 1, 2)
    m.row(HARD, 13, 17, 8)                                                 # upper cell
    if b1: m.put(BUZZY, 14, 9, flags=DEFAULT_FLAGS | ALT)
    m.row(HARD, 18, 19, 6); m.put(HARD, 20, 7)                             # right catch ledge and its wall
    if gate == 'xor':
        m.row(HARD, 11, 12, 6); m.put(HARD, 10, 7)                         # left catch ledge and its wall
        m.row(HARD, 12, 18, 4); m.put(HARD, 15, 1)                         # lower cell; bins split at tile 15
    else:
        m.row(HARD, 14, 18, 4); m.put(HARD, 17, 1)                         # lower cell; bins split at tile 17
    if b2: m.put(BUZZY, 15, 5, flags=DEFAULT_FLAGS | ALT)
    m.pipe(15, 11, 2, 'down', inside=GOOMBA, colour=BLUE240)
    m.shots = sorted(set(range(0, 30, 10)) | set(range(30, 760, 10))); m.press(760)
    return m


def x00(): return _two_cells('x00', 0, 0, 'xor')
def x01(): return _two_cells('x01', 0, 1, 'xor')
def x10(): return _two_cells('x10', 1, 0, 'xor')
def x11(): return _two_cells('x11', 1, 1, 'xor')
def a00(): return _two_cells('a00', 0, 0, 'and')
def a01(): return _two_cells('a01', 0, 1, 'and')
def a10(): return _two_cells('a10', 1, 0, 'and')
def a11(): return _two_cells('a11', 1, 1, 'and')


def m22():
    """Does a pipe replace a storable token once it has been knocked out? m6's lane with a wall instead of the
    switch, so one sliding shell runs up and down it for good. Two red pipes hang over the lane: the left one holds
    a Buzzy shell (comes out lying), the right one a red Koopa. The sliding shell knocks out whatever they drop.
    The draw log counts creations; the screenshots show which pipe they came from."""
    m = Micro('m22', width=48)
    m.row(HARD, 7, 37, 0)
    row = _shell_cell(m); m.put(HARD, 8, row); m.put(HARD, 8, row + 1)
    m.pipe(11, 6, 2, 'down', inside=BUZZY, colour=RED60, inside_flags=0x06000004)
    m.pipe(16, 6, 2, 'down', inside=KOOPA, colour=RED60, inside_flags=0x06000004)
    m.shots = list(range(0, 900, 10)); m.press(900)
    return m


def round_bit_exit(a, b, c, d, k):
    """Which end of the last cell the probe should leave by ('L' or 'R'), from the rules seen in single cells and
    two-cell chains: a set bit turns the probe back, a clear bit lets it pass, and a catch ledge turns it once more
    before the next cell. The probe starts on cell A walking left."""
    if a:                                   # turned back on A, leaves right, right catch ledge: enters B walking left
        way = 'L' if b else 'R'             # into C: B turned it back (left again after B's right catch) or let it pass
    else:
        way = 'R'                           # passed A, fell to B's left catch ledge: enters C walking right
    for bit in (c, d, k):
        leaves = way if not bit else ('L' if way == 'R' else 'R')
        way = 'L' if leaves == 'R' else 'R'            # the catch ledge under that end turns it round
    return leaves


def _column(m, e, bits):
    """One Simon round bit as a column of five read cells: (a AND b) XOR c XOR d XOR k. Cell platforms are tiles
    e..e+4 on rows 22, 18, 14, 10, 6 (cells A, B, C, D, K), a lying shell on the middle tile for a set bit. Under
    each end of a cell, two rows down, a two-tile catch ledge with a wall turns the probe round and drops it on
    the next cell; cell A has none on the left, so a probe that passes A falls to B's left catch ledge (three
    tiles, for the longer fall) and skips B. The probe is one Goomba on a start ledge at the top right. Bins on a
    floor at row 4: left bin tiles e-2..e+1, right bin tiles e+3..e+6. Rows 14 and up are above the screen."""
    a, b, c, d, k = bits
    m.row(HARD, e - 3, e + 7, 4); m.put(HARD, e - 3, 5); m.put(HARD, e + 7, 5); m.put(HARD, e + 2, 5)   # bins
    for row, bit in zip((22, 18, 14, 10, 6), (a, b, c, d, k)):
        m.row(HARD, e, e + 4, row)
        if bit: m.put(BUZZY, e + 2, row + 1, flags=DEFAULT_FLAGS | ALT)
    for row in (20, 16, 12, 8):                                   # catch ledges under cells A, B, C, D
        m.row(HARD, e + 5, e + 6, row)
        if not any(m.occupied(e + 7, row + 1)): m.put(HARD, e + 7, row + 1)
        if row == 20: continue                                    # none on the left under cell A
        left = e - 3 if row == 16 else e - 2
        m.row(HARD, left, e - 1, row)
        if not any(m.occupied(left - 1, row + 1)): m.put(HARD, left - 1, row + 1)
    m.row(HARD, e + 5, e + 6, 24); m.put(HARD, e + 7, 25); m.put(GOOMBA, e + 6, 25)       # start ledge and the probe


def _round_bit(a, b, c, d):
    """Two columns per course: the left one with k = 0, the right one with k = 1."""
    name = f'r{a}{b}{c}{d}'
    m = Micro(name, width=48); m.row(HARD, 7, 37, 0)
    m.expect = {}
    for e, k in ((4, 0), (15, 1)):
        _column(m, e, (a, b, c, d, k)); m.expect[e] = round_bit_exit(a, b, c, d, k)
    m.shots = sorted(set(range(0, 600, 100)) | set(range(600, 1500, 20))); m.press(1500)
    return m


for _i in range(16):
    _bits = tuple(_i >> s & 1 for s in (3, 2, 1, 0))
    globals()['r%d%d%d%d' % _bits] = (lambda bb: (lambda: _round_bit(*bb)))(_bits)


def m14():
    """m9 with a lying Buzzy shell as the stored bit instead of a pacing red Koopa. Questions: does a Goomba turn
    back at a lying shell (then every Goomba ends in the right bin), and is the shell left where it was."""
    m = _probe_course('m14', koopa=False); m.put(BUZZY, 13, 6, flags=DEFAULT_FLAGS | ALT)
    return m


def m15():
    """A pipe as a source of lying shells. A red pipe (60-update clock) holding a Buzzy shell points down over a fast
    belt that fills a lane between two walls, so each shell is carried away from the mouth at once. In m8 the one
    shell stayed at the mouth and no second one came. Question: with the mouth cleared, does the pipe go on
    producing (the draw log gives every creation)."""
    m = Micro('m15', width=48)
    m.row(HARD, 7, 37, 0)
    m.put(CONVEYOR, 10, 2, 9, 1, flags=0x06040040)
    for x in (9, 19): m.col(HARD, x, 2, 4)
    m.pipe(16, 6, 2, 'down', inside=BUZZY, colour=RED60, inside_flags=0x06000004)
    m.put(GOOMBA, 22, 1); m.put(HARD, 21, 1); m.put(HARD, 23, 1)          # a walker on screen, as in every accepted belt course
    m.shots = list(range(0, 700, 10)); m.press(700)
    return m


def m10b():
    """m10 again for small walkers, which must land squarely on the P switch this time (in m10 the Goomba came down
    beside it): each walks off a ledge into a shaft one tile wide whose floor is a P switch. Left to right: Goomba,
    green Koopa, bob-omb. Three P-blocks at the bottom show the P state."""
    m = Micro('m10b', width=48)
    m.row(HARD, 7, 37, 0)
    for x, walker in ((9, GOOMBA), (14, KOOPA), (19, BOB_OMB)):
        m.row(HARD, x - 1, x + 1, 6); m.put(P_SWITCH, x, 7)
        m.col(HARD, x - 1, 7, 10); m.col(HARD, x + 1, 7, 8)             # far wall, and the shaft's near wall
        m.row(HARD, x + 1, x + 3, 9); m.put(walker, x + 2, 10)          # the ledge and the walker on it
    for x in (14, 15, 16): m.put(P_BLOCK, x, 3)
    m.shots = sorted(set(range(0, 200, 6)) | set(range(200, 400, 25))); m.press(400)
    return m


def m13():
    """A walker that can hit the ON/OFF switch: the bob-omb. Bottom lane: a bob-omb placed already lit (flag 0x4)
    next to an ON/OFF switch, with a row of bricks and two boxed Goombas to its right and bricks above as markers
    of the blast's reach. Top lane: an unlit bob-omb walks left over three burners toward a second ON/OFF switch.
    Questions: does the blast toggle the switch, how far does it reach, what is the fuse time, and does a burner
    light a passing bob-omb."""
    m = Micro('m13', width=48)
    m.row(HARD, 7, 37, 0)
    m.row(HARD, 8, 18, 2); m.put(ON_OFF, 8, 3); m.put(HARD, 8, 4)
    m.put(BOB_OMB, 9, 3, flags=DEFAULT_FLAGS | ALT)
    for x in (10, 11, 12, 14, 16): m.put(BRICK, x, 3)
    m.put(GOOMBA, 13, 3); m.put(GOOMBA, 15, 3)
    m.put(BRICK, 9, 4); m.put(BRICK, 9, 5); m.put(BRICK, 10, 4); m.put(BRICK, 11, 4)
    m.row(HARD, 12, 13, 6); m.row(HARD, 17, 23, 6)
    for x, fl in ((14, 0x06000040), (15, 0x06000044), (16, 0x06000040)): m.put(54, x, 6, flags=fl)
    m.put(ON_OFF, 12, 7); m.put(HARD, 12, 8); m.put(HARD, 23, 7); m.put(BOB_OMB, 21, 7)
    m.put(DOTTED, 21, 10); m.put(DOTTED, 22, 10, flags=DEFAULT_FLAGS | ALT)
    m.shots = list(range(0, 720, 8)); m.press(720)
    return m


def _bisect2(name, corridor=True, blaster=True, goomba=True, koopa=True):
    """Second bisect of the belt refusal: local3 rebuilt piece by piece, always with the same free-standing slow
    belt that m4d (accepted) and m4f (refused) had. All four pieces on: the same course as m4d."""
    m = Micro(name, width=48); m.row(HARD, 7, 37, 0)
    if corridor:
        m.row(HARD, 8, 23, 2); m.put(HARD, 23, 3); m.put(HARD, 23, 4); m.put(HARD, 8, 3); m.put(HARD, 8, 4)
    if blaster: m.put(BLASTER, 22, 3 if corridor else 1, 1, 2, cid=BUZZY, cflags=DEFAULT_FLAGS | ALT)
    if goomba: m.put(GOOMBA, 16, 3 if corridor else 1)
    if koopa: m.put(KOOPA, 12, 3 if corridor else 1)
    m.put(CONVEYOR, 30, 4, 5, 1); m.shots = [0, 30, 60]; m.press(100)
    return m


def m4d2(): return _bisect2('m4d2')                                            # m4d again, fresh build
def m4v1(): return _bisect2('m4v1', blaster=False, goomba=False, koopa=False)  # corridor only
def m4v2(): return _bisect2('m4v2', corridor=False, blaster=False)             # Goomba and Koopa on the floor
def m4v3(): return _bisect2('m4v3', goomba=False, koopa=False)                 # corridor and blaster
def m4v4(): return _bisect2('m4v4', koopa=False)                               # all but the Koopa
def m4v5(): return _bisect2('m4v5', goomba=False)                              # all but the Goomba


def m6():
    """The global bit as a broadcast. Five Goombas, each boxed in on a floor tile that is a red dotted-line block
    (solid while ON). A shell in the corridor below hits the ON/OFF switch. Question: do all five drop on the same
    toggle."""
    m = Micro('m6', width=48)
    m.row(HARD, 7, 37, 0)
    row = _shell_cell(m); m.put(ON_OFF, 8, row); m.put(HARD, 8, row + 1)
    for x in range(8, 24):
        if x in (10, 12, 14, 16, 18): m.put(DOTTED, x, 5, flags=DEFAULT_FLAGS | ALT); m.put(GOOMBA, x, 6)
        else:
            m.put(HARD, x, 5)
            if 9 <= x <= 19: m.put(HARD, x, 6)
    m.shots = sorted(set(range(0, 180, 30)) | set(range(180, 290, 5)) | set(range(290, 500, 30))); m.press(500)
    return m


def m8():
    """Fast sources of other tokens: a red pipe (one part per 60 updates) holding a Buzzy shell, and one holding a
    green Koopa. Question: what comes out, how often, and is it moving."""
    m = Micro('m8', width=48)
    m.row(HARD, 7, 37, 0)
    for floor, inside, fl in ((2, BUZZY, 0x06000004), (5, KOOPA, 0x06000000)):
        m.row(HARD, 8, 23, floor); m.put(HARD, 8, floor + 1); m.put(HARD, 8, floor + 2)
        m.pipe(21, floor + 1, 2, 'left', inside=inside, colour=1, inside_flags=fl)
        m.put(HARD, 23, floor + 1); m.put(HARD, 23, floor + 2)
    m.shots = list(range(0, 640, 20)); m.press(640)
    return m


COURSES = {**{'r%d%d%d%d' % b: globals()['r%d%d%d%d' % b] for b in [tuple(i >> s & 1 for s in (3, 2, 1, 0)) for i in range(16)]},
           'm4a': m4a, 'm4b': m4b, 'm4c': m4c, 'm4d': m4d, 'm4e': m4e, 'm4f': m4f, 'm4g': m4g, 'm4h': m4h, 'm4i': m4i, 'm4j': m4j, 'm4k': m4k, 'm4l': m4l, 'm11': m11, 'm12v': m12v, 'm12h': m12h, 'm10b': m10b, 'm4d2': m4d2, 'm4v1': m4v1, 'm4v2': m4v2, 'm4v3': m4v3, 'm4v4': m4v4, 'm4v5': m4v5, 'm0': m0, 'm16': m16, 'm16b': m16b, 'm18': m18, 'm19': m19, 'm20': m20, 'm20b': m20b, 'x00': x00, 'x01': x01, 'x10': x10, 'x11': x11, 'a00': a00, 'a01': a01, 'a10': a10, 'a11': a11, 'm22': m22, 'm21': m21, 'm21b': m21b, 'm14': m14, 'm15': m15, 'm12b': m12b, 'm12c': m12c, 'm13': m13, 'm4z': m4z, 'm9': m9, 'm9b': m9b, 'm10': m10, 'm6': m6, 'm8': m8, 'm4': m4, 'm5': m5, 'm1': m1, 'm1b': m1b, 'm2': m2, 'm3': m3, 'toggle1': toggle1, 'local1': local1, 'local2': local2, 'local3': local3, 'local4': local4}

if __name__ == '__main__':
    if len(sys.argv) == 2 and sys.argv[1] in COURSES:
        COURSES[sys.argv[1]]().write()
    else:
        print(__doc__); print('courses:', ', '.join(f'{k}: {(v.__doc__ or "(see the source)").split(".")[0]}' for k, v in COURSES.items()))

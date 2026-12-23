#!/usr/bin/env python3
"""Reader and writer for decrypted Super Mario Maker 2 course data (0x5BFC0 bytes, little-endian).

Where each field sits is from the public descriptions of the format (0Liam's smm2-documentation, smm2recomp's format
notes) and this repo's tools/parse_course.py. Bytes this module has no name for are kept as they are: a course that is
loaded and saved without edits is byte-identical.

  python3 -I research/secure_hash/tools/course.py selftest [decrypted.bin ...]   round trip (default: the N7Q course
                                                                                  and every built-in course it finds)
  python3 -I research/secure_hash/tools/course.py info decrypted.bin            header and per-area summary

Positions of objects are stored in 1/160 tile, y up: a 1x1 part on tile (tx, ty) has x = 160*tx + 80, y = 160*ty + 80;
taller parts are anchored at the centre of their bottom row (see Obj.at).
"""
import os, struct, sys
from collections import namedtuple
from dataclasses import dataclass

# a course is a 0x200-byte header and two areas of equal size
MAIN_AT, SUB_AT, COURSE_END = 0x200, 0x2E0E0, 0x5BFC0
AREA_LEN = SUB_AT - MAIN_AT
DEFAULT_FLAGS = 0x06000040


class Num:
    """A number at a fixed place of its owner's bytes (owner.raw), read and written in place."""

    def __init__(self, at, code):
        self.at, self.code = at, struct.Struct('<' + code)

    def __get__(self, owner, cls=None):
        return self if owner is None else self.code.unpack_from(owner.raw, self.at)[0]

    def __set__(self, owner, value):
        self.code.pack_into(owner.raw, self.at, value)


class Text:
    """A UTF-16 text of at most `room` - 1 characters, padded with zeros."""

    def __init__(self, at, room):
        self.at, self.end, self.room = at, at + 2 * room, room

    def __get__(self, owner, cls=None):
        return self if owner is None else owner.raw[self.at:self.end].decode('utf-16-le').partition('\0')[0]

    def __set__(self, owner, value):
        b = value.encode('utf-16-le')[:2 * (self.room - 1)]
        owner.raw[self.at:self.end] = b.ljust(2 * self.room, b'\0')


# The lists of an area: where the area header keeps the length (i32), where the list starts, how many entries fit, bytes
# per entry. The first three are taken apart into records; the others are only counted, or removed as a whole.
Room = namedtuple('Room', 'count start most size')
OBJECTS = Room(0x1C, 0x48, 2600, 32)
GROUND = Room(0x3C, 0x247A4, 4000, 4)
TRACKS = Room(0x40, 0x28624, 1500, 12)
UNPARSED = {
    'sounds': Room(0x20, 0x14548, 300, 4),
    'snake blocks': Room(0x24, 0x149F8, 5, 0x3C4),
    'clear pipes': Room(0x28, 0x15CCC, 200, 0x124),
    'creepers': Room(0x2C, 0x240EC, 10, 0x54),
    '! blocks': Room(0x30, 0x24434, 10, 0x2C),
    'track blocks': Room(0x34, 0x245EC, 10, 0x2C),
    'icicles': Room(0x44, 0x2CC74, 300, 4),
}


@dataclass
class Obj:
    """One part. x, y are in 1/160 tile (centre); use Obj.at() for tile coordinates."""
    id: int
    x: int
    y: int
    w: int = 1
    h: int = 1
    flags: int = DEFAULT_FLAGS
    cflags: int = DEFAULT_FLAGS     # the child's: what a ? block, a pipe or a blaster holds
    ext: int = 0
    cid: int = -1
    link: int = -1
    sound: int = -1
    unk: int = 0

    LAYOUT = struct.Struct('<2iH2B3I4h')

    @classmethod
    def at(cls, id, tx, ty, w=1, h=1, **kw):
        """A w x h part whose bottom-left tile is (tx, ty). Stored position: the middle of the footprint horizontally
        and the centre of the BOTTOM row vertically (checked on the built-in courses: a 1x2 Bill Blaster standing on
        row 3 has y = 160*3 + 80; a 2x2 big Goomba on row 2 has x on the tile edge and y = 160*2 + 80). Pipes are
        different (their base tile's centre): use microcourse.Micro.pipe. Conveyor belts are different too: they are
        stored at the centre of their LEFT-END tile (seen in the game, run m4x); microcourse.Micro.put corrects x."""
        return cls(id, int(round(160 * tx + 80 * w)), int(round(160 * ty + 80)), w, h, **kw)

    @property
    def tile(self):
        return ((self.x - 80 * self.w) / 160, (self.y - 80) / 160)

    @classmethod
    def read(cls, entry):
        x, y, unk, w, h, flags, cflags, ext, id, cid, link, sound = cls.LAYOUT.unpack(entry)
        return cls(id, x, y, w, h, flags, cflags, ext, cid, link, sound, unk)

    def packed(self):
        return self.LAYOUT.pack(self.x, self.y, self.unk, self.w, self.h, self.flags, self.cflags, self.ext,
                                self.id, self.cid, self.link, self.sound)


@dataclass
class Tile:
    """One tile of ground."""
    x: int
    y: int
    id: int
    back: int = 0

    @classmethod
    def read(cls, entry):
        return cls(*entry)

    def packed(self):
        return bytes((self.x, self.y, self.id, self.back))


@dataclass
class Track:
    """One piece of track. link is stored one higher than the object it points at; end1, end2 say how its ends join."""
    x: int
    y: int
    type: int
    link: int = 0
    end1: int = 0x104
    end2: int = 0x104
    flags: int = 0
    unk: int = 0

    LAYOUT = struct.Struct('<H4B3H')

    @classmethod
    def read(cls, entry):
        unk, flags, *rest = cls.LAYOUT.unpack(entry)
        return cls(*rest, flags, unk)

    def packed(self):
        return self.LAYOUT.pack(self.unk, self.flags, self.x, self.y, self.type, self.link, self.end1, self.end2)


class Area:
    """One of the two areas. objects, ground and tracks are ordinary lists; everything else stays in raw."""
    theme, autoscroll, boundary, orient = Num(0, 'B'), Num(1, 'B'), Num(2, 'B'), Num(3, 'B')
    liquid_end, liquid_mode, liquid_speed, liquid_start = Num(4, 'B'), Num(5, 'B'), Num(6, 'B'), Num(7, 'B')
    right, top, left, bottom = Num(0x08, 'i'), Num(0x0C, 'i'), Num(0x10, 'i'), Num(0x14, 'i')      # in 1/16 tile
    flags = Num(0x18, 'I')

    LISTS = (('objects', OBJECTS, Obj), ('ground', GROUND, Tile), ('tracks', TRACKS, Track))

    def __init__(self, raw):
        self.raw = bytearray(raw)
        for name, room, kind in self.LISTS:
            stop = room.start + self.count(room) * room.size
            setattr(self, name, [kind.read(self.raw[i:i + room.size]) for i in range(room.start, stop, room.size)])

    def count(self, room):
        return int.from_bytes(self.raw[room.count:room.count + 4], 'little')

    def _store(self, room, data):
        """Put a list's bytes in place, with zeros over what the list held beyond them, and set its length."""
        n, held = len(data) // room.size, self.count(room) * room.size
        if n > room.most:
            raise ValueError(f'{n} entries where the format has room for {room.most}')
        data = data.ljust(held, b'\0')
        self.raw[room.start:room.start + len(data)] = data
        self.raw[room.count:room.count + 4] = n.to_bytes(4, 'little')

    def drop_unparsed(self):
        """Remove the sound effects, snake blocks, clear pipes, creepers, ! blocks, track blocks and icicles."""
        for room in UNPARSED.values():
            self.raw[room.start:room.start + room.most * room.size] = bytes(room.most * room.size)
            self.raw[room.count:room.count + 4] = bytes(4)

    def packed(self):
        for name, room, _ in self.LISTS:
            self._store(room, b''.join(e.packed() for e in getattr(self, name)))
        return bytes(self.raw)


class Course:
    start_y, goal_y, goal_x, timer = Num(0, 'B'), Num(1, 'B'), Num(2, 'h'), Num(4, 'h')        # goal_x in tenths of a tile
    condition_amount, condition_kind, condition = Num(0x06, 'h'), Num(0x0F, 'B'), Num(0x10, 'I')        # to clear it
    autoscroll_speed = Num(0x0E, 'B')
    version, state = Num(0x14, 'I'), Num(0x18, 'I')             # state: bit 0 must be set
    tries, clear_time, upload = Num(0x1C, 'I'), Num(0x20, 'I'), Num(0x28, 'Q')          # the maker's own clear check
    name, description = Text(0xF4, 33), Text(0x136, 101)

    def __init__(self, data):
        if len(data) != COURSE_END:
            raise ValueError(f'{len(data):#x} bytes is not a decrypted course, which has {COURSE_END:#x}')
        self.raw = bytearray(data[:MAIN_AT])
        self.main, self.sub = Area(data[MAIN_AT:SUB_AT]), Area(data[SUB_AT:])

    @classmethod
    def load(cls, path):
        with open(path, 'rb') as f:
            return cls(f.read())

    @property
    def style(self):
        """'M1' SMB1, 'M3' SMB3, 'MW' SMW, 'WU' NSMBU, '3W' SM3DW"""
        return self.raw[0xF1:0xF3].decode('ascii')

    @style.setter
    def style(self, two):
        self.raw[0xF1:0xF4] = two.encode('ascii')[:2] + b'\0'

    def packed(self):
        return bytes(self.raw) + self.main.packed() + self.sub.packed()


# ---------------------------------------------------------------------------------------------------------------
def _builtin_courses(repo):
    """Decrypted built-in courses from the extracted romfs, if present (uses this repo's existing decryptor)."""
    d = os.path.join(repo, 'extracted', 'dump', 'smm2-v303-romfs', 'Course')
    if not os.path.isdir(d):
        return
    sys.path.insert(0, os.path.join(repo, 'tools'))                       # deliberate: this repo's own modules, read-only
    from smm2_course_crypt import decrypt
    from make_title_mod_yaz0 import yaz0_dec       # see _load_yaz0 below
    for name in sorted(os.listdir(d)):
        if not name.endswith('.szs'):
            continue
        sarc = yaz0_dec(open(os.path.join(d, name), 'rb').read())
        if sarc[:4] != b'SARC' or sarc[0x14:0x18] != b'SFAT':
            continue
        data_off, = struct.unpack_from('<I', sarc, 0x0C)
        nfiles, = struct.unpack_from('<H', sarc, 0x1A)
        for k in range(nfiles):
            s, e = struct.unpack_from('<II', sarc, 0x20 + 16 * k + 8)
            if e - s == 0x5C000:
                plain, info = decrypt(sarc[data_off + s:data_off + e])
                if info['cmac_ok'] and info['crc_ok']:
                    yield f'{name}[{k}]', plain


def _load_yaz0():
    """make_title_mod.py runs its conversion at import time, so take only its Yaz0 decoder (the text of one function)."""
    import types
    repo = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
    src = open(os.path.join(repo, 'tools', 'make_title_mod.py')).read()
    a = src.index('def yaz0_dec'); b = src.index('def yaz0_enc_literal')
    m = types.ModuleType('make_title_mod_yaz0'); exec('import struct\n' + src[a:b], m.__dict__)
    sys.modules['make_title_mod_yaz0'] = m
    return repo


def selftest(paths):
    repo = _load_yaz0()
    samples = [(p, open(p, 'rb').read()) for p in paths]
    if not paths:
        p = os.path.join(repo, 'levels', 'N7Q-04Y-GSF', 'course', 'course_data.decrypted.bin')
        samples.append((p, open(p, 'rb').read()))
        samples += list(_builtin_courses(repo))
    bad = nobj = 0
    for name, data in samples:
        c = Course(data)
        same = c.packed() == data
        for area, start in ((c.main, MAIN_AT), (c.sub, SUB_AT)):
            nobj += len(area.objects)
            # packed() writes over a copy of the original, so also compare every record made from its fields alone
            for kind, room, _ in Area.LISTS:
                made = b''.join(e.packed() for e in getattr(area, kind))
                same &= made == data[start + room.start:start + room.start + len(made)]
        if not same:
            bad += 1; print('MISMATCH', name)
    print(f'{len(samples)} courses, {nobj} objects, {bad} mismatches')
    return bad == 0


def info(path):
    c = Course.load(path)
    print(f'name {c.name!r} style {c.style} timer {c.timer} start_y {c.start_y} goal ({c.goal_x / 10}, {c.goal_y}) '
          f'clear condition {c.condition:#x} x{c.condition_amount} version bits {c.version:#x} flags {c.state:#x}')
    for nm, a in (('main', c.main), ('sub', c.sub)):
        others = [f'{k} {a.count(room)}' for k, room in UNPARSED.items() if a.count(room)]
        print(f'{nm}: theme {a.theme} orientation {a.orient} autoscroll {a.autoscroll} '
              f'size {a.right / 16:g} x {a.top / 16:g} tiles, '
              + ', '.join([f'{len(a.objects)} objects', f'{len(a.ground)} ground', f'{len(a.tracks)} tracks'] + others))


if __name__ == '__main__':
    if len(sys.argv) >= 2 and sys.argv[1] == 'selftest':
        sys.exit(0 if selftest(sys.argv[2:]) else 1)
    elif len(sys.argv) == 3 and sys.argv[1] == 'info':
        info(sys.argv[2])
    else:
        print(__doc__)

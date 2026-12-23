#!/usr/bin/env python3
"""Decrypt / re-encrypt Super Mario Maker 2 course files (course_data_*.bcd).

Encrypted layout (0x5C000 bytes):
  0x00000  header (0x10): u32 version=1, u16 type=0x10, u16 0, u32 crc32(plain), "SCDL"
  0x00010  AES-128-CBC ciphertext (0x5BFC0)
  0x5BFD0  IV (0x10)
  0x5BFE0  sead::Random state, 4 x u32 LE (0x10)
  0x5BFF0  AES-CMAC of the plaintext (0x10)

The AES key and the CMAC key are each built from the course key table, using
bytes chosen by a sead::Random seeded with the stored state. The table comes from
the player's own game files (course_table below): without them no course opens.

Usage:
  smm2_course_crypt.py decrypt in.bcd out.bin
  smm2_course_crypt.py encrypt in.bin out.bcd
"""
import functools
import hashlib
import os
import struct
import sys
import zlib

from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes
from cryptography.hazmat.primitives.cmac import CMAC

ENC_SIZE = 0x5C000
PLAIN_SIZE = 0x5BFC0
MAGIC = b"SCDL"

# The key table is part of the game and is not in this repo. It is read from the player's own program file and known by
# its checksum; the copy in extracted/ is git-ignored.
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TABLE_BYTES = 256
TABLE_SHA256 = "b871b210a0a9759b84650e33de3f203b63d2b3ef069a3a6acc41c162b3937434"
TABLE_CACHE = f"{ROOT}/extracted/course_table.bin"
KNOWN_PLACES = (0x23D68C0, 0x1D0A990)      # in the flat images of 3.0.3 and 1.0.0
GAME_MAIN = f"{ROOT}/reference/smm2recomp/recomp/private/smm2/extracted/exefs/main"
IMAGES = (f"{ROOT}/extracted/v3.0.3/main.elfless.bin", f"{ROOT}/extracted/v1.0.0/main.elfless.bin")


class NoGameFiles(Exception):
    pass


def _is_table(b):
    return len(b) == TABLE_BYTES and hashlib.sha256(b).hexdigest() == TABLE_SHA256


def _find(image):
    for at in KNOWN_PLACES:
        if _is_table(image[at:at + TABLE_BYTES]):
            return image[at:at + TABLE_BYTES]
    return next((image[a:a + TABLE_BYTES] for a in range(0, len(image) - TABLE_BYTES, 16)
                 if _is_table(image[a:a + TABLE_BYTES])), None)


@functools.lru_cache(None)
def course_table():
    """The 64 words the course keys are drawn from, out of the player's own game."""
    b = open(TABLE_CACHE, "rb").read() if os.path.exists(TABLE_CACHE) else b""
    if not _is_table(b):
        b = None
        for path in IMAGES:
            if b is None and os.path.exists(path):
                b = _find(open(path, "rb").read())
        if b is None and os.path.exists(GAME_MAIN):
            sys.path.insert(0, f"{ROOT}/re")
            import nso
            b = _find(nso.unpack(open(GAME_MAIN, "rb").read())[0])
        if b is None:
            raise NoGameFiles("course files can be opened only with the player's own game files in place "
                              "(bash tools/setup_lab.sh game; what is missing: python3 -I tools/doctor.py)")
        os.makedirs(os.path.dirname(TABLE_CACHE), exist_ok=True)
        open(TABLE_CACHE, "wb").write(b)
    return struct.unpack("<64I", b)


class SeadRandom:
    """xorshift128 as implemented by sead::Random."""

    def __init__(self, s0, s1, s2, s3):
        self.s = [s0, s1, s2, s3]

    def u32(self):
        t = self.s[0]
        t = (t ^ (t << 11)) & 0xFFFFFFFF
        t ^= t >> 8
        t ^= self.s[3] ^ (self.s[3] >> 19)
        self.s = [self.s[1], self.s[2], self.s[3], t]
        return t

    def below(self, n):
        return (self.u32() * n) >> 32


def make_key(rand, table):
    key = b""
    for _ in range(4):
        value = 0
        for _ in range(4):
            index = rand.below(len(table))
            shift = rand.below(4) * 8
            value = (value << 8) | ((table[index] >> shift) & 0xFF)
        key += struct.pack("<I", value)
    return key


def cmac(key, data):
    c = CMAC(algorithms.AES(key))
    c.update(data)
    return c.finalize()


def decrypt(data):
    if len(data) != ENC_SIZE:
        raise ValueError(f"expected {ENC_SIZE:#x} bytes, got {len(data):#x}")
    header, body, footer = data[:0x10], data[0x10:-0x30], data[-0x30:]
    version, ftype, _, crc, magic = struct.unpack("<IHHI4s", header)
    if magic != MAGIC:
        raise ValueError(f"bad magic {magic!r}")
    iv, state, mac = footer[:0x10], footer[0x10:0x20], footer[0x20:]
    rand = SeadRandom(*struct.unpack("<4I", state))
    aes_key = make_key(rand, course_table())
    mac_key = make_key(rand, course_table())
    dec = Cipher(algorithms.AES(aes_key), modes.CBC(iv)).decryptor()
    plain = dec.update(body) + dec.finalize()
    mac_ok = cmac(mac_key, plain) == mac
    crc_ok = zlib.crc32(plain) == crc
    return plain, {"version": version, "type": ftype, "cmac_ok": mac_ok, "crc_ok": crc_ok}


def encrypt(plain):
    if len(plain) != PLAIN_SIZE:
        raise ValueError(f"expected {PLAIN_SIZE:#x} bytes, got {len(plain):#x}")
    state = os.urandom(0x10)
    iv = os.urandom(0x10)
    rand = SeadRandom(*struct.unpack("<4I", state))
    aes_key = make_key(rand, course_table())
    mac_key = make_key(rand, course_table())
    enc = Cipher(algorithms.AES(aes_key), modes.CBC(iv)).encryptor()
    body = enc.update(plain) + enc.finalize()
    header = struct.pack("<IHHI4s", 1, 0x10, 0, zlib.crc32(plain), MAGIC)
    return header + body + iv + state + cmac(mac_key, plain)


def main(argv):
    if len(argv) != 4 or argv[1] not in ("decrypt", "encrypt"):
        sys.exit(__doc__)
    data = open(argv[2], "rb").read()
    if argv[1] == "decrypt":
        out, info = decrypt(data)
        print(f"version {info['version']} type {info['type']:#x}  "
              f"CMAC {'OK' if info['cmac_ok'] else 'MISMATCH'}  CRC32 {'OK' if info['crc_ok'] else 'MISMATCH'}")
        if not (info["cmac_ok"] and info["crc_ok"]):
            sys.exit("integrity check failed; not writing output")
    else:
        out = encrypt(data)
    open(argv[3], "wb").write(out)
    print(f"wrote {len(out)} bytes to {argv[3]}")


if __name__ == "__main__":
    try:
        main(sys.argv)
    except NoGameFiles as e:
        sys.exit(f"smm2_course_crypt: {e}")

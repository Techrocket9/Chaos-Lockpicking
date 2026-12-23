#!/usr/bin/env python3
"""Read a smm2recomp RECOMP_TRACE_OUT file. Usage: read_trace.py trace.bin [step]
Prints update index, buttons, and the player's x/y (floats at +0x230/+0x234 in v3.0.3, pixels; 16 px per tile)."""
import sys, struct
def records(path):
    d = open(path, 'rb').read(); o = 0
    while o + 24 <= len(d):
        magic, idx, addr, btn, ln = struct.unpack_from('<IiQIi', d, o); assert magic == 0x31435254
        o += 24; body = d[o:o+ln]; o += ln
        n, = struct.unpack_from('<i', d, o); o += 4; der = []
        for _ in range(n):
            p, l = struct.unpack_from('<Qi', d, o); o += 12; der.append((p, d[o:o+l])); o += l
        yield idx, addr, btn, body, der
if __name__ == '__main__':
    step = int(sys.argv[2]) if len(sys.argv) > 2 else 30
    for idx, addr, btn, body, der in records(sys.argv[1]):
        if idx % step == 0:
            x, y = struct.unpack_from('<ff', body, 0x230)
            print(f'{idx:6d} player {addr:#x} btn {btn:#x} x {x:8.2f} y {y:8.2f}  tile ({x/16:.2f},{y/16:.2f})')

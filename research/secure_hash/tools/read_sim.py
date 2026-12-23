#!/usr/bin/env python3
"""Read a SIM_OUT file written by recomp_hook/simhook.c (a draft; see that file for the record layout).
Usage: python3 -I research/secure_hash/tools/read_sim.py sim.bin [first [last]]   prints one line per update."""
import sys, struct
HDR = struct.Struct('<IiIIII8Bff'); ACT = struct.Struct('<QQffII')
def records(path):
    d = open(path, 'rb').read(); o = 0
    while o + HDR.size <= len(d):
        magic, pos, btn, n, ptimer, timer2, *rest = HDR.unpack_from(d, o); assert magic == 0x314D4953, hex(magic)
        f = rest[:8]; px, py = rest[8:]; o += HDR.size
        acts = [ACT.unpack_from(d, o + i * ACT.size) for i in range(n)]; o += n * ACT.size
        yield dict(pos=pos, btn=btn, p_timer=ptimer, timer2=timer2, p_active=f[0], p_request=f[1], on=f[2],
                   toggle_request=f[3], cooldown=f[4], present=f[5], px=px, py=py, actors=acts)
if __name__ == '__main__':
    lo = int(sys.argv[2]) if len(sys.argv) > 2 else -1; hi = int(sys.argv[3]) if len(sys.argv) > 3 else 1 << 30
    for r in records(sys.argv[1]):
        if lo <= r['pos'] <= hi:
            print(f"{r['pos']:6d} btn {r['btn']:#06x} ON={r['on']} req={r['toggle_request']} cool={r['cooldown']:2d} "
                  f"P={r['p_active']} t={r['p_timer']:3d} player ({r['px']:.2f},{r['py']:.2f}) actors {len(r['actors'])}")

#!/usr/bin/env python3
"""Dump the object and ground lists of a decrypted SMM2 course.

Usage: parse_course.py course_data.decrypted.bin [main|sub]
Each line ends with the object's name (tools/smm2_names.py). "holding" is the child object: what a ? block, a pipe, a
blaster or Lakitu gives, or what rides on it. Layout follows 0Liam/smm2-documentation (area header 0x48 bytes, 2600 objects
of 0x20 bytes at +0x48, 4000 ground tiles of 4 bytes at +0x247A4).
"""
import sys, struct, collections
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from smm2_names import obj
d = open(sys.argv[1], 'rb').read()
base = 0x200 if (len(sys.argv) < 3 or sys.argv[2] == 'main') else 0x2E0E0
h = d[base:base+0x48]
theme, autoscroll, boundary, orient, liq_end, liq_mode, liq_speed, liq_start = h[:8]
right, top, left, bottom, flags, nobj, nsnd, nsnake, nclear, ncreeper, nexp, ntrackblk = struct.unpack_from('<12i', h, 8)
nground, nrail, nicicle = struct.unpack_from('<3i', h, 0x3C)
print(f"theme={theme} autoscroll={autoscroll} boundary={boundary} orient={orient} liquid end/mode/speed/start={liq_end}/{liq_mode}/{liq_speed}/{liq_start}")
print(f"bounds right={right} top={top} left={left} bottom={bottom} flags={flags:#x}")
print(f"objects={nobj} sounds={nsnd} snake={nsnake} clearpipe={nclear} creeper={ncreeper} expblk={nexp} trackblk={ntrackblk} ground={nground} rails={nrail} icicles={nicicle}")
objs = []
for i in range(nobj):
    x, y, unk, w, hh, fl, cfl, ext, oid, cid, lid, sid = struct.unpack_from('<iihBBIIIhhhh', d, base+0x48+i*0x20)
    objs.append(dict(i=i, x=x, y=y, unk=unk, w=w, h=hh, fl=fl, cfl=cfl, ext=ext, id=oid, cid=cid, lid=lid, sid=sid))
cnt = collections.Counter((o['id'], o['fl'], o['cid'], o['cfl']) for o in objs)
print("\n(id, flags, child id, child flags) -> count")
for k, v in sorted(cnt.items()):
    print(f"  id={k[0]:4d} fl={k[1]:#010x} cid={k[2]:4d} cfl={k[3]:#010x} x{v}  {obj(k[0])}" + (f' holding {obj(k[2])}' if k[2] >= 0 else ''))
print("\nobjects:")
for o in objs:
    print(f"  #{o['i']:3d} id={o['id']:4d} tile=({(o['x']-80)/160:6.1f},{(o['y']-80)/160:5.1f}) w={o['w']} h={o['h']} fl={o['fl']:#010x} cid={o['cid']} cfl={o['cfl']:#010x} ext={o['ext']:#x} link={o['lid']} unk={o['unk']}  {obj(o['id'])}" + (f" holding {obj(o['cid'])}" if o['cid'] >= 0 else ''))
print("\nground:")
g = [struct.unpack_from('<BBH', d, base+0x247A4+i*4) for i in range(nground)]
print(g)
print("\nrails:")
for i in range(nrail):
    print(struct.unpack_from('<HBBBBH', d, base+0x28624+i*12), d[base+0x28624+i*12:base+0x28624+i*12+12].hex())

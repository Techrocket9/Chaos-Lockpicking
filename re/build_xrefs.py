#!/usr/bin/env python3
"""Linear-sweep the NSO .text and index BL targets and ADRP+ADD/LDR data refs.

Usage: build_xrefs.py main.elfless.bin text_size out.npz
Writes arrays: bl_src, bl_dst, ref_src, ref_dst (addresses relative to image base).
Pure numpy decoding of the three instruction forms; no disassembler needed.
"""
import sys, numpy as np
img = np.fromfile(sys.argv[1], dtype='<u4', count=int(sys.argv[2], 0)//4)
pc = np.arange(len(img), dtype=np.int64)*4
# BL imm26
m = (img & 0xFC000000) == 0x94000000
imm = (img[m] & 0x3FFFFFF).astype(np.int64); imm = np.where(imm & 0x2000000, imm-0x4000000, imm)
bl_src = pc[m]; bl_dst = bl_src + imm*4
# B imm26 (tail calls)
m = (img & 0xFC000000) == 0x14000000
imm = (img[m] & 0x3FFFFFF).astype(np.int64); imm = np.where(imm & 0x2000000, imm-0x4000000, imm)
b_src = pc[m]; b_dst = b_src + imm*4
# ADRP followed (within 3 insns) by ADD imm / LDR / STR using the same reg
adrp = np.nonzero((img & 0x9F000000) == 0x90000000)[0]
w = img[adrp].astype(np.int64)
immhi = (w >> 5) & 0x7FFFF; immlo = (w >> 29) & 3
page = (immhi << 2) | immlo; page = np.where(page & 0x100000, page-0x200000, page)
base = (pc[adrp] & ~0xFFF) + (page << 12); rd = w & 31
rs, rdst = [], []
for k in (1, 2, 3):
    idx = adrp + k; ok = idx < len(img); idx2 = np.where(ok, idx, 0)
    n = img[idx2].astype(np.int64); rn = (n >> 5) & 31
    # ADD x, x, #imm12 (64-bit, no shift)
    madd = ok & ((n & 0xFFC00000) == 0x91000000) & (rn == rd)
    rs.append(pc[adrp][madd]); rdst.append(base[madd] + ((n[madd] >> 10) & 0xFFF))
    # LDR/STR unsigned offset, any size: xx111001 xx imm12 rn rt
    mld = ok & ((n & 0x3B000000) == 0x39000000) & (rn == rd)
    size = (n >> 30) & 3
    rs.append(pc[adrp][mld]); rdst.append(base[mld] + (((n[mld] >> 10) & 0xFFF) << size[mld]))
np.savez(sys.argv[3], bl_src=bl_src, bl_dst=bl_dst, b_src=b_src, b_dst=b_dst, ref_src=np.concatenate(rs), ref_dst=np.concatenate(rdst))
print(len(bl_src), 'BLs', len(b_src), 'Bs', sum(map(len, rs)), 'data refs')

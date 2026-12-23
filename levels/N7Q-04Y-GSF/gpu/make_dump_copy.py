#!/usr/bin/env python3
"""Rebuild gpu/locksteer_dump.c from the repo's current locksteer.c: a verbatim copy plus LOCK_DUMP_STATES=<file>.

Run with: python3 -I levels/N7Q-04Y-GSF/gpu/make_dump_copy.py
"""
import pathlib
root = pathlib.Path(__file__).resolve().parent.parent   # levels/N7Q-04Y-GSF
s = (root / 'locksteer.c').read_text()
anchor = '''    printf("PLAN (best state's bounce draws so far):");'''
dump = r'''    if (getenv("LOCK_DUMP_STATES")) {   // gpu/: hand the beam's states, with their histories, to the GPU frontier.
        // Per state: the Node, then what this program computes for it (key, score, each Magikoopa's score1), so the
        // GPU port of state_key() and score() can be checked against these values.
        FILE *f = fopen(getenv("LOCK_DUMP_STATES"), "wb");
        struct { char magic[8]; uint32_t count, hand, node_size, duck_only; float auth, smin, tp_mid, tp_half, nw, rho, noff, tgt, w16, wk[10]; int32_t kill_ext, ndot; uint8_t dot[200][2]; } h;
        memset(&h, 0, sizeof h); memcpy(h.magic, "LOCKDMP1", 8);
        h.count = (uint32_t)na; h.hand = (uint32_t)hand; h.node_size = (uint32_t)sizeof(Node); h.duck_only = (uint32_t)DUCK_ONLY;
        h.auth = AUTH; h.smin = SMIN; h.tp_mid = TP_MID; h.tp_half = TP_HALF; h.nw = NW; h.rho = RHO; h.noff = NOFF; h.tgt = TGT; h.w16 = W16;
        for (int k = 0; k < 10; k++) h.wk[k] = WK[k];
        h.kill_ext = KILL_EXT; h.ndot = NDOT; memcpy(h.dot, DOT, sizeof h.dot);
        fwrite(&h, sizeof h, 1, f);
        for (size_t i = 0; i < na; i++) {
            struct { uint64_t key; float sc; float s1[16]; uint32_t pad; } x; memset(&x, 0, sizeof x);
            x.key = state_key(&A[i].s, A[i].s.t, A[i].last, A[i].prev, 0, 0); x.sc = score(&A[i].s, 0);
            for (int q = 0; q < 16; q++) x.s1[q] = score1(&A[i].s.m[q]);
            fwrite(&A[i], sizeof(Node), 1, f); fwrite(&x, sizeof x, 1, f);
        }
        fclose(f);
        fprintf(stderr, "dumped %zu states at update %d to %s\n", na, hand, getenv("LOCK_DUMP_STATES"));
    }
'''
assert s.count(anchor) == 1
s = s.replace(anchor, dump + anchor)
head = ("// gpu/locksteer_dump.c: copy of the repo's locksteer.c with one addition, LOCK_DUMP_STATES=<file> (search for it),\n"
        "// which writes the beam's hand-over states for the GPU frontier. Made by gpu/make_dump_copy.py; do not edit.\n")
(root / 'gpu' / 'locksteer_dump.c').write_text(head + s)
print('wrote gpu/locksteer_dump.c from locksteer.c')

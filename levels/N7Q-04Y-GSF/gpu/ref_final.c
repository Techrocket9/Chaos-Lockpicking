// CPU reference for the bit-exactness check: the repo's locksim.c, unmodified (gpu/locksim.c is a copy), run update
// by update the way locksteer.c's kills_for() does, on the test schedules of schedgen.h.
// Build: cc -O2 -ffp-contract=off -o ref_final ref_final.c
//   ref_final <count> <seed> <out file> [first index]
// Writes one FinalRec per schedule: the whole Lock at update 10105 and the kill counts under both rules.
#define LOCKSIM_LIB
#include "locksim.c"
#include "schedgen.h"

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: ref_final <count> <seed> <out file> [first index]\n"); return 2; }
    uint64_t cnt = strtoull(argv[1], 0, 0), seed = strtoull(argv[2], 0, 0), first = argc > 4 ? strtoull(argv[4], 0, 0) : 0;
    if (sizeof(Lock) != 520 || sizeof(FinalRec) != 524) { fprintf(stderr, "unexpected struct size\n"); return 1; }
    init_stream();
    FILE *f = fopen(argv[3], "wb"); if (!f) { perror(argv[3]); return 1; }
    uint64_t hist[2][17] = {{0}}, h = 0xcbf29ce484222325ull;
    for (uint64_t i = first; i < first + cnt; i++) {
        uint16_t sk[SCHED_MAX]; int n = gen_schedule(i, seed, sk), j = 0;
        Lock s; memset(&s, 0, sizeof s); lock_init(&s);
        for (; s.t < EVENT; s.t++) {
            int t = s.t;
            if (j < n && sk[j] == t) { s.n++; j++; }
            if (t >= PERIODIC0 && (t - PERIODIC0) % PERIODIC_DT == 0) s.n += 3;
            for (int q = 15; q >= 0; q--) if (s.m[q].next == t) step_actor(&s, &s.m[q]);
        }
        FinalRec r; memset(&r, 0, sizeof r); memcpy(r.lock, &s, sizeof s); r.nsk = (uint16_t)n;
        for (int q = 0; q < 16; q++) r.lock[8 + 32 * q + 31] = 0;      // the one padding byte of each Kameck
        KILL_EXT = 0; for (int q = 0; q < 16; q++) r.kills_strict += kill_cell(&s.m[q]);
        KILL_EXT = 1; for (int q = 0; q < 16; q++) r.kills_ext += kill_cell(&s.m[q]);
        hist[0][r.kills_strict]++; hist[1][r.kills_ext]++;
        for (size_t b = 0; b < sizeof r; b++) { h ^= ((unsigned char *)&r)[b]; h *= 0x100000001b3ull; }
        fwrite(&r, sizeof r, 1, f);
    }
    fclose(f);
    printf("%llu schedules from index %llu, seed %llu; FNV-1a of all records %016llx\n", (unsigned long long)cnt, (unsigned long long)first, (unsigned long long)seed, (unsigned long long)h);
    for (int e = 0; e < 2; e++) { printf("  kills (%s):", e ? "extended" : "strict"); for (int k = 0; k <= 16; k++) if (hist[e][k]) printf(" %d:%llu", k, (unsigned long long)hist[e][k]); printf("\n"); }
    return 0;
}

// Bit-exactness check of the device port (lockmodel.h) against locksim.c.
// Build (PC): nvcc -O2 -arch=sm_86 --fmad=false -o validate.exe validate.cu
//   validate <count> <seed> <reference file from ref_final> [first index]
// For every test schedule (schedgen.h) the GPU runs the event-driven simulation to update 10105 and the result is
// compared, byte for byte, with (a) the record ref_final wrote (locksim.c built by clang, update by update) and
// (b) the same port run update by update on the host (MSVC). Kill counts under both rules are part of the record.
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cuda_runtime.h>
#include "lockmodel.h"
#include "schedgen.h"

__constant__ Params dP;

__global__ void k_final(uint64_t first, uint32_t count, uint64_t seed, const Lock *init, const uint32_t *R, FinalRec *out) {
    uint32_t i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= count) return;
    uint16_t sk[SCHED_MAX];
    int n = gen_schedule(first + i, seed, sk);
    Lock s = *init;
    run_schedule(&s, sk, n, EVENT, R);
    FinalRec r;
    unsigned char *d = r.lock; const unsigned char *src = (const unsigned char *)&s;
    for (int b = 0; b < 520; b++) d[b] = src[b];
    for (int q = 0; q < 16; q++) d[8 + 32 * q + 31] = 0;
    int ks = 0, ke = 0;
    for (int q = 0; q < 16; q++) { ks += kill_cell_rule(&s.m[q], 0, &dP); ke += kill_cell_rule(&s.m[q], 1, &dP); }
    r.kills_strict = (uint8_t)ks; r.kills_ext = (uint8_t)ke; r.nsk = (uint16_t)n;
    out[i] = r;
}

#define CK(x) do { cudaError_t e_ = (x); if (e_ != cudaSuccess) { fprintf(stderr, "CUDA error %s at %s:%d\n", cudaGetErrorString(e_), __FILE__, __LINE__); exit(1); } } while (0)

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: validate <count> <seed> <reference file> [first index]\n"); return 2; }
    uint64_t cnt = strtoull(argv[1], 0, 0), seed = strtoull(argv[2], 0, 0), first = argc > 4 ? strtoull(argv[4], 0, 0) : 0;
    if (sizeof(Lock) != 520 || sizeof(FinalRec) != 524) { fprintf(stderr, "unexpected struct size\n"); return 1; }
    static uint32_t R[NSTREAM]; init_stream(R);
    Params P; params_default(&P);
    Lock init; lock_init(&init, R);
    uint32_t *dR; Lock *dInit; FinalRec *dOut;
    const uint32_t BATCH = 1 << 17;
    CK(cudaMalloc(&dR, sizeof R)); CK(cudaMemcpy(dR, R, sizeof R, cudaMemcpyHostToDevice));
    CK(cudaMalloc(&dInit, sizeof init)); CK(cudaMemcpy(dInit, &init, sizeof init, cudaMemcpyHostToDevice));
    CK(cudaMalloc(&dOut, (size_t)BATCH * sizeof(FinalRec)));
    CK(cudaMemcpyToSymbol(dP, &P, sizeof P));
    FILE *f = fopen(argv[3], "rb"); if (!f) { perror(argv[3]); return 1; }
    std::vector<FinalRec> g(BATCH), ref(BATCH);
    uint64_t bad_ref = 0, bad_host = 0, bad_kill = 0, done = 0, h = 0xcbf29ce484222325ull, hist[2][17] = {{0}}, types[4] = {0}, draws = 0;
    while (done < cnt) {
        uint32_t n = (uint32_t)(cnt - done < BATCH ? cnt - done : BATCH);
        k_final<<<(n + 127) / 128, 128>>>(first + done, n, seed, dInit, dR, dOut);
        CK(cudaGetLastError()); CK(cudaDeviceSynchronize());
        CK(cudaMemcpy(g.data(), dOut, (size_t)n * sizeof(FinalRec), cudaMemcpyDeviceToHost));
        if (fread(ref.data(), sizeof(FinalRec), n, f) != n) { fprintf(stderr, "reference file too short\n"); return 1; }
        for (uint32_t i = 0; i < n; i++) {
            uint64_t idx = first + done + i;
            const unsigned char *gb = (const unsigned char *)&g[i];
            for (size_t b = 0; b < sizeof(FinalRec); b++) { h ^= gb[b]; h *= 0x100000001b3ull; }
            hist[0][g[i].kills_strict]++; hist[1][g[i].kills_ext]++; types[idx % 4]++; draws += g[i].nsk;
            if (memcmp(&g[i], &ref[i], sizeof(FinalRec))) {
                if (!bad_ref) {
                    Lock a, b; memcpy(&a, g[i].lock, 520); memcpy(&b, ref[i].lock, 520);
                    fprintf(stderr, "first mismatch with the reference at schedule %llu: gpu n=%d kills %d/%d, ref n=%d kills %d/%d\n", (unsigned long long)idx, a.n, g[i].kills_strict, g[i].kills_ext, b.n, ref[i].kills_strict, ref[i].kills_ext);
                    for (int q = 0; q < 16; q++) if (memcmp(&a.m[q], &b.m[q], 31)) fprintf(stderr, "  actor %d: gpu x=%.9g y=%.9g cx=%.9g cy=%.9g next=%d enter=%d tp=%d ph=%d k=%d ku=%d | ref x=%.9g y=%.9g cx=%.9g cy=%.9g next=%d enter=%d tp=%d ph=%d k=%d ku=%d\n", q,
                        a.m[q].x, a.m[q].y, a.m[q].cx, a.m[q].cy, a.m[q].next, a.m[q].enter, a.m[q].tp, a.m[q].phase, a.m[q].k, a.m[q].ku, b.m[q].x, b.m[q].y, b.m[q].cx, b.m[q].cy, b.m[q].next, b.m[q].enter, b.m[q].tp, b.m[q].phase, b.m[q].k, b.m[q].ku);
                }
                bad_ref++;
                if (g[i].kills_strict != ref[i].kills_strict || g[i].kills_ext != ref[i].kills_ext) bad_kill++;
            }
            // the same port on the host, update by update
            uint16_t sk[SCHED_MAX]; int m = gen_schedule(idx, seed, sk);
            Lock s = init; run_schedule_slow(&s, sk, m, EVENT, R);
            FinalRec r; memset(&r, 0, sizeof r); memcpy(r.lock, &s, 520);
            for (int q = 0; q < 16; q++) r.lock[8 + 32 * q + 31] = 0;
            for (int q = 0; q < 16; q++) { r.kills_strict += (uint8_t)kill_cell_rule(&s.m[q], 0, &P); r.kills_ext += (uint8_t)kill_cell_rule(&s.m[q], 1, &P); }
            r.nsk = (uint16_t)m;
            if (memcmp(&g[i], &r, sizeof r)) { if (!bad_host) fprintf(stderr, "first mismatch with the host port at schedule %llu\n", (unsigned long long)idx); bad_host++; }
        }
        done += n;
    }
    fclose(f);
    printf("%llu schedules from index %llu, seed %llu; FNV-1a of all GPU records %016llx\n", (unsigned long long)cnt, (unsigned long long)first, (unsigned long long)seed, (unsigned long long)h);
    printf("  by kind: duck half %llu, duck random share %llu, swim-timed %llu, arbitrary %llu; %.1f bounce draws per schedule\n", (unsigned long long)types[0], (unsigned long long)types[1], (unsigned long long)types[2], (unsigned long long)types[3], (double)draws / (double)cnt);
    for (int e = 0; e < 2; e++) { printf("  kills (%s):", e ? "extended" : "strict"); for (int k = 0; k <= 16; k++) if (hist[e][k]) printf(" %d:%llu", k, (unsigned long long)hist[e][k]); printf("\n"); }
    printf("  records differing from the locksim.c reference: %llu (of them with a different kill count: %llu)\n", (unsigned long long)bad_ref, (unsigned long long)bad_kill);
    printf("  records differing from the host run of the same port: %llu\n", (unsigned long long)bad_host);
    printf(bad_ref || bad_host ? "RESULT: MISMATCH\n" : "RESULT: IDENTICAL\n");
    return bad_ref || bad_host ? 1 : 0;
}

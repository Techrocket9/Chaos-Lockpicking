// Duck-or-not frontier search for the N7Q-04Y-GSF lock on a GPU.
//
// The input is 160 choices: bounce k (update 563 + 60k) either draws one value from the lock's stream or is ducked.
// The frontier is the set of functionally distinct lock states at a bounce; one stage turns the states at bounce k into
// the states at bounce k + 1: every state gets two children (draw / duck), each child is simulated for the 60 updates
// of the interval, dropped by the stage-2 rules of locksteer.c's walk() once they apply, de-duplicated by state_key,
// and when more survive than fit, the best by score() are kept. States carry their 160-bit history, so a state that
// reaches update 10105 with enough Magikoopas in kill position prints its whole input, which is then re-simulated on
// the host with the full model (and should be checked again with the repo's own tools, see README.md).
//
// Build (PC):  nvcc -O2 -arch=sm_86 --fmad=false -o lockgpu.exe lockgpu.cu
//   lockgpu selftest <count> [seed]      compact state vs full model, stage by stage, on the GPU and on the host
//   lockgpu run key=value ...            the search; see usage() for the keys
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <unordered_set>
#include <chrono>
#include <cuda_runtime.h>
#include "lockcompact.h"
#include "schedgen.h"

__constant__ Params dP;

#define CK(x) do { cudaError_t e_ = (x); if (e_ != cudaSuccess) { fprintf(stderr, "CUDA error %s at %s:%d\n", cudaGetErrorString(e_), __FILE__, __LINE__); exit(1); } } while (0)

enum { F_PRUNE = 1, F_FIRSTPRUNE = 2, F_SAMPLE = 4, F_FINAL = 8, F_NODEDUP = 16, F_NOSTAT = 32 };
enum { C_CHILD, C_DROP_MISS, C_DROP_BAD, C_BELOW, C_DUP, C_TABFULL, C_SURV, C_KH, C_N = C_KH + 17 };
enum { U_OUT, U_SOL, U_BEST, U_KS, U_DN, U_N };
enum { NPST = 37, DUMPCAP = 1 << 18 };
struct DumpRec { CState c; uint8_t stage, ka, ks, ke; };     // a state past bounce `stage` (160: at the event), for analyze.cpp
enum { FPROWS = 5, FPBINS = 512, FPBASE = 7936, KSCAP = 65536 };   // first-final-pick histogram: after bounces 155..158 and at the event
enum { HBINS = 1 << 20 };

struct SolRec { CState c; uint8_t ka, ks, ke, pad; };

struct StageArgs {
    const CState *cur; CState *next; unsigned long long *tab; unsigned int *hist; unsigned long long *ctr; unsigned int *uc; const uint32_t *R; SolRec *sol; unsigned int *fp; unsigned long long *ks; unsigned long long *ps; DumpRec *dump;
    uint64_t tabmask, base, end;
    uint32_t stride, cap, thr_u, solcap;
    int32_t kbounce, T, until, flags, report;
};

__device__ inline int tab_insert(unsigned long long *tab, uint64_t mask, uint64_t key) {     // 1 new, 0 seen, 2 no room
    uint64_t slot = ((key * 0x9E3779B97F4A7C15ull) >> 24) & mask;
    for (int p = 0; p < 512; p++) {
        unsigned long long old = atomicCAS(&tab[slot], 0ull, (unsigned long long)key);
        if (old == 0ull) return 1;
        if (old == key) return 0;
        slot = (slot + 1) & mask;
    }
    return 2;
}

// One parent per thread: its two children through one bounce interval.
__global__ void k_stage(StageArgs A) {
    uint64_t pi = A.base + (uint64_t)(blockIdx.x * blockDim.x + threadIdx.x) * A.stride;
    if (pi >= A.end) return;
    const Params *P = &dP;
    CState par = A.cur[pi];
    if (A.flags & F_FIRSTPRUNE) { par.miss = 0; par.badm = (uint16_t)c_bad_mask(&par, P); }
    unsigned lc[C_KH] = {0}; unsigned pst[NPST] = {0};
    for (int b = 0; b < 2; b++) {
        CState c = par; int why = 0;
        if (b) c.hist[A.kbounce >> 5] |= 1u << (A.kbounce & 31);
        lc[C_CHILD]++;
        if (!c_run_stage(&c, A.T, A.until, b, A.flags & F_PRUNE, &why, A.R, P, pst)) { lc[why == 1 ? C_DROP_MISS : C_DROP_BAD]++; continue; }
        lc[C_SURV]++;
        AV v[16]; c_views(&c, v, P);
        uint64_t key = c_key(v, &c, A.until);
        if (A.flags & F_FINAL) {
            if (!(A.flags & F_NODEDUP) && tab_insert(A.tab, A.tabmask, key) == 0) { lc[C_DUP]++; continue; }
            int ks = c_kills(&c, 0), ke = c_kills(&c, 1), ka = P->KILL_EXT ? ke : ks;
            atomicAdd(&A.ctr[C_KH + ka], 1ull);
            atomicAdd(&A.fp[4 * FPBINS + (c.spare & 511)], 1u);
            { unsigned di = atomicAdd(&A.uc[U_DN], 1u); if (di < (unsigned)DUMPCAP) { DumpRec r; r.c = c; r.stage = 160; r.ka = (uint8_t)ka; r.ks = (uint8_t)ks; r.ke = (uint8_t)ke; A.dump[di] = r; } }
            if (ka >= A.report) {
                unsigned si = atomicAdd(&A.uc[U_SOL], 1u);
                if (si < A.solcap) { SolRec r; r.c = c; r.ka = (uint8_t)ka; r.ks = (uint8_t)ks; r.ke = (uint8_t)ke; r.pad = 0; A.sol[si] = r; }
            }
            atomicAdd(&A.uc[U_OUT], 1u);
            continue;
        }
        float sc = score_views(v, c.n, A.until, 0, P) + jitter_key(key, P);
        uint32_t u = f2sort(sc);
        if (A.flags & F_SAMPLE) { atomicAdd(&A.hist[u >> 12], 1u); continue; }
        if (u < A.thr_u) { lc[C_BELOW]++; continue; }
        if (!(A.flags & F_NODEDUP)) {
            int r = tab_insert(A.tab, A.tabmask, key);
            if (r == 0) { lc[C_DUP]++; continue; }
            if (r == 2) lc[C_TABFULL]++;
        }
        atomicMax(&A.uc[U_BEST], u);
        unsigned idx = atomicAdd(&A.uc[U_OUT], 1u);
        if (idx < A.cap) A.next[idx] = c;
        if (A.kbounce >= 155 && A.kbounce <= 158) {     // statistics on the states that get past the final picks
            atomicAdd(&A.fp[(A.kbounce - 155) * FPBINS + (c.spare & 511)], 1u);
            if (A.kbounce > 155 || ((key >> 24) & 63) == 0) {       // every state past bounce 156 and later; 1 in 64 of those past 155
                unsigned di = atomicAdd(&A.uc[U_DN], 1u);
                if (di < (unsigned)DUMPCAP) { DumpRec r; r.c = c; r.stage = (uint8_t)A.kbounce; r.ka = r.ks = r.ke = 0; A.dump[di] = r; }
            }
            if (A.kbounce == 155 && ((key >> 20) & 255) == 0) { unsigned i = atomicAdd(&A.uc[U_KS], 1u); if (i < (unsigned)KSCAP) A.ks[i] = key; }
        }
    }
    for (int i = 0; i < C_KH; i++) if (lc[i]) atomicAdd(&A.ctr[i], (unsigned long long)lc[i]);
    if (!(A.flags & (F_SAMPLE | F_NOSTAT))) for (int i = 0; i < NPST; i++) if (pst[i]) atomicAdd(&A.ps[i], (unsigned long long)pst[i]);
}

// ---- selftest: compact state vs full model ----
__global__ void k_selftest(uint64_t first, uint32_t count, uint64_t seed, const Lock *init563, const uint32_t *R, unsigned long long *bad) {
    uint32_t i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= count) return;
    const Params *P = &dP;
    uint64_t s = (first + i + 1) * 0x9E3779B97F4A7C15ull ^ (seed + 1) * 0xD6E8FEB86659FD93ull; if (!s) s = 1;
    sg_next(&s); sg_next(&s);
    unsigned dens = (unsigned)(sg_next(&s) >> 24) % 257;
    Lock L = *init563; CState c; c_from_lock(&c, &L, P);
    unsigned long long b_state = 0, b_key = 0, b_score = 0, b_kill = 0;
    for (int k = 0; k < NBITS; k++) {
        int T = BOUNCE0 + BOUNCE_DT * k, until = T + BOUNCE_DT < EVENT ? T + BOUNCE_DT : EVENT;
        int draw = (unsigned)(sg_next(&s) >> 24) % 256 < dens, why = 0;
        uint16_t sk1[1]; sk1[0] = (uint16_t)T;
        run_schedule(&L, sk1, draw, until, R);
        c_run_stage(&c, T, until, draw, 0, &why, R, P);
        int diff = c.n != (uint16_t)L.n;
        for (int q = 0; q < 16; q++) diff |= c.a[q] != c_pack(&L.m[q], P);
        b_state += diff;
        AV v[16]; c_views(&c, v, P);
        b_key += c_key(v, &c, until) != state_key(&L, until, until, until, 0, 0, P);
        float s1 = score_views(v, c.n, until, 0, P), s2 = score_lock(&L, P);
        b_score += !(s1 == s2) && !(s1 != s1 && s2 != s2);
    }
    int ks = 0, ke = 0;
    for (int q = 0; q < 16; q++) { ks += kill_cell_rule(&L.m[q], 0, P); ke += kill_cell_rule(&L.m[q], 1, P); }
    b_kill += ks != c_kills(&c, 0) || ke != c_kills(&c, 1);
    if (b_state) atomicAdd(&bad[0], b_state);
    if (b_key) atomicAdd(&bad[1], b_key);
    if (b_score) atomicAdd(&bad[2], b_score);
    if (b_kill) atomicAdd(&bad[3], b_kill);
    atomicAdd(&bad[4 + (ks > 16 ? 16 : ks)], 1ull);
}

static uint32_t R[NSTREAM];
static double now_s() { using namespace std::chrono; return duration<double>(steady_clock::now().time_since_epoch()).count(); }

static int selftest(uint64_t count, uint64_t seed) {
    Lock init; lock_init(&init, R); run_schedule(&init, 0, 0, BOUNCE0, R);
    uint32_t *dR; Lock *dInit; unsigned long long *dBad;
    CK(cudaMalloc(&dR, sizeof R)); CK(cudaMemcpy(dR, R, sizeof R, cudaMemcpyHostToDevice));
    CK(cudaMalloc(&dInit, sizeof init)); CK(cudaMemcpy(dInit, &init, sizeof init, cudaMemcpyHostToDevice));
    CK(cudaMalloc(&dBad, 32 * 8));
    int rc = 0;
    for (int variant = 0; variant < 3; variant++) {
        Params P; params_default(&P);
        if (variant >= 1) P.KILL_EXT = 1;
        if (variant == 2) { static const uint8_t ex[5][2] = {{58,5},{58,6},{58,7},{59,7},{59,9}}; for (int i = 0; i < 5; i++) { P.DOT[P.NDOT][0] = ex[i][0]; P.DOT[P.NDOT][1] = ex[i][1]; P.NDOT++; } P.AUTH = 20; P.SMIN = -3.4f; P.W16 = 1; P.NW = 32; P.RHO = 0.0102f; P.TGT = 8091; }
        CK(cudaMemcpyToSymbol(dP, &P, sizeof P));
        CK(cudaMemset(dBad, 0, 32 * 8));
        uint64_t done = 0; const uint32_t BATCH = 1 << 16;
        while (done < count) {
            uint32_t n = (uint32_t)(count - done < BATCH ? count - done : BATCH);
            k_selftest<<<(n + 127) / 128, 128>>>(done, n, seed, dInit, dR, dBad);
            CK(cudaGetLastError()); CK(cudaDeviceSynchronize());
            done += n;
        }
        unsigned long long bad[32]; CK(cudaMemcpy(bad, dBad, sizeof bad, cudaMemcpyDeviceToHost));
        // the same comparison on the host for a small sample
        unsigned long long hb = 0; uint64_t hn = count < 2000 ? count : 2000;
        for (uint64_t i = 0; i < hn; i++) {
            uint64_t s = (i + 1) * 0x9E3779B97F4A7C15ull ^ (seed + 1) * 0xD6E8FEB86659FD93ull; if (!s) s = 1;
            sg_next(&s); sg_next(&s);
            unsigned dens = (unsigned)(sg_next(&s) >> 24) % 257;
            Lock L = init; CState c; c_from_lock(&c, &L, &P);
            for (int k = 0; k < NBITS; k++) {
                int T = BOUNCE0 + BOUNCE_DT * k, until = T + BOUNCE_DT < EVENT ? T + BOUNCE_DT : EVENT;
                int draw = (unsigned)(sg_next(&s) >> 24) % 256 < dens, why = 0;
                uint16_t sk1[1] = {(uint16_t)T};
                run_schedule(&L, sk1, draw, until, R);
                c_run_stage(&c, T, until, draw, 0, &why, R, &P);
                int diff = c.n != (uint16_t)L.n;
                for (int q = 0; q < 16; q++) diff |= c.a[q] != c_pack(&L.m[q], &P);
                AV v[16]; c_views(&c, v, &P);
                diff |= c_key(v, &c, until) != state_key(&L, until, until, until, 0, 0, &P);
                hb += diff;
            }
        }
        printf("selftest variant %d (kill rule %s, %d cells): %llu patterns x 160 stages on the GPU: state mismatches %llu, key mismatches %llu, score mismatches %llu, kill-count mismatches %llu; host sample of %llu: %llu mismatches\n",
               variant, P.KILL_EXT ? "extended" : "strict", P.NDOT, (unsigned long long)count, bad[0], bad[1], bad[2], bad[3], (unsigned long long)hn, hb);
        printf("  strict kills of these patterns:"); for (int k = 0; k <= 16; k++) if (bad[4 + k]) printf(" %d:%llu", k, bad[4 + k]); printf("\n");
        if (bad[0] || bad[1] || bad[2] || bad[3] || hb) rc = 1;
    }
    printf(rc ? "RESULT: MISMATCH\n" : "RESULT: IDENTICAL\n");
    return rc;
}

// ---- the search ----
struct CpuDumpHeader { char magic[8]; uint32_t count, hand, node_size, duck_only; float auth, smin, tp_mid, tp_half, nw, rho, noff, tgt, w16, wk[10]; int32_t kill_ext, ndot; uint8_t dot[200][2]; };
struct CpuNode { Lock s; int32_t last, prev; float sc; uint16_t nsk, sk[200]; };
struct CpuExtra { uint64_t key; float sc; float s1[16]; uint32_t pad; };

static void usage() {
    fprintf(stderr,
        "lockgpu run key=value ...\n"
        "  n=<states>        frontier capacity (default 4000000; 92 bytes each, two buffers)\n"
        "  dump=<file>       start from a CPU beam dump (locksteer_dump, LOCK_DUMP_STATES); its parameters are adopted\n"
        "                    (without it: start from the lock's initial state at the first bounce)\n"
        "  prune=<update>    apply the stage-2 drop rules from this update on (default 9500; 0 = never)\n"
        "  auth= smin= nzpen= w16= nw= rho= tgt= tpmid= tphalf= jitter= seed=   as locksteer's arguments / LOCK_ variables\n"
        "  killext=0|1       kill rule (LOCK_KILL_EXT)      cells=58:5,58:6   extra kill cells (LOCK_EXTRA_CELLS)\n"
        "  need=15           kills needed      report=<k>   print final states with at least k kills (default need)\n"
        "  tabbits=<b>       duplicate table of 2^b keys (default: at least 2.5 x n)\n"
        "  chunk=<parents>   parents per kernel launch (default 1048576; keeps launches short on a display GPU)\n"
        "  dedup=0           switch duplicate removal off      hostcheck=1   re-run every stage on the host and compare\n"
        "  maxsol=<n>        solutions to print (default 50)   stopk=<k>     stop after bounce k\n"
        "  slack=<n>         let n more Magikoopas fail before a state is dropped (to see near misses; default 0)\n"
        "  maxbad=<n>        drop a state only when more than n Magikoopas are below smin (default: the missed-pick limit)\n"
        "  tag=<name>        append a 1-in-256 sample of the keys of states that get past bounce 155 to keys_<name>.bin\n"
        "  stopsol=1         with parts: stop after the first part that yields a confirmed solution\n"
        "  split=<k> parts=<m> [from=<p>] [to=<p>]   run to bounce k once, deal the states there into m parts by key, and\n"
        "                    finish each part on its own: m times the population through the last stretch, one part at a\n"
        "                    time. quiet=0 prints every stage of every part. A file stop.flag ends the loop after a part.\n");
}

struct Opts {
    uint64_t n = 4000000; std::string dump; int prune = 9500; int tabbits = 0; uint32_t chunk = 1 << 20; int dedup = 1, hostcheck = 0, maxsol = 50, stopk = NBITS - 1, report = -1;
    float nzpen = 0;
    int split = -1, parts = 1, from = 0, to = -1, quiet = 1, slack = 0, stopsol = 0, maxbad = -1; std::string tag;
};

static void host_children(const std::vector<CState> &cur, std::vector<CState> &nx, std::vector<uint64_t> &keys, int k, int T, int until, int flags, const Params *P, unsigned long long *kh, int dedup) {
    std::unordered_set<uint64_t> seen;
    for (size_t i = 0; i < cur.size(); i++) {
        CState par = cur[i];
        if (flags & F_FIRSTPRUNE) { par.miss = 0; par.badm = (uint16_t)c_bad_mask(&par, P); }
        for (int b = 0; b < 2; b++) {
            CState c = par; int why = 0;
            if (b) c.hist[k >> 5] |= 1u << (k & 31);
            if (!c_run_stage(&c, T, until, b, flags & F_PRUNE, &why, R, P)) continue;
            AV v[16]; c_views(&c, v, P);
            uint64_t key = c_key(v, &c, until);
            if (dedup && !seen.insert(key).second) continue;
            if (flags & F_FINAL) kh[c_kills(&c, P->KILL_EXT)]++;
            nx.push_back(c); keys.push_back(key);
        }
    }
}

static int run(int argc, char **argv) {
    Opts o; Params P; params_default(&P);
    // first pass: the dump, whose parameters come before the command line's
    for (int i = 2; i < argc; i++) if (!strncmp(argv[i], "dump=", 5)) o.dump = argv[i] + 5;
    std::vector<CState> roots; int k0 = 0;
    if (!o.dump.empty()) {
        FILE *f = fopen(o.dump.c_str(), "rb"); if (!f) { perror(o.dump.c_str()); return 1; }
        CpuDumpHeader h;
        if (fread(&h, sizeof h, 1, f) != 1 || memcmp(h.magic, "LOCKDMP1", 8) || h.node_size != sizeof(CpuNode)) { fprintf(stderr, "not a dump this build understands\n"); return 1; }
        if (!h.duck_only) { fprintf(stderr, "the dump was not made with LOCK_DUCK_ONLY=1; this program only searches duck-or-not inputs\n"); return 1; }
        if ((int)h.hand < BOUNCE0 || ((int)h.hand - BOUNCE0) % BOUNCE_DT) { fprintf(stderr, "hand-over update %u is not a bounce update (563 + 60k)\n", h.hand); return 1; }
        k0 = ((int)h.hand - BOUNCE0) / BOUNCE_DT;
        P.AUTH = h.auth; P.SMIN = h.smin; P.TP_MID = h.tp_mid; P.TP_HALF = h.tp_half; P.NW = h.nw; P.RHO = h.rho; P.NOFF = h.noff; P.TGT = h.tgt; P.W16 = h.w16;
        for (int k = 0; k < 10; k++) P.WK[k] = h.wk[k];
        P.KILL_EXT = h.kill_ext; P.NDOT = h.ndot; memcpy(P.DOT, h.dot, sizeof P.DOT);
        uint64_t badkey = 0, badsc = 0, bads1 = 0; double maxd = 0, maxd1 = 0; uint64_t exact = 0;
        for (uint32_t i = 0; i < h.count; i++) {
            CpuNode nd; CpuExtra x;
            if (fread(&nd, sizeof nd, 1, f) != 1 || fread(&x, sizeof x, 1, f) != 1) { fprintf(stderr, "dump truncated\n"); return 1; }
            if (nd.s.t != (int)h.hand) { fprintf(stderr, "state %u is at update %d, not %u\n", i, nd.s.t, h.hand); return 1; }
            badkey += state_key(&nd.s, nd.s.t, nd.last, nd.prev, 0, 0, &P) != x.key;
            float sc = score_lock(&nd.s, &P); double d = fabs((double)sc - (double)x.sc); if (d > maxd) maxd = d; badsc += d > 1e-3; exact += sc == x.sc;
            for (int q = 0; q < 16; q++) { AV v = view_of(&nd.s.m[q], &P); double d1 = fabs((double)score1x(&v, 0, &P) - (double)x.s1[q]); if (d1 > maxd1) maxd1 = d1; bads1 += d1 > 1e-4; }
            CState c; c_from_lock(&c, &nd.s, &P);
            for (int j = 0; j < nd.nsk; j++) {
                int u = nd.sk[j];
                if (u < BOUNCE0 || (u - BOUNCE0) % BOUNCE_DT) { fprintf(stderr, "state %u has a draw on update %d, which is not a bounce update\n", i, u); return 1; }
                int kb = (u - BOUNCE0) / BOUNCE_DT; c.hist[kb >> 5] |= 1u << (kb & 31);
            }
            roots.push_back(c);
        }
        fclose(f);
        printf("dump %s: %u states at update %u (bounce %d). Host port vs the CPU program's own values: key mismatches %llu; score: %llu identical, largest difference %.3g, %llu beyond 1e-3; per-Magikoopa score: largest difference %.3g, %llu beyond 1e-4\n",
               o.dump.c_str(), h.count, h.hand, k0, (unsigned long long)badkey, (unsigned long long)exact, maxd, (unsigned long long)badsc, maxd1, (unsigned long long)bads1);
        if (badkey || badsc || bads1) { fprintf(stderr, "the port disagrees with the CPU program on the dumped states; stopping\n"); return 1; }
    }
    for (int i = 2; i < argc; i++) {
        const char *a = argv[i]; const char *eq = strchr(a, '='); if (!eq) { usage(); return 2; }
        std::string key(a, eq - a); const char *v = eq + 1;
        if (key == "n") o.n = strtoull(v, 0, 0); else if (key == "dump") ; else if (key == "prune") o.prune = atoi(v);
        else if (key == "auth") P.AUTH = (float)atof(v); else if (key == "smin") P.SMIN = (float)atof(v); else if (key == "nzpen") o.nzpen = (float)atof(v);
        else if (key == "w16") P.W16 = (float)atof(v); else if (key == "nw") P.NW = (float)atof(v); else if (key == "rho") P.RHO = (float)atof(v);
        else if (key == "tgt") P.TGT = (float)atof(v); else if (key == "tpmid") P.TP_MID = (float)atof(v); else if (key == "tphalf") P.TP_HALF = (float)atof(v);
        else if (key == "jitter") P.JIT = (float)atof(v); else if (key == "seed") P.seed = strtoull(v, 0, 0); else if (key == "killext") P.KILL_EXT = atoi(v);
        else if (key == "cells") { const char *e = v; int c, r, used; while (sscanf(e, "%d:%d%n", &c, &r, &used) == 2) { P.DOT[P.NDOT][0] = (uint8_t)c; P.DOT[P.NDOT][1] = (uint8_t)r; P.NDOT++; e += used; if (*e == ',') e++; } }
        else if (key == "need") P.NEED = atoi(v); else if (key == "report") o.report = atoi(v); else if (key == "tabbits") o.tabbits = atoi(v);
        else if (key == "chunk") o.chunk = (uint32_t)strtoul(v, 0, 0); else if (key == "dedup") o.dedup = atoi(v); else if (key == "hostcheck") o.hostcheck = atoi(v);
        else if (key == "maxsol") o.maxsol = atoi(v); else if (key == "stopk") o.stopk = atoi(v);
        else if (key == "split") o.split = atoi(v); else if (key == "parts") o.parts = atoi(v); else if (key == "from") o.from = atoi(v);
        else if (key == "to") o.to = atoi(v); else if (key == "quiet") o.quiet = atoi(v);
        else if (key == "slack") o.slack = atoi(v); else if (key == "stopsol") o.stopsol = atoi(v); else if (key == "tag") o.tag = v;
        else if (key == "maxbad") o.maxbad = atoi(v);
        else { fprintf(stderr, "unknown key %s\n", key.c_str()); usage(); return 2; }
    }
    if (o.nzpen != 0) { if (!o.dump.empty()) fprintf(stderr, "note: nzpen is applied on top of the dump's table\n"); for (int k = 1; k < 10; k++) P.WK[k] -= o.nzpen; }
    if (o.report < 0) o.report = P.NEED;
    P.MAXFAIL = 16 - P.NEED + o.slack; P.MAXBAD = o.maxbad >= 0 ? o.maxbad : P.MAXFAIL;
    Lock init; lock_init(&init, R); run_schedule(&init, 0, 0, BOUNCE0, R);
    if (roots.empty()) { CState c; c_from_lock(&c, &init, &P); roots.push_back(c); k0 = 0; }
    if (roots.size() > o.n) { fprintf(stderr, "%zu starting states do not fit in n=%llu\n", roots.size(), (unsigned long long)o.n); return 1; }
    if (!o.tabbits) { o.tabbits = 16; while (((uint64_t)1 << o.tabbits) < o.n * 5 / 2) o.tabbits++; }

    printf("parameters: n=%llu prune=%d auth=%g smin=%g w16=%g nw=%g rho=%g tgt=%g tpmid=%g tphalf=%g jitter=%g seed=%llu killext=%d cells=%d need=%d\n  drop a state at more than %d missed final picks or more than %d Magikoopas below smin;  WK:", (unsigned long long)o.n, o.prune, P.AUTH, P.SMIN, P.W16, P.NW, P.RHO, P.TGT, P.TP_MID, P.TP_HALF, P.JIT, (unsigned long long)P.seed, P.KILL_EXT, P.NDOT, P.NEED, P.MAXFAIL, P.MAXBAD);
    for (int k = 0; k < 10; k++) printf(" %g", P.WK[k]); printf("\n");
    size_t fr, tot; CK(cudaMemGetInfo(&fr, &tot));
    const uint32_t SOLCAP = 1 << 16;
    uint64_t need_bytes = 2 * o.n * sizeof(CState) + ((uint64_t)8 << o.tabbits) + HBINS * 4 + SOLCAP * sizeof(SolRec);
    printf("GPU memory: %.2f GiB free of %.2f; this run needs %.2f GiB (2 x %llu states of %zu bytes, table 2^%d)\n", fr / 1073741824.0, tot / 1073741824.0, need_bytes / 1073741824.0, (unsigned long long)o.n, sizeof(CState), o.tabbits);
    if (need_bytes + (200u << 20) > fr) { fprintf(stderr, "not enough free GPU memory\n"); return 1; }

    CState *dA, *dB; unsigned long long *dTab, *dCtr; unsigned int *dHist, *dUc; uint32_t *dR; SolRec *dSol;
    CK(cudaMalloc(&dA, o.n * sizeof(CState))); CK(cudaMalloc(&dB, o.n * sizeof(CState)));
    CK(cudaMalloc(&dTab, (uint64_t)8 << o.tabbits)); CK(cudaMalloc(&dHist, HBINS * 4)); CK(cudaMalloc(&dCtr, C_N * 8)); CK(cudaMalloc(&dUc, U_N * 4));
    CK(cudaMalloc(&dR, sizeof R)); CK(cudaMalloc(&dSol, SOLCAP * sizeof(SolRec)));
    unsigned int *dFp; unsigned long long *dKs; CK(cudaMalloc(&dFp, FPROWS * FPBINS * 4)); CK(cudaMemset(dFp, 0, FPROWS * FPBINS * 4)); CK(cudaMalloc(&dKs, KSCAP * 8));
    unsigned long long *dPs; DumpRec *dDump; CK(cudaMalloc(&dPs, NPST * 8)); CK(cudaMemset(dPs, 0, NPST * 8)); CK(cudaMalloc(&dDump, (size_t)DUMPCAP * sizeof(DumpRec)));
    CK(cudaMemcpy(dR, R, sizeof R, cudaMemcpyHostToDevice)); CK(cudaMemcpyToSymbol(dP, &P, sizeof P));
    CK(cudaMemcpy(dA, roots.data(), roots.size() * sizeof(CState), cudaMemcpyHostToDevice));
    uint64_t ncur = roots.size();
    std::vector<CState> hcur; if (o.hostcheck) hcur = roots;
    std::vector<unsigned int> hist(HBINS);
    int pruning = 0, hostbad = 0; double t0 = now_s(), comp = 1.0;
    unsigned long long tot_children = 0, tot_kept = 0, kh[17] = {0}; unsigned nsol = 0;
    const char *HEADER = "bounce update    parents   children  drop:miss   drop:bad  below cut duplicates       kept  best score  cut score  seconds\n";
    bool verbose = true; std::string summ;
    auto run_stages = [&](int kfrom, int kto) {
    for (int k = kfrom; k <= kto && k < NBITS && ncur; k++) {
        int T = BOUNCE0 + BOUNCE_DT * k, until = T + BOUNCE_DT < EVENT ? T + BOUNCE_DT : EVENT, final = until == EVENT;
        int flags = (o.dedup ? 0 : F_NODEDUP) | (final ? F_FINAL : 0);
        if (o.prune && T >= o.prune) { flags |= F_PRUNE; if (!pruning) { flags |= F_FIRSTPRUNE; pruning = 1; } }
        double ts = now_s();
        StageArgs A; memset(&A, 0, sizeof A);
        A.cur = dA; A.next = dB; A.tab = dTab; A.hist = dHist; A.ctr = dCtr; A.uc = dUc; A.R = dR; A.sol = dSol; A.fp = dFp; A.ks = dKs; A.ps = dPs; A.dump = dDump;
        A.tabmask = ((uint64_t)1 << o.tabbits) - 1; A.cap = (uint32_t)o.n; A.solcap = SOLCAP; A.kbounce = k; A.T = T; A.until = until; A.report = o.report;
        auto pass = [&](int fl, uint32_t stride, uint32_t thr_u) {
            A.flags = fl; A.stride = stride; A.thr_u = thr_u;
            for (uint64_t base = 0; base < ncur; base += (uint64_t)o.chunk * stride) {
                uint64_t end = base + (uint64_t)o.chunk * stride; if (end > ncur) end = ncur;
                A.base = base; A.end = end;
                uint32_t nth = (uint32_t)((end - base + stride - 1) / stride);
                k_stage<<<(nth + 127) / 128, 128>>>(A);
                CK(cudaGetLastError()); CK(cudaDeviceSynchronize());
            }
        };
        uint32_t thr_u = 0; uint32_t stride = 1; unsigned long long ctr[C_N]; unsigned int uc[U_N];
        auto choose_cut = [&](double target) {     // target: how many children (in sample units x stride) to keep
            double cum = 0; uint32_t bin = 0;
            for (int b = HBINS - 1; b >= 0; b--) { cum += (double)hist[b] * stride; if (cum >= target) { bin = cum * comp <= 0.99 * (double)o.n ? (uint32_t)b : (uint32_t)b + 1; break; } }
            return bin << 12;
        };
        double est = 0;
        if (!final && 2 * ncur > (uint64_t)(0.85 * (double)o.n)) {      // the children may not fit: sample their scores
            stride = (uint32_t)(ncur >> 17); if (stride < 1) stride = 1;
            CK(cudaMemset(dHist, 0, HBINS * 4)); CK(cudaMemset(dCtr, 0, C_N * 8)); CK(cudaMemset(dUc, 0, U_N * 4));
            pass(flags | F_SAMPLE, stride, 0);
            CK(cudaMemcpy(hist.data(), dHist, HBINS * 4, cudaMemcpyDeviceToHost)); CK(cudaMemcpy(ctr, dCtr, sizeof ctr, cudaMemcpyDeviceToHost));
            est = (double)ctr[C_SURV] * stride;
            if (est * comp > 0.85 * (double)o.n) thr_u = choose_cut(0.95 * (double)o.n / comp);
        }
        for (int attempt = 0; ; attempt++) {
            CK(cudaMemset(dCtr, 0, C_N * 8)); CK(cudaMemset(dUc, 0, U_N * 4));
            if (o.dedup) CK(cudaMemset(dTab, 0, (uint64_t)8 << o.tabbits));
            pass(flags | (attempt ? F_NOSTAT : 0), 1, thr_u);
            CK(cudaMemcpy(ctr, dCtr, sizeof ctr, cudaMemcpyDeviceToHost)); CK(cudaMemcpy(uc, dUc, sizeof uc, cudaMemcpyDeviceToHost));
            if (final || uc[U_OUT] <= o.n) break;
            if (attempt >= 3 || stride == 0) { fprintf(stderr, "bounce %d: %u children above the cut, %llu fit; the rest are lost\n", k, uc[U_OUT], (unsigned long long)o.n); break; }
            // more than fit: sample if we have not, and cut lower
            if (est == 0) {
                stride = (uint32_t)(ncur >> 17); if (stride < 1) stride = 1;
                CK(cudaMemset(dHist, 0, HBINS * 4)); CK(cudaMemset(dCtr, 0, C_N * 8)); CK(cudaMemset(dUc, 0, U_N * 4));
                pass(flags | F_SAMPLE, stride, 0);
                CK(cudaMemcpy(hist.data(), dHist, HBINS * 4, cudaMemcpyDeviceToHost)); CK(cudaMemcpy(ctr, dCtr, sizeof ctr, cudaMemcpyDeviceToHost));
                est = (double)ctr[C_SURV] * stride;
            }
            thr_u = choose_cut((0.90 - 0.1 * attempt) * (double)o.n / comp * (thr_u ? (double)o.n / (double)uc[U_OUT] : 1.0));
        }
        uint64_t kept = uc[U_OUT] < o.n ? uc[U_OUT] : o.n;
        if (k >= 155 && !o.tag.empty() && uc[U_DN]) {
            unsigned nd = uc[U_DN] < (unsigned)DUMPCAP ? uc[U_DN] : (unsigned)DUMPCAP; std::vector<DumpRec> dr(nd);
            CK(cudaMemcpy(dr.data(), dDump, nd * sizeof(DumpRec), cudaMemcpyDeviceToHost));
            FILE *df = fopen(("states_" + o.tag + ".bin").c_str(), "ab"); if (df) { fwrite(dr.data(), sizeof(DumpRec), nd, df); fclose(df); }
        }
        if (k == 155 && !o.tag.empty() && uc[U_KS]) {
            unsigned nk = uc[U_KS] < (unsigned)KSCAP ? uc[U_KS] : (unsigned)KSCAP; std::vector<unsigned long long> ks(nk);
            CK(cudaMemcpy(ks.data(), dKs, nk * 8, cudaMemcpyDeviceToHost));
            FILE *kf = fopen(("keys_" + o.tag + ".bin").c_str(), "ab"); if (kf) { fwrite(ks.data(), 8, nk, kf); fclose(kf); }
        }
        if (thr_u && !final) {      // how much of what the sample promised above the cut was written (duplicates shrink it)
            double above = 0; for (int b = HBINS - 1; b >= (int)(thr_u >> 12); b--) above += (double)hist[b] * stride;
            if (above > 0) { double r = (double)uc[U_OUT] / above; comp = 0.5 * comp + 0.5 * (r < 0.25 ? 0.25 : r > 1.0 ? 1.0 : r); }
        }
        tot_children += ctr[C_CHILD]; tot_kept += kept;
        if (!verbose) { if (k >= 149) { char b[96]; if (ctr[C_BELOW] || uc[U_OUT] > o.n) snprintf(b, sizeof b, " %d:%llu(cut %llu)", k, (unsigned long long)kept, ctr[C_BELOW] + (uc[U_OUT] > o.n ? uc[U_OUT] - o.n : 0)); else snprintf(b, sizeof b, " %d:%llu", k, (unsigned long long)(final ? uc[U_OUT] : kept)); summ += b; } }
        else printf("%6d %6d %10llu %10llu %10llu %10llu %10llu %10llu %10llu %11.3f %10.3f %8.1f\n", k, T, (unsigned long long)ncur, ctr[C_CHILD], ctr[C_DROP_MISS], ctr[C_DROP_BAD], ctr[C_BELOW], ctr[C_DUP],
               (unsigned long long)kept, final ? 0.0 : sort2f(uc[U_BEST]), thr_u ? sort2f(thr_u) : 0.0, now_s() - ts);
        if (ctr[C_TABFULL]) printf("       (duplicate table full for %llu children; they were kept unchecked)\n", ctr[C_TABFULL]);
        fflush(stdout);
        if (final) { for (int q = 0; q <= 16; q++) kh[q] = ctr[C_KH + q]; nsol = uc[U_SOL]; }
        if (o.hostcheck) {
            std::vector<CState> hn; std::vector<uint64_t> hk; unsigned long long hkh[17] = {0};
            host_children(hcur, hn, hk, k, T, until, flags, &P, hkh, o.dedup);
            std::sort(hk.begin(), hk.end());
            int ok = 1;
            if (final) { for (int q = 0; q <= 16; q++) ok &= hkh[q] == kh[q]; ok &= hn.size() == uc[U_OUT]; }
            else {
                std::vector<CState> g(kept); CK(cudaMemcpy(g.data(), dB, kept * sizeof(CState), cudaMemcpyDeviceToHost));
                std::vector<uint64_t> gk(kept);
                for (size_t i = 0; i < kept; i++) { AV v[16]; c_views(&g[i], v, &P); gk[i] = c_key(v, &g[i], until); }
                std::sort(gk.begin(), gk.end());
                ok = thr_u == 0 && gk == hk;
            }
            printf("       host check: %zu distinct children on the host, %s\n", hn.size(), ok ? "same set of keys as the GPU" : thr_u ? "not comparable (the GPU cut by score)" : "DIFFERENT from the GPU");
            if (!ok && !thr_u) hostbad++;
            hcur.swap(hn);
        }
        if (!final) { CState *t = dA; dA = dB; dB = t; ncur = kept; }
        else ncur = uc[U_OUT];
    }
    };
    unsigned wrong = 0, all_sol = 0, good_sol = 0; unsigned long long all_kh[17] = {0};
    auto report = [&]() {      // rebuild each reported input and run it again on the host with the full model, update by update
        unsigned got = nsol < SOLCAP ? nsol : SOLCAP;
        std::vector<SolRec> sol(got); if (got) CK(cudaMemcpy(sol.data(), dSol, got * sizeof(SolRec), cudaMemcpyDeviceToHost));
        std::sort(sol.begin(), sol.end(), [](const SolRec &a, const SolRec &b) { return a.ka != b.ka ? a.ka > b.ka : a.ks > b.ks; });
        for (unsigned i = 0; i < got; i++) {
            uint16_t sk[NBITS]; int n = 0;
            for (int kb = 0; kb < NBITS; kb++) if (sol[i].c.hist[kb >> 5] >> (kb & 31) & 1) sk[n++] = (uint16_t)(BOUNCE0 + BOUNCE_DT * kb);
            Lock s; lock_init(&s, R); run_schedule_slow(&s, sk, n, EVENT, R);
            int ks = 0, ke = 0; for (int q = 0; q < 16; q++) { ks += kill_cell_rule(&s.m[q], 0, &P); ke += kill_cell_rule(&s.m[q], 1, &P); }
            int ok = ks == sol[i].ks && ke == sol[i].ke; if (!ok) wrong++;
            if (ok && (P.KILL_EXT ? ke : ks) >= P.NEED) good_sol++;
            if ((int)(all_sol + i) < o.maxsol || !ok || sol[i].ka >= P.NEED) {
                int due1 = 0; for (int q = 0; q < 16; q++) due1 += kill_cell_rule(&s.m[q], P.KILL_EXT, &P) && s.m[q].phase == PREPICK && s.m[q].next == EVENT + 1;
                printf("%s kills=%d (strict rule %d, extended rule %d) host re-simulation: strict %d, extended %d%s; killed with a pick due on update %d (not seen in the game): %d\n", sol[i].ka >= P.NEED ? "SOLUTION" : "NEAR", sol[i].ka, sol[i].ks, sol[i].ke, ks, ke, ok ? "" : "  MISMATCH", EVENT + 1, due1);
                printf("  DRAWS %d:", n); for (int j = 0; j < n; j++) printf(" %d", sk[j]); printf("\n");
                printf("  DUCKS (1 = duck, bounce 0 first; the argument of `locksim state`): "); for (int kb = 0; kb < NBITS; kb++) putchar((sol[i].c.hist[kb >> 5] >> (kb & 31) & 1) ? '0' : '1'); printf("\n");
            }
        }
        all_sol += got; for (int q = 0; q <= 16; q++) all_kh[q] += kh[q];
        fflush(stdout);
    };
    auto print_fp = [&]() {    // where the first final pick started (stream index), for the states that got this far, all parts so far
        std::vector<unsigned int> fp(FPROWS * FPBINS); CK(cudaMemcpy(fp.data(), dFp, fp.size() * 4, cudaMemcpyDeviceToHost));
        static const char *row[FPROWS] = {"after bounce 155", "after bounce 156", "after bounce 157", "after bounce 158", "at the event"};
        for (int r = 0; r < FPROWS; r++) {
            unsigned long long tot = 0; for (int b = 0; b < FPBINS; b++) tot += fp[r * FPBINS + b];
            if (!tot) continue;
            printf("FIRSTPICK %s (%llu states) index:count", row[r], tot);
            for (int b = 0; b < FPBINS; b++) { unsigned c = fp[r * FPBINS + b]; if (c && (r > 0 || (double)c >= 0.002 * (double)tot)) printf(" %d:%u", b ? FPBASE + b : 0, c); }
            printf("\n");
        }
        unsigned long long ps[NPST]; CK(cudaMemcpy(ps, dPs, sizeof ps, cudaMemcpyDeviceToHost));
        unsigned long long hits = 0, all = 0; for (int q = 0; q < 17; q++) { hits += ps[2 * q + 1]; all += ps[2 * q] + ps[2 * q + 1]; }
        if (all) {
            printf("FINALPICKS over every branch simulated, by order on the branch, hits/picks:");
            for (int q = 0; q < 17; q++) if (ps[2 * q] + ps[2 * q + 1]) printf(" %d:%llu/%llu", q + 1, ps[2 * q + 1], ps[2 * q] + ps[2 * q + 1]);
            printf("; all %llu/%llu = %.4f; left of the grid %llu, bad or late landings %llu, late picks %llu\n", hits, all, (double)hits / (double)all, ps[34], ps[35], ps[36]);
        }
        fflush(stdout);
    };
    printf("%s", HEADER);
    if (o.split >= 0) {
        run_stages(k0, o.split - 1);
        std::vector<CState> saved(ncur); CK(cudaMemcpy(saved.data(), dA, ncur * sizeof(CState), cudaMemcpyDeviceToHost));
        int Tsplit = BOUNCE0 + BOUNCE_DT * o.split, pruning0 = pruning; if (o.to < 0 || o.to > o.parts) o.to = o.parts;
        std::vector<uint16_t> partof(saved.size());
        for (size_t i = 0; i < saved.size(); i++) { AV v[16]; c_views(&saved[i], v, &P); partof[i] = (uint16_t)((c_key(v, &saved[i], Tsplit) >> 11) % (uint64_t)o.parts); }
        printf("split at bounce %d (update %d): %zu states dealt into %d parts; running parts %d..%d (%.0f s so far)\n", o.split, Tsplit, saved.size(), o.parts, o.from, o.to - 1, now_s() - t0); fflush(stdout);
        verbose = !o.quiet;
        std::vector<CState> sub;
        for (int p = o.from; p < o.to; p++) {
            sub.clear(); for (size_t i = 0; i < saved.size(); i++) if (partof[i] == p) sub.push_back(saved[i]);
            if (sub.empty()) continue;
            CK(cudaMemcpy(dA, sub.data(), sub.size() * sizeof(CState), cudaMemcpyHostToDevice));
            ncur = sub.size(); pruning = pruning0; comp = 1.0; nsol = 0; for (int q = 0; q <= 16; q++) kh[q] = 0; summ.clear();
            double tp = now_s(); unsigned long long c0 = tot_children;
            run_stages(o.split, o.stopk);
            printf("PART %d/%d: %zu states; kept by bounce:%s; at the event by kills:", p, o.parts, sub.size(), summ.c_str());
            for (int q = 0; q <= 16; q++) if (kh[q]) printf(" %d:%llu", q, kh[q]);
            printf("; reported %u; %.2fe6 children, %.1f s\n", nsol, (tot_children - c0) / 1e6, now_s() - tp);
            report();
            if ((p - o.from) % 16 == 15) print_fp();
            if (o.stopsol && good_sol) { printf("stopping after part %d: %u solution(s) confirmed by the host re-simulation\n", p, good_sol); break; }
            FILE *sf = fopen("stop.flag", "rb"); if (sf) { fclose(sf); printf("stop.flag found after part %d\n", p); break; }
        }
        for (int q = 0; q <= 16; q++) kh[q] = all_kh[q];
    } else { run_stages(k0, o.stopk); }
    print_fp();
    double secs = now_s() - t0;
    printf("done: %llu children simulated, %llu states kept over all bounces, %.1f s (%.2f million children per second)\n", tot_children, tot_kept, secs, tot_children / secs / 1e6);
    printf("distinct states at update %d by Magikoopas in kill position (%s rule):", EVENT, P.KILL_EXT ? "extended" : "strict");
    for (int q = 0; q <= 16; q++) if (kh[q]) printf(" %d:%llu", q, kh[q]); printf("\n");
    if (o.hostcheck) printf("host check: %s\n", hostbad ? "FAILED" : "every stage matched");
    if (o.split < 0) report();
    printf("final states with at least %d kills: %u; host re-simulation disagreed for %u\n", o.report, all_sol, wrong);
    return wrong || hostbad ? 1 : 0;
}

int main(int argc, char **argv) {
    if (sizeof(Lock) != 520 || sizeof(CState) != 92 || sizeof(CpuNode) != 936 || sizeof(CpuDumpHeader) != 508 || sizeof(CpuExtra) != 80 || sizeof(DumpRec) != 96) { fprintf(stderr, "unexpected struct size\n"); return 1; }
    init_stream(R);
    if (argc >= 3 && !strcmp(argv[1], "selftest")) return selftest(strtoull(argv[2], 0, 0), argc > 3 ? strtoull(argv[3], 0, 0) : 1);
    if (argc >= 2 && !strcmp(argv[1], "run")) return run(argc, argv);
    usage(); return 2;
}

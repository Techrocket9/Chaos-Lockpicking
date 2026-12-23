// Search block choices for 3V8-C74-BMF with the chamber model, on the GPU (nvcc) or the CPU (any C++ compiler).
//
//   nvcc -O2 -arch=sm_86 --fmad=false -o chsearch.exe chsearch.cu                 (PC; pc/env.cmd first)
//   clang++ -O2 -ffp-contract=off -x c++ -o chsearch_cpu chsearch.cu              (CPU; add -DCH_STUB for the placeholder)
//
//   chsearch run [key=value ...]      random inputs, forever or n= of them
//       enum=K       every input with exactly K blocks, each once, in a fixed order (the K-subsets of the 38 blocks
//                    by index); first= the index to start at (to resume, or to give each process its own slice), n= how
//                    many (default: to the end). Random inputs repeat the small ones many times over: of a run at
//                    dens=3 only about a quarter of the trials are inputs not tried before.
//       perm=1       with enum=: go through the K-block inputs in a scrambled order instead of by index, so that any
//                    part of a run is a fair sample of them (by index, the first part of a run has no high blocks);
//                    first= and n= then count positions in that order. K up to 11 (C(38, K) must stay below the multiplier 2654435761).
//       perm=2       the same idea in groups: the groups of 32 neighbouring indices are scrambled, the 32 inputs inside
//                    a group stay together (they differ only in their lowest blocks). A warp then runs 32 similar
//                    trials, which the GPU does much faster than 32 unrelated ones, and a run is still a fair sample
//                    group by group. Positions run to the next multiple of 32 above C(38, K); any K. Its positions are
//                    not perm=1's: do not mix the two orders within one K.
//       split=S      with enum=K perm=2: only the inputs with exactly S springs (and K - S P-switches), C(19, S) x
//                    C(19, K - S) of them, in their own scrambled order (groups of 32 that share their P-switches
//                    and differ in their lowest springs); first= and n= count positions of that split. Used to run
//                    the P-switch-heavy splits of a block count first: results with few springs are somewhat
//                    likelier to be good (README, 2026-11-16). All splits S = 0..K together are enum=K once.
//       seed=1       stream of random inputs (same seed, same inputs, GPU or CPU); not used with enum=
//       dens=2       each block is chosen with chance 1/2^dens (1: 19 blocks on average, 2: 9.5, 3: 4.75); dens=0 mixes 1..4
//       batch=1048576  trials per kernel launch (CPU: per progress line). On the GPU a launch's blocks run in waves of as
//                    many as fit on the card at once: 160 blocks of 128 threads = 20,480 trials on the RTX 3080 Ti
//                    (255 registers a thread: two blocks an SM, 80 SMs). A launch lasts as long as its last wave, so
//                    make batch (plus side=) a whole number of waves: 61,440 runs 9% faster than 65,536 (which ends
//                    every launch with a wave one fifth full; measured 2026-11-26, speed round 6). 3 waves is as
//                    good as more (40,960: 978 a second, 61,440: 983); less than a wave is slower per trial.
//       n=0          stop after this many trials (0: until stop.flag appears in the working folder)
//       report=11    print every input that frees at least this many lit tiles with all five Bob-ombs dead
//       report4=12   also print (as NEAR4) every input with four Bob-ombs dead by the model's last update that frees at
//                    least this many lit tiles: a death after the P-switch fires counts for the lock too, and the
//                    model does not run that far yet, so such an input may be better than it looks (14: off)
//       dlog=FILE    append "D <mask> <result word>" to FILE for every input with four or five dead (about 1% of
//                    inputs): the raw material for asking which blocks make near misses likelier
//       step=256     updates per kernel launch (GPU)
//       dump=0       also print the first N inputs with their result words (to compare two builds)
//       mode=1       (GPU) 1: each launch copies the trial into the thread's local memory (interleaved across a warp, so
//                    a warp's accesses coalesce; 2.4x faster than 0, the trial worked on in the global array); 2, 3:
//                    experiments, a refilled pool of slots (global / local), results only at the end
//       tpb=128      (GPU) threads per block;  uni=1: measurement only, every thread of a warp runs the warp's first
//                    input (results are not those of the inputs printed)
//       states=15    a trial that makes a loose coin (or squashes a Bob-omb straight down) uses the game's gameplay
//                    random generator. Its state when the chamber starts depends on how Mario got there: the
//                    generator is drawn once for every update he walks, a block hit costs eight walking updates
//                    and adds four draws (played runs, 2026-11-17). On the plain route (hold right, hold left,
//                    jump under the chosen blocks without stopping) an input with n blocks starts the chamber at
//                    state k = 152 - 4 n, counted in draws from the model's CH_RNG0 = the trial server's name@k (0 for
//                    the all-hit boot itself). (Until 2026-11-23 this was 46 - 4 n: that is the generator's place at
//                    the fork relative to CH_RNG0, but CH_RNG0 is the trial server's state 106 draws after its fork:
//                    105 draws of the actors made from 2,258 to 2,314 and one when Mario lands on 2,329. Played runs
//                    of 12 to 15 blocks put the first coin draw at 152 - 4 n in every one of 262 runs: acc15.)
//                    Every trial is run from that state. The ones that would be printed (WIN, NEAR, NEAR4)
//                    and used the generator are then run again from this many later states (k + 1, 2, 3, 5, 8, ..
//                    987: Mario walking that many updates more) and the line says in how many the result word is
//                    the same ("rng same 15/15") and in how many of all the states it is a win. 0: no second runs.
//       rr5=8 rr4=9  the same second runs, without a line of their own, for every trial that used the generator and has
//                    five counted with at least rr5 lit tiles or four counted with at least rr4 (owner, 2026-11-17: more
//                    generator states only for likely candidates): a win from one of the later states prints RNGWIN
//       kbase=1      1: start from the plain route's state as above; 0: from the trial server's state (k = 0)
//       side=0       (GPU) S > 0: the second runs of a batch's candidates (states=, rr5=, rr4=) ride in the next batch's
//                    launches, in up to S slots behind its trials, instead of taking fourteen launches of their own
//                    (255 trials alone take 4.8 s, as long as 4,700 trials inside a full batch). The batch's lines
//                    from its second runs on (those candidates, PROGRESS .. NEXT) are printed when the next batch's
//                    launches end, before that batch's TIME line: the same lines in the same order, one batch later
//                    (PROGRESS's rate reads low on a run's first batches for that reason). A batch with more than
//                    S / states second runs, the last batch, and a batch that finds stop.flag run theirs at once, as
//                    with side=0; a stop.flag that appears while the next batch runs is obeyed after that batch.
//                    Choose batch + S as a whole number of waves (see batch=): batch=60928 side=512 is 61,440.
//                    Measured 2026-11-27 against batch=65536 without side=: +14.6% at 8 blocks, +16.8% at 10 blocks
//                    split 4, +16.9% at 12 blocks split 3 (whole cost of a batch, second runs included). The CPU
//                    build takes the key and ignores it.
//       sort=0       (GPU, mode=1; an experiment that did not pay: 2% slower, 2026-11-27) 1: before every launch the
//                    trials are dealt to the threads sorted by the order in which each will update its items and
//                    carriers in its next update; 2: also by the items' states. Results are the same. The lanes of a
//                    warp update 10.8 different actors at the same place of the order on average (uni=1, all lanes
//                    alike, is 2.7 times faster), and sorting by the order does not change that: the orders are
//                    close to unique per trial and drift within a launch.
//       stack=0      (GPU) bytes of stack per thread to ask for (0: leave the driver's choice); the line "GPU stack per
//                    thread" says what is in force
//       live=0       (GPU, mode=1, 2026-12-11) 1: before every launch the trials not yet over (their own end, a give-up,
//                    or the early stop below) are dealt to the first threads in their order (through sort='s idx[]
//                    machinery, k_done + k_step_idx), so a launch has only as many threads as there are trials still
//                    running, and a batch's launches end once none is. Results are the same; it pays with the early
//                    stop, which ends about a third of the trials long before the end. sort= takes precedence.
//       work=0       (FAKE_GPU only, measurement) 1: a WORK line per batch: the launches' threads, the warps (of 32, in the
//                    order dealt) that hold a trial still running, the trial-updates run, and the waves of 160 blocks
//   The early stop (2026-12-11; chamber.h CH_HOPELESS, off unless built with -DCH_HOPELESS=1): a trial ends as soon
//                    as, before the flip and while no loose coin exists, its unfreed lit tiles need more explosions
//                    than it has Bob-ombs left to count (it cannot win from any generator state). Its word has bit 20;
//                    it is counted on a STOPPED line per batch and otherwise skipped like a give-up (no NEAR line, no
//                    dlog= line, no second runs, not in PROGRESS / HIST). It can never be a WIN, RNGWIN or NEAR4
//                    (README, 2026-12-11 "The early stop").
//   Every line also gets a TIME line per batch (wall clock, trials a second).
//   chsearch one <mask hex>[@k] [...] the result word of given inputs (CPU path, for checking against the game); @k: the
//                    gameplay generator k draws from the trial server's state (name@k there; k may be negative);
//                    without @k: the plain route's state for that input, 152 - 4 n
//
// An input is a 38-bit mask: springs for tile x 4..22 in bits 0..18, P-switches in bits 19..37 (as search.py's names).
// A result word: bits 0..12 the lit tiles freed, bits 13..15 Bob-ombs dead by update 4,930, bit 16 the model gave up,
// bit 17 (added here, not by the model) the trial used the gameplay random generator; bit 18 (model, CH_LATE) the
// count or the tiles include a death after the flip, for which Mario has to wait in the chamber (lines end "LATE");
// bit 19 the late part gave up (the word is the one at the flip); bit 20 (CH_HOPELESS builds only) the trial was stopped
// early as hopeless (the word is the one at the stop).
// WIN lines (all 13 freed, 5 dead) are candidates: confirm each in the game (oracle.py / batch.py).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <ctime>
#include <chrono>
#include <algorithm>
#include <stdint.h>
#include <math.h>
// -DFAKE_GPU (any C++ compiler, test only): the GPU build's driver path with the kernels run on the CPU, thread by
// thread, so that the driver's bookkeeping (batches, second runs, side=) can be checked without a GPU.
#if defined(__CUDACC__) || defined(FAKE_GPU)
#define GPU_PATH 1
#endif
#if defined(FAKE_GPU) && !defined(__CUDACC__)
struct FakeIdx { unsigned x; }; static FakeIdx blockIdx, blockDim, threadIdx;
#define __global__ static
#define LAUNCH(kern, nb, nt, ...) do { blockDim.x = (unsigned)(nt); for (unsigned b_ = 0; b_ < (unsigned)(nb); b_++) for (unsigned t_ = 0; t_ < (unsigned)(nt); t_++) { blockIdx.x = b_; threadIdx.x = t_; kern(__VA_ARGS__); } } while (0)
typedef int cudaError_t; enum { cudaSuccess = 0, cudaMemcpyHostToDevice = 1, cudaMemcpyDeviceToHost = 2, cudaLimitStackSize = 0 };
struct cudaDeviceProp { char name[32]; };
template <class T> static cudaError_t cudaMalloc(T **p, size_t n) { *p = (T *)malloc(n ? n : 1); return *p ? 0 : 1; }
static cudaError_t cudaMemcpy(void *d, const void *s, size_t n, int) { memcpy(d, s, n); return 0; }
static cudaError_t cudaDeviceSynchronize() { return 0; }
static cudaError_t cudaDeviceSetLimit(int, size_t) { return 0; }
static cudaError_t cudaDeviceGetLimit(size_t *v, int) { *v = 0; return 0; }
static cudaError_t cudaGetDeviceProperties(cudaDeviceProp *p, int) { strcpy(p->name, "FAKE_GPU (CPU)"); return 0; }
static const char *cudaGetErrorString(cudaError_t) { return "fake"; }
template <class T, class U> static T atomicAdd(T *p, U v) { T o = *p; *p = (T)(o + v); return o; }
template <class T, class U> static T atomicSub(T *p, U v) { T o = *p; *p = (T)(o - v); return o; }
#endif
#ifdef __CUDACC__
#define LAUNCH(kern, nb, nt, ...) kern<<<(nb), (nt)>>>(__VA_ARGS__)
#include <cuda_runtime.h>
// The model's headers are plain C: "static inline" functions and file-scope "static const" tables. For the device
// every function has to be __device__ and every table a __device__ variable, so in this build the model exists on
// the device only (the "one" command is CPU-build only). The system headers the model includes are already in above,
// so these macros touch nothing else.
#define CH_FN __device__ static inline
#ifdef NOINL_CAST
#define SOLID_NOINL_CAST __noinline__
#endif
#ifdef NOINL_QUERY
#define SOLID_NOINL_QUERY __noinline__
#endif
#define inline __device__ inline
#define static static __device__
#endif
#ifndef SOLID_HOT
#define SOLID_HOT 1         /* (speed only) solid.h reads the shapes' cells as ch_shapes computed them */
#endif
#ifndef SOLID_SKIP_SELF
#define SOLID_SKIP_SELF 1   /* (speed only) solid.h skips the mover's own shapes, so chamber.h keeps one list a frame */
#endif
#ifdef CH_STUB
#include "chamber_stub.h"
#else
#include "chamber.h"
#endif
#ifdef __CUDACC__
#undef inline
#undef static
#endif
#ifdef __CUDACC__
#define HD __host__ __device__ static inline
#else
#define HD static inline
#endif
HD uint64_t mix64(uint64_t z) { z += 0x9E3779B97F4A7C15ull; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return z ^ (z >> 31); }
HD uint64_t input_of(uint64_t seed, uint64_t idx, int dens) {
    uint64_t h = mix64(seed * 0x100000001B3ull + idx), m = h;
    int d = dens ? dens : 1 + (int)(mix64(h ^ 0xD1B54A32D192ED03ull) & 3);
    for (int k = 1; k < d; k++) { h = mix64(h); m &= h; }
    return m & ((1ull << 38) - 1);
}
HD uint64_t binom(int c, int k) { if (k < 0 || k > c) return 0; uint64_t r = 1; for (int j = 1; j <= k; j++) r = r * (uint64_t)(c - k + j) / (uint64_t)j; return r; }
// the idx-th K-subset of 38 bits (combinatorial number system: idx = sum of C(c_i, i) over the chosen bits c_1 < .. < c_K)
HD uint64_t input_enum(uint64_t idx, int k) {
    uint64_t m = 0;
    for (int c = 37; c >= 0 && k > 0; c--) { uint64_t b = binom(c, k); if (b <= idx) { m |= 1ull << c; idx -= b; k--; } }
    return m;
}
// enumk: -1 random inputs; K the K-block inputs by index; 100 + K the same inputs in a scrambled order (perm=1):
// position i is index i * P mod C(38, K), P a prime above every C(38, K) used, so each input still comes once.
// the idx-th k-subset of nb bits (as input_enum, for one row of 19 blocks)
HD uint64_t enum_bits(uint64_t idx, int k, int nb) {
    uint64_t m = 0;
    for (int c = nb - 1; c >= 0 && k > 0; c--) { uint64_t b = binom(c, k); if (b <= idx) { m |= 1ull << c; idx -= b; k--; } }
    return m;
}
// enumk 1000 + 32 K + S: the K-block inputs with S springs (split=S), scrambled in groups of 32
HD uint64_t input_at(uint64_t seed, uint64_t idx, int dens, int enumk) {
    if (enumk >= 1000) {
        int k = (enumk - 1000) / 32, sp = (enumk - 1000) % 32; uint64_t cs = binom(19, sp), N = cs * binom(19, k - sp), nb = (N + 31) >> 5;
        uint64_t i = ((((idx >> 5) % nb) * 2654435761ull % nb) << 5) | (idx & 31); if (i >= N) i = N - 1;
        return enum_bits(i % cs, sp, 19) | enum_bits(i / cs, k - sp, 19) << 19;
    }
    if (enumk >= 200) {   // perm=2: scrambled in groups of 32 neighbouring indices, so that a warp's 32 trials share most blocks
        int k = enumk - 200; uint64_t N = binom(38, k), nb = (N + 31) >> 5;
        uint64_t i = ((((idx >> 5) % nb) * 2654435761ull % nb) << 5) | (idx & 31);
        return input_enum(i < N ? i : N - 1, k);      // (the last group may run past the end: those positions repeat the last input)
    }
    if (enumk >= 100) { uint64_t N = binom(38, enumk - 100); return input_enum((idx % N) * 2654435761ull % N, enumk - 100); }
    return enumk >= 0 ? input_enum(idx, enumk) : input_of(seed, idx, dens);
}
HD int popc13(uint32_t v) { int n = 0; for (int i = 0; i < 13; i++) n += v >> i & 1; return n; }
#define RES_RNG 0x20000u
#ifdef __CUDACC__
#define DV __device__ static inline
#else
#define DV static inline
#endif
// the result word of a trial begun from generator state k, with bit 17: the generator has moved
DV void rng_at(int k, uint32_t *s);
DV uint32_t res_word(const Trial *T, int k) {
    uint32_t r = trial_result(T);
#ifndef CH_STUB
    uint32_t r0[4]; rng_at(k, r0); for (int i = 0; i < 4; i++) if (T->rng[i] != r0[i]) r |= RES_RNG;
#endif
    return r;
}
// the gameplay generator (sead::Random, xorshift128) one draw on, and one draw back
DV void rng_fwd(uint32_t *s) { uint32_t t = s[0] ^ (s[0] << 11); s[0] = s[1]; s[1] = s[2]; s[2] = s[3]; s[3] = s[3] ^ (s[3] >> 19) ^ t ^ (t >> 8); }
DV void rng_back(uint32_t *s) {
    uint32_t w = s[2], tt = s[3] ^ w ^ (w >> 19), t = tt, x;       // tt = t ^ (t >> 8)
    t = tt ^ (t >> 8); t = tt ^ (t >> 8); t = tt ^ (t >> 8); t = tt ^ (t >> 8);
    x = t; x = t ^ (x << 11); x = t ^ (x << 11); x = t ^ (x << 11);  // t = x ^ (x << 11)
    s[3] = s[2]; s[2] = s[1]; s[1] = s[0]; s[0] = x;
}
// the state k draws from the trial server's (CH_RNG0): k < 0 is before it
DV void rng_at(int k, uint32_t *s) {
#ifndef CH_STUB
    const uint32_t r0[4] = CH_RNG0; for (int i = 0; i < 4; i++) s[i] = r0[i];
#else
    s[0] = s[1] = s[2] = s[3] = 1;
#endif
    for (; k > 0; k--) rng_fwd(s);
    for (; k < 0; k++) rng_back(s);
}
// the plain route's state for an input: 152 - 4 * (number of blocks), in draws from CH_RNG0 (acc15, 2026-11-23: the fork is at
// 46 - 4 n, and 106 draws follow it before any coin can draw; CH_RNG0 is the trial server's state after its own 106)
#ifndef CH_KPLAIN0
#define CH_KPLAIN0 152
#endif
HD int k_plain(uint64_t mask) { int n = 0; for (int i = 0; i < 38; i++) n += (int)(mask >> i & 1); return CH_KPLAIN0 - 4 * n; }
DV void init_k(Trial *T, uint64_t mask, int k) {
    trial_init(T, mask);
#ifndef CH_STUB
    rng_at(k, T->rng);
#endif
}
// the state a trial of the main run starts from: the plain route's (kb 1) or the trial server's (kb 0)
HD int k_start(uint64_t mask, int kb) { return kb ? k_plain(mask) : 0; }
static const uint32_t KS[15] = {1, 2, 3, 5, 8, 13, 21, 34, 55, 89, 144, 233, 377, 610, 987};   // the other generator states (name@k)
#ifdef GPU_PATH
// A trial is advanced a few hundred updates per launch, its state kept on the device, so no launch runs for long.
__global__ void k_init(uint64_t seed, uint64_t first, uint32_t n, int dens, int enumk, Trial *st, int kb) {
    uint32_t i = blockIdx.x * blockDim.x + threadIdx.x; if (i < n) { uint64_t m = input_at(seed, first + i, dens, enumk); init_k(&st[i], m, k_start(m, kb)); }
}
__global__ void k_init1(uint64_t mask, Trial *st) { init_k(st, mask, k_plain(mask)); }
__global__ void k_init_list(uint32_t n, const uint64_t *m, const int *k, Trial *st) {
    uint32_t i = blockIdx.x * blockDim.x + threadIdx.x; if (i < n) init_k(&st[i], m[i], k[i]);
}
__global__ void k_step(uint32_t n, int updates, Trial *st) {
    uint32_t i = blockIdx.x * blockDim.x + threadIdx.x; if (i < n) trial_step(&st[i], updates);
}
// mode=1: the trial is copied into the thread's local memory for the launch (local memory is interleaved across a
// warp's threads, so a warp's accesses to one field coalesce; the global array of structs does not)
__global__ void k_step_loc(uint32_t n, int updates, Trial *st) {
    uint32_t i = blockIdx.x * blockDim.x + threadIdx.x; if (i >= n) return;
    Trial L; L = st[i]; if (!trial_done(&L)) { trial_step(&L, updates); st[i] = L; }
}
// sort=1/2: the trials of a launch are dealt to the threads through idx[], which the host sorts before each launch by
// k_sig's signature of each trial, so that a warp's 32 lanes are trials that will update the same actors in the same
// order (1), in the same states (2), for as long as that holds: lanes that do the same thing at the same time share
// their instructions and their memory lines (uni=1 measures the limit). The trials themselves stay where they are.
__global__ void k_sig(uint32_t n, const Trial *st, uint64_t *sig, int kind) {
    uint32_t i = blockIdx.x * blockDim.x + threadIdx.x; if (i >= n) return;
    const Trial *T = &st[i]; uint64_t a = 0, b = 0, c = 0;
    if (trial_done(T)) a = ~0ull;
    else if (T->t > 2200) {
        int ord[CH_NITEM + 2], nn; float key[CH_NITEM];
        for (int j = 0; j < T->nitem; j++) key[j] = T->item[j].y;
        nn = ch_order(T, ord, key);
        for (int q = 0; q < nn; q++) { int e = ord[q]; uint64_t v = (uint64_t)(e >= 100 ? 40 + e - 100 : e) & 63u;
            if (q < 10) a |= v << (54 - 6 * q); else if (q < 20) b |= v << (54 - 6 * (q - 10));
            if (kind >= 2 && e < 100) { const Item *it = &T->item[e]; c = c * 1000003ull + (uint64_t)(it->state * 16 + (T->ci[e].carried ? 8 : 0) + (it->box_mode & 3) * 2 + (it->feet_last ? 1 : 0)); } }
    }
    sig[3 * (size_t)i] = a; sig[3 * (size_t)i + 1] = b; sig[3 * (size_t)i + 2] = c;
}
// live=1: 1 for each trial that is over
__global__ void k_done(uint32_t n, const Trial *st, uint32_t *d) {
    uint32_t i = blockIdx.x * blockDim.x + threadIdx.x; if (i < n) d[i] = (uint32_t)trial_done(&st[i]);
}
__global__ void k_step_idx(uint32_t n, int updates, Trial *st, const uint32_t *idx) {
    uint32_t i = blockIdx.x * blockDim.x + threadIdx.x; if (i >= n) return;
    Trial *p = &st[idx[i]]; Trial L; L = *p; if (!trial_done(&L)) { trial_step(&L, updates); *p = L; }
}
// mode=2/3 (experiment): a pool of slots; a slot whose trial ends takes the next input at once (refill), so trials
// that give up early do not hold an idle thread until the batch ends. 3: the trial in local memory during the launch.
__global__ void k_refill(uint32_t P, int updates, Trial *st, long long *slot, uint32_t *res, unsigned long long *ctr, unsigned int *active,
                         uint64_t n, uint64_t seed, uint64_t first, int dens, int enumk, int loc) {
    uint32_t i = blockIdx.x * blockDim.x + threadIdx.x; if (i >= P) return;
    long long idx = slot[i]; if (idx < 0) return;
    Trial L, *T = loc ? &L : &st[i]; int left = updates;
    if (loc) L = st[i];
    for (;;) {
        while (left > 0 && !trial_done(T)) { ch_frame(T, 0); left--; }
        if (!trial_done(T)) break;
        res[idx] = trial_result(T);
        { unsigned long long nx = atomicAdd(ctr, 1ull);
          if (nx >= n) { idx = -1; atomicSub(active, 1u); break; }
          idx = (long long)nx; trial_init(T, input_at(seed, first + nx, dens, enumk)); }
    }
    slot[i] = idx;
    if (loc && idx >= 0) st[i] = L;
}
__global__ void k_refill_init(uint32_t P, Trial *st, long long *slot, uint64_t seed, uint64_t first, int dens, int enumk) {
    uint32_t i = blockIdx.x * blockDim.x + threadIdx.x; if (i >= P) return;
    slot[i] = i; trial_init(&st[i], input_at(seed, first + i, dens, enumk));
}
// uni=1 (measurement only: results are not the inputs printed): all 32 threads of a warp run the same input
__global__ void k_init_uni(uint64_t seed, uint64_t first, uint32_t n, int dens, int enumk, Trial *st) {
    uint32_t i = blockIdx.x * blockDim.x + threadIdx.x; if (i < n) trial_init(&st[i], input_at(seed, first + (i & ~31u), dens, enumk));
}
__global__ void k_result(uint32_t n, const Trial *st, uint32_t *res, uint64_t seed, uint64_t first, int dens, int enumk, int kb) {
    uint32_t i = blockIdx.x * blockDim.x + threadIdx.x; if (i < n) res[i] = res_word(&st[i], k_start(input_at(seed, first + i, dens, enumk), kb));
}
__global__ void k_result_plain(uint32_t n, const Trial *st, uint32_t *res) {
    uint32_t i = blockIdx.x * blockDim.x + threadIdx.x; if (i < n) res[i] = trial_result(&st[i]);
}
#define CK(x) do { cudaError_t e_ = (x); if (e_ != cudaSuccess) { printf("CUDA error %s at line %d\n", cudaGetErrorString(e_), __LINE__); exit(1); } } while (0)
#endif
#ifndef __CUDACC__
static uint32_t run_one(uint64_t m, int kb) { Trial t; int k = k_start(m, kb); init_k(&t, m, k); while (!trial_step(&t, 4096)) {} return res_word(&t, k); }
static uint32_t run_one_k(uint64_t m, int k) { Trial t; init_k(&t, m, k); while (!trial_step(&t, 4096)) {} return trial_result(&t); }
#endif
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
int main(int argc, char **argv) {
#ifndef __CUDACC__
    if (argc >= 3 && !strcmp(argv[1], "one")) {
        for (int i = 2; i < argc; i++) { char *at = 0; uint64_t m = strtoull(argv[i], &at, 16); int k = *at == '@' ? (int)strtol(at + 1, 0, 10) : k_plain(m);
            uint32_t r = *at == '@' ? run_one_k(m, k) : run_one(m, 1);
            printf("%s freed %04x (%d of 13) dead %u%s%s%s%s\n", argv[i], r & 0x1fff, popc13(r & 0x1fff), r >> 13 & 7, r >> 16 & 1 ? " GAVE UP" : "", r & RES_RNG ? " (uses the random generator)" : "",
                   r & 0x40000u ? " LATE (with a death after the flip: Mario must wait)" : r & 0x80000u ? " (late part gave up)" : "", r & 0x100000u ? " STOPPED (hopeless)" : ""); if (r & RES_RNG) printf("    (generator state k = %d: the plain route's)\n", k); }
        return 0;
    }
#endif
#ifndef CH_STUB
    if (argc >= 3 && !strcmp(argv[1], "trace")) {      // trace <mask>: every actor's place after every update, as float bits (GPU against CPU)
        uint64_t m = strtoull(argv[2], 0, 16); static Trial t;
#ifdef __CUDACC__
        Trial *d; CK(cudaMalloc(&d, sizeof(Trial))); LAUNCH(k_init1, 1, 1, m, d); CK(cudaDeviceSynchronize());
#else
        init_k(&t, m, k_plain(m));
#endif
        for (int u = 0; u < CH_UPDATES + 2; u++) {
#ifdef __CUDACC__
            LAUNCH(k_step, 1, 1, 1, 1, d); CK(cudaDeviceSynchronize()); CK(cudaMemcpy(&t, d, sizeof t, cudaMemcpyDeviceToHost));
#else
            trial_step(&t, 1);
#endif
            printf("%d", t.t);
            for (int i = 0; i < CH_NBOB; i++) { uint32_t a, b; memcpy(&a, &t.bob[i].x, 4); memcpy(&b, &t.bob[i].y, 4); printf(" B%d:%08x,%08x,%d", i, a, b, t.bob_on[i]); }
            for (int i = 0; i < 2; i++) { uint32_t a, b; memcpy(&a, &t.claw[i].hx, 4); memcpy(&b, &t.claw[i].hy, 4); printf(" C%d:%08x,%08x", i, a, b); }
            for (int i = 0; i < t.nitem; i++) { uint32_t a, b; memcpy(&a, &t.item[i].x, 4); memcpy(&b, &t.item[i].y, 4); printf(" I%d:%08x,%08x", i, a, b); }
            printf(" dead %d gave %u\n", t.dead, t.gave);
        }
        return 0;
    }
#endif
    if (argc < 2 || strcmp(argv[1], "run")) { printf("usage: chsearch run [seed= dens= batch= n= report=] | chsearch one <mask> ...\n"); return 2; }
    uint64_t seed = 1, n = 0, batch = 1 << 20; int dens = 2, report = 11, step = 256, enumk = -1, perm = 0, ek = -1, report4 = 12, tpb = 128, mode = 1, uni = 0, nst = 15, split = -1, kbase = 1, rr5 = 8, rr4 = 9; uint64_t dump = 0, first = 0, gstack = 0, side = 0; int sortk = 0, livek = 0, workk = 0;
    FILE *dfile = 0;
    for (int i = 2; i < argc; i++) {
        const char *a = argv[i], *eq = strchr(a, '='); if (!eq) { printf("bad argument %s\n", a); return 2; }
        if (!strncmp(a, "dlog=", 5)) { dfile = fopen(eq + 1, "a"); if (!dfile) { printf("cannot open %s\n", eq + 1); return 2; } continue; }
        uint64_t v = strtoull(eq + 1, 0, 0);
        if (!strncmp(a, "seed=", 5)) seed = v; else if (!strncmp(a, "dens=", 5)) dens = (int)v; else if (!strncmp(a, "batch=", 6)) batch = v;
        else if (!strncmp(a, "n=", 2)) n = v; else if (!strncmp(a, "enum=", 5)) enumk = (int)v; else if (!strncmp(a, "perm=", 5)) perm = (int)v; else if (!strncmp(a, "report4=", 8)) report4 = (int)v; else if (!strncmp(a, "first=", 6)) first = v; else if (!strncmp(a, "step=", 5)) step = (int)v; else if (!strncmp(a, "dump=", 5)) dump = v; else if (!strncmp(a, "report=", 7)) report = (int)v;
        else if (!strncmp(a, "tpb=", 4)) tpb = (int)v; else if (!strncmp(a, "mode=", 5)) mode = (int)v; else if (!strncmp(a, "uni=", 4)) uni = (int)v; else if (!strncmp(a, "states=", 7)) nst = (int)v; else if (!strncmp(a, "split=", 6)) split = (int)v; else if (!strncmp(a, "kbase=", 6)) kbase = (int)v; else if (!strncmp(a, "stack=", 6)) gstack = v; else if (!strncmp(a, "rr5=", 4)) rr5 = (int)v; else if (!strncmp(a, "rr4=", 4)) rr4 = (int)v; else if (!strncmp(a, "side=", 5)) side = v; else if (!strncmp(a, "sort=", 5)) sortk = (int)v; else if (!strncmp(a, "live=", 5)) livek = (int)v; else if (!strncmp(a, "work=", 5)) workk = (int)v; else { printf("unknown key %s\n", a); return 2; }
    }
    if (enumk >= 0) {
        if (split >= 0 && (perm != 2 || split > 19 || enumk - split > 19 || split > enumk)) { printf("split= needs enum=K perm=2 and 0 <= S <= K, at most 19 of a kind\n"); return 2; }
        uint64_t total = split >= 0 ? binom(19, split) * binom(19, enumk - split) : binom(38, enumk); if (enumk > 38 || first >= total) { printf("enum=%d has %llu inputs; first=%llu is past the end\n", enumk, (unsigned long long)total, (unsigned long long)first); return 2; }
        uint64_t n0 = n;                              /* as given (0: to the end) */
        if (!n || n > total - first) n = total - first;
        if (perm == 1 && total >= 2654435761ull) { printf("perm=1 needs C(38, K) below 2654435761: K up to 11\n"); return 2; }
        if (perm == 2) { total = (total + 31) / 32 * 32; if (first >= total) { printf("first=%llu is past the end\n", (unsigned long long)first); return 2; } n = (!n0 || n0 > total - first) ? total - first : n0; }
        printf("ENUM %d blocks: %llu inputs, this run index %llu to %llu%s\n", enumk, (unsigned long long)total, (unsigned long long)first, (unsigned long long)(first + n - 1), perm == 2 ? " (scrambled in groups of 32, perm=2)" : perm ? " (scrambled order, perm=1)" : "");
        if (split >= 0) printf("SPLIT %d springs and %d P-switches (the positions above are this split's own)\n", split, enumk - split);
        ek = split >= 0 ? 1000 + 32 * enumk + split : perm == 2 ? 200 + enumk : perm ? 100 + enumk : enumk;
    }
    if (nst > 15) nst = 15; if (nst < 0) nst = 0; if ((uint64_t)nst > batch) nst = (int)batch;
    uint32_t *res = (uint32_t *)malloc(batch * 4);
    struct Cand { uint64_t m, idx; uint32_t r; }; enum { MAXC = 4096 };
    Cand *cand = (Cand *)malloc(MAXC * sizeof(Cand)); int ncand = 0;
    uint64_t *hM = (uint64_t *)malloc(batch * 8); int *hK = (int *)malloc(batch * 4); uint32_t *hR = (uint32_t *)malloc(batch * 4);
#ifdef GPU_PATH
    if (side > batch) side = batch;
    if (gstack) { CK(cudaDeviceSetLimit(cudaLimitStackSize, (size_t)gstack)); }   // stack=N: bytes of stack per GPU thread (0: the driver's choice)
    { size_t ss = 0; CK(cudaDeviceGetLimit(&ss, cudaLimitStackSize)); printf("GPU stack per thread %zu bytes\n", ss); }
    Trial *dSt; uint32_t *dRes; CK(cudaMalloc(&dSt, (batch + side) * sizeof(Trial))); CK(cudaMalloc(&dRes, batch * 4));
    uint64_t *dM; int *dK; CK(cudaMalloc(&dM, batch * 8)); CK(cudaMalloc(&dK, batch * 4));
    uint64_t *dSig = 0, *hSig = 0; uint32_t *dIdx = 0, *hIdx = 0;
    if (sortk) { CK(cudaMalloc(&dSig, (batch + side) * 24)); CK(cudaMalloc(&dIdx, (batch + side) * 4)); hSig = (uint64_t *)malloc((batch + side) * 24); hIdx = (uint32_t *)malloc((batch + side) * 4); }
    uint32_t *dDone = 0, *hDone = 0;
    if (livek && !sortk && mode == 1) { CK(cudaMalloc(&dDone, (batch + side) * 4)); CK(cudaMalloc(&dIdx, (batch + side) * 4)); hDone = (uint32_t *)malloc((batch + side) * 4); hIdx = (uint32_t *)malloc((batch + side) * 4); }
    else livek = 0;
    unsigned long long w_thr = 0, w_warp = 0, w_upd = 0, w_wave = 0;   // work=1 (FAKE_GPU): the counts of the WORK line
    (void)w_thr; (void)w_warp; (void)w_upd; (void)w_wave;
    // one launch of `updates` updates for the trials st[0 .. nt): through the sorted deal when sort= is on, through the
    // deal of the trials still running when live= is on; the answer is the number of threads launched (0: none was left)
    auto launch_step = [&](uint32_t nt) -> uint32_t {
        int nb = (int)((nt + tpb - 1) / tpb);
#ifdef FAKE_GPU
        unsigned long long t_before = 0;
        if (workk) for (uint32_t i = 0; i < nt; i++) t_before += (unsigned long long)dSt[i].t;
#endif
        if (livek) {
            uint32_t nl = 0;
            LAUNCH(k_done, nb, tpb, nt, dSt, dDone); CK(cudaDeviceSynchronize());
            CK(cudaMemcpy(hDone, dDone, (size_t)nt * 4, cudaMemcpyDeviceToHost));
            for (uint32_t i = 0; i < nt; i++) if (!hDone[i]) hIdx[nl++] = i;
            if (!nl) return 0u;
            CK(cudaMemcpy(dIdx, hIdx, (size_t)nl * 4, cudaMemcpyHostToDevice));
            nb = (int)((nl + tpb - 1) / tpb);
#ifdef FAKE_GPU
            if (workk) { w_thr += (unsigned long long)nb * tpb; w_wave += (unsigned long long)((nb + 159) / 160);
                for (uint32_t w = 0; w < nl; w += 32) w_warp++; }
#endif
            LAUNCH(k_step_idx, nb, tpb, nl, step, dSt, dIdx);
            CK(cudaDeviceSynchronize());
#ifdef FAKE_GPU
            if (workk) { unsigned long long ta = 0; for (uint32_t i = 0; i < nt; i++) ta += (unsigned long long)dSt[i].t; w_upd += ta - t_before; }
#endif
            return nl;
        }
#ifdef FAKE_GPU
        if (workk) { w_thr += (unsigned long long)nb * tpb; w_wave += (unsigned long long)((nb + 159) / 160);
            for (uint32_t w = 0; w < nt; w += 32) { int any = 0; for (uint32_t q = w; q < w + 32 && q < nt; q++) any |= !trial_done(&dSt[q]); w_warp += any; } }
#endif
        if (sortk && mode == 1) {
            LAUNCH(k_sig, nb, tpb, nt, dSt, dSig, sortk); CK(cudaDeviceSynchronize());
            CK(cudaMemcpy(hSig, dSig, (size_t)nt * 24, cudaMemcpyDeviceToHost));
            for (uint32_t i = 0; i < nt; i++) hIdx[i] = i;
            std::sort(hIdx, hIdx + nt, [&](uint32_t x, uint32_t y) { const uint64_t *p = hSig + 3 * (size_t)x, *r = hSig + 3 * (size_t)y;
                if (p[0] != r[0]) return p[0] < r[0]; if (p[1] != r[1]) return p[1] < r[1]; if (p[2] != r[2]) return p[2] < r[2]; return x < y; });
            CK(cudaMemcpy(dIdx, hIdx, (size_t)nt * 4, cudaMemcpyHostToDevice));
            LAUNCH(k_step_idx, nb, tpb, nt, step, dSt, dIdx);
        } else if (mode == 1) LAUNCH(k_step_loc, nb, tpb, nt, step, dSt); else LAUNCH(k_step, nb, tpb, nt, step, dSt);
        CK(cudaDeviceSynchronize());
#ifdef FAKE_GPU
        if (workk) { unsigned long long ta = 0; for (uint32_t i = 0; i < nt; i++) ta += (unsigned long long)dSt[i].t; w_upd += ta - t_before; }
#endif
        return nt;
    };
    cudaDeviceProp p; CK(cudaGetDeviceProperties(&p, 0)); printf("device %s, %zu bytes of state per trial, batch %llu\n", p.name, sizeof(Trial), (unsigned long long)batch);
#else
    printf("CPU build, %zu bytes of state per trial, batch %llu\n", sizeof(Trial), (unsigned long long)batch);
#endif
    uint64_t done = 0, hist[14] = {0}, hist4[14] = {0}, dead[6] = {0}, gaveup = 0, wins = 0, rngused = 0, rngcand = 0, rngsame = 0, late = 0, lategu = 0, rrsilent = 0, stopped = 0; double t0 = now(); time_t w0 = time(0);
#ifdef __CUDACC__
    if (mode >= 2) {   /* experiment: the whole run through a pool of `batch` slots; results printed at the end */
        uint32_t P = (uint32_t)(n < batch ? n : batch); int blocks = (int)((P + tpb - 1) / tpb); double tb = now();
        long long *dSlot; uint32_t *dAll; unsigned long long *dCtr; unsigned int *dAct, act = P; unsigned long long c0 = P;
        CK(cudaMalloc(&dSlot, P * 8)); CK(cudaMalloc(&dAll, n * 4)); CK(cudaMalloc(&dCtr, 8)); CK(cudaMalloc(&dAct, 4));
        CK(cudaMemcpy(dCtr, &c0, 8, cudaMemcpyHostToDevice)); CK(cudaMemcpy(dAct, &act, 4, cudaMemcpyHostToDevice));
        LAUNCH(k_refill_init, blocks, tpb, P, dSt, dSlot, seed, first, dens, ek); CK(cudaDeviceSynchronize());
        int launches = 0;
        while (act > 0) { LAUNCH(k_refill, blocks, tpb, P, step, dSt, dSlot, dAll, dCtr, dAct, n, seed, first, dens, ek, mode == 3); CK(cudaDeviceSynchronize());
            CK(cudaMemcpy(&act, dAct, 4, cudaMemcpyDeviceToHost)); launches++; }
        double el = now() - tb; uint32_t *all = (uint32_t *)malloc(n * 4); CK(cudaMemcpy(all, dAll, n * 4, cudaMemcpyDeviceToHost));
        printf("TIME refill %llu trials %.3f s, %.1f a second, %d launches\n", (unsigned long long)n, el, n / el, launches);
        for (uint64_t i = 0; i < n && i < dump; i++) printf("R %010llx %05x\n", (unsigned long long)input_at(seed, first + i, dens, ek), all[i]);
        return 0;
    }
#endif
    // the lines of the candidates cand[c0 .. c0 + nc) from their second runs' result words hR[c * nst + s]
    auto cand_lines = [&](int c0, int nc) {
            for (int c = 0; c < nc; c++) {
                uint32_t r = cand[c0 + c].r; int quiet = r >> 31; r &= 0x7fffffffu; int f = popc13(r & 0x1fff), d = r >> 13 & 7, same = 0, win = d == 5 && f == 13, best = d == 5 ? f : -1;
                for (int s = 0; s < nst; s++) { uint32_t q = hR[c * nst + s]; int qf = popc13(q & 0x1fff), qd = q >> 13 & 7, ok = !(q >> 16 & 1);
                    same += (q & 0x1ffff) == (r & 0x1ffff); win += ok && qd == 5 && qf == 13; if (ok && qd == 5 && qf > best) best = qf; }
                if (quiet) rrsilent++; else { rngcand++; rngsame += same == nst; }
                if (!quiet) printf("%s %010llx freed %04x (%d of 13)%s seed %llu index %llu rng k=%d same %d/%d, win %d/%d, best five-dead %d%s\n", d == 4 ? "NEAR4" : f == 13 ? "WIN" : "NEAR",
                       (unsigned long long)cand[c0 + c].m, r & 0x1fff, f, d == 4 ? " four dead," : "", (unsigned long long)seed, (unsigned long long)cand[c0 + c].idx, k_start(cand[c0 + c].m, kbase), same, nst, win, nst + 1, best, r & 0x40000u ? " LATE" : "");
                if (win && same != nst) {   // a win from some states only: which (name@k in the trial server)
                    int kb0 = k_start(cand[c0 + c].m, kbase);
                    printf("RNGWIN %010llx wins from %d of %d generator states: k =", (unsigned long long)cand[c0 + c].m, win, nst + 1); if (d == 5 && f == 13) printf(" %d", kb0);
                    for (int s = 0; s < nst; s++) { uint32_t q = hR[c * nst + s]; if (!(q >> 16 & 1) && (q >> 13 & 7) == 5 && popc13(q & 0x1fff) == 13) printf(" %d", kb0 + (int)KS[s]); }
                    printf("\n"); }
            }
    };
    // a batch's closing lines (done is the batch's end)
    auto batch_lines = [&]() {
        double el = difftime(time(0), w0); if (el < 1) el = 1;
        printf("PROGRESS %llu trials, %.0f s, %.0f a second; gave up %llu; dead 0..5: %llu %llu %llu %llu %llu %llu; five dead by freed 8..13: %llu %llu %llu %llu %llu %llu; wins %llu\n",
               (unsigned long long)done, el, done / el, (unsigned long long)gaveup, (unsigned long long)dead[0], (unsigned long long)dead[1], (unsigned long long)dead[2],
               (unsigned long long)dead[3], (unsigned long long)dead[4], (unsigned long long)dead[5], (unsigned long long)hist[8], (unsigned long long)hist[9], (unsigned long long)hist[10],
               (unsigned long long)hist[11], (unsigned long long)hist[12], (unsigned long long)hist[13], (unsigned long long)wins);
        fflush(stdout);
        printf("HIST5"); for (int q = 0; q < 14; q++) printf(" %llu", (unsigned long long)hist[q]);     // five dead, by lit tiles freed 0..13
        printf("\nHIST4"); for (int q = 0; q < 14; q++) printf(" %llu", (unsigned long long)hist4[q]);  // four dead, the same
        printf("\nLATE %llu results include a death after the flip; the late part gave up in %llu", (unsigned long long)late, (unsigned long long)lategu);
#if CH_HOPELESS
        printf("\nSTOPPED %llu trials stopped early as hopeless (CH_HOPELESS)", (unsigned long long)stopped);
#endif
#if defined(FAKE_GPU) && !defined(__CUDACC__)
        if (workk) printf("\nWORK %llu threads launched, %llu warps with a trial running, %llu trial-updates run, %llu waves of 160 blocks", w_thr, w_warp, w_upd, w_wave);
#endif
        printf("\nRNGUSED %llu trials; of the printed candidates %llu used it, %llu of those with the same result from every state tried; %llu more likely ones run from the other states\n", (unsigned long long)rngused, (unsigned long long)rngcand, (unsigned long long)rngsame, (unsigned long long)rrsilent);
        if (enumk >= 0) { printf("NEXT enum=%d first=%llu%s", enumk, (unsigned long long)(first + done), perm == 2 ? " perm=2" : perm ? " perm=1" : ""); if (split >= 0) printf(" split=%d", split); printf("\n"); }   // where to resume
        fflush(stdout); if (dfile) fflush(dfile);
    };
    auto stop_flag = [&]() -> bool { FILE *sf = fopen("stop.flag", "rb"); if (sf) fclose(sf); return sf != 0; };
    // side=S (GPU): pendR second runs of the last batch's pendc candidates (cand[0 .. pendc)) ride in this batch's launches,
    // in the slots after its trials; that batch's lines from the second runs on are printed when these launches end
    uint32_t pendR = 0; int pendc = 0; bool stop = false;
    while (!n || done < n) {
        uint32_t cnt = (uint32_t)((n && n - done < batch) ? n - done : batch);
#ifdef GPU_PATH
        uint32_t tot = cnt + pendR;
        int blocks = (int)((cnt + tpb - 1) / tpb), tblocks = (int)((tot + tpb - 1) / tpb); double tb = now(), tbe;
        if (uni) LAUNCH(k_init_uni, blocks, tpb, seed, first + done, cnt, dens, ek, dSt); else LAUNCH(k_init, blocks, tpb, seed, first + done, cnt, dens, ek, dSt, kbase);
        CK(cudaDeviceSynchronize());
        for (int u = 0; u < CH_UPDATES + step; u += step) if (!launch_step(tot)) break;
        (void)tblocks;
        LAUNCH(k_result, blocks, tpb, cnt, dSt, dRes, seed, first + done, dens, ek, kbase); CK(cudaDeviceSynchronize());
        tbe = now() - tb;
        CK(cudaMemcpy(res, dRes, (size_t)cnt * 4, cudaMemcpyDeviceToHost));
        if (pendR) {   // the last batch's lines that waited for its second runs (done is still that batch's end)
            LAUNCH(k_result_plain, (int)((pendR + tpb - 1) / tpb), tpb, pendR, dSt + cnt, dRes); CK(cudaDeviceSynchronize());
            CK(cudaMemcpy(hR, dRes, (size_t)pendR * 4, cudaMemcpyDeviceToHost));
            cand_lines(0, pendc); pendR = 0; pendc = 0; ncand = 0;
            batch_lines(); stop = stop_flag();   // (found now: this batch, already run, is the last)
        }
        printf("TIME batch %u trials %.3f s, %.1f a second\n", cnt, tbe, cnt / tbe);
#else
        double tb = now();
        for (uint32_t i = 0; i < cnt; i++) res[i] = run_one(input_at(seed, first + done + i, dens, ek), kbase);
        printf("TIME batch %u trials %.3f s, %.1f a second\n", cnt, now() - tb, cnt / (now() - tb));
#endif
        for (uint32_t i = 0; i < cnt; i++) {
            uint32_t r = res[i]; int f = popc13(r & 0x1fff), d = r >> 13 & 7;
            if (done + i < dump) printf("R %010llx %05x\n", (unsigned long long)input_at(seed, first + done + i, dens, ek), r);   // dump=N: the first N result words
            if (r >> 16 & 1) { gaveup++; continue; }
            if (r & 0x100000u) { stopped++; continue; }   // (CH_HOPELESS) stopped early: hopeless from every generator state
            if (r & RES_RNG) rngused++;
            if (r & 0x40000u) late++; if (r & 0x80000u) lategu++;
            dead[d > 5 ? 5 : d]++; if (d == 5) hist[f]++; if (d == 4) hist4[f]++;
            if (dfile && d >= 4) fprintf(dfile, "D %010llx %05x\n", (unsigned long long)input_at(seed, first + done + i, dens, ek), r);
            if ((r & RES_RNG) && nst > 0 && ((d == 4 && f >= report4) || (d == 5 && f >= report)) && ncand < MAXC) {   // printed below, after its other states
                cand[ncand].m = input_at(seed, first + done + i, dens, ek); cand[ncand].idx = first + done + i; cand[ncand].r = r; ncand++; wins += d == 5 && f == 13; continue; }
            if ((r & RES_RNG) && nst > 0 && ((d == 4 && f >= rr4) || (d == 5 && f >= rr5)) && ncand < MAXC) {   // a likely one: its other states too, silently (bit 31 marks it)
                cand[ncand].m = input_at(seed, first + done + i, dens, ek); cand[ncand].idx = first + done + i; cand[ncand].r = r | 0x80000000u; ncand++; }
            if (d == 4 && f >= report4)
                printf("NEAR4 %010llx freed %04x (%d of 13) four dead, seed %llu index %llu%s\n", (unsigned long long)input_at(seed, first + done + i, dens, ek), r & 0x1fff, f,
                       (unsigned long long)seed, (unsigned long long)(first + done + i), r & 0x40000u ? " LATE" : "");
            if (d == 5 && f >= report) {
                printf("%s %010llx freed %04x (%d of 13) seed %llu index %llu%s\n", f == 13 ? "WIN" : "NEAR", (unsigned long long)input_at(seed, first + done + i, dens, ek), r & 0x1fff, f,
                       (unsigned long long)seed, (unsigned long long)(first + done + i), r & 0x40000u ? " LATE" : "");
                wins += f == 13;
            }
        }
#ifdef GPU_PATH
        if (side && ncand > 0 && !stop && (!n || done + cnt < n) && (uint64_t)ncand * (uint64_t)nst <= side && !(stop = stop_flag())) {
            // another batch follows: the second runs go behind its trials (it has ncnt of them)
            uint64_t d2 = done + cnt; uint32_t ncnt = (uint32_t)((n && n - d2 < batch) ? n - d2 : batch), R = (uint32_t)(ncand * nst);
            for (int c = 0; c < ncand; c++) for (int s = 0; s < nst; s++) { hM[c * nst + s] = cand[c].m; hK[c * nst + s] = k_start(cand[c].m, kbase) + (int)KS[s]; }
            CK(cudaMemcpy(dM, hM, (size_t)R * 8, cudaMemcpyHostToDevice)); CK(cudaMemcpy(dK, hK, (size_t)R * 4, cudaMemcpyHostToDevice));
            LAUNCH(k_init_list, (int)((R + tpb - 1) / tpb), tpb, R, dM, dK, dSt + ncnt); CK(cudaDeviceSynchronize());
            pendR = R; pendc = ncand; done += cnt; continue;
        }
#endif
        // the candidates that used the random generator: the same inputs from nst other generator states
        for (int c0 = 0; c0 < ncand; ) {
            int per = (int)(batch / (uint64_t)nst), nc = ncand - c0 < per ? ncand - c0 : per; uint32_t R = (uint32_t)(nc * nst);
            for (int c = 0; c < nc; c++) for (int s = 0; s < nst; s++) { hM[c * nst + s] = cand[c0 + c].m; hK[c * nst + s] = k_start(cand[c0 + c].m, kbase) + (int)KS[s]; }
#ifdef GPU_PATH
            int rb = (int)((R + tpb - 1) / tpb);
            CK(cudaMemcpy(dM, hM, (size_t)R * 8, cudaMemcpyHostToDevice)); CK(cudaMemcpy(dK, hK, (size_t)R * 4, cudaMemcpyHostToDevice));
            LAUNCH(k_init_list, rb, tpb, R, dM, dK, dSt); CK(cudaDeviceSynchronize());
            for (int u = 0; u < CH_UPDATES + step; u += step) if (!launch_step(R)) break;
            LAUNCH(k_result_plain, rb, tpb, R, dSt, dRes); CK(cudaDeviceSynchronize());
            CK(cudaMemcpy(hR, dRes, (size_t)R * 4, cudaMemcpyDeviceToHost));
#else
            for (uint32_t q = 0; q < R; q++) hR[q] = run_one_k(hM[q], hK[q]);
#endif
            cand_lines(c0, nc);
            c0 += nc;
        }
        ncand = 0;
        done += cnt;
        batch_lines();
        if (stop || stop_flag()) { printf("stop.flag found\n"); break; }
    }
    (void)t0; (void)step; (void)tpb; (void)mode; (void)uni; (void)side; (void)pendR; (void)pendc; (void)sortk; (void)livek; (void)workk; (void)stopped; return 0;
}

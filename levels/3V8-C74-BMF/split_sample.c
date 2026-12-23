/* split_sample.c: every Bob-omb's fate, and the update on which the early stop would end the trial, for inputs drawn
   at random from ONE split (K blocks, S of them springs) of the chamber model (2026-12-12, README "What to queue
   next"). fate_sample.c draws from all inputs of a block count; the search's logs keep only trials with four or five
   dead. Each line:
       <mask> <result word of the full trial> then for each Bob-omb 221..225: <state> <death update> <x> <y>
       then <stop update, 0 if never hopeless> <first update> <last update>
   (state as Trial.bob_on: 1 alive, 2 crushed (it explodes), 3 knocked out by a blast (counted, frees nothing)). The
   model is built with the early stop so that it marks the stop update itself (Trial.hl_t), but the trial is run on
   to its end here, so the fates are the full trial's. The plain route's start state 152 - 4K. split_yield.py reads it.
   Build: cc -O2 -ffp-contract=off -DCH_HOPELESS=1 -Ilevels/3V8-C74-BMF -o extracted/levels/3V8-C74-BMF/simwork/odds/split_sample levels/3V8-C74-BMF/split_sample.c -lm
   Use:   split_sample <trials> <seed> <K> <S>      (S = -1: any S, K blocks at random among all 38) */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include "sim/chamber.h"
static uint64_t R[2];
static uint64_t rnd(void) { uint64_t a = R[0], b = R[1]; R[0] = b; a ^= a << 23; R[1] = a ^ b ^ (a >> 17) ^ (b >> 26); return R[1] + b; }
static uint64_t pick(int n, int of, int base) { uint64_t m = 0; int c = 0; while (c < n) { int b = (int)(rnd() % (uint64_t)of); if (!(m >> b & 1)) { m |= 1ull << b; c++; } } return m << base; }
int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "split_sample <trials> <seed> <K> <S or -1>\n"); return 2; }
    long n = atol(argv[1]); int K = atoi(argv[3]), S = atoi(argv[4]);
    if (K < 0 || K > 38 || S > 19 || (S >= 0 && (S > K || K - S > 19))) { fprintf(stderr, "no such split\n"); return 2; }
    R[0] = strtoull(argv[2], 0, 10) * 0x9e3779b97f4a7c15ull + 1; R[1] = 0x2545f4914f6cdd1dull;
    for (int i = 0; i < 20; i++) rnd();
    Trial *T = (Trial *)malloc(sizeof(Trial));
    for (long t = 0; t < n; t++) {
        uint64_t mask = S < 0 ? pick(K, 38, 0) : pick(S, 19, 0) | pick(K - S, 19, 19);   /* springs bits 0..18, P-switches 19..37 */
        trial_init_k(T, mask, (uint32_t)(152 - 4 * K));
        int t0 = T->t;
        while (!(T->t > CH_LAST || T->gave != 0 || (CH_LATE && T->t > CH_END && !T->late))) ch_frame(T, 0);   /* trial_done without the stop */
        int hl = T->hl_t; T->hl_t = 0;
        printf("%010llx %05x", (unsigned long long)mask, trial_result(T));
        for (int i = 0; i < CH_NBOB; i++) printf(" %d %d %.2f %.2f", T->bob_on[i], T->die_t[i], T->die_x[i], T->die_y[i]);
        printf(" %d %d %d\n", hl, t0, T->t);
    }
    return 0;
}

/* fate_sample.c: every Bob-omb's fate in random trials of the chamber model (2026-12-11, README "Why the fifth Bob-omb
   misses"). The search's logs keep only trials with four or five dead; this takes inputs at random (K blocks, K
   drawn evenly from kmin..kmax, the plain route's start state 152 - 4K) and prints for each
       <mask> <result word> then for each Bob-omb 221..225: <state> <death update> <x> <y>
   (state as Trial.bob_on: 1 alive, 2 crushed (it explodes), 3 knocked out by a blast (counted, frees nothing);
   the death update is the dump label, one more than the game log's). fate_tally.py reads it.
   Build: cc -O2 -ffp-contract=off -o extracted/levels/3V8-C74-BMF/simwork/odds/fate_sample levels/3V8-C74-BMF/fate_sample.c -lm
   Use:   fate_sample <trials> <seed> <kmin> <kmax> > fates_<seed>.txt */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include "sim/chamber.h"
static uint64_t S[2];
static uint64_t rnd(void) { uint64_t a = S[0], b = S[1]; S[0] = b; a ^= a << 23; S[1] = a ^ b ^ (a >> 17) ^ (b >> 26); return S[1] + b; }
int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "fate_sample <trials> <seed> <kmin> <kmax>\n"); return 2; }
    long n = atol(argv[1]); int kmin = atoi(argv[3]), kmax = atoi(argv[4]);
    S[0] = strtoull(argv[2], 0, 10) * 0x9e3779b97f4a7c15ull + 1; S[1] = 0x2545f4914f6cdd1dull;
    for (int i = 0; i < 20; i++) rnd();
    Trial *T = (Trial *)malloc(sizeof(Trial));
    for (long t = 0; t < n; t++) {
        int K = kmin + (int)(rnd() % (uint64_t)(kmax - kmin + 1)), c = 0; uint64_t mask = 0;
        while (c < K) { int b = (int)(rnd() % 38); if (!(mask >> b & 1)) { mask |= 1ull << b; c++; } }
        trial_init_k(T, mask, (uint32_t)(152 - 4 * K));
        while (!trial_step(T, 4096)) {}
        printf("%010llx %05x", (unsigned long long)mask, trial_result(T));
        for (int i = 0; i < CH_NBOB; i++) printf(" %d %d %.2f %.2f", T->bob_on[i], T->die_t[i], T->die_x[i], T->die_y[i]);
        printf("\n");
    }
    return 0;
}

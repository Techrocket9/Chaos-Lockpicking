/* dlog_tally_ks.c: dlog_tally.c's tally with the spring count kept: the search's result logs (chsearch dlog= files,
   "D <mask> <result word>", every input with four or five dead) by block count K, spring count S (mask bits 0..18 are
   the springs, 19..37 the P-switches), dead count and freed-tile word (2026-12-12, README "What to queue next").
   Build: clang -O2 -o extracted/levels/3V8-C74-BMF/simwork/odds/dlog_tally_ks levels/3V8-C74-BMF/dlog_tally_ks.c
   Use: ssh ... 'cd chaoslock\m41 && type dlog_*.txt' | tr -d '\r' | dlog_tally_ks > tally_ks.txt
   Lines out: K S dead freed-word(hex) count. Bits of the freed word: 0..7 the left tiles, 8..11 the four round
   (18,86), 12 (23,86). */
#include <stdio.h>
#include <stdlib.h>
static unsigned long long C[39][20][8][8192];
int main(void) {
    char ln[128]; unsigned long long n = 0, bad = 0;
    while (fgets(ln, sizeof ln, stdin)) {
        if (ln[0] != 'D') { bad++; continue; }
        char *p = ln + 1; unsigned long long m = strtoull(p, &p, 16); unsigned r = (unsigned)strtoul(p, &p, 16);
        int K = __builtin_popcountll(m), S = __builtin_popcountll(m & 0x7ffffULL); if (K > 38 || m >> 38) { bad++; continue; }
        C[K][S][(r >> 13) & 7][r & 0x1fff]++; n++;
    }
    for (int K = 0; K < 39; K++) for (int S = 0; S < 20; S++) for (int d = 0; d < 8; d++) for (int f = 0; f < 8192; f++)
        if (C[K][S][d][f]) printf("%d %d %d %04x %llu\n", K, S, d, f, C[K][S][d][f]);
    fprintf(stderr, "lines %llu bad %llu\n", n, bad);
    return 0;
}

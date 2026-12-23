/* dlog_tally.c: tally the search's result logs (chsearch dlog= files, "D <mask> <result word>", every input with four or
   five dead) by block count, dead count, RNG and late flags, and freed-tile word (2026-12-06, README "Is the last tile
   shut out?"). Build: clang -O2 -o extracted/levels/3V8-C74-BMF/simwork/odds/dlog_tally levels/3V8-C74-BMF/dlog_tally.c
   Use: ssh ... 'cd chaoslock\m41 && type dlog_*.txt' | tr -d '\r' | dlog_tally > tally.txt   (then win_odds.py) */
#include <stdio.h>
#include <stdlib.h>
static unsigned long long C[39][8][2][2][8192];
int main(void) {
    char ln[128]; unsigned long long n = 0, bad = 0;
    while (fgets(ln, sizeof ln, stdin)) {
        if (ln[0] != 'D') { bad++; continue; }
        char *p = ln + 1; unsigned long long m = strtoull(p, &p, 16); unsigned r = (unsigned)strtoul(p, &p, 16);
        int K = __builtin_popcountll(m); if (K > 38) { bad++; continue; }
        C[K][(r >> 13) & 7][(r >> 17) & 1][(r >> 18) & 1][r & 0x1fff]++; n++;
    }
    for (int K = 0; K < 39; K++) for (int d = 0; d < 8; d++) for (int g = 0; g < 2; g++) for (int l = 0; l < 2; l++) for (int f = 0; f < 8192; f++)
        if (C[K][d][g][l][f]) printf("%d %d %d %d %04x %llu\n", K, d, g, l, f, C[K][d][g][l][f]);
    fprintf(stderr, "lines %llu bad %llu\n", n, bad);
    return 0;
}

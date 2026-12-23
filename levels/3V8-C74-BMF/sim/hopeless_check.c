/* hopeless_check.c: the early stop's rule (chamber.h CH_HOPELESS, ch_hopeless) against every winning set of five
   explosion centres, found here by brute force with crush.h's own cr_blast (not from hopeless.h).
   cc -O2 -ffp-contract=off -o hopeless_check hopeless_check.c && ./hopeless_check
   1. Every set of five distinct centre tiles whose explosions free all 13 lit tiles (printed: how many; README says 324).
   2. For each, every subset of its deaths already happened (32 states: coins as cr_blast leaves them, dead = the number):
      ch_hopeless must say no. 3. The table's own sense: HOPELESS_NEED is the fewest explosions over every centre (checked by
      a second brute force up to five), so the rule says yes exactly when no such cover exists. */
#define CH_HOPELESS 1
#include <stdio.h>
#include "chamber.h"
#define X0 -6
#define X1 34
#define Y0 74
#define Y1 106
static uint32_t blast_of(int cx, int cy) { return CR_ALL & ~cr_blast((float)(cx * 16 + 8), (float)(cy * 16), CR_ALL); }
int main(void) {
    static uint32_t cov[2000]; static int cxy[2000][2]; int nc = 0, maxlit = 0;
    for (int cx = X0; cx <= X1; cx++) for (int cy = Y0; cy <= Y1; cy++) { uint32_t m = blast_of(cx, cy) & CR_LIT; if (m) { cov[nc] = m; cxy[nc][0] = cx; cxy[nc][1] = cy; nc++;
        int p = __builtin_popcount(m); if (p > maxlit) maxlit = p; } }
    printf("%d centre tiles free at least one lit tile; at most %d lit tiles per explosion\n", nc, maxlit);
    /* 1 and 2 */
    long wins = 0, states = 0, bad = 0; int a[5];
    for (a[0] = 0; a[0] < nc; a[0]++) for (a[1] = a[0] + 1; a[1] < nc; a[1]++) for (a[2] = a[1] + 1; a[2] < nc; a[2]++) {
        uint32_t u3 = cov[a[0]] | cov[a[1]] | cov[a[2]];
        if (13 - __builtin_popcount(u3) > 2 * maxlit) continue;
        for (a[3] = a[2] + 1; a[3] < nc; a[3]++) { uint32_t u4 = u3 | cov[a[3]]; if (13 - __builtin_popcount(u4) > maxlit) continue;
            for (a[4] = a[3] + 1; a[4] < nc; a[4]++) { if ((u4 | cov[a[4]]) != CR_LIT) continue;
                wins++;
                for (int d = 0; d < 32; d++) { uint32_t coins = CR_ALL; int dead = 0;
                    for (int q = 0; q < 5; q++) if (d >> q & 1) { coins = cr_blast((float)(cxy[a[q]][0] * 16 + 8), (float)(cxy[a[q]][1] * 16), coins); dead++; }
                    states++; if (ch_hopeless(coins, dead)) { bad++; if (bad < 10) printf("BAD: set %d %d %d %d %d, deaths %02x\n", a[0], a[1], a[2], a[3], a[4], d); } } } } }
    printf("winning sets of five centres: %ld; states checked %ld; called hopeless: %ld\n", wins, states, bad);
    /* 3: fewest explosions by brute force: rk[k] the unions of k covers, sup[k] every subset of one of them */
    long tabbad = 0, mono = 0;
    {   static uint8_t rk[6][8192]; for (int m = 0; m < 8192; m++) rk[0][m] = m == 0;
        for (int k = 1; k <= 5; k++) { for (int m = 0; m < 8192; m++) rk[k][m] = rk[k - 1][m];
            for (int m = 0; m < 8192; m++) if (rk[k - 1][m]) for (int c = 0; c < nc; c++) rk[k][m | cov[c]] = 1; }
        static uint8_t sup[6][8192];   /* sup[k][u]: some f in rk[k] with u a subset of f */
        for (int k = 0; k <= 5; k++) { for (int m = 0; m < 8192; m++) sup[k][m] = rk[k][m];
            for (int m = 8191; m >= 0; m--) if (sup[k][m]) for (int b = 0; b < 13; b++) if (m >> b & 1) sup[k][m & ~(1 << b)] = 1; }
        for (int u = 0; u < 8192; u++) { int k = 0; while (k <= 5 && !sup[k][u]) k++;
            if (k != HOPELESS_NEED[u]) { tabbad++; if (tabbad < 10) printf("TABLE %04x: brute %d, table %d\n", u, k, HOPELESS_NEED[u]); }
            for (int c = 0; c < nc; c++) if (HOPELESS_NEED[u & ~cov[c]] + 1 < HOPELESS_NEED[u]) mono++; } }
    printf("table entries that differ from brute force: %ld; explosions that lower the need by more than one: %ld\n", tabbad, mono);
    printf("ch_hopeless(all, 0) %d, (all, 1) %d, one tile left with 0 alive %d, with 1 alive %d\n", ch_hopeless(CR_ALL, 0), ch_hopeless(CR_ALL, 1), ch_hopeless(CR_ALL & ~(CR_LIT & ~1u), 5), ch_hopeless(CR_ALL & ~(CR_LIT & ~1u), 4));
    return (bad || tabbad || mono || wins == 0) ? 1 : 0;
}

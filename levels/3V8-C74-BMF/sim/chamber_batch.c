/* chamber_batch.c: stage (c), whole trials of chamber.h (hit.h decisions, nothing from dumps) against the game's
   results. Input lines (made by chamber_batch.py from batch/enum5.trials.jsonl):
   "<mask hex> <n> (<update> <serial> <x> <y>)*": the game's parachute Bob-omb deaths (profile 136), the log's update
   (one less than the dump label the model keeps).
   A trial matches exactly when the same Bob-ombs die on the same updates within 0.01 px of the game's places.
   Output: per trial "mask game n model n gave g count|exact|-" and the first death that differs; then the totals.
   Build: cc -O2 -ffp-contract=off -o extracted/levels/3V8-C74-BMF/simwork/chamber/chamber_batch levels/3V8-C74-BMF/sim/chamber_batch.c -lm */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "chamber.h"
int main(int argc, char **argv) {
    char line[8192]; long n = 0, match = 0, exact = 0, gave = 0, cnt = 0; int quiet = argc > 1;
    long byd[6][2] = {{0}}, byb[39][2] = {{0}}, byc[2][2] = {{0}};   /* byc: [the game's trial has a loose coin (an early death's blast takes a coin)] */   /* [game deaths | blocks][trials, exact] */
    Trial *T = (Trial *)malloc(sizeof(Trial));
    while (fgets(line, sizeof line, stdin)) {
        char *p = line, why[200] = ""; uint64_t mask = strtoull(p, &p, 16); int nd = (int)strtol(p, &p, 10), md = 0, ok;
        int gt[CH_NBOB] = {0}; float gx[CH_NBOB], gy[CH_NBOB]; uint32_t r;
        for (int e = 0; e < nd; e++) { int u = (int)strtol(p, &p, 10), s = (int)strtol(p, &p, 10); float x = strtof(p, &p), y = strtof(p, &p);
            if (s >= 221 && s < 221 + CH_NBOB) { gt[s - 221] = u + 1; gx[s - 221] = x; gy[s - 221] = y; } }
        /* an optional "E <end>" after the deaths: the game's trial stopped after update <end> (the trial loop's early
           stop, README "The trial loop"), so deaths after it are not known: both sides' are left out */
        int gend = 1 << 30; { char *q = p; while (*q == ' ') q++; if (*q == 'E') gend = (int)strtol(q + 1, 0, 10); }
        { const char *cap = getenv("CHB_CAP"); if (cap && atoi(cap) < gend) gend = atoi(cap); }
        int gcoin = 0;
        {   uint32_t cs = CR_ALL; int ord[CH_NBOB], no = 0;   /* the game's early deaths in time order: does a blast take a coin? */
            for (int i = 0; i < CH_NBOB; i++) if (gt[i] && gt[i] < CH_FLIP) { int q = no++; while (q > 0 && gt[ord[q - 1]] > gt[i]) { ord[q] = ord[q - 1]; q--; } ord[q] = i; }
            for (int q = 0; q < no; q++) { uint32_t l = cr_blast(gx[ord[q]], gy[ord[q]], cs); if (l != cs) gcoin = 1; cs = l; } }
        trial_init(T, mask); while (!trial_step(T, 4096)) {}
        r = trial_result(T);
        for (int i = 0; i < CH_NBOB; i++) { if (gt[i] > gend + 1) gt[i] = 0, nd--; if (T->die_t[i] > gend + 1) T->die_t[i] = 0; }
        for (int i = 0; i < CH_NBOB; i++) if (T->die_t[i]) md++;
        n++;
        if (r >> 16 & 1) { gave++; if (!quiet) printf("%010llx game %d model %d gave %u (flags %u) at %d dx %.2f dy %.2f\n", (unsigned long long)mask, nd, md, 1u, T->gave, T->gave_t, T->gave_dx, T->gave_dy); continue; }
        cnt++; if (md == nd) match++;
        ok = 1;
        for (int i = 0; i < CH_NBOB && ok; i++) {
            if (gt[i] != T->die_t[i]) { ok = 0; snprintf(why, sizeof why, "%d: game %d model %d", 221 + i, gt[i], T->die_t[i]); }
            else if (gt[i] && (fabsf(gx[i] - T->die_x[i]) > 0.01f || fabsf(gy[i] - T->die_y[i]) > 0.01f)) { ok = 0; snprintf(why, sizeof why, "%d at %d: game %.3f,%.3f model %.3f,%.3f", 221 + i, gt[i], gx[i], gy[i], T->die_x[i], T->die_y[i]); }
        }
        if (ok) exact++;
        { int nb = 0; for (uint64_t m = mask; m; m &= m - 1) nb++; if (nd > 5) nd = 5;
          byd[nd][0]++; byd[nd][1] += ok; byb[nb][0]++; byb[nb][1] += ok; byc[gcoin][0]++; byc[gcoin][1] += ok; }
        if (!quiet) printf("%010llx game %d model %d gave 0 %s %s\n", (unsigned long long)mask, nd, md, ok ? "exact" : md == nd ? "count" : "-", why);
    }
    printf("exact by the game's deaths:"); for (int d = 0; d <= 5; d++) if (byd[d][0]) printf("  %d: %ld/%ld (%.1f%%)", d, byd[d][1], byd[d][0], 100.0 * byd[d][1] / byd[d][0]); printf("\n");
    printf("exact by blocks hit:"); for (int b = 0; b <= 38; b++) if (byb[b][0]) printf("  %d: %ld/%ld (%.0f%%)", b, byb[b][1], byb[b][0], 100.0 * byb[b][1] / byb[b][0]); printf("\n");
    printf("exact with a loose coin in the game: %ld/%ld (%.1f%%), without: %ld/%ld (%.1f%%)\n", byc[1][1], byc[1][0], byc[1][0] ? 100.0 * byc[1][1] / byc[1][0] : 0.0, byc[0][1], byc[0][0], byc[0][0] ? 100.0 * byc[0][1] / byc[0][0] : 0.0);
    printf("trials %ld: gave up %ld; of the %ld run to the end the deaths match exactly (Bob-omb, update, place) in %ld (%.1f%%), the count in %ld (%.1f%%)\n",
           n, gave, cnt, exact, cnt ? 100.0 * exact / cnt : 0.0, match, cnt ? 100.0 * match / cnt : 0.0);
#ifdef CH_CQ_STAT
    printf("cq: nearer-other %ld tie %ld any-other %ld\n", cq_stat[1], cq_stat[2], cq_stat[3]);
#endif
    return 0;
}

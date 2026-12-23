/* merge_probe.c: whole trials of the chamber model, alone or two side by side, for questions of equivalent inputs
   (2026-12-04, README "the duplicate near-misses looked at again"). Build from the repo root:
     clang++ -O2 -ffp-contract=off -DCH_LATE_END=5452 -x c++ -w -I levels/3V8-C74-BMF/sim \
         -o extracted/levels/3V8-C74-BMF/simwork/sym2/merge_probe levels/3V8-C74-BMF/sim/merge_probe.c
   one:  stdin "mask k"        -> "mask k result  (on:die_t:die_x:die_y:x:y)x5  dead"   (floats as raw bits)
   pair: stdin "maskA maskB k" -> both stepped together; "maskA maskB k last=<last update where any Bob-omb or any
         matched item differs> same=<1 if the five Bob-ombs' deaths and final places agree>"
         Items are matched by serial; the items whose serial is in one mask only are matched to each other in order. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "chamber.h"
static unsigned fb(float f) { unsigned u; memcpy(&u, &f, 4); return u; }
static int bobs_differ(const Trial *A, const Trial *B) {
    for (int i = 0; i < CH_NBOB; i++) {
        if (A->bob_on[i] != B->bob_on[i]) return 1;
        if (fb(A->bob[i].x) != fb(B->bob[i].x) || fb(A->bob[i].y) != fb(B->bob[i].y) ||
            fb(A->bob[i].vx) != fb(B->bob[i].vx) || fb(A->bob[i].vy) != fb(B->bob[i].vy)) return 1;
    }
    for (int c = 0; c < 2; c++) if (memcmp(&A->claw[c], &B->claw[c], sizeof A->claw[c])) return 1;
    return A->coins != B->coins || A->dead != B->dead;
}
static int items_differ(const Trial *A, const Trial *B, const int *mapB) {
    for (int j = 0; j < A->nitem; j++) { int k = mapB[j]; const Item *a = &A->item[j], *b = &B->item[k];
        if (A->ci[j].on != B->ci[k].on) return 1;
        if (!A->ci[j].on) continue;
        if (fb(a->x) != fb(b->x) || fb(a->y) != fb(b->y) || fb(a->vx) != fb(b->vx) || fb(a->vy) != fb(b->vy)) return 1; }
    return 0;
}
int main(int argc, char **argv) {
    char line[256]; int pair = argc > 1 && !strcmp(argv[1], "pair");
    Trial *A = (Trial *)malloc(sizeof(Trial)), *B = (Trial *)malloc(sizeof(Trial));
    while (fgets(line, sizeof line, stdin)) {
        char *p = line; uint64_t ma = strtoull(p, &p, 16), mb = 0; unsigned k;
        if (pair) mb = strtoull(p, &p, 16);
        k = (unsigned)strtoul(p, &p, 10);
        if (!pair) {
            trial_init_k(A, ma, k); while (!trial_step(A, 4096)) {}
            printf("%010llx %u %08x", (unsigned long long)ma, k, trial_result(A));
            for (int i = 0; i < CH_NBOB; i++) printf(" %d:%d:%08x:%08x:%08x:%08x", A->bob_on[i], A->die_t[i], fb(A->die_x[i]), fb(A->die_y[i]), fb(A->bob[i].x), fb(A->bob[i].y));
            printf(" %d\n", A->dead); continue;
        }
        trial_init_k(A, ma, k); trial_init_k(B, mb, k);
        int mapB[CH_NITEM], used[CH_NITEM] = {0}, last = 0, doneA = 0, doneB = 0, onlyA[CH_NITEM], na = 0, onlyB[CH_NITEM], nb = 0;
        for (int j = 0; j < A->nitem; j++) { mapB[j] = -1; for (int q = 0; q < B->nitem; q++) if (!used[q] && A->item[j].serial == B->item[q].serial) { mapB[j] = q; used[q] = 1; break; } if (mapB[j] < 0) onlyA[na++] = j; }
        for (int q = 0; q < B->nitem; q++) if (!used[q]) onlyB[nb++] = q;
        if (na != nb || A->nitem != B->nitem) { printf("%010llx %010llx %u skip (not a swap)\n", (unsigned long long)ma, (unsigned long long)mb, k); continue; }
        for (int i = 0; i < na; i++) mapB[onlyA[i]] = onlyB[i];
        while (!(doneA && doneB)) {
            if (!doneA) doneA = trial_step(A, 1);
            if (!doneB) doneB = trial_step(B, 1);
            if (doneA != doneB || bobs_differ(A, B) || items_differ(A, B, mapB)) last = A->t;
        }
        int same = 1;
        for (int i = 0; i < CH_NBOB; i++) if (A->die_t[i] != B->die_t[i] || fb(A->die_x[i]) != fb(B->die_x[i]) || fb(A->bob[i].x) != fb(B->bob[i].x) || fb(A->bob[i].y) != fb(B->bob[i].y)) same = 0;
        printf("%010llx %010llx %u last=%d same=%d resA=%08x resB=%08x\n", (unsigned long long)ma, (unsigned long long)mb, k, last, same, trial_result(A), trial_result(B));
    }
    return 0;
}

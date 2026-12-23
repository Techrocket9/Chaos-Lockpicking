/* chamber_check.c: whole trials of chamber.h against the game's dumps.
   Build (repo root):  cc -O2 -ffp-contract=off -o extracted/levels/3V8-C74-BMF/simwork/chamber/chamber_check \
                           levels/3V8-C74-BMF/sim/chamber_check.c -lm
   Run:                chamber_check [-dumphit] [-v] <name> ...      (name = the 10-hex-digit input mask)
   For each trial: trial_init(mask), then one frame at a time, the hit phase's decisions from hit.h (default) or
   from the dump (-dumphit: thrown by a carrier, bounce off an enemy, Bob-omb touch, spring push, claw candidate,
   read the way the parts' checkers read them). After every update every actor of the model is compared with the
   game's record of that update (x, y, vx, vy, state for Bob-ombs and items, the hand for claws, the position for
   carriers); the first difference of each kind of actor is reported, and whether the model gave up and when.
   Dumps: runs/itemw_trace/<name>.mem if present (0x1800-byte records: the springs' press), else runs/ref_trace. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct Trial; struct ChHit;
static void hit_cmp(const struct Trial *T, const struct ChHit *g, const struct ChHit *m);
#define CH_HITCMP hit_cmp
static void ch_trace(const struct Trial *T, int where, int a);
#ifndef CH_TRACE
#define CH_TRACE(T, w, a) ch_trace(T, w, a)
#endif
static int trace_on;
#define ITEM_TRACE_HIT(it, h, px, py) do { if (trace_on) printf("      query %u: from %.6f %.6f to %.6f %.6f -> %.6f %.6f flags %x owners %d %d %d %d sides %d %d\n", (it)->serial, px, py, (it)->x, (it)->y, (h)->x, (h)->y, (h)->flags, (h)->hit_owner[0], (h)->hit_owner[1], (h)->hit_owner[2], (h)->hit_owner[3], (h)->side_id[0], (h)->side_id[1]); } while (0)
#include "chamber.h"
/* CHTRACE=<from>:<to>: the model's actors inside each frame (after each claw's first half, each item, each Bob-omb,
   each claw's second half) */
static void ch_trace(const Trial *T, int where, int a) {
    static int lo = -1, hi = -1; const char *e;
    if (lo < 0) { lo = 0; hi = -1; if ((e = getenv("CHTRACE"))) sscanf(e, "%d:%d", &lo, &hi); }
    trace_on = T->t >= lo && T->t <= hi;
    if (T->t < lo || T->t > hi) return;
    if (where == 1 || where == 4) printf("    [%d] claw %d %s hand %.6f %.6f v %.6f %.6f\n", T->t, a ? 237 : 228, where == 1 ? "pass1" : "pass2", T->claw[a].hx, T->claw[a].hy, T->claw[a].vx, T->claw[a].vy);
    else if (where == 2) printf("    [%d] item %u after its update: %.6f %.6f f658 %llx on %d sides %d %d\n", T->t, T->item[a].serial, T->item[a].x, T->item[a].y, (unsigned long long)T->item[a].f658, T->item[a].on_id, T->item[a].side_last[0], T->item[a].side_last[1]);
    else if (where == 3) printf("    [%d] bob %d after its update: %.6f %.6f f658 %llx on %d\n", T->t, 221 + a, T->bob[a].x, T->bob[a].y, (unsigned long long)T->bob[a].f658, T->bob[a].on_id);
    if (where == 1 || where == 4) for (int j = 0; j < T->nitem; j++) if (T->ci[j].on && T->ci[j].carried) printf("        held item %u at %.6f %.6f\n", T->item[j].serial, T->item[j].x, T->item[j].y);
}
/* with -cmphit (and -dumphit): print every update where hit.h's decisions differ from the dump's */
static int cmphit;
static void hit_str(const Trial *T, const ChHit *h, char *o) {
    int n = 0;
    for (int e = 0; e < h->nthrow; e++) n += sprintf(o + n, " thr%s%d/%u", h->thr[e].kind ? "B" : "I", h->thr[e].kind ? 221 + h->thr[e].idx : (int)T->item[h->thr[e].idx].serial, h->thr[e].dir);
    for (int e = 0; e < h->nbounce; e++) n += sprintf(o + n, " bnc%d/%s%s", (int)T->item[h->bnc[e].idx].serial, h->bnc[e].side ? "side" : "top", h->bnc[e].strong ? "!" : "");
    for (int i = 0; i < CH_NBOB; i++) if (h->bob_touch >> i & 1) n += sprintf(o + n, " touch%d", 221 + i);
    for (int i = 0; i < CH_NBOB; i++) if (h->bob_blast >> i & 1) n += sprintf(o + n, " blast%d", 221 + i);
    for (int e = 0; e < h->npush; e++) if (h->push[e].x != 0.0f || h->push[e].y != 0.0f) n += sprintf(o + n, " push%d/%g", (int)T->item[h->push[e].idx].serial, h->push[e].x);
    for (int k = 0; k < 2; k++) if (h->cand[k]) n += sprintf(o + n, " cand%d=%d", k ? 237 : 228, h->cand[k]);
    o[n] = 0;
}
static void hit_cmp(const Trial *T, const ChHit *g, const ChHit *m) {
    char a[2048], b[2048];
    if (!cmphit) return;
    hit_str(T, g, a); hit_str(T, m, b);
    if (strcmp(a, b)) printf("  hit %d game:%s | hit.h:%s\n", T->t, a, b);
}

typedef struct { long long pos; unsigned long long addr; unsigned serial; unsigned short prof, len; const unsigned char *data; } Rec;
typedef struct { unsigned char *buf; size_t size; Rec *rec; int nrec; } Dump;
static int load_dump(const char *path, Dump *d) {
    FILE *f = fopen(path, "rb"); size_t o = 0; int n = 0;
    if (!f) return 0;
    fseek(f, 0, SEEK_END); d->size = (size_t)ftell(f); fseek(f, 0, SEEK_SET);
    d->buf = (unsigned char *)malloc(d->size); if (fread(d->buf, 1, d->size, f) != d->size) { fclose(f); return 0; } fclose(f);
    while (o + 24 <= d->size) { unsigned short ln; memcpy(&ln, d->buf + o + 22, 2); o += 24 + ln; n++; }
    d->rec = (Rec *)malloc(sizeof(Rec) * (size_t)(n ? n : 1)); d->nrec = 0; o = 0;
    while (o + 24 <= d->size) { Rec *r = &d->rec[d->nrec++];
        memcpy(&r->pos, d->buf + o, 8); memcpy(&r->addr, d->buf + o + 8, 8); memcpy(&r->serial, d->buf + o + 16, 4);
        memcpy(&r->prof, d->buf + o + 20, 2); memcpy(&r->len, d->buf + o + 22, 2); r->data = d->buf + o + 24; o += 24 + r->len; }
    return 1;
}
static const Rec *find_rec(const Dump *d, unsigned serial, long long pos) {
    int lo = 0, hi = d->nrec;
    while (lo < hi) { int m = (lo + hi) / 2; if (d->rec[m].pos < pos) lo = m + 1; else hi = m; }
    for (; lo < d->nrec && d->rec[lo].pos == pos; lo++) if (d->rec[lo].serial == serial) return &d->rec[lo];
    return NULL;
}
static unsigned long long ru(const Rec *r, int off, int size) { unsigned long long v = 0; if (off + size <= r->len) memcpy(&v, r->data + off, (size_t)size); return v; }
static float rf(const Rec *r, int off) { float v = 0; if (off + 4 <= r->len) memcpy(&v, r->data + off, 4); return v; }

/* ---- the hit phase's decisions read from the dump of update t (one small interface: fill a ChHit) ---- */
static void hit_from_dump(const Trial *T, const Dump *d, long long t, ChHit *h) {
    memset(h, 0, sizeof *h); for (int i = 0; i < CH_NBOB; i++) h->t2e0[i] = -1;
    for (int i = 0; i < CH_NBOB; i++) if (T->bob_on[i] == 1) {
        const Rec *r = find_rec(d, 221 + i, t); if (!r) continue;
        if (ru(r, 0x400, 4) == 12 && ru(r, 0x404, 4) == 0 && (ru(r, 0x419, 1) & 1) && ru(r, 0x2e4, 4) == 2 && h->nthrow < CH_MAXEV) {
            h->thr[h->nthrow].kind = 1; h->thr[h->nthrow].idx = i; h->thr[h->nthrow].dir = (ru(r, 0x658, 8) & 0x40000) ? 1u : 0u; h->nthrow++; }
        if (ru(r, 0x528, 4) & 0x8000000) h->bob_touch |= 1u << i;
        { const Rec *r0 = find_rec(d, 221 + i, t - 1); if ((ru(r, 0x520, 4) & 0x400) && r0 && !(ru(r0, 0x520, 4) & 0x400) && ru(r, 0x400, 4) == 4) h->bob_blast |= 1u << i; }
        { const Rec *r0 = find_rec(d, 221 + i, t - 1); int now = (int)ru(r, 0x2e0, 4), was = r0 ? (int)ru(r0, 0x2e0, 4) - 1 : 0;
          if (was < 0) was = 0; h->t2e0[i] = now != was ? now : -1; }
    }
    for (int j = 0; j < T->nitem; j++) if (T->ci[j].on) {
        const Rec *r = find_rec(d, T->item[j].serial, t); if (!r) continue;
        if (ru(r, 0x400, 4) == 12 && ru(r, 0x404, 4) == 0 && (ru(r, 0x419, 1) & 1) && ru(r, 0x2e4, 4) == 2 && h->nthrow < CH_MAXEV) {
            h->thr[h->nthrow].kind = 0; h->thr[h->nthrow].idx = j; h->thr[h->nthrow].dir = (ru(r, 0x658, 8) & 0x40000) ? 1u : 0u; h->nthrow++; }
        const Rec *r0 = find_rec(d, T->item[j].serial, t - 1);
        int newhold = r0 && (ru(r, 0x524, 4) & 0x80000) && !(ru(r0, 0x524, 4) & 0x80000);
        if (ru(r, 0x688, 4) == 30 && (!r0 || ru(r0, 0x688, 4) != 30 || !(ru(r, 0x524, 4) & 0x80000)) && !newhold && h->nbounce < CH_MAXEV) {
            float v = rf(r, 0x240), sp = rf(r, 0x274); const Item *it = &T->item[j];
            h->bnc[h->nbounce].idx = j; h->bnc[h->nbounce].ex = sp < 0.0f ? it->x + 1.0f : it->x - 1.0f;
            h->bnc[h->nbounce].strong = fabsf(sp) == 1.75f; h->bnc[h->nbounce].side = v == 0.8f;
            h->bnc[h->nbounce].keep = !(v == 0.8f) && v != 1.75f; h->nbounce++; }
        if (T->item[j].prof == 48 && r->len >= 0x17ac && h->npush < CH_MAXEV) { h->push[h->npush].idx = j; h->push[h->npush].x = rf(r, 0x17a4); h->push[h->npush].y = rf(r, 0x17a8); h->npush++; }
    }
    for (int k = 0; k < 2; k++) if (T->claw_on[k]) {
        const Rec *r = find_rec(d, k == 0 ? 228 : 237, t); if (!r) continue;
        if (!r->data[0x5d4] && ru(r, 0x5f8, 4)) { h->cand[k] = (int32_t)ru(r, 0x5f8, 4); h->cand_d[k] = 0.0f; }
    }
}

/* ---- comparison ---- */
enum { K_BOB, K_ITEM, K_CLAW, K_CAR, K_N };
static const char *KN[K_N] = { "Bob-omb", "item", "claw", "carrier" };
typedef struct { long long t; unsigned serial; char what[160]; long long n, ok; } First;
static void note(First *F, int k, long long t, unsigned s, const char *w) { if (F[k].t == 0) { F[k].t = t; F[k].serial = s; snprintf(F[k].what, sizeof F[k].what, "%s", w); } }
static int fdiff(float a, float b) { return memcmp(&a, &b, 4) != 0; }

int main(int argc, char **argv) {
    int dumphit = 0, verbose = 0, ai = 1;
    const char *root = "extracted/levels/3V8-C74-BMF/runs";
    for (; ai < argc && argv[ai][0] == '-'; ai++) {
        if (!strcmp(argv[ai], "-dumphit")) dumphit = 1; else if (!strcmp(argv[ai], "-cmphit")) { dumphit = 1; cmphit = 1; } else if (!strcmp(argv[ai], "-v")) verbose = 1;
        else if (!strcmp(argv[ai], "-root") && ai + 1 < argc) root = argv[++ai];
    }
    for (; ai < argc; ai++) {
        char path[1024]; Dump od; Trial *T = (Trial *)malloc(sizeof(Trial)); First F[K_N]; uint64_t mask = strtoull(argv[ai], 0, 16);
        memset(F, 0, sizeof F);
        snprintf(path, sizeof path, "%s/itemw_trace/%s.mem", root, argv[ai]);
        if (!load_dump(path, &od)) { snprintf(path, sizeof path, "%s/ref_trace/%s.mem", root, argv[ai]); if (!load_dump(path, &od)) { fprintf(stderr, "no dump %s\n", argv[ai]); return 1; } }
        trial_init(T, mask);
        while (!trial_done(T)) {
            long long t = T->t; ChHit h; char w[160];
            if (dumphit && t > 2200) { /* decisions of update t are read after the frame's actors moved: take the
                                          dump of t (the hit phase's effects are in it) */
                hit_from_dump(T, &od, t, &h); trial_step_hit(T, &h);
            } else trial_step(T, 1);
            if (t <= 2200 || t > CH_LAST) continue;   /* (acc6: to the end, CH_END) */
            if (getenv("CHDBG")) { unsigned ds = (unsigned)atoi(getenv("CHDBG")); long long d0 = getenv("CHFROM") ? atoll(getenv("CHFROM")) : 0;
                if (t >= d0 && t < d0 + 8) {
                    for (int i = 0; i < CH_NBOB; i++) if (221 + i == (int)ds) { const Rec *r = find_rec(&od, ds, t); const Bob *b = &T->bob[i];
                        if (r) printf("  [%lld] bob %u model x %.9g y %.9g vx %.9g vy %.9g st %d f658 %llx f524 %x on %d | game x %.9g y %.9g vx %.9g vy %.9g st %u f658 %llx f524 %x\n", t, ds, b->x, b->y, b->vx, b->vy, b->state, (unsigned long long)b->f658, b->f524, b->on_id,
                            rf(r, 0x230), rf(r, 0x234), rf(r, 0x23c), rf(r, 0x240), (unsigned)ru(r, 0x400, 4), ru(r, 0x658, 8), (unsigned)ru(r, 0x524, 4)); }
                    for (int j = 0; j < T->nitem; j++) if (T->item[j].serial == ds) { const Rec *r = find_rec(&od, ds, t); const Item *b = &T->item[j];
                        if (r) printf("  [%lld] item %u model x %.9g y %.9g vx %.9g vy %.9g st %d f658 %llx f524 %x on %d press %g | game x %.9g y %.9g vx %.9g vy %.9g st %u f658 %llx f524 %x press %g\n", t, ds, b->x, b->y, b->vx, b->vy, b->state, (unsigned long long)b->f658, b->f524, b->on_id, b->press,
                            rf(r, 0x230), rf(r, 0x234), rf(r, 0x23c), rf(r, 0x240), (unsigned)ru(r, 0x400, 4), ru(r, 0x658, 8), (unsigned)ru(r, 0x524, 4), rf(r, 0x16ac)); } } }
            for (int i = 0; i < CH_NBOB; i++) if (T->bob_on[i]) {
                const Rec *r = find_rec(&od, 221 + i, t); const Bob *b = &T->bob[i];
                if (!r) { if (T->bob_on[i] == 1) note(F, K_BOB, t, 221 + i, "model has it, game does not"); continue; }
                F[K_BOB].n++;
                if (T->bob_on[i] >= 2) { if (ru(r, 0x400, 4) != 4) note(F, K_BOB, t, 221 + i, T->bob_on[i] == 2 ? "model: dead" : "model: knocked out"); else F[K_BOB].ok++; continue; }
                if (fdiff(b->x, rf(r, 0x230)) || fdiff(b->y, rf(r, 0x234)) || fdiff(b->vx, rf(r, 0x23c)) || fdiff(b->vy, rf(r, 0x240)) || (unsigned)b->state != ru(r, 0x400, 4)) {
                    snprintf(w, sizeof w, "x %.6g/%.6g y %.6g/%.6g vy %.6g/%.6g state %d/%u", b->x, rf(r, 0x230), b->y, rf(r, 0x234), b->vy, rf(r, 0x240), b->state, (unsigned)ru(r, 0x400, 4));
                    note(F, K_BOB, t, 221 + i, w);
                } else F[K_BOB].ok++;
            }
            for (int j = 0; j < T->nitem; j++) if (T->ci[j].on) {
                const Item *it = &T->item[j]; const Rec *r = find_rec(&od, it->serial, t);
                if (!r) continue;
                F[K_ITEM].n++;
                if (fdiff(it->x, rf(r, 0x230)) || fdiff(it->y, rf(r, 0x234)) || fdiff(it->vx, rf(r, 0x23c)) || fdiff(it->vy, rf(r, 0x240)) || (unsigned)it->state != ru(r, 0x400, 4)) {
                    snprintf(w, sizeof w, "x %.6g/%.6g y %.6g/%.6g vy %.6g/%.6g state %d/%u", it->x, rf(r, 0x230), it->y, rf(r, 0x234), it->vy, rf(r, 0x240), it->state, (unsigned)ru(r, 0x400, 4));
                    note(F, K_ITEM, t, it->serial, w);
                } else F[K_ITEM].ok++;
            }
            for (int k = 0; k < 2; k++) if (T->claw_on[k]) {
                const Rec *r = find_rec(&od, k == 0 ? 228 : 237, t); if (!r) continue;
                F[K_CLAW].n++;
                if (fdiff(T->claw[k].hx, rf(r, 0x230)) || fdiff(T->claw[k].hy, rf(r, 0x234))) { snprintf(w, sizeof w, "hand %.6g,%.6g / %.6g,%.6g", T->claw[k].hx, T->claw[k].hy, rf(r, 0x230), rf(r, 0x234)); note(F, K_CLAW, t, k == 0 ? 228 : 237, w); }
                else F[K_CLAW].ok++;
            }
            for (int k = 0; k < 2; k++) if (T->car_on[k]) {
                const Rec *r = find_rec(&od, k == 0 ? 258 : 260, t); if (!r) continue;
                F[K_CAR].n++;
                if (fdiff(T->car[k].tr.x, rf(r, 0x230)) || fdiff(T->car[k].tr.y, rf(r, 0x234))) { snprintf(w, sizeof w, "%.6g,%.6g / %.6g,%.6g", T->car[k].tr.x, T->car[k].tr.y, rf(r, 0x230), rf(r, 0x234)); note(F, K_CAR, t, k == 0 ? 258 : 260, w); }
                else F[K_CAR].ok++;
            }
            if (verbose && (t % 500) == 0) fprintf(stderr, "%s %lld\n", argv[ai], t);
        }
        printf("%s (%s): result %05x, gave up %s (flags %x at update %d), dead %d\n", argv[ai], dumphit ? "hit decisions from the dump" : "hit.h",
               trial_result(T), T->gave ? "yes" : "no", T->gave, T->t - 1, T->dead);
        for (int i = 0; i < CH_NBOB; i++) if (T->bob[i].gap) printf("  gap: Bob-omb %d gap %x state %d sub12 %d\n", 221 + i, T->bob[i].gap, T->bob[i].state, T->bob[i].s12_sub);
        for (int j = 0; j < T->nitem; j++) if (T->item[j].gap) printf("  gap: item %u gap %x state %d sub12 %d sub16 %d\n", T->item[j].serial, T->item[j].gap, T->item[j].state, T->item[j].s12_sub, T->item[j].s16_sub);
        for (int k = 0; k < K_N; k++) {
            if (F[k].t) printf("  %-8s exact %lld / %lld actor-updates; first difference update %lld serial %u: %s\n", KN[k], F[k].ok, F[k].n, F[k].t, F[k].serial, F[k].what);
            else printf("  %-8s exact %lld / %lld actor-updates; no difference\n", KN[k], F[k].ok, F[k].n);
        }
        free(od.buf); free(od.rec); free(T);
    }
    return 0;
}

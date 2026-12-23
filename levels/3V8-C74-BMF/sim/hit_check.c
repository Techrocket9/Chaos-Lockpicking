/* hit_check.c: the check of hit.h on the dumps (the hit phase of 3V8-C74-BMF's chamber, and a spring's rider search).

   Build and run (repo root):
     cc -O2 -ffp-contract=off -o extracted/levels/3V8-C74-BMF/simwork/hit/hit_check levels/3V8-C74-BMF/sim/hit_check.c -lm
     extracted/levels/3V8-C74-BMF/simwork/hit/hit_check [-v N] <name> ...
   For every update t of 2201..4930 it builds the hit boxes from the final positions of update t (runs/itemw_trace:
   profiles 136, 28, 48, 49, 70, 36 at 0x1800 bytes), calls hit.h's decisions for every pair that meets, and compares
   with the events the dump of update t shows (detected as the parts' checkers detect them). The P-switch's box mode
   and the items' collision cores come from runs/itemwB_trace, the Bob-ombs' cores from runs/bobw_trace (rider search).
   Reports per event kind: observed, predicted right, missed, false. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hit.h"

typedef struct { long long pos; unsigned long long addr; unsigned serial; unsigned short prof, len; const unsigned char *data; } Rec;
typedef struct { unsigned char *buf; size_t size; Rec *rec; int nrec; } Dump;
static int load_dump(const char *path, Dump *d) {
    FILE *f = fopen(path, "rb"); if (!f) { perror(path); return 0; }
    fseek(f, 0, SEEK_END); d->size = (size_t)ftell(f); fseek(f, 0, SEEK_SET);
    d->buf = (unsigned char *)malloc(d->size); if (fread(d->buf, 1, d->size, f) != d->size) { fclose(f); return 0; } fclose(f);
    size_t o = 0; int n = 0;
    while (o + 24 <= d->size) { unsigned short ln; memcpy(&ln, d->buf + o + 22, 2); o += 24 + ln; n++; }
    d->rec = (Rec *)malloc(sizeof(Rec) * (size_t)(n ? n : 1)); d->nrec = 0; o = 0;
    while (o + 24 <= d->size) {
        Rec *r = &d->rec[d->nrec++];
        memcpy(&r->pos, d->buf + o, 8); memcpy(&r->addr, d->buf + o + 8, 8); memcpy(&r->serial, d->buf + o + 16, 4);
        memcpy(&r->prof, d->buf + o + 20, 2); memcpy(&r->len, d->buf + o + 22, 2); r->data = d->buf + o + 24; o += 24 + r->len;
    }
    return 1;
}
static int first_at(const Dump *d, long long pos) { int lo = 0, hi = d->nrec; while (lo < hi) { int m = (lo + hi) / 2; if (d->rec[m].pos < pos) lo = m + 1; else hi = m; } return lo; }
static const Rec *find_rec(const Dump *d, unsigned serial, long long pos) {
    if (!d) return NULL;
    for (int lo = first_at(d, pos); lo < d->nrec && d->rec[lo].pos == pos; lo++) if (d->rec[lo].serial == serial) return &d->rec[lo];
    return NULL;
}
static unsigned long long ru(const Rec *r, int off, int size) { unsigned long long v = 0; memcpy(&v, r->data + off, (size_t)size); return v; }
static float rf(const Rec *r, int off) { float v; memcpy(&v, r->data + off, 4); return v; }
static int pre_timer(const Rec *prev, int off) { int v = prev ? (int)ru(prev, off, 4) - 1 : 0; return v < 0 ? 0 : v; }

enum { E_THROW, E_BOUNCE, E_PUSH, E_BOBTOUCH, E_RIDER, E_LIST, NE };
static const char *ename[NE] = { "carrier throws an item or a Bob-omb", "P-switch bounces off a Bob-omb",
                                 "spring-spring push (+0x17a4, value)", "Bob-omb touches Bob-omb (+0x528 bit 27)",
                                 "spring's rider search (holds)", "carrier's list (slot ids and timers)" };
static long obs_n[NE], ok_n[NE], miss_n[NE], false_n[NE], detail_bad[NE];
static int verbose;
#define MAXA 128
typedef struct { const Rec *r; HitBox b; } Act;

static void report(int k, int obs, int pred, long long t, unsigned s, const char *what) {
    if (obs && pred) ok_n[k]++; else if (obs) { miss_n[k]++; if (verbose-- > 0) printf("  missed  %-40s %lld serial %u %s\n", ename[k], t, s, what); }
    else if (pred) { false_n[k]++; if (verbose-- > 0) printf("  false   %-40s %lld serial %u %s\n", ename[k], t, s, what); }
    if (obs) obs_n[k]++;
}
/* the thing's chosen feet record's owner (slot 2 = another actor's shape), from its collision core */
static int ground_owner(const Rec *r, int core) {
    int sl = (int)ru(r, core + 0x3d0, 4), o;
    if (sl != 2) return -1;
    o = core + 1000 + 3 * 0x188 + 2 * 0x38;
    if (!r->data[o]) return -1;
    return (int)(ru(r, o + 0x20, 8) & 0xffffffffu);
}

int main(int argc, char **argv) {
    const char *root = "extracted/levels/3V8-C74-BMF/runs"; int ai = 1;
    for (; ai < argc && argv[ai][0] == '-'; ai++) if (!strcmp(argv[ai], "-v") && ai + 1 < argc) verbose = atoi(argv[++ai]);
    if (ai >= argc) { fprintf(stderr, "usage: hit_check [-v N] <name> ...\n"); return 2; }
    for (; ai < argc; ai++) {
        char path[1024]; Dump od, bd, bob; int have_bob;
        snprintf(path, sizeof path, "%s/itemw_trace/%s.mem", root, argv[ai]); if (!load_dump(path, &od)) return 1;
        snprintf(path, sizeof path, "%s/itemwB_trace/%s.mem", root, argv[ai]); if (!load_dump(path, &bd)) return 1;
        snprintf(path, sizeof path, "%s/bobw_trace/%s.mem", root, argv[ai]); have_bob = load_dump(path, &bob);
        for (long long t = 2201; t <= 4930; t++) {
            Act A[MAXA]; int n = 0;
            for (int lo = first_at(&od, t); lo < od.nrec && od.rec[lo].pos == t && n < MAXA; lo++) {
                const Rec *r = &od.rec[lo]; float x = rf(r, 0x230), y = rf(r, 0x234);
                if (r->prof == 70) hit_box_carrier(&A[n].b, x, y, (int)r->serial);
                else if (r->prof == 48) hit_box_spring(&A[n].b, x, y, (int)r->serial);
                else if (r->prof == 49) { if (ru(r, 0x400, 4) == 14) continue; hit_box_pswitch(&A[n].b, x, y, (int)r->serial); }
                else if (r->prof == 136) hit_box_bobomb(&A[n].b, x, y, (int)r->serial);
                else continue;
                A[n].r = r; n++;
            }
            /* predictions */
            int pthrow[MAXA], pleft[MAXA], pbounce[MAXA], pbob[MAXA], pthrower[MAXA], lidx[MAXA]; float push[MAXA]; int ppush[MAXA];
            for (int i = 0; i < n; i++) { pthrow[i] = 0; pleft[i] = 0; pbounce[i] = 0; pbob[i] = 0; push[i] = 0.0f; ppush[i] = 0; pthrower[i] = -1; }
            /* the collider list's order (hit.h hit_pair_key): the frame's update order; items and carriers by their y at
               the start of the frame (equal y: profile ascending, newer first), then the Bob-ombs, newer first */
            for (int i = 0; i < n; i++) {
                const Rec *a = A[i].r, *ap = find_rec(&od, a->serial, t - 1); float ya = ap ? rf(ap, 0x234) : rf(a, 0x234); int k = 0;
                for (int j = 0; j < n; j++) {
                    const Rec *b = A[j].r, *bp = find_rec(&od, b->serial, t - 1); float yb = bp ? rf(bp, 0x234) : rf(b, 0x234); int before;
                    if (j == i) continue;
                    if ((a->prof == 136) != (b->prof == 136)) before = b->prof != 136;
                    else if (a->prof == 136) before = b->serial > a->serial;
                    else if (yb != ya) before = yb < ya;
                    else before = b->prof != a->prof ? b->prof < a->prof : b->serial > a->serial;
                    k += before;
                }
                lidx[i] = k;
            }
            for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) {
                const Rec *a = A[i].r, *b = A[j].r;
                if (i == j || !hit_meets(&A[i].b, &A[j].b)) continue;
                if (a->prof == 70 && b->prof != 70) {           /* the carrier's callback, for the other one */
                    HitSlots sl; HitThrowee o; const Rec *bp = find_rec(&od, b->serial, t - 1); int left;
                    for (int k = 0; k < 10; k++) { sl.id[k] = (int)(ru(a, 0x16d0 + 8 * k, 8) & 0xffffffffu); sl.tm[k] = (int)ru(a, 0x1720 + 4 * k, 4); }
                    o.x = rf(b, 0x230); o.x_prev = rf(b, 0x304); o.state = bp ? (int)ru(bp, 0x400, 4) : (int)ru(b, 0x400, 4);
                    o.t2e4 = pre_timer(bp, 0x2e4); o.tc38 = pre_timer(bp, 0xc38);
                    o.f520 = (unsigned)ru(b, 0x520, 4); o.f524 = (unsigned)ru(b, 0x524, 4); o.f528 = (unsigned)ru(b, 0x528, 4); o.f52c = (unsigned)ru(b, 0x52c, 4);
                    if (hit_carrier_throw(&A[i].b, &A[j].b, &sl, &o, &left, lidx[i] < lidx[j])) { pthrow[j] = 1; pleft[j] = left; pthrower[j] = i; }
                }
                if (a->prof == 49 && b->prof == 136) {          /* the P-switch's callback with an enemy */
                    const Rec *ab = find_rec(&bd, a->serial, t), *bp = find_rec(&od, b->serial, t - 1);
                    HitBouncer it; HitEnemy e; int strong, k;
                    if (!ab) continue;
                    it.prof = 49; it.box_mode = (int)ru(ab, (int)(ru(ab, 0x6e8, 8) - ab->addr) + 0x148, 4);
                    it.y = rf(a, 0x234); it.state = (int)ru(a, 0x400, 4); it.f524 = (unsigned)ru(a, 0x524, 4); it.d25 = a->data[0xd25];
                    e.y = rf(b, 0x234); e.vy = rf(b, 0x240); e.f524 = (unsigned)ru(b, 0x524, 4); e.b536 = b->data[0x536]; e.t2e0 = pre_timer(bp, 0x2e0);
                    k = hit_item_enemy(&A[i].b, &A[j].b, &it, &e, &strong);
                    if (k) pbounce[i] = k;
                }
                if (a->prof == 48 && b->prof == 48 && i < j) {
                    float pa = 0.0f, pb = 0.0f;
                    if (hit_spring_spring(&A[i].b, &A[j].b, a->data[0x17ac], b->data[0x17ac], (int)ru(a, 0x400, 4), (int)ru(b, 0x400, 4), &pa, &pb)) {
                        push[i] = push[i] + pa; push[j] = push[j] + pb; ppush[i] = ppush[j] = 1; }   /* (one partner each here) */
                }
            }
            /* Bob-omb against Bob-omb, after the throws: one the carrier throws in the phase is tested with the facing
               the throw gives it (the carrier's pair first) */
            for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) {
                const Rec *a = A[i].r, *b = A[j].r; float face;
                if (i == j || a->prof != 136 || b->prof != 136) continue;
                face = pthrow[i] ? (pleft[i] ? -1.0f : 1.0f) : (ru(a, 0x26c, 4) == 0 ? 1.0f : -1.0f);
                if (hit_bob_bob(&A[i].b, &A[j].b, rf(a, 0x23c), face)) { int keep = 1;
                    if (pthrow[i] && pthrower[i] >= 0) {   /* the pair order (hit.h hit_pair_key): the touch before the throw -> no bit */
                        int li = lidx[i], lj = lidx[j], lc = lidx[pthrower[i]];
                        uint64_t kt = hit_pair_key(&A[i].b, li, &A[pthrower[i]].b, lc);   /* carriers are always earlier than Bob-ombs */
                        uint64_t kb = li > lj ? hit_pair_key(&A[i].b, li, &A[j].b, lj) : hit_pair_key(&A[j].b, lj, &A[i].b, li);
                        if (kb < kt) {   /* the touch comes first: tested with the facing before the throw (the throw does not clear bit 27) */
                            const Rec *ap0 = find_rec(&od, a->serial, t - 1);
                            float f0 = ap0 ? (ru(ap0, 0x26c, 4) == 0 ? 1.0f : -1.0f) : face;
                            keep = hit_bob_bob(&A[i].b, &A[j].b, rf(a, 0x23c), f0);
                        }
                    }
                    if (keep) pbob[i] = 1;
                    if (pthrow[i] && getenv("HCTT")) { const Rec *ap = find_rec(&od, a->serial, t - 1);
                        printf("  TT keep %d %lld %u vs %u: bit %d face %g left %d vx %g other x %g me x %g st_prev %d 26c_prev %d 2e4p %d\n", keep, t, a->serial, b->serial, (ru(a, 0x528, 4) & 0x8000000) != 0, face, pleft[i], rf(a, 0x23c), rf(b, 0x230), rf(a, 0x230), ap ? (int)ru(ap, 0x400, 4) : -1, ap ? (int)ru(ap, 0x26c, 4) : -1, ap ? (int)ru(ap, 0x2e4, 4) : -1); } }
            }
            /* (a Bob-omb the carrier throws in the same phase keeps bit 27 in 29 cases and not in 4: which callback runs
               first, i.e. the pair order, which is not modelled; left as 4 false) */
            /* observations, compared */
            for (int i = 0; i < n; i++) {
                const Rec *r = A[i].r, *rp = find_rec(&od, r->serial, t - 1);
                if (!rp) continue;
                if (r->prof != 70) {
                    int thr = ru(r, 0x400, 4) == 12 && ru(r, 0x404, 4) == 0 && (r->data[0x419] & 1) && ru(r, 0x2e4, 4) == 2;
                    report(E_THROW, thr, pthrow[i], t, r->serial, "");
                    if (thr && pthrow[i] && pleft[i] != !!(ru(r, 0x658, 8) & 0x40000)) { detail_bad[E_THROW]++; if (verbose-- > 0) printf("  direction wrong: %lld serial %u\n", t, r->serial); }
                }
                if (r->prof == 49) {
                    int newhold = (ru(r, 0x524, 4) & 0x80000) && !(ru(rp, 0x524, 4) & 0x80000);
                    int bo = ru(r, 0x688, 4) == 30 && !newhold;
                    report(E_BOUNCE, bo, pbounce[i] != 0, t, r->serial, "");
                    if (bo && pbounce[i] && ((rf(r, 0x240) == 0.8f) != (pbounce[i] == 2))) detail_bad[E_BOUNCE]++;
                }
                if (r->prof == 48) {
                    float v = rf(r, 0x17a4);
                    report(E_PUSH, v != 0.0f, ppush[i], t, r->serial, "");
                    if (v != 0.0f && ppush[i] && memcmp(&v, &push[i], 4)) { detail_bad[E_PUSH]++; if (verbose-- > 0) printf("  push value: %lld serial %u model %.9g game %.9g\n", t, r->serial, push[i], v); }
                }
                if (r->prof == 136) report(E_BOBTOUCH, (ru(r, 0x528, 4) & 0x8000000) != 0, pbob[i], t, r->serial, "");
            }
            /* the carriers' lists: the dumped list of t - 1, the touches of the springs whose feet record of t names the
               carrier (those before the carrier in the frame's y order first), the carrier's countdown, the later touches */
            for (int i = 0; i < n; i++) {
                const Rec *a = A[i].r, *ap = find_rec(&od, a->serial, t - 1); HitSlots sl; int obs = 0, bad = 0;
                if (a->prof != 70 || !ap) continue;
                for (int k = 0; k < 10; k++) { sl.id[k] = (int)(ru(ap, 0x16d0 + 8 * k, 8) & 0xffffffffu); sl.tm[k] = (int)ru(ap, 0x1720 + 4 * k, 4); }
                for (int pass = 0; pass < 3; pass++) {
                    if (pass == 1) { hit_slots_step(&sl); continue; }
                    for (int j = 0; j < n; j++) {
                        const Rec *r = A[j].r, *rp = find_rec(&od, r->serial, t - 1), *cr = find_rec(&bd, r->serial, t); int core, before;
                        if (r->prof != 48 || !cr || !rp || !hit_slots_listed(r->prof, r->data[0x2b8])) continue;
                        core = (int)(ru(cr, 0x650, 8) - cr->addr) + 0x10;
                        if (ground_owner(cr, core) != (int)a->serial) continue;
                        before = rf(rp, 0x234) <= rf(ap, 0x234);
                        if (before == (pass == 0)) hit_slots_touch(&sl, (int)r->serial);
                    }
                }
                for (int k = 0; k < 10; k++) {
                    int id = (int)(ru(a, 0x16d0 + 8 * k, 8) & 0xffffffffu), tm = (int)ru(a, 0x1720 + 4 * k, 4);
                    if (id) obs = 1;
                    if (id != sl.id[k] || tm != sl.tm[k]) bad = 1;
                }
                if (obs || bad) { report(E_LIST, obs, !bad && obs, t, a->serial, ""); if (bad) { detail_bad[E_LIST]++; if (verbose-- > 0) { printf("  list %lld carrier %u game", t, a->serial); for (int k = 0; k < 10; k++) printf(" %d:%d", (int)(ru(a, 0x16d0 + 8 * k, 8) & 0xffffffffu), (int)ru(a, 0x1720 + 4 * k, 4)); printf(" model"); for (int k = 0; k < 10; k++) printf(" %d:%d", sl.id[k], sl.tm[k]); printf("\n"); } } }
            }
            /* the springs' rider search (in their updates of frame t, from the others' feet records of update t - 1) */
            {
                int pred_rider[MAXA];
                for (int i = 0; i < n; i++) pred_rider[i] = 0;
                for (int i = 0; i < n; i++) {
                    const Rec *r = A[i].r, *rp = find_rec(&od, r->serial, t - 1), *core_rec = NULL; int core = 0, own;
                    if (r->prof != 48 && r->prof != 49 && r->prof != 136) continue;
                    if (r->prof == 136) { if (!have_bob) continue; core_rec = find_rec(&bob, r->serial, t - 1); core = 0x1e40; }
                    else { core_rec = find_rec(&bd, r->serial, t - 1); if (core_rec) core = (int)(ru(core_rec, 0x650, 8) - core_rec->addr) + 0x10; }
                    if (!core_rec || !rp) continue;
                    own = ground_owner(core_rec, core);
                    if (own < 0) continue;
                    { const Rec *sp = find_rec(&od, (unsigned)own, t); if (!sp || sp->prof != 48) continue; }
                    if (hit_spring_rider(r->prof == 136, rf(rp, 0x240), (unsigned)ru(rp, 0x520, 4), (unsigned)ru(rp, 0x524, 4))) pred_rider[i] = own;
                }
                for (int i = 0; i < n; i++) {
                    const Rec *r = A[i].r, *rp = find_rec(&od, r->serial, t - 1); int obs;
                    if (!rp || (r->prof != 48 && r->prof != 49 && r->prof != 136)) continue;
                    if (r->prof == 136 && !have_bob) continue;
                    obs = (ru(r, 0x524, 4) & 0x80000) && !(ru(rp, 0x524, 4) & 0x80000);
                    if (!obs && pred_rider[i] && !(ru(rp, 0x528, 4) & 0x4000) && (ru(r, 0x528, 4) & 0x4000)) {
                        const Rec *sp = find_rec(&od, (unsigned)pred_rider[i], t); if (sp && sp->data[0x16d8]) obs = 1;   /* held and thrown at once */
                    }
                    if (!obs && pred_rider[i] && ru(r, 0x400, 4) == 12 && ru(r, 0x404, 4) == 0 && ru(r, 0x2e4, 4) == 2) obs = 1;   /* the hold hidden by a throw */
                    report(E_RIDER, obs, pred_rider[i] != 0, t, r->serial, "");
                }
            }
        }
        printf("%s: done\n", argv[ai]);
        free(od.buf); free(od.rec); free(bd.buf); free(bd.rec); if (have_bob) { free(bob.buf); free(bob.rec); }
    }
    printf("%-44s %9s %9s %7s %6s  %s\n", "event", "observed", "right", "missed", "false", "detail wrong");
    for (int k = 0; k < NE; k++) printf("%-44s %9ld %9ld %7ld %6ld  %ld\n", ename[k], obs_n[k], ok_n[k], miss_n[k], false_n[k], detail_bad[k]);
    return 0;
}

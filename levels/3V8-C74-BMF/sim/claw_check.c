/* claw_check.c: check claw.h against the game's dumps (oracle.py --dump; see README.md here).
 *
 * Build and run from the repo root:
 *   cc -O2 -ffp-contract=off -o extracted/levels/3V8-C74-BMF/simwork/claw/claw_check levels/3V8-C74-BMF/sim/claw_check.c -lm
 *   extracted/levels/3V8-C74-BMF/simwork/claw/claw_check extracted/levels/3V8-C74-BMF/runs/ref_trace/0000000000 [-v] [-n N]
 * The argument is a trial's path without extension (<name>.mem and <name>.live are read). -v prints every
 * mismatch (default: the first N = 6 per actor and kind), -to U stops at update U (default 4930).
 *
 * One-step: the claw's (carrier's) state is taken from the dump of update t, stepped once, and compared with
 * the dump of t + 1. What the dump does not hold is carried from step to step: the track's target corner, and
 * the held thing's carry timer. Free-running: the whole state is carried from the frame the actor is made; the
 * other actors still come from the dump.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "claw.h"

#define T0 2197
#define T1 4947
#define NT (T1 - T0 + 1)
#define MAXS 1024

static unsigned char *mem; static long memlen;
static unsigned char *rec[MAXS][NT];      /* [serial][update - T0] -> the actor's bytes */
static int prof_of[MAXS], first_of[MAXS], last_of[MAXS], reclen;

typedef struct { uint32_t serial; uint16_t prof; uint8_t parked, b521; float x, y, vx, vy; uint32_t w520; } LiveRec;
static LiveRec *live[NT]; static int nlive[NT]; static float mario_x[NT], mario_y[NT];

static float F(const unsigned char *r, int o) { float v; memcpy(&v, r + o, 4); return v; }
static uint32_t U(const unsigned char *r, int o) { uint32_t v; memcpy(&v, r + o, 4); return v; }
static int32_t I(const unsigned char *r, int o) { int32_t v; memcpy(&v, r + o, 4); return v; }
static uint32_t bits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }

static void load(const char *base) {
    char p[1024]; FILE *f; long o;
    snprintf(p, sizeof p, "%s.mem", base);
    if (!(f = fopen(p, "rb"))) { perror(p); exit(1); }
    fseek(f, 0, SEEK_END); memlen = ftell(f); fseek(f, 0, SEEK_SET);
    mem = malloc(memlen); if (fread(mem, 1, memlen, f) != (size_t)memlen) { perror("read"); exit(1); } fclose(f);
    for (o = 0; o + 24 <= memlen; ) {
        int64_t pos; uint32_t serial; uint16_t prof, n;
        memcpy(&pos, mem + o, 8); memcpy(&serial, mem + o + 16, 4); memcpy(&prof, mem + o + 20, 2); memcpy(&n, mem + o + 22, 2);
        o += 24;
        if (serial < MAXS && pos >= T0 && pos <= T1) {
            rec[serial][pos - T0] = mem + o; prof_of[serial] = prof; reclen = n;
            if (!first_of[serial]) first_of[serial] = (int)pos;
            last_of[serial] = (int)pos;
        }
        o += n;
    }
    snprintf(p, sizeof p, "%s.live", base);
    if (!(f = fopen(p, "rb"))) { perror(p); exit(1); }
    for (;;) {
        struct { int64_t pos; float px, py; uint32_t count, n; } h;
        if (fread(&h, sizeof h, 1, f) != 1) break;
        LiveRec *a = malloc(sizeof(LiveRec) * (h.n ? h.n : 1));
        if (fread(a, sizeof(LiveRec), h.n, f) != h.n) break;
        if (h.pos >= T0 && h.pos <= T1) { live[h.pos - T0] = a; nlive[h.pos - T0] = (int)h.n; mario_x[h.pos - T0] = h.px; mario_y[h.pos - T0] = h.py; }
        else free(a);
    }
    fclose(f);
}

/* The frame's order (claw.md, "Update order"): rank_[serial] = place in the order of frame t + 1, from the
 * live list after update t (actors made in frame t + 1 are not in it). The update list is in ascending profile
 * id, the newest actor first within a profile; with -sorted the profiles 48..74 are then ordered by ascending y
 * (the rule of the list's sorted mode). Either way a claw (28) comes before everything it can hold. */
static int rank_[MAXS], sorted_mode;
static void frame_order(int t) {
    static int ord[4096]; static float key[4096]; static int pr_[4096];
    int n = 0, i, j;
    LiveRec *a = live[t - T0]; int m = nlive[t - T0];
    memset(rank_, -1, sizeof rank_);
    for (i = 0; i < m; i++) {                    /* the live list is in creation order */
        int s = (int)a[i].serial, pr = a[i].prof;
        for (j = 0; j < n; j++) if (pr_[j] >= pr) break;       /* before the first of the same or a higher profile */
        memmove(ord + j + 1, ord + j, sizeof(int) * (n - j)); memmove(key + j + 1, key + j, sizeof(float) * (n - j)); memmove(pr_ + j + 1, pr_ + j, sizeof(int) * (n - j));
        ord[j] = s; key[j] = a[i].y; pr_[j] = pr; n++;
    }
    if (sorted_mode) {                           /* stable insertion sort of the keyed block by y */
        int lo = 0, hi;
        while (lo < n && pr_[lo] < 0x30) lo++;
        hi = lo; while (hi < n && pr_[hi] <= 0x4a) hi++;
        for (i = lo + 1; i < hi; i++) {
            int s = ord[i], p = pr_[i]; float k = key[i];
            for (j = lo; j < i; j++) if (k < key[j]) break;
            memmove(ord + j + 1, ord + j, sizeof(int) * (i - j)); memmove(key + j + 1, key + j, sizeof(float) * (i - j)); memmove(pr_ + j + 1, pr_ + j, sizeof(int) * (i - j));
            ord[j] = s; key[j] = k; pr_[j] = p;
        }
    }
    for (i = 0; i < n; i++) if (ord[i] < MAXS) rank_[ord[i]] = i;
}

/* The carry component's offsets by profile (read from records long enough to hold the component). */
static void item_offsets(int prof, float *o20, float *o24) {
    *o20 = (prof == 136) ? -21.0f : -22.0f;      /* Bob-omb -21; spring, P-switch -22 */
    *o24 = -34.0f;
}
static int long_records;      /* the records hold the collision object and the carry component */
static void item_view(ClawItem *it, const unsigned char *r, int prof) {
    uint64_t addr, p; long co, cp;
    memset(it, 0, sizeof *it);
    it->x = F(r, 0x230); it->y = F(r, 0x234); it->vx = F(r, 0x23c); it->vy = F(r, 0x240); it->ox = F(r, 0x304);
    it->f658 = U(r, 0x658); it->b52a = r[0x52a]; it->b52e = r[0x52e]; it->state = I(r, 0x400);
    item_offsets(prof, &it->off20, &it->off24);
    it->can_take = 1; it->carried = 0;
    it->b523 = r[0x523]; it->b52f = r[0x52f]; it->b530 = r[0x530]; it->b537 = r[0x537]; it->b330 = r[0x330]; it->f32c = U(r, 0x32c);
    it->cx = F(r, 0x2f8); it->cy = F(r, 0x2fc); it->keep = 30.0f; it->sensor = 1; it->last_claw = 0;
    it->ride_x = 0.0f; it->ride_y = 0.0f; it->ride_flag = (uint8_t)(it->f658 & 1);   /* (a stand-in: equal on 99.8% of records) */
    memcpy(&addr, r - 16, 8);
    memcpy(&p, r + 0x650, 8); co = (long)(p - addr) + 0x10;
    memcpy(&p, r + 0x390, 8); cp = (long)(p - addr);
    if (co > 0 && co + 0x318 <= reclen && cp > 0 && cp + 0x48 <= reclen) {
        long_records = 1;
        it->ride_flag = r[co + 0x2b8] & 1; it->ride_x = F(r, (int)co + 0x310); it->ride_y = F(r, (int)co + 0x314);
        it->off20 = F(r, (int)cp + 0x20); it->off24 = F(r, (int)cp + 0x24); it->carried = r[cp + 0x28]; it->keep = F(r, (int)cp + 0x34);
    }
}

static void claw_from_dump(Claw *c, const unsigned char *r) {
    c->tr.x = F(r, 0x5c8); c->tr.y = F(r, 0x5cc);
    c->hx = F(r, 0x230); c->hy = F(r, 0x234); c->ox = F(r, 0x304); c->oy = F(r, 0x308);
    c->vx = F(r, 0x6a0); c->vy = F(r, 0x6a4); c->w = I(r, 0x6a8); c->ex = F(r, 0x6b0); c->ey = F(r, 0x6b4);
    c->ax = F(r, 0x768); c->ay = F(r, 0x76c); c->bx = F(r, 0x770); c->by = F(r, 0x774); c->link = F(r, 0x7e4);
    c->px = F(r, 0x5d8); c->py = F(r, 0x5dc); c->held = I(r, 0x5f8); c->cool = I(r, 0x608);
    c->hold = r[0x5d4]; c->took = r[0x5d5]; c->taut = r[0x6c8];
}
typedef struct { const char *name; int kind; int off; } Fld;   /* kind 0 float, 1 s32, 2 u8 */
static const Fld flds[] = {
    {"anchor.x", 0, 0x5c8}, {"anchor.y", 0, 0x5cc}, {"hand.x", 0, 0x230}, {"hand.y", 0, 0x234}, {"o.x", 0, 0x304}, {"o.y", 0, 0x308},
    {"v.x", 0, 0x6a0}, {"v.y", 0, 0x6a4}, {"w", 1, 0x6a8}, {"e.x", 0, 0x6b0}, {"e.y", 0, 0x6b4}, {"a.x", 0, 0x768}, {"a.y", 0, 0x76c},
    {"b.x", 0, 0x770}, {"b.y", 0, 0x774}, {"link", 0, 0x7e4}, {"p.x", 0, 0x5d8}, {"p.y", 0, 0x5dc}, {"held", 1, 0x5f8}, {"cool", 1, 0x608},
    {"hold", 2, 0x5d4}, {"took", 2, 0x5d5}, {"taut", 2, 0x6c8},
};
#define NF ((int)(sizeof flds / sizeof flds[0]))
static void claw_vals(const Claw *c, uint32_t *v) {
    float f[] = {c->tr.x, c->tr.y, c->hx, c->hy, c->ox, c->oy, c->vx, c->vy, 0, c->ex, c->ey, c->ax, c->ay, c->bx, c->by, c->link, c->px, c->py};
    int i; for (i = 0; i < 18; i++) v[i] = bits(f[i]);
    v[8] = (uint32_t)c->w; v[18] = (uint32_t)c->held; v[19] = (uint32_t)c->cool; v[20] = c->hold; v[21] = c->took; v[22] = c->taut;
}
static uint32_t dump_val(const unsigned char *r, int i) { return flds[i].kind == 2 ? r[flds[i].off] : U(r, flds[i].off); }

static int verbose, maxshow = 6, t_end = 4930;

/* One frame of one claw: state c (as after update t), result as after t + 1. Items from the dump. */
static int step_claw(Claw *c, int serial, int t, int *note) {
    ClawItem a, b; const ClawItem *pa = 0, *pb = 0; int ev, h = c->held;
    *note = 0;
    if (h > 0 && h < MAXS) {
        const unsigned char *r0 = rec[h][t - T0], *r1 = rec[h][t + 1 - T0];
        int ahead = rank_[h] >= 0 && rank_[serial] >= 0 && rank_[h] < rank_[serial];
        if (ahead) *note |= 1;
        if (ahead ? r1 != 0 : r0 != 0) { item_view(&a, ahead ? r1 : r0, prof_of[h]); pa = &a; }
        else if (r0) { item_view(&a, r0, prof_of[h]); pa = &a; }
        if (r1) { item_view(&b, r1, prof_of[h]); pb = &b; }
    }
    ev = claw_update(c, pa, mario_x[t + 1 - T0], mario_y[t + 1 - T0]);
    if (c->held != h) pb = 0;
    ev |= claw_post(c, c->hold ? pb : 0);
    return ev;
}

static void check_claw(int serial, int which) {
    Claw fr, c; int t, i, f0 = first_of[serial], bad1 = 0, n1 = 0, badf = 0, nf = 0, shown = 0, firstbad = 0, firstbadf = 0;
    int fbad[NF] = {0}, ffree[NF] = {0}; int cand_diff = 0, held_changes = 0;
    ClawTrack tr; int carry;
    claw_init(&fr, which);
    {   /* the state in the frame it is made, against claw_init */
        uint32_t v[NF]; int d = 0; claw_vals(&fr, v);
        for (i = 0; i < NF; i++) if (v[i] != dump_val(rec[serial][f0 - T0], i)) { printf("  claw %d init: %s differs (%08x, game %08x)\n", serial, flds[i].name, v[i], dump_val(rec[serial][f0 - T0], i)); d++; }
        if (!d) printf("  claw %d: claw_init equals the dump of update %d\n", serial, f0);
    }
    tr = fr.tr; carry = fr.carry_t;
    for (t = f0; t < t_end && rec[serial][t + 1 - T0]; t++) {
        const unsigned char *r0 = rec[serial][t - T0], *r1 = rec[serial][t + 1 - T0];
        uint32_t v[NF]; int note, ev, d = 0, df = 0;
        frame_order(t);
        /* one-step */
        claw_from_dump(&c, r0);
        c.tr.speed = 0.75f; c.tr.dir = tr.dir; c.tr.target = tr.target; c.carry_t = carry;
        ev = step_claw(&c, serial, t, &note);
        tr = c.tr; tr.x = F(r1, 0x5c8); tr.y = F(r1, 0x5cc); carry = c.carry_t;
        claw_vals(&c, v);
        for (i = 0; i < NF; i++) {
            uint32_t g = dump_val(r1, i);
            if (i == 18 && !r1[0x5d4]) {              /* not holding: +0x5f8 is the hit callback's candidate */
                if (v[i] != g) cand_diff++;
                continue;
            }
            if (v[i] != g) { d++; fbad[i]++; }
        }
        if (I(r0, 0x5f8) != I(r1, 0x5f8) || r0[0x5d4] != r1[0x5d4]) held_changes++;
        n1++;
        if (d) {
            bad1++; if (!firstbad) firstbad = t + 1;
            if (verbose || shown < maxshow) {
                shown++;
                printf("  claw %d one-step %d -> %d (hold %d->%d held %d->%d ev %d%s):", serial, t, t + 1, r0[0x5d4], r1[0x5d4], I(r0, 0x5f8), I(r1, 0x5f8), ev, (note & 1) ? ", item ahead" : "");
                for (i = 0; i < NF; i++) {
                    uint32_t g = dump_val(r1, i);
                    if (i == 18 && !r1[0x5d4]) continue;
                    if (v[i] != g) {
                        if (flds[i].kind == 0) { float a, b; memcpy(&a, &v[i], 4); memcpy(&b, &g, 4); printf(" %s %.9g|%.9g", flds[i].name, a, b); }
                        else printf(" %s %d|%d", flds[i].name, (int)v[i], (int)g);
                    }
                }
                printf("\n");
            }
        }
        /* free-running */
        ev = step_claw(&fr, serial, t, &note);
        claw_vals(&fr, v);
        for (i = 0; i < NF; i++) {
            uint32_t g = dump_val(r1, i);
            if (i == 18 && !r1[0x5d4]) { fr.held = (int32_t)g; continue; }      /* the candidate comes from the dump */
            if (v[i] != g) { df++; ffree[i]++; }
        }
        nf++;
        if (df) { badf++; if (!firstbadf) firstbadf = t + 1; }
    }
    printf("  claw %d: one-step %d of %d updates exact (%d differ, first at %d); free-running %d of %d exact (first difference at %d); %d updates with a change of hold or handle; candidate differs on %d\n",
           serial, n1 - bad1, n1, bad1, firstbad, nf - badf, nf, firstbadf, held_changes, cand_diff);
    if (bad1) { printf("    one-step differences by field:"); for (i = 0; i < NF; i++) if (fbad[i]) printf(" %s %d", flds[i].name, fbad[i]); printf("\n"); }
}

static void check_carrier(int serial, int which) {
    Carrier fr, c; int t, f0 = first_of[serial], bad1 = 0, badf = 0, n = 0, shown = 0;
    carrier_init(&fr, which);
    if (bits(fr.tr.x) != U(rec[serial][f0 - T0], 0x230) || bits(fr.tr.y) != U(rec[serial][f0 - T0], 0x234)) printf("  carrier %d: carrier_init differs from the dump of %d\n", serial, f0);
    c = fr;
    for (t = f0; t < t_end && rec[serial][t + 1 - T0]; t++) {
        const unsigned char *r0 = rec[serial][t - T0], *r1 = rec[serial][t + 1 - T0];
        c.tr.x = F(r0, 0x230); c.tr.y = F(r0, 0x234);
        carrier_step(&c); carrier_step(&fr); n++;
        if (bits(c.tr.x) != U(r1, 0x230) || bits(c.tr.y) != U(r1, 0x234) || bits(c.dx) != U(r1, 0x560) || bits(c.dy) != U(r1, 0x564)) {
            bad1++;
            if (verbose || shown++ < maxshow) printf("  carrier %d one-step %d -> %d: (%.9g, %.9g) d (%.9g, %.9g) | game (%.9g, %.9g) d (%.9g, %.9g)\n", serial, t, t + 1,
                c.tr.x, c.tr.y, c.dx, c.dy, F(r1, 0x230), F(r1, 0x234), F(r1, 0x560), F(r1, 0x564));
        }
        if (bits(fr.tr.x) != U(r1, 0x230) || bits(fr.tr.y) != U(r1, 0x234)) badf++;
    }
    printf("  carrier %d: one-step %d of %d updates exact; free-running position %d of %d exact\n", serial, n - bad1, n, n - badf, n);
}

/* The hit phase: which thing becomes each claw's candidate at the end of every frame, and each item's "last
 * claw". The claws are stepped one frame from the dump (as in the one-step check), the items come from the dump,
 * the last claw is carried by the model. The course's segment test is not available here: it is taken as free,
 * and a predicted candidate the game did not set is listed with where the segment runs. */
static int last_claw[MAXS];
static int seg_box(float x0, float y0, float x1, float y1, float bx0, float by0, float bx1, float by1) {   /* Liang-Barsky, for the report only */
    double t0 = 0, t1 = 1, p[4] = {-(x1 - x0), x1 - x0, -(y1 - y0), y1 - y0}, q[4] = {x0 - bx0, bx1 - x0, y0 - by0, by1 - y0}; int i;
    for (i = 0; i < 4; i++) {
        if (p[i] == 0) { if (q[i] < 0) return 0; }
        else { double r = q[i] / p[i]; if (p[i] < 0) { if (r > t1) return 0; if (r > t0) t0 = r; } else { if (r < t0) return 0; if (r < t1) t1 = r; } }
    }
    return 1;
}
/* is a carrier's body (taken as x - 8 .. x + 8, y .. y + 16) on the segment from (x0, y0) to (x1, y1) after update t? */
static int carrier_between(int t, float x0, float y0, float x1, float y1) {
    int s; for (s = 0; s < MAXS; s++) if (prof_of[s] == 70 && rec[s][t - T0]) {
        float cx = F(rec[s][t - T0], 0x230), cy = F(rec[s][t - T0], 0x234);
        if (seg_box(x0, y0, x1, y1, cx - 8, cy, cx + 8, cy + 16)) return s;
    }
    return 0;
}
static void check_hits(const int *cl, int ncl) {
    int t, k, s, frames = 0, cands = 0, same = 0, missed = 0, wrong = 0, extra = 0, extra_wall = 0, shown = 0, lc_cmp = 0, lc_bad = 0, lc_shown = 0, contra = 0;
    int tr_target[2], carry[2], f0 = 1 << 30;
    Claw c[2], pass1[2];
    for (k = 0; k < ncl; k++) { Claw i; claw_init(&i, k); tr_target[k] = i.tr.target; carry[k] = i.carry_t; if (first_of[cl[k]] < f0) f0 = first_of[cl[k]]; }
    for (t = f0; t < t_end; t++) {
        int have[2];
        /* pass 1: the claws, newest first */
        for (k = ncl - 1; k >= 0; k--) {
            const unsigned char *r0 = rec[cl[k]][t - T0], *r1 = rec[cl[k]][t + 1 - T0];
            ClawItem a; const ClawItem *pa = 0; int h, ev;
            have[k] = r0 && r1;
            if (!have[k]) { if (r1) { claw_from_dump(&c[k], r1); c[k].tr.speed = 0.75f; } continue; }
            claw_from_dump(&c[k], r0);
            { Claw i; claw_init(&i, k); c[k].tr.speed = 0.75f; c[k].tr.dir = i.tr.dir; c[k].tr.target = tr_target[k]; c[k].carry_t = carry[k]; }
            h = c[k].held;
            if (h > 0 && h < MAXS && rec[h][t - T0]) { item_view(&a, rec[h][t - T0], prof_of[h]); pa = &a; }
            ev = claw_update(&c[k], pa, mario_x[t + 1 - T0], mario_y[t + 1 - T0]);
            if ((ev & CLAW_EV_LET_GO) && h > 0 && h < MAXS) last_claw[h] = cl[k];
            pass1[k] = c[k];
        }
        /* pass 1: each item, after its own update, may forget its last claw */
        for (s = 0; s < MAXS; s++) if (last_claw[s] && rec[s][t + 1 - T0]) {
            ClawItem a; item_view(&a, rec[s][t + 1 - T0], prof_of[s]); a.last_claw = last_claw[s];
            for (k = 0; k < ncl; k++) if (cl[k] == last_claw[s] && have[k]) claw_item_forget(&a, &pass1[k]);
            last_claw[s] = a.last_claw;
        }
        /* pass 2 */
        for (k = ncl - 1; k >= 0; k--) if (have[k]) {
            ClawItem b; const ClawItem *pb = 0; int h = c[k].held;
            if (c[k].hold && h > 0 && h < MAXS && rec[h][t + 1 - T0]) { item_view(&b, rec[h][t + 1 - T0], prof_of[h]); pb = &b; }
            claw_post(&c[k], pb);
            tr_target[k] = c[k].tr.target; carry[k] = c[k].carry_t;
        }
        /* the hit phase, from the dump of t + 1 */
        for (k = 0; k < ncl; k++) {
            const unsigned char *r1 = rec[cl[k]][t + 1 - T0]; int game, blockedish = 0; float bx = 0, by = 0;
            if (!r1 || r1[0x5d4]) continue;
            claw_from_dump(&c[k], r1); c[k].held = 0;            /* (the update has used up last frame's candidate) */
            for (s = 0; s < MAXS; s++) {
                const unsigned char *q = rec[s][t + 1 - T0]; ClawItem a; float d; int j, heldby = 0;
                if (!q || (prof_of[s] != 48 && prof_of[s] != 49 && prof_of[s] != 136)) continue;
                item_view(&a, q, prof_of[s]); a.last_claw = last_claw[s];
                for (j = 0; j < ncl; j++) { const unsigned char *rj = rec[cl[j]][t + 1 - T0]; if (rj && rj[0x5d4] && I(rj, 0x5f8) == s) heldby = 1; }
                a.sensor = !(heldby || a.state == 4 || a.state == 0x10 || t + 1 == first_of[s]);
                if (claw_hit_test(&c[k], cl[k], &a, &d)) { claw_hit_set(&c[k], s, d); bx = a.x + a.cx; by = a.y + a.cy; }
                last_claw[s] = a.last_claw;
            }
            game = I(r1, 0x5f8); frames++;
            if (game) cands++;
            if (c[k].held == game) {
                same++;
                if (game && carrier_between(t + 1, bx, by, c[k].hx, c[k].hy)) {
                    contra++;
                    if (verbose) printf("  hit phase %d, claw %d: candidate %d set although a carrier is between its centre (%.3f, %.3f) and the hand (%.3f, %.3f)\n", t + 1, cl[k], game, bx, by, c[k].hx, c[k].hy);
                }
                continue;
            }
            if (c[k].held && !game) {
                /* the segment test is not modelled; is a carrier in the way? */
                blockedish = carrier_between(t + 1, bx, by, c[k].hx, c[k].hy) != 0;
                extra++; extra_wall += blockedish;
            } else if (!c[k].held) missed++; else wrong++;
            if (verbose || shown++ < maxshow)
                printf("  hit phase %d, claw %d: model %d, game %d; centre (%.3f, %.3f) hand (%.3f, %.3f)%s\n", t + 1, cl[k], c[k].held, game, bx, by, c[k].hx, c[k].hy,
                       blockedish ? "; a carrier is between the item's centre and the hand" : "");
        }
        /* the last claw against the component's +0x18, where the record holds it */
        for (s = 0; s < MAXS; s++) {
            const unsigned char *q = rec[s][t + 1 - T0]; uint64_t addr, p; long cp;
            if (!q || (prof_of[s] != 48 && prof_of[s] != 49 && prof_of[s] != 136)) continue;
            memcpy(&addr, q - 16, 8); memcpy(&p, q + 0x390, 8); cp = (long)(p - addr);
            if (cp <= 0 || cp + 0x48 > reclen) continue;
            lc_cmp++;
            if (I(q, (int)cp + 0x18) != last_claw[s]) {
                lc_bad++;
                if (verbose || lc_shown++ < maxshow) printf("  last claw of %d after %d: model %d, game %d\n", s, t + 1, last_claw[s], I(q, (int)cp + 0x18));
                last_claw[s] = I(q, (int)cp + 0x18);
            }
        }
    }
    printf("  hit phase: %d claw-frames without a held thing, %d with a candidate in the game; model equal on %d; candidate missed %d, other item %d, candidate the game did not set %d (%d of them with a carrier between the item's centre and the hand)\n",
           frames, cands, same, missed, wrong, extra, extra_wall);
    if (contra) printf("  (%d candidates the game did set also have a carrier between centre and hand)\n", contra);
    if (lc_cmp) printf("  last claw: %d item-frames compared with the component, %d differ\n", lc_cmp, lc_bad);
    else printf("  last claw: carried by the model only (records too short to hold the component)\n");
}

int main(int argc, char **argv) {
    int i, s, nc = 0, nk = 0; const char *base = 0;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) verbose = 1;
        else if (!strcmp(argv[i], "-n") && i + 1 < argc) maxshow = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-to") && i + 1 < argc) t_end = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-sorted")) sorted_mode = 1;
        else base = argv[i];
    }
    if (!base) { fprintf(stderr, "usage: claw_check <trial path without extension> [-v] [-n N] [-to U]\n"); return 2; }
    load(base);
    printf("%s (records of %#x bytes), to update %d\n", base, reclen, t_end);
    for (s = 0; s < MAXS; s++) if (first_of[s] && prof_of[s] == 70 && last_of[s] - first_of[s] > 100) check_carrier(s, nk++);
    { int cl[2]; for (s = 0; s < MAXS; s++) if (first_of[s] && prof_of[s] == 28) { if (nc < 2) cl[nc] = s; check_claw(s, nc++); }
      if (nc == 2) check_hits(cl, 2); }
    return 0;
}

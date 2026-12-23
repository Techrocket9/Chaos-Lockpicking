/* bob_check.c: the one-step and free-running checks of bob.h against the game's memory dumps.

   Build (repo root):  cc -O2 -ffp-contract=off -o extracted/levels/3V8-C74-BMF/simwork/bob/bob_check \
                           levels/3V8-C74-BMF/sim/bob_check.c -lm
   Run:                bob_check [-v N] [-s SERIAL] [-from U] [-to U] <name> [<name> ...]
   For each <name> it reads extracted/levels/3V8-C74-BMF/runs/bobw_trace/<name>.mem (the Bob-ombs, records of at
   least 0x4c00 bytes: oracle.py bobw --dump 136 --len 0x4c00 --jobs 1 <name>) and
   extracted/levels/3V8-C74-BMF/runs/ref_trace/<name>.mem (the other actors).
   One-step: for every update t, the model's state is filled from the dump at t - 1, stepped once and compared with
   the dump at t, field by field (bit patterns). Free-running: filled once at the spawn, then only stepped.
   In both, the note blocks are the model's own (bob_blocks_frame, set off by the model's Bob-ombs and by the items'
   landings read from the dump), and what the hit pass does to a Bob-omb (thrown by a carrier, touched by another
   enemy) is read from the dump at t and applied with bob_ev_*(): the conditions for those are not in the model yet.
   The other actors' solid shapes (springs', P-switches' and carriers' tops, the P-switches' boxes, the carriers'
   sides) are built from the dumps (build_tops, build_pboxes, build_sides) and handed to solid.h; what the Bob-omb
   stood on and what its side sensors touched at its last update are read from the game's hit records (the
   collision core at actor+0x1e40). Updates touching a solid actor are counted inside the one-step count and also
   shown apart ("touching"); updates held by a claw, or with a hit-pass event without a rule, are counted apart.
   -v N prints the first N mismatching updates of each Bob-omb with the fields that differ (-a: also the ones
   counted apart). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "bob.h"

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
/* the record of one actor at one update (records are in update order, actors in a fixed order inside one) */
static const Rec *find_rec(const Dump *d, unsigned serial, long long pos) {
    int lo = 0, hi = d->nrec;                      /* first record with pos >= pos */
    while (lo < hi) { int m = (lo + hi) / 2; if (d->rec[m].pos < pos) lo = m + 1; else hi = m; }
    for (; lo < d->nrec && d->rec[lo].pos == pos; lo++) if (d->rec[lo].serial == serial) return &d->rec[lo];
    return NULL;
}

/* model field <-> offset in the dumped actor */
typedef struct { const char *name; size_t off; int size; int doff; char kind; } Map;
#define M(field, doff, kind) { #field, offsetof(Bob, field), (int)sizeof(((Bob *)0)->field), doff, kind }
static const Map MAP[] = {
    M(x, 0x230, 'f'), M(y, 0x234, 'f'), M(vx, 0x23c, 'f'), M(vy, 0x240, 'f'), M(roll, 0x264, 'x'), M(dir, 0x26c, 'x'),
    M(spd, 0x274, 'f'), M(spd_tgt, 0x278, 'f'), M(vmax, 0x27c, 'f'), M(grav, 0x280, 'f'), M(acc, 0x284, 'f'),
    M(t2bc, 0x2bc, 'x'), M(t2e4, 0x2e4, 'x'), M(carry, 0x320, 'f'),
    M(state, 0x400, 'x'), M(state_n, 0x404, 'x'), M(state_prev, 0x408, 'x'), M(state_prev_n, 0x40c, 'x'),
    M(f520, 0x520, 'x'), M(f524, 0x524, 'x'), M(f528, 0x528, 'x'), M(t53c, 0x53c, 'x'), M(f540, 0x540, 'x'),
    M(f658, 0x658, 'x'), M(f660, 0x660, 'x'), M(land_vy, 0x668, 'f'), M(ceil_vy, 0x66c, 'f'),
    M(carry_out, 0x67c, 'f'), M(carry_n, 0x680, 'x'), M(tc38, 0xc38, 'x'), M(tc3c, 0xc3c, 'x'), M(t2e0, 0x2e0, 'x'),
    M(s0_sub, 0x2ef0 + 0x28, 'x'), M(s0_n, 0x2ef0 + 0x2c, 'x'),
    M(s2_sub, 0x3318 + 0x28, 'x'), M(s2_n, 0x3318 + 0x2c, 'x'),
    M(p_phase, 0x3318 + 0x74, 'x'), M(p_speed, 0x3318 + 0x78, 'f'), M(p_centre, 0x3318 + 0x7c, 'f'),
    M(p_last, 0x3318 + 0x80, 'f'), M(p_delta, 0x3318 + 0x84, 'f'), M(p_flags, 0x3318 + 0x8c, 'x'),
    M(s16_sub, 0x4898 + 0x28, 'x'), M(s16_n, 0x4898 + 0x2c, 'x'), M(s16_timer, 0x4898 + 0x68, 'x'),
    M(s12_sub, 0x42c0 + 0x28, 'x'), M(s12_n, 0x42c0 + 0x2c, 'x'), M(s12_flags, 0x42c0 + 0x68, 'x'), M(s12_t, 0x42c0 + 0x6c, 'f'),
};
#define NMAP ((int)(sizeof(MAP) / sizeof(MAP[0])))
/* fields that are not compared (bits the model does not keep) */
static int skip_field(const char *n) { return !strcmp(n, "f520"); }

static void fill(Bob *b, const Rec *r) {
    memset(b, 0, sizeof *b);
    for (int i = 0; i < NMAP; i++) memcpy((char *)b + MAP[i].off, r->data + MAP[i].doff, (size_t)MAP[i].size);
    b->ox = b->x; b->oy = b->y;
}
static unsigned long long ru(const Rec *r, int off, int size) { unsigned long long v = 0; memcpy(&v, r->data + off, (size_t)size); return v; }
static float rf(const Rec *r, int off) { float v; memcpy(&v, r->data + off, 4); return v; }
static int compare(const Bob *b, const Rec *r, int verbose, long long t, unsigned serial) {
    int bad = 0;
    for (int i = 0; i < NMAP; i++) {
        if (skip_field(MAP[i].name)) continue;
        if (memcmp((const char *)b + MAP[i].off, r->data + MAP[i].doff, (size_t)MAP[i].size)) {
            if (verbose) {
                if (!bad) printf("  serial %u update %lld:", serial, t);
                if (MAP[i].kind == 'f') { float m, g; memcpy(&m, (const char *)b + MAP[i].off, 4); memcpy(&g, r->data + MAP[i].doff, 4);
                    printf(" %s model %.9g game %.9g;", MAP[i].name, (double)m, (double)g); }
                else { unsigned long long m = 0, g = 0; memcpy(&m, (const char *)b + MAP[i].off, (size_t)MAP[i].size); memcpy(&g, r->data + MAP[i].doff, (size_t)MAP[i].size);
                    printf(" %s model %llx game %llx;", MAP[i].name, m, g); }
            }
            bad++;
        }
    }
    if (bad && verbose) printf("\n");
    return bad;
}
/* is the game's Bob-omb held by a claw in the update that ends in r1 (no rule yet)? */
static int apart(const Rec *r0, const Rec *r1) {
    if (ru(r0, 0x400, 4) == 16 || ru(r1, 0x400, 4) == 16) return 2;
    return 0;
}
/* does the game's Bob-omb touch a solid actor in the update that ends in r1? (for the statistics only) */
static int touches(const Rec *r0, const Rec *r1) {
    for (int k = 0; k < 2; k++) {
        const Rec *r = k ? r1 : r0; unsigned long long f = ru(r, 0x658, 8); float x = rf(r, 0x230), y = rf(r, 0x234);
        if ((f & 2) && !(f & 8)) return 1;
        if (ru(r, 0x524, 4) & 0x80000) return 1;
        if ((f & 0x1000) && x != BOB_WALL_L + BOB_HALF_W) return 1;
        if ((f & 0x2000) && x != BOB_WALL_R - BOB_HALF_W) return 1;
        if ((f & 0x3000000) && y != BOB_CEIL_Y - BOB_HEAD) return 1;
    }
    return 0;
}
/* the chamber's fixed tiles [C] and the other actors' solid boxes at update t */
#define CH_W 30
#define CH_Y0 80
#define CH_H 24
static uint8_t ch_code[CH_W * CH_H];
static void chamber_tiles(SolidTiles *T) {
    for (int ty = CH_Y0; ty < CH_Y0 + CH_H; ty++) for (int tx = 0; tx < CH_W; tx++) {
        int k = SOLID_T_EMPTY;
        if (tx <= 2 || tx >= 24 || ty <= 82) k = SOLID_T_SOLID;
        else if (ty == 83) k = SOLID_T_NOTE;
        else if (ty >= 98 && (tx <= 3 || tx >= 23)) k = SOLID_T_SOLID;   /* (as item_check / chamber.h: the drop shafts' walls) */
        else if (ty == 98 || ty == 99) k = SOLID_T_ONEDOWN;
        ch_code[(ty - CH_Y0) * CH_W + tx] = (uint8_t)k;
    }
    T->code = ch_code; T->w = CH_W; T->h = CH_H; T->ty0 = CH_Y0; T->blk = 0; T->nout = 0; T->ostk = 0; T->opp = 0;
}
#define MAXBOX 64
/* the other actors' solid shapes at update t [C]: the chamber's springs, P-switches and carriers (solid.h, SolidTop) */
static void top_of(const Rec *r, SolidTop *b) {
    float c = (r->prof == 48 && r->len >= 0x16b0) ? rf(r, 0x16ac) : 0.0f;     /* the spring's press */
    b->x = rf(r, 0x230); b->y = rf(r, 0x234); b->ox = 0.0f; b->oy = 0.0f; b->margin = 4.0f; b->id = (int)r->serial; b->kind = 0;
    if (r->prof == 70) { b->sx0 = -7.0f; b->sx1 = 7.0f; b->sy = 16.0f; }
    else if (r->prof == 48) { b->sx0 = -8.0f; b->sx1 = 8.0f; b->sy = 13.5f; b->oy = -c; b->kind = 0x24; }
    else { b->sx0 = -8.0f; b->sx1 = 8.0f; b->sy = 0.0f; b->oy = 16.0f; }
    b->psx0 = b->sx0; b->psx1 = b->sx1; b->psy = b->sy;
}
#ifndef BOXPREV_PLACE
#define BOXPREV_PLACE 1
#endif
static int pbox_of(const Rec *r, float *v);
static int build_tops(const Dump *od, long long t, SolidTop *box) {
    int n = 0, lo = 0, hi = od->nrec;
    while (lo < hi) { int m = (lo + hi) / 2; if (od->rec[m].pos < t) lo = m + 1; else hi = m; }
    for (; lo < od->nrec && od->rec[lo].pos == t && n < MAXBOX; lo++) { const Rec *r = &od->rec[lo], *q; SolidTop *b = &box[n], pb;
        if (r->prof != 70 && r->prof != 48 && r->prof != 49) continue;
        /* (the P-switch top's registration, +0x2e0, is beyond ref_trace's 0x1000 bytes: all tops passed; using
           "top off while the box is in step" lost Bob-ombs in 0110820000, 2026-11-16) */
        top_of(r, b);
        q = find_rec(od, r->serial, t - 1);
        if (q) top_of(q, &pb); else pb = *b;
        b->px = pb.x; b->py = pb.y; b->pox = pb.ox; b->poy = pb.oy;
        b->crush = 0; b->odx = b->x - b->px; b->ody = b->y - b->py;
        b->upd = (int)r->prof;      /* (key below) */
        n++; }
    /* update order of the items and carriers (item.md "Update order"): y at the start of the frame, then profile,
       then the newest first; SolidTop.upd = the rank */
    { int rk[MAXBOX];
      for (int i = 0; i < n; i++) { rk[i] = 0; for (int j = 0; j < n; j++) { if (j == i) continue;
          int before = box[j].py < box[i].py || (box[j].py == box[i].py && (box[j].upd < box[i].upd || (box[j].upd == box[i].upd && box[j].id > box[i].id)));
          if (before) rk[i]++; } }
      for (int i = 0; i < n; i++) box[i].upd = box[i].pupd = rk[i]; }
    return n;
}
/* the carriers' two sides at update t [C] (solid.h, SolidSide) */
static int build_sides(const Dump *od, long long t, SolidSide *sd) {
    int n = 0, lo = 0, hi = od->nrec;
    while (lo < hi) { int m = (lo + hi) / 2; if (od->rec[m].pos < t) lo = m + 1; else hi = m; }
    for (; lo < od->nrec && od->rec[lo].pos == t && n + 1 < MAXBOX; lo++) { const Rec *r = &od->rec[lo], *q;
        if (r->prof != 70) continue;
        q = find_rec(od, r->serial, t - 1); if (!q) q = r;
        for (int k = 0; k < 2; k++) { SolidSide *e = &sd[n++];
            e->x = rf(r, 0x230); e->y = rf(r, 0x234); e->px = rf(q, 0x230); e->py = rf(q, 0x234);
            e->ox = e->oy = e->pox = e->poy = 0.0f; e->margin = 4.0f; e->id = (int)r->serial; e->dir = k;
            e->fx = e->pfx = k == 0 ? -4.0f : 4.0f; e->fy0 = e->pfy0 = 0.0f; e->fy1 = e->pfy1 = 16.0f;
            e->crush = 3; e->odx = e->x - e->px; e->ody = e->y - e->py; } }
    return n;
}
/* the P-switches' boxes at update t (actor+0xdb8, box at +0xff0 inside the 0x1000-byte records), taken as
   registered when they are in step with the P-switch (box = x - 8 .. x + 8, y .. y + 16) */
static int pbox_of(const Rec *r, float *v) {
    float x = rf(r, 0x230), y = rf(r, 0x234);
    if (r->prof != 49 || r->len < 0x1000) return 0;
    for (int i = 0; i < 4; i++) v[i] = rf(r, 0xff0 + 4 * i);
    return v[0] == x - 8.0f && v[1] == y && v[2] == x + 8.0f && v[3] == y + 16.0f && ru(r, 0x400, 4) != 14;
}
static int build_pboxes(const Dump *od, long long t, SolidBox *box) {
    int n = 0, lo = 0, hi = od->nrec;
    while (lo < hi) { int m = (lo + hi) / 2; if (od->rec[m].pos < t) lo = m + 1; else hi = m; }
    for (; lo < od->nrec && od->rec[lo].pos == t && n < MAXBOX; lo++) { const Rec *r = &od->rec[lo], *q; float v[4], w[4];
        if (!pbox_of(r, v)) continue;
        box[n].L = v[0]; box[n].B = v[1]; box[n].R = v[2]; box[n].T = v[3]; box[n].id = (int)r->serial;
        q = find_rec(od, r->serial, t - 1);
        box[n].crush = 15; box[n].odx = 0.0f; box[n].ody = 0.0f; box[n].upd = 0; box[n].pupd = 0; box[n].hdec = 0;   /* Bob-ombs update after every item: never stale */
        if (q) { box[n].odx = rf(r, 0x230) - rf(q, 0x230); box[n].ody = rf(r, 0x234) - rf(q, 0x234); }
#if BOXPREV_PLACE
        /* the box's last bbox (+0x248..) is the owner's place at its previous update (shape +0x298 -> actor+0x196c),
           whether or not the box was registered then (solid.md "The box's previous place", 2026-11-15) */
        (void)w;
        if (q) { float qx = rf(q, 0x230), qy = rf(q, 0x234); box[n].pL = qx - 8.0f; box[n].pB = qy; box[n].pR = qx + 8.0f; box[n].pT = qy + 16.0f; }
#else
        if (q && pbox_of(q, w)) { box[n].pL = w[0]; box[n].pB = w[1]; box[n].pR = w[2]; box[n].pT = w[3]; }
#endif
        else { box[n].pL = v[0]; box[n].pB = v[1]; box[n].pR = v[2]; box[n].pT = v[3]; }
        n++; }
    return n;
}
/* what the hit pass did to the game's Bob-omb in the update that ends in r1 */
/* what the springs' updates (before the Bob-ombs') did to the game's Bob-omb in the update that ends in r1 */
/* the claw's side (claw.md), read from the dump: take, let go, and the place it writes in its update */
static float ride_x, ride_y;            /* this frame's ride step of the Bob-omb being checked (set by the caller) */
static void claw_before(Bob *b, const Rec *r0, const Rec *r1) {
    unsigned s0 = (unsigned)ru(r0, 0x400, 4), s1 = (unsigned)ru(r1, 0x400, 4), q0 = (unsigned)ru(r0, 0x4898 + 0x28, 4), q1 = (unsigned)ru(r1, 0x4898 + 0x28, 4);
    if (s0 != 16 && s1 == 16) { bob_ev_claw_take(b); bob_ev_claw_place(b, rf(r1, 0x1e40 + 0x308) - ride_x, rf(r1, 0x1e40 + 0x30c) - ride_y); }
    else if (s0 == 16 && q0 == 1 && ((s1 == 16 && q1 == 2) || (s1 != 16 && s1 != 12))) bob_ev_claw_release(b);
    else if (s0 == 16 && q0 == 1 && s1 == 16 && q1 == 1)   /* pass 1's place: the game's core+0x308 less the ride */
        bob_ev_claw_place(b, rf(r1, 0x1e40 + 0x308) - ride_x, rf(r1, 0x1e40 + 0x30c) - ride_y);
}
static void claw_after(Bob *b, const Rec *r1) {         /* the claw's second half */
    unsigned s1 = (unsigned)ru(r1, 0x400, 4);          /* (12: knocked out of the hand in the hit pass, after this place) */
    if (b->state == 16 && b->s16_sub == 1 && (s1 == 16 || s1 == 12)) bob_ev_claw_place_after(b, rf(r1, 0x230), rf(r1, 0x234));
}
static void events_before(Bob *b, const Rec *r0, const Rec *r1) {
    unsigned f0 = (unsigned)ru(r0, 0x524, 4), f1 = (unsigned)ru(r1, 0x524, 4);
    if (!(f0 & 0x80000) && (f1 & 0x80000)) bob_ev_spring_hold(b);
    /* a spring that is already pressed (seen: flying in state 12 with press 4) holds and launches in its one update */
    else if (!(f0 & 0x80000) && !(f1 & 0x80000) && !(ru(r0, 0x528, 4) & 0x4000) && (ru(r1, 0x528, 4) & 0x4000)
             && (rf(r1, 0x240) == 5.5f - 0.1875f || ((ru(r1, 0x658, 4) & 0x1000000) && rf(r1, 0x66c) == 5.5f - 0.1875f))
             && ru(r1, 0x400, 4) == ru(r0, 0x400, 4)) { bob_ev_spring_hold(b); bob_ev_spring_launch(b); }
    int thrown = ru(r1, 0x400, 4) == 12 && ru(r1, 0x404, 4) == 0 && ru(r1, 0x42c0 + 0x2c, 4) == 0 && (ru(r1, 0x419, 1) & 1);
    /* (a launch whose vy a ceiling then zeroed in the same update shows in +0x66c: cls3d 000000d003 222 at 2,896) */
    if ((f0 & 0x80000) && !(f1 & 0x80000) && (ru(r1, 0x528, 4) & 0x4000) && (rf(r1, 0x240) > 4.0f || ((ru(r1, 0x658, 4) & 0x1000000) && rf(r1, 0x66c) > 4.0f))) bob_ev_spring_launch(b);
    else if ((f0 & 0x80000) && !(f1 & 0x80000) && !thrown && ru(r1, 0x400, 4) == ru(r0, 0x400, 4)) bob_ev_spring_release(b);
                                                       /* (a throw in the hit pass also clears the bit: no let-go then) */
}
static int events(Bob *b, const Rec *r1) {                  /* returns 1 for an event without a rule yet */
    int norule = 0;
    if (ru(r1, 0x400, 4) == 12 && ru(r1, 0x404, 4) == 0 && ru(r1, 0x42c0 + 0x2c, 4) == 0 && (ru(r1, 0x419, 1) & 1)) {
        if (ru(r1, 0x42c0 + 0x28, 4) == 2 && ru(r1, 0x2e4, 4) == 2) bob_ev_side_throw(b, (ru(r1, 0x658, 8) & 0x40000) ? 1u : 0u);
        else norule = 1;
    }
    if (ru(r1, 0x528, 4) & 0x8000000) bob_ev_touch_enemy(b);
    /* a P-switch bounced off it (the +0x2e0 timer it sets; the decision is hit.h's hit_item_enemy) */
    if ((ru(r1, 0x2e0, 4) == 25 || ru(r1, 0x2e0, 4) == 15) && (int)ru(r1, 0x2e0, 4) != b->t2e0) bob_ev_item_bounce(b, ru(r1, 0x2e0, 4) == 15);
    return norule;
}

#define MAXB 8
int main(int argc, char **argv) {
    int verbose = 0, all = 0; unsigned only = 0; long long from = 0, to = 4930; int ai = 1;
    const char *root = "extracted/levels/3V8-C74-BMF/runs";
    for (; ai < argc && argv[ai][0] == '-'; ai++) {
        if (!strcmp(argv[ai], "-v") && ai + 1 < argc) verbose = atoi(argv[++ai]);
        else if (!strcmp(argv[ai], "-a")) all = 1;
        else if (!strcmp(argv[ai], "-s") && ai + 1 < argc) only = (unsigned)atoi(argv[++ai]);
        else if (!strcmp(argv[ai], "-from") && ai + 1 < argc) from = atoll(argv[++ai]);
        else if (!strcmp(argv[ai], "-to") && ai + 1 < argc) to = atoll(argv[++ai]);
        else if (!strcmp(argv[ai], "-root") && ai + 1 < argc) root = argv[++ai];
    }
    SolidTiles T; chamber_tiles(&T);
    if (ai >= argc) { fprintf(stderr, "usage: bob_check [-v N] [-a] [-s SERIAL] [-from U] [-to U] <name> ...\n"); return 2; }
    for (; ai < argc; ai++) {
        char path[1024]; Dump bd, od;
        snprintf(path, sizeof path, "%s/bobw_trace/%s.mem", root, argv[ai]); if (!load_dump(path, &bd)) return 1;
        snprintf(path, sizeof path, "%s/itemw_trace/%s.mem", root, argv[ai]);        /* (0x1800-byte records: the springs' press) */
        { FILE *f = fopen(path, "rb"); if (f) fclose(f); else snprintf(path, sizeof path, "%s/ref_trace/%s.mem", root, argv[ai]); }
        if (!load_dump(path, &od)) return 1;
        unsigned serials[MAXB]; long long first[MAXB], last[MAXB]; int ns = 0;
        for (int i = 0; i < bd.nrec; i++) if (bd.rec[i].prof == 136) {
            int k; for (k = 0; k < ns; k++) if (serials[k] == bd.rec[i].serial) break;
            if (k == ns) { if (ns < MAXB) { serials[ns] = bd.rec[i].serial; first[ns] = bd.rec[i].pos; last[ns] = bd.rec[i].pos; ns++; } }
            else last[k] = bd.rec[i].pos;
        }
        { int m = 0; for (int k = 0; k < ns; k++) if (last[k] - first[k] >= 20 && bd.rec[0].prof == bd.rec[0].prof) { serials[m] = serials[k]; first[m] = first[k]; last[m] = last[k] > to ? to : last[k]; m++; } ns = m; }
        /* newest first */
        for (int i = 0; i < ns; i++) for (int j = i + 1; j < ns; j++) if (serials[j] > serials[i]) {
            unsigned s = serials[i]; long long f = first[i], l = last[i]; serials[i] = serials[j]; first[i] = first[j]; last[i] = last[j]; serials[j] = s; first[j] = f; last[j] = l; }
        long long t0 = first[0], t1 = last[0];
        for (int k = 1; k < ns; k++) { if (first[k] < t0) t0 = first[k]; if (last[k] > t1) t1 = last[k]; }
        for (int mode = 0; mode < 2; mode++) {                       /* 0 one-step, 1 free-running */
            BobBlocks B; Bob bob[MAXB]; int pre_on[MAXB], pre_feet[MAXB]; int alive[MAXB], shown[MAXB]; long long n[MAXB], ok[MAXB], nap[MAXB], okap[MAXB], firstbad[MAXB];
            long long blk_n = 0, blk_bad = 0, blk_sync = 0, nt = 0, okt = 0, sq_n = 0, sq_ok = 0; SolidTop box[MAXBOX]; SolidBox pbx[MAXBOX]; SolidSide sds[MAXBOX]; int nbox, npbx, nsds;
            bob_blocks_init(&B);
            for (int k = 0; k < ns; k++) { alive[k] = 0; shown[k] = 0; n[k] = ok[k] = nap[k] = okap[k] = 0; firstbad[k] = -1; }
            for (long long t = t0 + 1; t <= t1; t++) {
                uint32_t launch, release;
                nbox = build_tops(&od, t, box); npbx = build_pboxes(&od, t, pbx); nsds = build_sides(&od, t, sds);
                for (int k = 0; k < ns; k++) {
                    if (t - 1 < first[k] || t > last[k]) { alive[k] = 0; continue; }
                    if (mode == 0 || !alive[k]) { const Rec *r0 = find_rec(&bd, serials[k], t - 1); if (!r0) { alive[k] = 0; continue; } fill(&bob[k], r0); alive[k] = 1;
                        /* what it stood on: the game's chosen feet record (core = actor+0x1e40; slot 2 = an actor's shape) */
                        { int sl = (int)ru(r0, 0x1e40 + 0x3d0, 4), o = 0x1e40 + 1000 + 3 * 0x188 + sl * 0x38;
                          bob[k].on_id = (sl == 2 && r0->data[o]) ? (int)(ru(r0, o + 0x20, 8) & 0xffffffffu) : -1;
                          bob[k].gx = bob[k].on_id >= 0 ? rf(r0, o + 0xc) : 0.0f; bob[k].gy = bob[k].on_id >= 0 ? rf(r0, o + 0x10) : 0.0f;
                          bob[k].on_box = bob[k].on_id >= 0 && (ru(r0, o + 0x30, 4) & 0x100000u) != 0;
                          bob[k].on_pt = bob[k].on_id >= 0 && (int)ru(r0, o + 4, 4) < 0;
                          bob[k].feet_last = (int)(ru(r0, 0x1e40 + 0x2b8, 4) & 1);
                          for (int d = 0; d < 2; d++) { int sd = (int)ru(r0, 0x1e40 + 0x3c4 + 4 * d, 4), od2 = 0x1e40 + 1000 + d * 0x188 + sd * 0x38;
                              bob[k].side_last[d] = !r0->data[od2] ? -1 : (sd == 2 ? (int)(ru(r0, od2 + 0x20, 8) & 0xffffffffu) : -2); } } }
                }
                bob_blocks_frame(&B, (int)t, &launch, &release);
                for (int k = 0; k < ns; k++) if (alive[k]) { if (release >> k & 1) bob_note_release(&bob[k]); if (launch >> k & 1) bob_note_launch(&bob[k]); }
                /* the items' landings on the floor (they update before the Bob-ombs), from the dump */
                { int lo = 0, hi = od.nrec; while (lo < hi) { int m = (lo + hi) / 2; if (od.rec[m].pos < t) lo = m + 1; else hi = m; }
                  for (; lo < od.nrec && od.rec[lo].pos == t; lo++) { const Rec *r = &od.rec[lo];
                      if ((r->prof == 48 || r->prof == 49) && (ru(r, 0x658, 8) & 1) && rf(r, 0x234) == BOB_FLOOR_Y && ru(r, 0x400, 4) != 16) {
                          float x = rf(r, 0x230); uint32_t g = 0; int tl = (int)floorf((x - 4.0f) * 0.0625f), tr = (int)floorf((x + 4.0f) * 0.0625f);
                          for (int tx = tl; tx <= tr; tx++) bob_block_touch(&B, (int)t, tx, 1u << (8 + (r->serial & 15)), &g); } } }
                /* a bounce actor set off again in this frame while no Bob-omb lands on its tile: an item did it in
                   its update, before the Bob-ombs' (seen: 1001000041, tile 10 on 2,636) */
                { int lo = 0, hi = od.nrec; while (lo < hi) { int m = (lo + hi) / 2; if (od.rec[m].pos < t) lo = m + 1; else hi = m; }
                  for (; lo < od.nrec && od.rec[lo].pos == t; lo++) if (od.rec[lo].prof == 36) { const Rec *r = &od.rec[lo]; int tx = (int)(rf(r, 0x230) / 16.0f), bl = 0;
                      if (!(ru(r, 0x478, 4) == 2 && ru(r, 0x47c, 4) == 0 && ru(r, 0x480, 4) == 5) || tx < 0 || tx >= 32 || B.tile[tx].t0 == (int)t) continue;
                      for (int k = 0; k < ns; k++) { const Rec *q1 = find_rec(&bd, serials[k], t), *q0 = find_rec(&bd, serials[k], t - 1);
                          if (q1 && q0 && (rf(q1, 0x234) == BOB_FLOOR_Y || rf(q0, 0x234) == BOB_FLOOR_Y)) {
                              int tl = (int)floorf((rf(q1, 0x230) - 4.0f) * 0.0625f), tr = (int)floorf((rf(q1, 0x230) + 4.0f) * 0.0625f); if (tx >= tl && tx <= tr) bl = 1; } }
                      { int it = 0, lo2 = 0, hi2 = od.nrec;           /* an item on that tile now or one update ago */
                        while (lo2 < hi2) { int m = (lo2 + hi2) / 2; if (od.rec[m].pos < t - 1) lo2 = m + 1; else hi2 = m; }
                        for (; lo2 < od.nrec && od.rec[lo2].pos <= t; lo2++) { const Rec *ri = &od.rec[lo2];
                            if ((ri->prof == 48 || ri->prof == 49) && rf(ri, 0x234) == BOB_FLOOR_Y && ru(ri, 0x400, 4) != 16) {
                                int tl = (int)floorf((rf(ri, 0x230) - 4.0f) * 0.0625f), tr = (int)floorf((rf(ri, 0x230) + 4.0f) * 0.0625f); if (tx >= tl && tx <= tr) it = 1; } }
                        if (it) bl = 0; else bl = 1; }
                      if (!bl) { BobBlock *q = &B.tile[tx]; uint32_t l2 = 0, r2 = 0; int a = (int)t - q->t0;
                          int fresh = !(a >= 0 && a < 17);
                          if (a >= 14 && a <= 16) bob_block_process(q, 1, 1, &l2, &r2);
                          q->t0 = (int)t; q->phase = 0; q->cd = 0; q->cur = q->prev = q->done = 0; q->maker = fresh ? 0x80000000u : 0u; if (mode == 0) blk_sync++; } } }
                for (int k = 0; k < ns; k++) if (alive[k]) {
                    const Rec *r0 = find_rec(&bd, serials[k], t - 1), *r1 = find_rec(&bd, serials[k], t); int ap, bad;
                    if (!r1) { alive[k] = 0; continue; }
                    ride_x = ride_y = 0.0f;
                    for (int i = 0; i < nbox; i++) if (box[i].id == bob[k].on_id) { solid_top_ride(&box[i], bob[k].gx, bob[k].gy, &ride_x, &ride_y); }
                    pre_on[k] = bob[k].on_id; pre_feet[k] = bob[k].feet_last;
                    claw_before(&bob[k], r0, r1);
                    events_before(&bob[k], r0, r1);
                    bob_step_solid(&bob[k], &T, box, nbox, pbx, npbx, sds, nsds, &B, (int)t, 1u << k);
                    if (mode == 0 && ru(r0, 0x400, 4) != 4) { int gd = ru(r1, 0x400, 4) == 4, md = bob[k].squash != 0;
                        if (gd || md) { sq_n++; if (gd == md) sq_ok++; if (verbose) printf("  squash serial %u update %lld: model %d game %s (model: hits R %d L %d head %d feet %d, crush %x, x %.4f y %.4f)\n", serials[k], t, bob[k].squash, gd ? "dies" : "lives", bob[k].hit_owner[0], bob[k].hit_owner[1], bob[k].hit_owner[2], bob[k].hit_owner[3], bob[k].hit_crush, (double)bob[k].x, (double)bob[k].y); } }
                    ap = apart(r0, r1);
                    claw_after(&bob[k], r1);
                    if (events(&bob[k], r1)) ap = 3;
                    if (only && serials[k] != only) continue;
                    if (t <= from) continue;
                    bad = compare(&bob[k], r1, mode == 0 && shown[k] < verbose && (all || !ap), t, serials[k]);
                    if (mode == 0) { if (ap) { nap[k]++; if (!bad) okap[k]++; } else { n[k]++; if (!bad) ok[k]++; else shown[k]++; if (touches(r0, r1)) { nt++; if (!bad) okt++; } } }
                    else { if (getenv("BOBDBG")) { printf("  [free %lld] st %d sub16 %d f524 %x f658 %llx vy %g on %d claw_free %d hits R%d L%d H%d F%d:", t, bob[k].state, bob[k].s16_sub, bob[k].f524, (unsigned long long)bob[k].f658, (double)bob[k].vy, bob[k].on_id, bob[k].claw_free, bob[k].hit_owner[0], bob[k].hit_owner[1], bob[k].hit_owner[2], bob[k].hit_owner[3]); compare(&bob[k], r1, 1, t, serials[k]); printf("\n"); }
                        n[k]++; if (bad && firstbad[k] < 0) { firstbad[k] = t; if (verbose) { int sl = (int)ru(r0, 0x1e40 + 0x3d0, 4), o = 0x1e40 + 1000 + 3 * 0x188 + sl * 0x38;
                            printf("  free-running, first difference (model before: on %d feet %d; game: on %d feet %d):", pre_on[k], pre_feet[k], (sl == 2 && r0->data[o]) ? (int)(ru(r0, o + 0x20, 8) & 0xffffffffu) : -1, (int)(ru(r0, 0x1e40 + 0x2b8, 4) & 1)); compare(&bob[k], r1, 1, t, serials[k]); } } if (firstbad[k] < 0) ok[k]++; }
                }
                /* bounce actors made or set off again by something the checker does not step (dropped things, the
                   claws' springs before they are in the items' list): taken from the dump, counted */
                { int lo = 0, hi = od.nrec; while (lo < hi) { int m = (lo + hi) / 2; if (od.rec[m].pos < t) lo = m + 1; else hi = m; }
                  for (; lo < od.nrec && od.rec[lo].pos == t; lo++) if (od.rec[lo].prof == 36) { const Rec *r = &od.rec[lo]; int tx = (int)(rf(r, 0x230) / 16.0f);
                      int made = ru(r, 0x478, 4) == 0 && ru(r, 0x480, 4) == 0xffffffffu, again = ru(r, 0x478, 4) == 2 && ru(r, 0x47c, 4) == 0 && ru(r, 0x480, 4) == 5;
                      if (tx >= 0 && tx < 32 && (made || again) && B.tile[tx].t0 != (int)t) { BobBlock *q = &B.tile[tx]; q->t0 = (int)t; q->phase = 0; q->cd = 0; q->cur = q->prev = q->done = 0; q->maker = made ? 0x80000000u : 0u; if (mode == 0) blk_sync++; } } }
                /* the model's note blocks against the game's bounce actors (profile 36) */
                if (mode == 0) { unsigned char have[32]; memset(have, 0, sizeof have);
                    int lo = 0, hi = od.nrec; while (lo < hi) { int m = (lo + hi) / 2; if (od.rec[m].pos < t) lo = m + 1; else hi = m; }
                    for (; lo < od.nrec && od.rec[lo].pos == t; lo++) if (od.rec[lo].prof == 36) { int tx = (int)(rf(&od.rec[lo], 0x230) / 16.0f); if (tx >= 0 && tx < 32) have[tx] = 1; }
                    for (int tx = BOB_NOTE_X0; tx <= BOB_NOTE_X1; tx++) { int a = (int)t - B.tile[tx].t0, m = a >= 0 && a <= 17; blk_n++; if (B.tile[tx].t0 == BOB_BLOCK_IDLE && have[tx]) m = 1;   /* (its last update) */
                        if (m != have[tx]) { blk_bad++; if (verbose && blk_bad <= 5) printf("  note block %d update %lld: model %s, game %s\n", tx, t, m ? "bouncing" : "at rest", have[tx] ? "bouncing" : "at rest"); } } }
            }
            long long N = 0, OK = 0, NAP = 0, OKAP = 0; int whole = 0;
            for (int k = 0; k < ns; k++) { if (only && serials[k] != only) continue; N += n[k]; OK += ok[k]; NAP += nap[k]; OKAP += okap[k]; if (mode == 1 && firstbad[k] < 0) whole++;
                if (mode == 0) printf("%s serial %u: one-step %lld / %lld exact (and %lld / %lld of the updates held by a claw or with an event without a rule)\n", argv[ai], serials[k], ok[k], n[k], okap[k], nap[k]);
                else printf("%s serial %u: free-running exact for %lld of %lld updates (first difference at %lld)\n", argv[ai], serials[k], ok[k], n[k], firstbad[k]); }
            if (mode == 0) printf("%s: squash predicted / died: %lld of %lld updates agree\n", argv[ai], sq_ok, sq_n);
            if (mode == 0) printf("%s: ONE-STEP %lld / %lld exact (of these, touching a solid actor: %lld / %lld); apart (claw, events without a rule) %lld / %lld; note-block frames wrong %lld / %lld (%lld taken from the dump)\n", argv[ai], OK, N, okt, nt, OKAP, NAP, blk_bad, blk_n, blk_sync);
            else printf("%s: FREE-RUNNING %lld / %lld updates before the first difference; %d of %d Bob-ombs exact to %lld\n", argv[ai], OK, N, whole, ns, to);
        }
        free(bd.buf); free(bd.rec); free(od.buf); free(od.rec);
    }
    return 0;
}

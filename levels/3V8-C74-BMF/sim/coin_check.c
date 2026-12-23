/* coin_check.c: the one-step and free-running checks of the loose coin (profile 75; item.h item_coin_*).

   Build and run (repo root):
     cc -O2 -ffp-contract=off -o extracted/levels/3V8-C74-BMF/simwork/coin/coin_check levels/3V8-C74-BMF/sim/coin_check.c -lm
     extracted/levels/3V8-C74-BMF/simwork/coin/coin_check [-v N] <name> ...
   For each <name>: runs/coinL_trace/<name>.mem (the coins, records of 0x3400 bytes: with the collision object;
   oracle.py coinL --dump 75 --len 0x3400) and runs/hit2coin_trace/<name>.mem (every actor of profiles 75, 48, 49,
   136, 28, 70, 36 with 0x1800 bytes) for the other actors' shapes.
   One-step: every update t of every coin after its first record: the coin filled from the dump at t - 1 (what the
   record lacks, the state-0 count and SideBound's fields, carried from the model), stepped once with the other
   actors' shapes of frame t, compared with the dump at t. A coin updates after every item and carrier (profile 75,
   not y-sorted) and before the Bob-ombs. Free-running: the coin's own state carried, the others from the dump.
   Events from the dump: a spring's hold and launch (in the spring's update, before the coin's), a carrier's throw
   (the hit phase, after it). The gameplay random generator: its state at the trial's start (chamber.h CH_RNG0),
   4 draws for each coin made (in serial order, in the frame of its first record), one at each coin's first landing. */
#define main item_check_main_unused
#include "item_check.c"
#undef main
#include "chamber.h"

static void coin_fill(Item *it, const Rec *r) {
    memset(it, 0, sizeof *it);
    it->prof = 75; it->serial = r->serial;
    it->x = rf(r, 0x230); it->y = rf(r, 0x234); it->vx = rf(r, 0x23c); it->vy = rf(r, 0x240);
    it->dir = (uint32_t)ru(r, 0x26c, 4); it->spd = rf(r, 0x274); it->spd_tgt = rf(r, 0x278);
    it->vmax = rf(r, 0x27c); it->grav = rf(r, 0x280); it->acc = rf(r, 0x284);
    it->t2bc = (int32_t)ru(r, 0x2bc, 4); it->t2e4 = (int32_t)ru(r, 0x2e4, 4);
    it->carry = rf(r, 0x320); it->carry_n = (int32_t)ru(r, 0x680, 4); it->carry_out = rf(r, 0x67c);
    it->state = (int32_t)ru(r, 0x400, 4); it->state_n = (int32_t)ru(r, 0x404, 4);
    it->state_prev = (int32_t)ru(r, 0x408, 4); it->state_prev_n = (int32_t)ru(r, 0x40c, 4);
    it->f520 = (uint32_t)ru(r, 0x520, 4); it->f524 = (uint32_t)ru(r, 0x524, 4); it->f528 = (uint32_t)ru(r, 0x528, 4);
    it->t53c = (int32_t)ru(r, 0x53c, 4);
    it->f658 = ru(r, 0x658, 8); it->f660 = ru(r, 0x660, 8); it->land_vy = rf(r, 0x668); it->ceil_vy = rf(r, 0x66c);
    it->tc38 = (int32_t)ru(r, 0xc38, 4); it->tc3c = (int32_t)ru(r, 0xc3c, 4); it->t688 = (int32_t)ru(r, 0x688, 4);
    it->upd = 1 << 19;
    if (r->len >= 0x3400) {
        int core = coll(r) + 0x10, sl = (int)ru(r, core + 0x3d0, 4), o = core + 1000 + 3 * 0x188 + sl * 0x38;
        it->on_id = (sl >= 0 && sl < 7 && sl == 2 && r->data[o]) ? (int)(ru(r, o + 0x20, 8) & 0xffffffffu) : -1;
        it->on_spring = it->on_id >= 0 && (ru(r, o + 0x30, 4) & 0xff) == 0x24;
        it->gx = it->on_id >= 0 ? rf(r, o + 0xc) : 0.0f; it->gy = it->on_id >= 0 ? rf(r, o + 0x10) : 0.0f;
        it->on_box = it->on_id >= 0 && (ru(r, o + 0x30, 4) & 0x100000u) != 0;
        it->on_pt = it->on_id >= 0 && (int)ru(r, o + 4, 4) < 0;
        feet_link_fill(it, r, core);
        it->feet_last = (int)(ru(r, core + 0x2b8, 4) & 1);
        for (int d = 0; d < 2; d++) {
            int sd = (int)ru(r, core + 0x3c4 + 4 * d, 4), od = core + 1000 + d * 0x188 + sd * 0x38;
            it->side_last[d] = (sd < 0 || sd >= 7 || !r->data[od]) ? -1 : (sd == 2 ? (int)(ru(r, od + 0x20, 8) & 0xffffffffu) : -2);
        }
    } else { it->on_id = -1; it->side_last[0] = it->side_last[1] = -1; }
}
/* the other actors' shapes in frame t, for an actor that updates after every item and carrier */
static void shapes_after(const Dump *od, long long t, Shapes *S) {
    Order o; frame_order(od, t - 1, &o);
    memset(S, 0, sizeof *S);
    for (int lo = first_at(od, t); lo < od->nrec && od->rec[lo].pos == t; lo++) {
        const Rec *now = &od->rec[lo], *prev;
        if (now->prof != 48 && now->prof != 49 && now->prof != 70) continue;
        prev = find_rec(od, now->serial, t - 1); if (!prev) prev = now;
        if (S->ntop < MAXBOX && (now->prof != 49 || ru(now, 0x1278 + 0x2e0, 4) == 6)) { SolidTop *b = &S->top[S->ntop++], pb; top_of(now, b); top_of(prev, &pb); b->px = pb.x; b->py = pb.y; b->pox = pb.ox; b->poy = pb.oy; b->upd = b->pupd = order_pos(&o, now->serial); b->owner_on = 0; b->odx = b->x - b->px; b->ody = b->y - b->py; }
        if (now->prof == 49 && ru(now, 0x400, 4) != 14 && ru(now, 0xdb8 + 0x2e0, 4) == 6 && S->nbox < MAXBOX) {
            SolidBox *b = &S->box[S->nbox++]; float v[4];
            for (int i = 0; i < 4; i++) v[i] = rf(now, 0xff0 + 4 * i);
            b->L = v[0]; b->B = v[1]; b->R = v[2]; b->T = v[3]; b->id = (int)now->serial; b->crush = 15; b->upd = b->pupd = order_pos(&o, now->serial); b->hdec = 0;
            if (ru(prev, 0xdb8 + 0x2e0, 4) == 6) { b->pL = rf(prev, 0xff0); b->pB = rf(prev, 0xff4); b->pR = rf(prev, 0xff8); b->pT = rf(prev, 0xffc); }
            else { b->pL = v[0]; b->pB = v[1]; b->pR = v[2]; b->pT = v[3]; }
            b->odx = rf(now, 0x230) - rf(prev, 0x230); b->ody = rf(now, 0x234) - rf(prev, 0x234);
        }
        if (now->prof == 70 && S->nside + 1 < MAXBOX) for (int k = 0; k < 2; k++) { SolidSide *e = &S->side[S->nside++];
            e->x = rf(now, 0x230); e->y = rf(now, 0x234); e->px = rf(prev, 0x230); e->py = rf(prev, 0x234);
            e->ox = e->oy = e->pox = e->poy = 0.0f; e->margin = 4.0f; e->id = (int)now->serial; e->dir = k; e->crush = 3;
            e->fx = e->pfx = k == 0 ? -4.0f : 4.0f; e->fy0 = e->pfy0 = 0.0f; e->fy1 = e->pfy1 = 16.0f; e->odx = e->x - e->px; e->ody = e->y - e->py; }
    }
}
/* a lander's touch of the note blocks as the game did it (item_check's shadow): feet half width fw, feet offset fo */
static void shadow_touch(BobBlocks *B, const Rec *r, const Rec *rp, uint32_t bit, float fw, float fo, int t) {
    float x = rf(r, 0x230); uint32_t g = 0; int tl = (int)floorf((x - fw) * 0.0625f), tr = (int)floorf((x + fw) * 0.0625f);
    float v = rf(rp, 0x240) + rf(rp, 0x280), vm = rf(rp, 0x27c), ey;
    if (!(vm <= v)) v = vm;
    if (!(ru(rp, 0x524, 4) & 0x1000) && ((ru(rp, 0x658, 8) & 8) || (ru(rp, 0x524, 4) & 0x100000))) { if (0.0f < v) v = 0.0f; v = v + -0.1875f; if (!(vm <= v)) v = vm; }
    ey = v + rf(rp, 0x234) + fo;
    for (int tx = tl; tx <= tr; tx++) bob_block_touch_at(B, t, tx, bit, &g, ey);
}
#define MAXC 16
typedef struct { unsigned serial; long long first, last; Item it; ItemCoin c; int on, ok; long exact, n, free_n; Item os; ItemCoin oc; } Coin;
static int cmp_coin(const Item *it, const ItemCoin *c, const Rec *r, char *buf, size_t bn) {
    int bad = 0; size_t n = 0; buf[0] = 0;
#define CF(v, off) if (memcmp(&(v), r->data + (off), 4)) { float g; memcpy(&g, r->data + (off), 4); n += (size_t)snprintf(buf + n, bn - n, " %s %.9g/%.9g", #v, (double)(v), (double)g); bad++; }
#define CX(v, off) if ((uint32_t)(v) != (uint32_t)ru(r, off, 4)) { n += (size_t)snprintf(buf + n, bn - n, " %s %x/%x", #v, (unsigned)(v), (unsigned)ru(r, off, 4)); bad++; }
    CF(it->x, 0x230) CF(it->y, 0x234) CF(it->vx, 0x23c) CF(it->vy, 0x240) CF(it->spd, 0x274) CF(it->spd_tgt, 0x278) CF(it->grav, 0x280)
    CX(it->state, 0x400) CX(it->f524, 0x524) CX(it->f658, 0x658) CX(it->dir, 0x26c) CF(c->keep, 0x11e0) CX(c->life, 0x1218)
    return bad;
}
/* events of frame t from the dump: before the coin's update (a spring's hold or launch), after it (a carrier's throw) */
static void ev_before(Item *it, const Rec *r0, const Rec *r1) {
    unsigned f0 = (unsigned)ru(r0, 0x524, 4), f1 = (unsigned)ru(r1, 0x524, 4);
    if ((f1 & 0x80000u) && !(f0 & 0x80000u)) { it->f524 |= 0x80000u; it->f658 |= 7u; it->t688 = 30; }
    if ((f0 & 0x80000u) && !(f1 & 0x80000u) && (ru(r1, 0x528, 4) & 0x4000u) && !(ru(r0, 0x528, 4) & 0x4000u)) item_coin_spring_launch(it);
}
static void ev_after(Item *it, ItemCoin *c, const Rec *r1, int32_t *s12) {
    if (ru(r1, 0x400, 4) == 12 && ru(r1, 0x404, 4) == 0 && ru(r1, 0x2e4, 4) == 2) {
        uint32_t dir = (ru(r1, 0x658, 8) & 0x40000) ? 1u : 0u;
        ch_item_side_throw(it, dir); item_coin_throw_keep(c, dir);
        s12[0] = it->s12_sub; s12[1] = it->s12_n; s12[2] = (int32_t)it->s12_flags;
    }
}
int main(int argc, char **argv) {
    int verbose = 3; long tot_n = 0, tot_e = 0, tot_f = 0, tot_c = 0;
    char buf[1024];
    for (int a = 1; a < argc; a++) {
        if (!strcmp(argv[a], "-v") && a + 1 < argc) { verbose = atoi(argv[++a]); continue; }
        const char *name = argv[a]; char p1[512], p2[512]; Dump cd, od; Coin C[MAXC]; int nc = 0;
        snprintf(p1, sizeof p1, "extracted/levels/3V8-C74-BMF/runs/coinL_trace/%s.mem", name);
        snprintf(p2, sizeof p2, "extracted/levels/3V8-C74-BMF/runs/hit2coin_trace/%s.mem", name);
        if (!load_dump(p1, &cd) || !load_dump(p2, &od)) continue;
        for (int i = 0; i < cd.nrec; i++) if (cd.rec[i].prof == 75) {
            int k = 0; while (k < nc && C[k].serial != cd.rec[i].serial) k++;
            if (k == nc && nc < MAXC) { memset(&C[nc], 0, sizeof C[nc]); C[nc].serial = cd.rec[i].serial; C[nc].first = cd.rec[i].pos; nc++; }
            if (k < MAXC) C[k].last = cd.rec[i].pos;
        }
        {   uint32_t rng1[4] = CH_RNG0, rng2[4] = CH_RNG0; long long t0 = 1LL << 40, t1 = 0; int32_t s12a[MAXC][3], s12b[MAXC][3];
            ChTiles TL; ch_tiles(&TL); BobBlocks B; bob_blocks_init(&B);
            for (int k = 0; k < nc; k++) { if (C[k].first < t0) t0 = C[k].first; if (C[k].last > t1) t1 = C[k].last; C[k].ok = 1; }
            for (long long t = t0; t <= t1; t++) {
                Shapes S; shapes_after(&od, t, &S);
                uint32_t launch, release; bob_blocks_frame(&B, (int)t, &launch, &release);
                for (int k = 0; k < nc; k++) { uint32_t m = 1u << (24 + k); if (release & m) item_note_release(&C[k].os); if (launch & m) item_coin_note_launch(&C[k].os); }
                {   /* the shadow note blocks (as item_check): the items' landings of this frame from the dump, in update order */
                    Order o; frame_order(&od, t - 1, &o);
                    for (int i = 0; i < o.n; i++) { const Rec *r = find_rec(&od, o.serial[i], t), *rp = find_rec(&od, o.serial[i], t - 1);
                        if (r && rp && (r->prof == 48 || r->prof == 49) && (ru(r, 0x658, 8) & 1) && rf(r, 0x234) == 1344.0f) shadow_touch(&B, r, rp, 1u << (8 + (i & 15)), 4.0f, 0.0f, (int)t); }
                }
                for (int k = nc - 1; k >= 0; k--) {     /* newest first (serials ascend with creation) */
                    Coin *q = &C[k]; const Rec *r0, *r1; Item it; float px, py, cx = 0.0f, cy = 0.0f; int sq;
                    if (t <= q->first || t > q->last) continue;
                    r0 = find_rec(&cd, q->serial, t - 1); r1 = find_rec(&cd, q->serial, t);
                    if (!r0 || !r1 || ru(r0, 0x400, 4) == 4) continue;
                    /* one-step */
                    coin_fill(&it, r0); it.s12_sub = s12a[k][0]; it.s12_n = s12a[k][1]; it.s12_flags = (uint32_t)s12a[k][2];
                    q->c.keep = rf(r0, 0x11e0); q->c.life = (int32_t)ru(r0, 0x1218, 4);
                    ev_before(&it, r0, r1);
                    px = it.x; py = it.y;
                    if (!it.on_box) for (int i = 0; i < S.ntop; i++) if (S.top[i].id == it.on_id) solid_top_ride(&S.top[i], it.gx, it.gy, &cx, &cy);
                    if (it.on_box && !it.on_pt) for (int i = 0; i < S.nbox; i++) if (S.box[i].id == it.on_id) solid_box_ride(&S.box[i], it.gx, it.gy, &cx, &cy);
                    {   uint32_t m = 1u << (24 + k); if (release & m) item_note_release(&it); if (launch & m) item_coin_note_launch(&it); }
                    item_coin_step_pre(&it, &q->c, rng1, cx, cy);
                    { BobBlocks B2 = B; sq = item_coin_collide(&it, px, py, &TL.T, S.top, S.ntop, S.box, S.nbox, S.side, S.nside, &B2, (int)t, 1u << (24 + k)); }
                    item_coin_life(&q->c);
                    s12a[k][0] = it.s12_sub; s12a[k][1] = it.s12_n; s12a[k][2] = (int32_t)it.s12_flags;
                    ev_after(&it, &q->c, r1, s12a[k]);
                    if (ru(r1, 0x400, 4) == 4) { if (verbose) printf("%s coin %u at %lld: game state 4 (dies), model squash %d\n", name, q->serial, t, sq); continue; }
                    q->n++; tot_n++;
                    if (!cmp_coin(&it, &q->c, r1, buf, sizeof buf)) { q->exact++; tot_e++; }
                    else if (verbose > 0) { verbose--; printf("%s coin %u one-step %lld:%s\n", name, q->serial, t, buf); }
                    /* free-running */
                    if (q->ok) {
                        if (t == q->first + 1) { coin_fill(&q->os, r0); q->oc.cnt = 0; q->oc.keep = rf(r0, 0x11e0); q->oc.life = (int32_t)ru(r0, 0x1218, 4); }
                        Item *f = &q->os; float fx = f->x, fy = f->y, gx = 0.0f, gy = 0.0f;
                        ev_before(f, r0, r1);
                        if (!f->on_box) for (int i = 0; i < S.ntop; i++) if (S.top[i].id == f->on_id) solid_top_ride(&S.top[i], f->gx, f->gy, &gx, &gy);
                        if (f->on_box && !f->on_pt) for (int i = 0; i < S.nbox; i++) if (S.box[i].id == f->on_id) solid_box_ride(&S.box[i], f->gx, f->gy, &gx, &gy);
                        item_coin_step_pre(f, &q->oc, rng2, gx, gy);
                        { BobBlocks B2 = B; item_coin_collide(f, fx, fy, &TL.T, S.top, S.ntop, S.box, S.nbox, S.side, S.nside, &B2, (int)t, 1u << (24 + k)); }
                        item_coin_life(&q->oc);
                        s12b[k][0] = f->s12_sub; s12b[k][1] = f->s12_n; s12b[k][2] = (int32_t)f->s12_flags;
                        ev_after(f, &q->oc, r1, s12b[k]);
                        if (!cmp_coin(f, &q->oc, r1, buf, sizeof buf)) { q->free_n++; tot_f++; }
                        else { q->ok = 0; printf("%s coin %u free-running first difference %lld:%s\n", name, q->serial, t, buf); }
                    }
                }
                for (int k = nc - 1; k >= 0; k--) { const Rec *r = find_rec(&cd, C[k].serial, t), *rp = find_rec(&cd, C[k].serial, t - 1);
                    if (r && rp && (ru(r, 0x658, 8) & 1) && rf(r, 0x234) == 1343.0f) shadow_touch(&B, r, rp, 1u << (24 + k), 2.8f, 1.0f, (int)t); }
                for (unsigned sb = 225; sb >= 221; sb--) { const Rec *r = find_rec(&od, sb, t), *rp = find_rec(&od, sb, t - 1);
                    if (r && rp && r->prof == 136 && (ru(r, 0x658, 8) & 1) && rf(r, 0x234) == 1344.0f) shadow_touch(&B, r, rp, 1u << (sb - 221), 4.0f, 0.0f, (int)t); }
                for (int lo = first_at(&od, t); lo < od.nrec && od.rec[lo].pos == t; lo++) if (od.rec[lo].prof == 36) { const Rec *r = &od.rec[lo]; int tx = (int)(rf(r, 0x230) / 16.0f);
                    int made = ru(r, 0x478, 4) == 0 && ru(r, 0x480, 4) == 0xffffffffu, again = ru(r, 0x478, 4) == 2 && ru(r, 0x47c, 4) == 0 && ru(r, 0x480, 4) == 5;
                    if (tx >= 0 && tx < 32 && (made || again) && B.tile[tx].t0 != (int)t) { BobBlock *qb = &B.tile[tx]; qb->t0 = (int)t; qb->phase = 0; qb->cd = 0; qb->cur = qb->prev = qb->done = 0; qb->maker = made ? 0x80000000u : 0u; } }
                for (int k = 0; k < nc; k++) if (C[k].first == t) {   /* made in this frame (the Bob-omb's update, after the coins) */
                    uint32_t u1 = 0, u2 = 0; const Rec *r = find_rec(&cd, C[k].serial, t);
                    for (int d = 0; d < 4; d++) { u1 = item_rng_next(rng1); u2 = item_rng_next(rng2); }
                    if (r && (u1 >> 31) != (uint32_t)ru(r, 0x26c, 4)) printf("%s coin %u: direction %u, the 4th draw says %u\n", name, C[k].serial, (unsigned)ru(r, 0x26c, 4), u1 >> 31);
                    (void)u2; tot_c++;
                    s12a[k][0] = s12a[k][1] = s12a[k][2] = 0; s12b[k][0] = s12b[k][1] = s12b[k][2] = 0;
                }
            }
            for (int k = 0; k < nc; k++) printf("%s coin %u (%lld..%lld): one-step %ld / %ld exact, free-running %ld%s\n", name, C[k].serial, C[k].first, C[k].last, C[k].exact, C[k].n, C[k].free_n, C[k].ok ? " (to its end)" : "");
        }
    }
    printf("coins %ld: one-step %ld / %ld exact, free-running %ld updates\n", tot_c, tot_e, tot_n, tot_f);
    return 0;
}

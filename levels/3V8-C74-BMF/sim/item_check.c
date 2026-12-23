/* item_check.c: the one-step and free-running checks of item.h (springs and P-switches of 3V8-C74-BMF's chamber).

   Build and run (repo root):
     cc -O2 -ffp-contract=off -o extracted/levels/3V8-C74-BMF/simwork/item/item_check levels/3V8-C74-BMF/sim/item_check.c -lm
     extracted/levels/3V8-C74-BMF/simwork/item/item_check [-v N] [-a] [-s serial] [-from T] [-to T] [-sig] <name> ...
   For each <name> it reads extracted/levels/3V8-C74-BMF/runs/itemwB_trace/<name>.mem (the items, records of
   0x5800 bytes: the whole item with its collision object; oracle.py itemwB --dump 48,49 --len 0x5800) and
   runs/itemw_trace/<name>.mem (every actor of profiles 136, 28, 48, 49, 70, 36 with 0x1800 bytes).
   One-step: for every update t + 1 of every item (not the track P-switch, state 14), the Item is filled from the
   dump at t, stepped once with the other actors' solid shapes built from the dump (each owner as the frame's
   update order leaves it: claw.md / item.md "Update order"), and compared field by field with the dump at t + 1.
   Free-running: the item's own state is carried forward (the others still from the dump); the count is of the
   updates before the first difference. Updates in which the item is held by a claw (state 16 at t or t + 1) are
   counted apart, and so are updates with an event without a rule; the note blocks are a shadow model (bob.h's
   BobBlocks) fed by every actor's landings from the dump, the stepped item's own landing from the model.
   -v N: the first N mismatches of each item; -a: also those counted apart; -sig: mismatches grouped by kind. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "item.h"
#include "claw.h"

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
static int first_at(const Dump *d, long long pos) {
    int lo = 0, hi = d->nrec;
    while (lo < hi) { int m = (lo + hi) / 2; if (d->rec[m].pos < pos) lo = m + 1; else hi = m; }
    return lo;
}
static const Rec *find_rec(const Dump *d, unsigned serial, long long pos) {
    for (int lo = first_at(d, pos); lo < d->nrec && d->rec[lo].pos == pos; lo++) if (d->rec[lo].serial == serial) return &d->rec[lo];
    return NULL;
}
static unsigned long long ru(const Rec *r, int off, int size) { unsigned long long v = 0; memcpy(&v, r->data + off, (size_t)size); return v; }
static float rf(const Rec *r, int off) { float v; memcpy(&v, r->data + off, 4); return v; }

/* ---- an item's state objects and collision object inside its record [G for the layout of these two kinds] ---- */
static int so0(const Rec *r) { return r->prof == 48 ? 0x3a00 : 0x3990; }
static int so12(const Rec *r) { return r->prof == 48 ? 0x4e78 : 0x4e08; }
static int so16(const Rec *r) { return r->prof == 48 ? 0x5450 : 0x53e0; }
static int coll(const Rec *r) { return (int)(ru(r, 0x650, 8) - r->addr); }
/* the feet link of the record's query (item.h item_feet_link) from the collision core: core+0x2a0 -> the place the
   query ended at, core+0x2a8 -> the last query's, core+0x2b4 the query's vertical push */
static void feet_link_fill(Item *it, const Rec *r, int core) {
    long a = (long)(ru(r, core + 0x2a0, 8) - r->addr), b = (long)(ru(r, core + 0x2a8, 8) - r->addr);
    if (a < 0 || b < 0 || a + 8 > (long)r->len || b + 8 > (long)r->len) { it->qy = rf(r, 0x234); it->feet_link = 1; return; }
    {   float here = rf(r, (int)a + 4), last = rf(r, (int)b + 4), push = rf(r, core + 0x2b4), moved = here - last;
        it->qy = here;
        it->feet_link = !(moved <= 1e-05f && moved >= -1e-05f) || !(push <= 1e-05f && push >= -1e-05f); }
}

static void item_fill(Item *it, const Rec *r) {
    memset(it, 0, sizeof *it);
    it->prof = r->prof; it->serial = r->serial;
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
    it->s0_sub = (int32_t)ru(r, so0(r) + 0x28, 4); it->s0_n = (int32_t)ru(r, so0(r) + 0x2c, 4);
    it->s12_sub = (int32_t)ru(r, so12(r) + 0x28, 4); it->s12_n = (int32_t)ru(r, so12(r) + 0x2c, 4);
    it->s12_flags = (uint32_t)ru(r, so12(r) + 0x68, 4); it->s12_t = rf(r, so12(r) + 0x6c);
    it->s16_sub = (int32_t)ru(r, so16(r) + 0x28, 4); it->s16_n = (int32_t)ru(r, so16(r) + 0x2c, 4);
    it->s16_timer = (uint8_t)ru(r, so16(r) + 0x68, 1);
    if (r->prof == 48) {
        it->push_x = rf(r, 0x17b0); it->push_y = rf(r, 0x17b4); it->push_in_x = rf(r, 0x17a4); it->push_in_y = rf(r, 0x17a8);
        it->press = rf(r, 0x16ac);
        it->sp_m = (int32_t)ru(r, 0x17e0, 4); it->sp_phase = (int32_t)ru(r, 0x16a4, 4); it->sp_wait = (int32_t)ru(r, 0x16a8, 4);
        it->sp_launch = (uint8_t)ru(r, 0x16d8, 1); it->sp_n = (int32_t)ru(r, 0x16d0, 4); it->sp_nlast = (int32_t)ru(r, 0x16d4, 4);
    }
    if (r->prof == 49) { int o = (int)(ru(r, 0x6e8, 8) - r->addr); it->box_mode = (int32_t)ru(r, o + 0x148, 4); }
    it->t_d29 = (uint8_t)ru(r, 0xd29, 1);
    {   /* what it stood on and what its sides touched at this update: the collision core's chosen records */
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
    }
}

/* model field <-> offset */
typedef struct { const char *name; size_t off; int size; int doff; char kind; int spring_only; } Map;
#define M(field, doff, kind) { #field, offsetof(Item, field), (int)sizeof(((Item *)0)->field), doff, kind, 0 }
#define MS(field, doff, kind) { #field, offsetof(Item, field), (int)sizeof(((Item *)0)->field), doff, kind, 1 }
static const Map MAP[] = {
    M(x, 0x230, 'f'), M(y, 0x234, 'f'), M(vx, 0x23c, 'f'), M(vy, 0x240, 'f'), M(dir, 0x26c, 'x'),
    M(spd, 0x274, 'f'), M(spd_tgt, 0x278, 'f'), M(vmax, 0x27c, 'f'), M(grav, 0x280, 'f'), M(acc, 0x284, 'f'),
    M(t2bc, 0x2bc, 'x'), M(t2e4, 0x2e4, 'x'), M(carry, 0x320, 'f'),
    M(state, 0x400, 'x'), M(state_n, 0x404, 'x'), M(state_prev, 0x408, 'x'),
    M(f524, 0x524, 'x'), M(f528, 0x528, 'x'),
    M(f658, 0x658, 'x'), M(t_d29, 0xd29, 'x'), M(land_vy, 0x668, 'f'), M(ceil_vy, 0x66c, 'f'), M(tc38, 0xc38, 'x'), M(tc3c, 0xc3c, 'x'), M(t688, 0x688, 'x'),
    MS(push_x, 0x17b0, 'f'), MS(push_y, 0x17b4, 'f'),
    MS(press, 0x16ac, 'f'), MS(sp_m, 0x17e0, 'x'), MS(sp_phase, 0x16a4, 'x'), MS(sp_wait, 0x16a8, 'x'),
    MS(sp_launch, 0x16d8, 'x'), MS(sp_n, 0x16d0, 'x'), MS(sp_nlast, 0x16d4, 'x'),
    { "box_mode", offsetof(Item, box_mode), 4, 0x19a0, 'x', 2 },
};
#define NMAP ((int)(sizeof MAP / sizeof MAP[0]))
static char diffbuf[1024];
static int compare(const Item *it, const Rec *r) {
    int bad = 0; size_t n = 0; diffbuf[0] = 0;
    for (int i = 0; i < NMAP; i++) {
        if (MAP[i].spring_only == 1 && it->prof != 48) continue;
        if (MAP[i].spring_only == 2 && it->prof != 49) continue;
        if (memcmp((const char *)it + MAP[i].off, r->data + MAP[i].doff, (size_t)MAP[i].size)) {
            if (n < sizeof diffbuf - 80) {
                if (MAP[i].kind == 'f') { float m, g; memcpy(&m, (const char *)it + MAP[i].off, 4); memcpy(&g, r->data + MAP[i].doff, 4);
                    n += (size_t)snprintf(diffbuf + n, sizeof diffbuf - n, " %s %.9g/%.9g", MAP[i].name, (double)m, (double)g); }
                else { unsigned long long m = 0, g = 0; memcpy(&m, (const char *)it + MAP[i].off, (size_t)MAP[i].size); memcpy(&g, r->data + MAP[i].doff, (size_t)MAP[i].size);
                    n += (size_t)snprintf(diffbuf + n, sizeof diffbuf - n, " %s %llx/%llx", MAP[i].name, m, g); }
            }
            bad++;
        }
    }
    return bad;
}

/* ---- the chamber's fixed tiles [C] (as bob_check.c) ---- */
#define CH_W 30
#define CH_Y0 80
#define CH_H 50
static uint8_t ch_code[CH_W * CH_H];
static void chamber_tiles(SolidTiles *T) {
    for (int ty = CH_Y0; ty < CH_Y0 + CH_H; ty++) for (int tx = 0; tx < CH_W; tx++) {
        int k = SOLID_T_EMPTY;
        if (tx <= 2 || tx >= 24 || ty <= 82) k = SOLID_T_SOLID;
        else if (ty == 83) k = SOLID_T_NOTE;
        else if (ty >= 125) k = SOLID_T_SOLID;                                /* the ceiling over the springs' blocks */
        else if (ty >= 98 && (tx <= 3 || (tx >= 23 && !(ty >= 119 && ty <= 122 && tx <= 24)))) k = SOLID_T_SOLID;   /* the drop shafts */
        else if (ty == 98 || ty == 99) k = SOLID_T_ONEDOWN;
        ch_code[(ty - CH_Y0) * CH_W + tx] = (uint8_t)k;
    }
    T->code = ch_code; T->w = CH_W; T->h = CH_H; T->ty0 = CH_Y0; T->blk = 0; T->nout = 0; T->ostk = 0; T->opp = 0;
}

/* ---- the update order of frame t + 1 among profiles 48..74 (item.md "Update order") ---- */
#define MAXO 64
typedef struct { int n; unsigned serial[MAXO]; } Order;
static void frame_order(const Dump *od, long long t, Order *o) {
    const Rec *e[MAXO]; int n = 0;
    for (int lo = first_at(od, t); lo < od->nrec && od->rec[lo].pos == t; lo++) {
        const Rec *r = &od->rec[lo];
        if (r->prof < 48 || r->prof > 74 || n >= MAXO) continue;
        /* base order: profile ascending, newest (highest serial) first */
        int k = n; while (k > 0 && (e[k - 1]->prof > r->prof || (e[k - 1]->prof == r->prof && e[k - 1]->serial < r->serial))) { e[k] = e[k - 1]; k--; }
        e[k] = r; n++;
    }
    /* sorted by y at the start of the frame: inserted before the first one whose y is strictly greater */
    const Rec *s[MAXO]; int m = 0;
    for (int i = 0; i < n; i++) {
        float y = rf(e[i], 0x234); int k = 0;
        while (k < m && !(rf(s[k], 0x234) > y)) k++;
        for (int j = m; j > k; j--) s[j] = s[j - 1];
        s[k] = e[i]; m++;
    }
    o->n = m; for (int i = 0; i < m; i++) o->serial[i] = s[i]->serial;
}
static int order_pos(const Order *o, unsigned serial) { for (int i = 0; i < o->n; i++) if (o->serial[i] == serial) return i; return 1 << 20; }

/* ---- the other actors' shapes for item `self` in frame t + 1 ---- */
#define MAXBOX 64
static void top_of(const Rec *r, SolidTop *b) {
    float c = (r->prof == 48) ? rf(r, 0x16ac) : 0.0f;
    b->x = rf(r, 0x230); b->y = rf(r, 0x234); b->ox = 0.0f; b->oy = 0.0f; b->margin = 4.0f; b->id = (int)r->serial; b->kind = 0;
    if (r->prof == 70) { b->sx0 = -7.0f; b->sx1 = 7.0f; b->sy = 16.0f; }
    else if (r->prof == 48) { b->sx0 = -8.0f; b->sx1 = 8.0f; b->sy = 13.5f; b->oy = -c; b->kind = 0x24; }
    else { b->sx0 = -8.0f; b->sx1 = 8.0f; b->sy = 0.0f; b->oy = 16.0f; }
    b->psx0 = b->sx0; b->psx1 = b->sx1; b->psy = b->sy;
}
static const Dump *g_bd;                         /* the itemwB dump: a P-switch's box mode */
static int pbox_of(const Rec *r, float *v) {
    const Rec *b;
    if (r->prof != 49 || ru(r, 0x400, 4) == 14) return 0;
    for (int i = 0; i < 4; i++) v[i] = rf(r, 0xff0 + 4 * i);
    b = find_rec(g_bd, r->serial, r->pos);
    if (!b) return 0;
    return ru(b, (int)(ru(b, 0x6e8, 8) - b->addr) + 0x148, 4) == 0;   /* registered exactly while box_mode == 0 */
}
/* what the owner stood on at its last query: its collision object +0x358 (the chosen feet record's owner; read with
   main+0xe207b0, which ignores the shape for that actor's sensors), from the itemwB record of the same update */
static int owner_on(const Rec *r) {
    const Rec *b = find_rec(g_bd, r->serial, r->pos);
    if (!b) return 0;
    { int coll = (int)(ru(b, 0x650, 8) - b->addr); unsigned v = (unsigned)(ru(b, coll + 0x358, 8) & 0xffffffffu); if (ru(b, coll + 0x10 + 0x2b8, 4) & 0x800000u) return 0; /* core+0x2ba bit 7: main+0xe207b0 tests its shapes anyway */ return v == 0xffffffffu ? 0 : (int)v; }
}
static int owner_hdec(const Rec *r) {   /* its core+0x2b8 bit 23 (SolidBox.hdec), from the itemwB record of the same update */
    const Rec *b = find_rec(g_bd, r->serial, r->pos);
    if (!b) return 0;
    { int coll = (int)(ru(b, 0x650, 8) - b->addr); return (int)((ru(b, coll + 0x10 + 0x2b8, 4) >> 23) & 1u); }
}
typedef struct { SolidTop top[MAXBOX]; SolidBox box[MAXBOX]; SolidSide side[MAXBOX]; int ntop, nbox, nside; } Shapes;
#ifndef BOXPREV_PLACE
#define BOXPREV_PLACE 1
#endif
static void build_shapes(const Dump *od, long long t, const Order *o, unsigned self, Shapes *S) {
    int me = order_pos(o, self);
    memset(S, 0, sizeof *S);                 /* (crush, odx, ody of solid.h's shapes: not used for items) */
    for (int lo = first_at(od, t); lo < od->nrec && od->rec[lo].pos == t; lo++) {
        const Rec *r0 = &od->rec[lo], *now, *prev;
        if ((r0->prof != 48 && r0->prof != 49 && r0->prof != 70) || r0->serial == self) continue;
        if (order_pos(o, r0->serial) < me) { now = find_rec(od, r0->serial, t + 1); prev = r0; if (!now) continue; }
        else { now = r0; prev = find_rec(od, r0->serial, t - 1); if (!prev) prev = r0; }
        /* a P-switch's top is solid only while registered (shape +0x2e0 = 6; it is off exactly while the box is on,
           solid.md "Ties": 0110820000 item 229 at 3,645 lands on P-switch 164's box when its top goes off) */
        if (S->ntop < MAXBOX && (now->prof != 49 || ru(now, 0x1278 + 0x2e0, 4) == 6)) { SolidTop *b = &S->top[S->ntop++], pb; top_of(now, b); top_of(prev, &pb); b->px = pb.x; b->py = pb.y; b->pox = pb.ox; b->poy = pb.oy; b->upd = b->pupd = order_pos(o, r0->serial); b->owner_on = owner_on(now); }
        if (now->prof == 49 && S->nbox < MAXBOX) { float v[4], w[4];
            if (pbox_of(now, v)) { SolidBox *b = &S->box[S->nbox++]; b->L = v[0]; b->B = v[1]; b->R = v[2]; b->T = v[3]; b->id = (int)now->serial; b->owner_on = owner_on(now); b->upd = b->pupd = order_pos(o, r0->serial); b->hdec = owner_hdec(now);
#if BOXPREV_PLACE   /* the box's previous place: its owner's place at its previous update, registered or not (solid.md, box +0x298 -> actor+0x196c) */
                (void)w; { float qx = rf(prev, 0x230), qy = rf(prev, 0x234); b->pL = qx - 8.0f; b->pB = qy; b->pR = qx + 8.0f; b->pT = qy + 16.0f; } } }
#else
                if (pbox_of(prev, w)) { b->pL = w[0]; b->pB = w[1]; b->pR = w[2]; b->pT = w[3]; } else { b->pL = v[0]; b->pB = v[1]; b->pR = v[2]; b->pT = v[3]; } } }
#endif
        if (now->prof == 70 && S->nside + 1 < MAXBOX) for (int k = 0; k < 2; k++) { SolidSide *e = &S->side[S->nside++];
            e->x = rf(now, 0x230); e->y = rf(now, 0x234); e->px = rf(prev, 0x230); e->py = rf(prev, 0x234);
            e->ox = e->oy = e->pox = e->poy = 0.0f; e->margin = 4.0f; e->id = (int)now->serial; e->dir = k;
            e->fx = e->pfx = k == 0 ? -4.0f : 4.0f; e->fy0 = e->pfy0 = 0.0f; e->fy1 = e->pfy1 = 16.0f; }
    }
}

/* ---- events from the dump (rules not in the model yet) ---- */
static void ev_side_throw(Item *it, uint32_t dir) {            /* the enemy's 0x128c9f0 -> 0x1051700 -> 0x1052180 (bob.h) */
    float d = bob_dirf(dir);
    it->t2e4 = 2; it->f520 &= ~0x10000000u; it->f658 |= (dir == 1) ? 0x40000u : 0x80000u; it->tc38 = 4;
    it->carry = 0.0f; it->carry_n = 0;
    item_change_state(it, 12);
    it->s12_flags = 0; it->s12_sub = 2; it->s12_n = 0; it->dir = dir;
    it->spd_tgt = 1.5f * d; it->spd = d * 3.0f;
    if (it->tc3c != 0) { it->spd = d * 0.1f; it->spd_tgt = d * 3.0f; it->s12_flags |= 4u; }
    it->tc3c = 5;
    if (it->vy < 2.4f) { it->f524 &= 0xffe7ffffu; it->f658 &= 0xfffffffffffffe30ull; it->vy = 2.4f; }
    it->f524 |= 8u; it->s12_t = 15.0f;
}
/* the hit pass of frame t + 1 (after every update): returns 1 for an event without a rule */
static int events_after(Item *it, const Rec *r1) {
    int norule = 0;
    if (ru(r1, 0x400, 4) == 12 && ru(r1, 0x404, 4) == 0 && ru(r1, so12(r1) + 0x2c, 4) == 0 && (ru(r1, 0x419, 1) & 1)) {
        if (ru(r1, so12(r1) + 0x28, 4) == 2 && ru(r1, 0x2e4, 4) == 2) ev_side_throw(it, (ru(r1, 0x658, 8) & 0x40000) ? 1u : 0u);
        else norule = 1;
    }
    if (it->prof == 48) { it->push_in_x = rf(r1, 0x17a4); it->push_in_y = rf(r1, 0x17a8); }
    /* bounced off an enemy (main+0x135c250 sets +0x688 = 30; a spring's hold does too, but with +0x524 bit 19) */
    if (ru(r1, 0x688, 4) == 30 && !((ru(r1, 0x524, 4) & 0x80000) && !(it->f524 & 0x80000) && it->t688 != 30)) {
        float v = rf(r1, 0x240), sp = rf(r1, 0x274);
        int strong = fabsf(sp) == 1.75f, side = v == 0.8f, keep = !side && v != 1.75f;
        item_ev_enemy_bounce(it, sp < 0.0f ? it->x + 1.0f : it->x - 1.0f, strong, keep, side);
    }
    return norule;
}
/* what a spring did to the item in its own update (hold / launch / let go; the spring's side is not modelled
   yet): from the dump's +0x524 bit 19. before = the spring updated before the item. */
static void spring_events(Item *it, const Rec *r0, const Rec *r1) {
    unsigned f0 = (unsigned)ru(r0, 0x524, 4), f1 = (unsigned)ru(r1, 0x524, 4);
    /* held and thrown in the same update (the spring's launch flag already set when it finds the rider): bit 19 is
       never seen; the throw shows as +0x528 bit 14 newly set without a note block's +0x2bc = 5 */
    if (!(f0 & 0x80000) && !(f1 & 0x80000) && !(ru(r0, 0x528, 4) & 0x4000) && (ru(r1, 0x528, 4) & 0x4000)
        && (int)ru(r1, 0x2bc, 4) < 4 && !(it->f524 & 0x80000) && (rf(r1, 0x240) > 4.0f || ((ru(r1, 0x658, 4) & 0x1000000) && rf(r1, 0x66c) > 4.0f))) {
        it->f524 |= 0x80000u; it->f658 |= 7u; it->t688 = 30;                                   /* the hold */
        it->vy = 5.5f;                                                                           /* the spring's write */
        it->f524 &= 0xffe7ffffu; it->f528 |= 0x4000u; it->f658 &= 0xfffffffffffffe30ull; it->f660 |= 7u; it->vy = 5.5f;   /* +0x1c8 */
        return;
    }
    if (!(f0 & 0x80000) && (f1 & 0x80000) && !(it->f524 & 0x80000)) { it->f524 |= 0x80000u; it->f658 |= 7u; it->t688 = 30; }
    if ((f0 & 0x80000) && !(f1 & 0x80000) && ru(r1, 0x400, 4) == ru(r0, 0x400, 4) && (it->f524 & 0x80000)) {
        if ((ru(r1, 0x528, 4) & 0x4000) && (rf(r1, 0x240) > 4.0f || ((ru(r1, 0x658, 4) & 0x1000000) && rf(r1, 0x66c) > 4.0f))) { it->f524 &= 0xffe7ffffu; it->f528 |= 0x4000u; it->f658 &= 0xfffffffffffffe30ull; it->f660 |= 7u; it->vy = 5.5f; }
        else { it->f524 &= 0xffe7ffffu; it->f658 &= 0xfffffffffffffe30ull; }
    }
}

/* ---- the claws (claw.h): which claw holds or is about to take an item at frame t + 1, and where it puts it ---- */
static void claw_fill(Claw *c, const Rec *r) {
    memset(c, 0, sizeof *c);
    c->tr.x = rf(r, 0x5c8); c->tr.y = rf(r, 0x5cc); c->tr.speed = 0.75f;
    c->hx = rf(r, 0x230); c->hy = rf(r, 0x234); c->ox = rf(r, 0x304); c->oy = rf(r, 0x308);
    c->vx = rf(r, 0x6a0); c->vy = rf(r, 0x6a4); c->w = (int32_t)ru(r, 0x6a8, 4); c->ex = rf(r, 0x6b0); c->ey = rf(r, 0x6b4);
    c->ax = rf(r, 0x768); c->ay = rf(r, 0x76c); c->bx = rf(r, 0x770); c->by = rf(r, 0x774); c->link = rf(r, 0x7e4);
    c->px = rf(r, 0x5d8); c->py = rf(r, 0x5dc); c->held = (int32_t)ru(r, 0x5f8, 4); c->cool = (int32_t)ru(r, 0x608, 4);
    c->hold = r->data[0x5d4]; c->took = r->data[0x5d5]; c->taut = r->data[0x6c8];
}
/* the track follower's target and direction are not in the record: taken from the anchor's place [C] (claw.md) */
static void claw_track_guess(Claw *c, unsigned serial, const Rec *prev) {
    float x = c->tr.x, y = c->tr.y, px = prev ? rf(prev, 0x5c8) : x, py = prev ? rf(prev, 0x5cc) : y;
    c->tr.dir = serial == 228 ? -1 : 1;
    if (x > px) c->tr.target = c->tr.dir == 1 ? 2 : 2;      /* moving right: along the top toward corner 2 */
    else if (x < px) c->tr.target = 0;                         /* moving left: along the bottom toward corner 0 */
    else if (y > py) c->tr.target = 1;
    else c->tr.target = 3;
    if (x > px && c->tr.dir == -1) c->tr.target = 3;          /* counter-clockwise: right along the bottom to 3 */
    if (x < px && c->tr.dir == -1) c->tr.target = 1;          /* left along the top to 1 */
    if (y > py && c->tr.dir == -1) c->tr.target = 2;
    if (y < py && c->tr.dir == -1) c->tr.target = 0;
    if (y > py && c->tr.dir == 1) c->tr.target = 1;
    if (y < py && c->tr.dir == 1) c->tr.target = 3;
}
static void claw_view(ClawItem *v, const Rec *r) {
    int co = coll(r) + 0x10, cp = (int)(ru(r, 0x390, 8) - r->addr);
    memset(v, 0, sizeof *v);
    v->x = rf(r, 0x230); v->y = rf(r, 0x234); v->vx = rf(r, 0x23c); v->vy = rf(r, 0x240); v->ox = rf(r, 0x304);
    v->f658 = (uint32_t)ru(r, 0x658, 4); v->b52a = r->data[0x52a]; v->b52e = r->data[0x52e]; v->state = (int32_t)ru(r, 0x400, 4);
    v->ride_flag = r->data[co + 0x2b8] & 1; v->ride_x = rf(r, co + 0x310); v->ride_y = rf(r, co + 0x314);
    v->off20 = -22.0f; v->off24 = -34.0f; v->keep = 30.0f; v->carried = 0;     /* (claw.md: spring and P-switch) */
    if (cp > 0 && cp + 0x48 <= r->len) { v->off20 = rf(r, cp + 0x20); v->off24 = rf(r, cp + 0x24); v->carried = r->data[cp + 0x28]; v->keep = rf(r, cp + 0x34); }
    v->can_take = 1; v->sensor = 1;
}

typedef struct { char key[128]; long n; long long t; unsigned serial; char file[16]; } Sig;
static Sig sigs[4096]; static int nsig;
static void sig_add(const char *key, long long t, unsigned serial, const char *file) {
    for (int i = 0; i < nsig; i++) if (!strcmp(sigs[i].key, key)) { sigs[i].n++; return; }
    if (nsig < 4096) { snprintf(sigs[nsig].key, sizeof sigs[0].key, "%s", key); sigs[nsig].n = 1; sigs[nsig].t = t; sigs[nsig].serial = serial; snprintf(sigs[nsig].file, 16, "%s", file); nsig++; }
}
static int sig_cmp(const void *a, const void *b) { long d = ((const Sig *)b)->n - ((const Sig *)a)->n; return d > 0 ? 1 : d < 0 ? -1 : 0; }

#define MAXI 40
int main(int argc, char **argv) {
    int verbose = 0, all = 0, dosig = 0; unsigned only = 0; long long from = 2197, to = 4930; int ai = 1;
    const char *root = "extracted/levels/3V8-C74-BMF/runs";
    for (; ai < argc && argv[ai][0] == '-'; ai++) {
        if (!strcmp(argv[ai], "-v") && ai + 1 < argc) verbose = atoi(argv[++ai]);
        else if (!strcmp(argv[ai], "-a")) all = 1;
        else if (!strcmp(argv[ai], "-sig")) dosig = 1;
        else if (!strcmp(argv[ai], "-s") && ai + 1 < argc) only = (unsigned)atoi(argv[++ai]);
        else if (!strcmp(argv[ai], "-from") && ai + 1 < argc) from = atoll(argv[++ai]);
        else if (!strcmp(argv[ai], "-to") && ai + 1 < argc) to = atoll(argv[++ai]);
        else if (!strcmp(argv[ai], "-root") && ai + 1 < argc) root = argv[++ai];
    }
    if (ai >= argc) { fprintf(stderr, "usage: item_check [-v N] [-a] [-sig] [-s SERIAL] [-from U] [-to U] <name> ...\n"); return 2; }
    SolidTiles T; chamber_tiles(&T);
    for (; ai < argc; ai++) {
        char path[1024]; Dump bd, od;
        snprintf(path, sizeof path, "%s/itemwB_trace/%s.mem", root, argv[ai]); if (!load_dump(path, &bd)) return 1;
        snprintf(path, sizeof path, "%s/itemw_trace/%s.mem", root, argv[ai]); if (!load_dump(path, &od)) return 1;
        g_bd = &bd;
        /* the items: alive for more than one update, not the track P-switch */
        unsigned ser[MAXI]; int ni = 0;
        for (int i = 0; i < bd.nrec; i++) { const Rec *r = &bd.rec[i]; int k;
            if (r->pos != 2200 && r->pos != 2300) continue;
            if (ru(r, 0x400, 4) == 14) continue;
            for (k = 0; k < ni; k++) if (ser[k] == r->serial) break;
            if (k == ni && ni < MAXI) ser[ni++] = r->serial; }
        for (int mode = 0; mode < 2; mode++) {
            long n[MAXI], ok[MAXI], nap[MAXI], okap[MAXI]; long long fb[MAXI]; int shown[MAXI], alive[MAXI]; Item cur[MAXI];
            BobBlocks B; bob_blocks_init(&B); long ninit = 0, okinit = 0;
            for (int k = 0; k < ni; k++) { n[k] = ok[k] = nap[k] = okap[k] = 0; fb[k] = -1; shown[k] = 0; alive[k] = 0; }
            for (long long t = from; t < to; t++) {
                Order o; frame_order(&od, t, &o);
                uint32_t launch, release; bob_blocks_frame(&B, (int)(t + 1), &launch, &release);
                /* the frame's landers on the floor, in update order: items (sorted), then Bob-ombs 225..221 */
                const Rec *land[MAXO]; int nl = 0;
                for (int i = 0; i < o.n; i++) { const Rec *r = find_rec(&od, o.serial[i], t + 1); if (r) land[nl++] = r; }
                for (unsigned s = 225; s >= 221; s--) { const Rec *r = find_rec(&od, s, t + 1); if (r && nl < MAXO) land[nl++] = r; }
                for (int li = 0; li < nl; li++) {
                    const Rec *r = land[li]; int k = -1;
                    for (int j = 0; j < ni; j++) if (ser[j] == r->serial) k = j;
                    uint32_t bit = (r->prof == 136) ? 1u << (r->serial - 221) : 1u << (8 + (k >= 0 ? k : 23));
                    if (k >= 0 && !(only && ser[k] != only)) {
                        /* the stepped item */
                        const Rec *a = find_rec(&bd, ser[k], t), *b = find_rec(&bd, ser[k], t + 1);
                        const Rec *a0 = find_rec(&bd, ser[k], 2197);
                        if (a0 && t < 2200) a = NULL;                         /* a dropped item's start: tabulated (item_drop_init) */
                        if (a && b) {
                            Item it; Shapes S; int ap = 0, bad;
                            if (a0 && t == 2200 && (mode == 1 || !alive[k])) {
                                item_drop_init(&it, a->prof, (int)((rf(a0, 0x230) - 8.0f) / 16.0f), (uint32_t)ru(a0, 0x26c, 4), ser[k]);
                                it.state_n = (int32_t)ru(a, 0x404, 4); it.state_prev_n = (int32_t)ru(a, 0x40c, 4);
                                if (mode == 0) { ninit++; if (!compare(&it, a)) okinit++; else if (verbose) printf("  %s %u: item_drop_init differs:%s\n", argv[ai], ser[k], diffbuf); }
                                alive[k] = 1;
                            } else if (mode == 0 || !alive[k]) { item_fill(&it, a); alive[k] = 1; } else it = cur[k];
                            if (ru(a, 0x400, 4) == 16 && ru(b, 0x400, 4) == 16 && ru(b, so16(b) + 0x28, 4) == 2 && ru(a, so16(a) + 0x28, 4) == 1) {}
                            /* (a claw's let-go while the item touched nothing: the flag the component keeps (comp+0x40 bit 0) is
                               not in the record, so a WaitInAir start is taken from the dump's sub-state in one-step mode) */
                            if (mode == 0 && ru(a, 0x400, 4) == 16 && ru(a, so16(a) + 0x28, 4) == 1 && ru(b, so16(b) + 0x28, 4) == 2) it.claw_free = 1;
                            build_shapes(&od, t, &o, ser[k], &S);
                            it.upd = order_pos(&o, ser[k]);   /* its rank in this frame's order (SolidSensors.upd: solid_box_stale_drop) */
                            if (release & bit) item_note_release(&it);
                            if (launch & bit) item_note_launch(&it);
                            /* the hit pass's side throw (events_after, read from b) clears bits 19/20 itself after the move: then
                               the drop of bit 19 is not a let-go before it (0000000001 / 1001000041 item 108 at 2,370, thrown
                               left while held by the pressed spring 229) */
                            { const Rec *ra = find_rec(&od, ser[k], t), *rb = r;
                              int thrown = ru(b, 0x400, 4) == 12 && ru(b, 0x404, 4) == 0 && ru(b, so12(b) + 0x28, 4) == 2 && ru(b, 0x2e4, 4) == 2;
                              if (ra && !(thrown && (ru(ra, 0x524, 4) & 0x80000))) spring_events(&it, ra, rb); }
                            int clawed = 0; float off20 = -22.0f; Claw cl;
                            float px0 = it.x, py0 = it.y;
                            {   /* a claw (updated first in the frame) holding it or taking it puts it at its hand */
                                for (unsigned cs = 237; cs >= 228; cs -= 9) { const Rec *cr = find_rec(&od, cs, t);
                                    if (!cr || (unsigned)ru(cr, 0x5f8, 4) != ser[k]) continue;
                                    ClawItem v; int ev; const Rec *cn = find_rec(&od, cs, t + 1); claw_fill(&cl, cr); claw_track_guess(&cl, cs, find_rec(&od, cs, t - 1));
                                    if (cn) for (int tg = 0; tg < 4; tg++) { ClawTrack tr = cl.tr; tr.target = tg; claw_track_step(&tr);   /* (the target is not in the record) */
                                        if (tr.x == rf(cn, 0x5c8) && tr.y == rf(cn, 0x5cc)) { cl.tr.target = tg; break; } }
                                    claw_view(&v, a); off20 = v.off20;
                                    ev = claw_update(&cl, &v, 8.0f, 1408.0f);
                                    if (ev & CLAW_EV_LET_GO) item_ev_claw_release(&it);
                                    if (ev & CLAW_EV_TOOK) item_ev_claw_take(&it);
                                    if (ev & CLAW_EV_PUT) { it.x = cl.out_x; it.y = cl.out_y; clawed = 1; }
                                    if (ev & CLAW_EV_REFUSE) ap = 4;
                                    break; }
                            }
                            if (it.prof == 48) {      /* the press, with the riders found taken from the dump */
                                int n1 = (int)ru(b, 0x16d0, 4), found = n1 - it.sp_n;
                                if (ru(b, 0x16d4, 4) != ru(a, 0x16d4, 4) || (n1 == 0 && it.sp_n != 0)) found = (int)ru(b, 0x16d4, 4) - it.sp_n;
                                if (found < 0) found = 0;
                                if (t + 1 > 2266) item_spring_press(&it, found);
                            }
                            if (getenv("ITEMDBG") && (int)it.serial == atoi(getenv("ITEMDBG"))) printf("  [pre t %lld] x %.7f vx %.7f f524 %x f658 %llx st %d\n", t + 1, (double)it.x, (double)it.vx, it.f524, (unsigned long long)it.f658, (int)it.state);
                            { BobBlocks B2 = B; item_step_at(&it, px0, py0, &T, S.top, S.ntop, S.box, S.nbox, S.side, S.nside, &B2, (int)(t + 1), bit); }
                            if (getenv("ITEMDBG") && (int)it.serial == atoi(getenv("ITEMDBG"))) printf("  [dbg t %lld] x %.7f y %.7f vx %.7f vy %.7f f524 %x f658 %llx st %d on %d box %d g %.7f %.7f nbox %d ntop %d\n", t + 1, (double)it.x, (double)it.y, (double)it.vx, (double)it.vy, it.f524, (unsigned long long)it.f658, (int)it.state, it.on_id, it.on_box, (double)it.gx, (double)it.gy, S.nbox, S.ntop);
                            if (it.prof == 48) item_spring_throw(&it);
                            if (clawed) { float hy = it.y - off20; it.y = hy + off20; }   /* pass 2: the hand follows it, and puts it back */
                            if (events_after(&it, b)) ap = 3;
                            if (ap == 2 || ap == 4) { item_fill(&it, b); }    /* taken / let go by a claw: re-synced (not all modelled) */
                            {   /* a head bump passed down a stack (item.h item_stack_bump, main+0xd81e60): from an item that
                                   updates after this one, whose head hit, down its chain of feet owners (tops or boxes of
                                   springs / P-switches) to this item; bumper and chain read from the dump */
                                int mine = order_pos(&o, ser[k]);
                                for (int lo = first_at(&od, t + 1); lo < od.nrec && od.rec[lo].pos == t + 1; lo++) {
                                    const Rec *q = &od.rec[lo]; const Rec *qb; float head;
                                    if ((q->prof != 48 && q->prof != 49) || q->serial == ser[k] || order_pos(&o, q->serial) <= mine) continue;
                                    if (!(ru(q, 0x658, 4) & 0x1000000u)) continue;
                                    head = rf(q, 0x234) + (q->prof == 48 ? 12.5f : 10.0f);
                                    qb = find_rec(&bd, q->serial, t + 1);
                                    for (int depth = 0; qb && depth < 6; depth++) {
                                        int core = (int)(ru(qb, 0x650, 8) - qb->addr) + 0x10, sl = (int)ru(qb, core + 0x3d0, 4), ofs = core + 1000 + 3 * 0x188 + sl * 0x38;
                                        unsigned own; const Rec *ob;
                                        if (sl != 2 || !qb->data[ofs]) break;
                                        own = (unsigned)(ru(qb, ofs + 0x20, 8) & 0xffffffffu);
                                        ob = find_rec(&bd, own, t + 1); if (!ob || (ob->prof != 48 && ob->prof != 49)) break;
                                        if (own == ser[k]) { item_stack_bump(&it, head); break; }
                                        {   /* the owner in between: the same test, then down from it */
                                            float oh = rf(ob, 0x234) + (ob->prof == 48 ? 12.5f : 10.0f);
                                            if (!(oh < head)) break;
                                            if (rf(ob, 0x234) - rf(ob, 0x308) <= 0.0f && rf(ob, 0x258) < 0.0f) break;
                                            head = oh; qb = ob;
                                        }
                                    }
                                }
                            }
                            cur[k] = it;
                            bad = compare(&it, b);
                            if (t + 1 > from) {
                                if (mode == 0) {
                                    if (ap) { nap[k]++; if (!bad) okap[k]++; } else { n[k]++; if (!bad) ok[k]++; }
                                    if (bad && (!ap || all) && shown[k] < verbose) { shown[k]++;
                                        printf("  %s %u (prof %d) %lld -> %lld st %d col %llx at (%.4f, %.4f):%s\n", argv[ai], ser[k], a->prof, t, t + 1, (int)ru(a, 0x400, 4),
                                               ru(a, 0x658, 8), rf(a, 0x230), rf(a, 0x234), diffbuf); }
                                    if (bad && !ap && dosig) { char key[128]; snprintf(key, sizeof key, "st %d>%d col %llx>%llx f524 %x>%x", (int)ru(a, 0x400, 4), (int)ru(b, 0x400, 4),
                                        ru(a, 0x658, 8), ru(b, 0x658, 8), (unsigned)ru(a, 0x524, 4), (unsigned)ru(b, 0x524, 4)); sig_add(key, t, ser[k], argv[ai]); }
                                } else if (!ap) {
                                    n[k]++;
                                    if (bad && fb[k] < 0) { fb[k] = t; if (verbose) printf("  free-running %s %u: first difference %lld -> %lld:%s\n", argv[ai], ser[k], t, t + 1, diffbuf); }
                                    if (fb[k] < 0) ok[k]++;
                                }
                            }
                        }
                    }
                    /* the shadow note blocks: this lander's touch as the game did it */
                    if ((r->prof == 48 || r->prof == 49 || r->prof == 136) && (ru(r, 0x658, 8) & 1) && rf(r, 0x234) == 1344.0f) {
                        float x = rf(r, 0x230); uint32_t g = 0; int tl = (int)floorf((x - 4.0f) * 0.0625f), tr = (int)floorf((x + 4.0f) * 0.0625f);
                        float ey = 3.0e38f; const Rec *rp = find_rec(&od, r->serial, t);
                        if (rp) {   /* the feet after its move, before the query (bob_block_touch_at): an estimate from the dump */
                            float v = rf(rp, 0x240) + rf(rp, 0x280), vm = rf(rp, 0x27c); if (!(vm <= v)) v = vm;
                            if (!(ru(rp, 0x524, 4) & 0x1000) && ((ru(rp, 0x658, 8) & 8) || (ru(rp, 0x524, 4) & 0x100000))) { if (0.0f < v) v = 0.0f; v = v + -0.1875f; if (!(vm <= v)) v = vm; }
                            ey = v + rf(rp, 0x234);
                        }
                        for (int tx = tl; tx <= tr; tx++) bob_block_touch_at(&B, (int)(t + 1), tx, bit, &g, ey);
                    }
                }
                /* bounce actors made or set off again by something the shadow does not see: from the dump */
                for (int lo = first_at(&od, t + 1); lo < od.nrec && od.rec[lo].pos == t + 1; lo++) if (od.rec[lo].prof == 36) { const Rec *r = &od.rec[lo]; int tx = (int)(rf(r, 0x230) / 16.0f);
                    int made = ru(r, 0x478, 4) == 0 && ru(r, 0x480, 4) == 0xffffffffu, again = ru(r, 0x478, 4) == 2 && ru(r, 0x47c, 4) == 0 && ru(r, 0x480, 4) == 5;
                    if (tx >= 0 && tx < 32 && (made || again) && B.tile[tx].t0 != (int)(t + 1)) { BobBlock *q = &B.tile[tx]; q->t0 = (int)(t + 1); q->phase = 0; q->cd = 0; q->cur = q->prev = q->done = 0; q->maker = made ? 0x80000000u : 0u; } }
            }
            long N = 0, OK = 0, NAP = 0, OKAP = 0;
            for (int k = 0; k < ni; k++) { if (only && ser[k] != only) continue; N += n[k]; OK += ok[k]; NAP += nap[k]; OKAP += okap[k];
                const Rec *r = find_rec(&bd, ser[k], 2300); int pf = r ? r->prof : 0;
                if (mode == 0) printf("%s %u (prof %d): one-step %ld / %ld exact; apart (held, events without a rule) %ld / %ld\n", argv[ai], ser[k], pf, ok[k], n[k], okap[k], nap[k]);
                else printf("%s %u (prof %d): free-running %ld / %ld before the first difference (%lld)\n", argv[ai], ser[k], pf, ok[k], n[k], fb[k]); }
            if (mode == 0) printf("%s: ONE-STEP %ld / %ld exact; apart %ld / %ld; item_drop_init exact for %ld / %ld\n", argv[ai], OK, N, OKAP, NAP, okinit, ninit);
            else printf("%s: FREE-RUNNING %ld / %ld\n", argv[ai], OK, N);
        }
        free(bd.buf); free(bd.rec); free(od.buf); free(od.rec);
    }
    if (dosig) { qsort(sigs, (size_t)nsig, sizeof sigs[0], sig_cmp); printf("mismatches by kind (state, +0x658, +0x524, before > after; first example):\n");
        for (int i = 0; i < nsig && i < 50; i++) printf("%7ld  %-64s %s %u %lld\n", sigs[i].n, sigs[i].key, sigs[i].file, sigs[i].serial, sigs[i].t); }
    return 0;
}

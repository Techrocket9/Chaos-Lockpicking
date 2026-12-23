/* claw.h: the two swinging claws (profile 28, SwingCrane) and the two carriers (profile 70, JumpStepSide) of
 * 3V8-C74-BMF's chamber. See claw.md for where each rule comes from and what is checked.
 *
 * C99 and C++, header only, float32 throughout, no fused multiply-adds (the game's code has none in these
 * functions): build with -ffp-contract=off. Library calls: sqrtf only.
 *
 * One frame of the game is two passes over the actors (claw.md, "Update order"):
 *   pass 1, in the frame's order:  claw_update()   for a claw,  carrier_step() for a carrier
 *   pass 2, in the same order:     claw_post()     for a claw
 *   then the hit phase:            claw_hit_test() / claw_hit_set() for each claw that holds nothing
 * Claws come before everything they can hold in that order (ascending profile id, newest first).
 * What is the game's and what is this course's: the track rectangle (CLAW_TRACK_*), carrier_init and claw_init
 * are this chamber's; everything else is the game's rule for any claw, carry component or straight track.
 * The things a claw touches are given to it as a ClawItem view; the caller fills it from its own model of the
 * spring / P-switch / Bob-omb (in the checker: from the game's dump).
 */
#ifndef CLAW_H
#define CLAW_H
#include <stdint.h>
#include <math.h>
#include "claw_tables.h"
#ifndef CH_FN                 /* (the same macro as the other parts of the chamber model) */
#ifdef __CUDACC__
#define CH_FN __host__ __device__ static inline
#else
#define CH_FN static inline
#endif
#endif

/* ------------------------------------------------------------------------------------------------------------
 * The track: a rectangle, corners in the coordinates of what rides it (a claw's anchor, a carrier's position).
 * The game's follower (main+0xd5fc80) runs 8 px higher (the middle of the track tiles); every value is a
 * multiple of 0.25 either way, so the arithmetic is the same.
 * Clockwise (y up): P0 -> P1 (up the left side) -> P2 (along the top) -> P3 (down the right) -> P0.
 * ---------------------------------------------------------------------------------------------------------- */
#define CLAW_TRACK_X0 88.0f
#define CLAW_TRACK_X1 344.0f
#define CLAW_TRACK_Y0 1344.0f
#define CLAW_TRACK_Y1 1472.0f

typedef struct ClawTrack {
    float x, y;      /* where the rider is */
    float speed;     /* px a update: 0.75 claw, 1.5 carrier */
    int32_t target;  /* index of the corner it is heading for, 0..3 */
    int32_t dir;     /* +1 clockwise, -1 counter-clockwise */
} ClawTrack;

CH_FN void claw_track_corner(int32_t i, float *x, float *y) {
    *x = (i == 0 || i == 1) ? CLAW_TRACK_X0 : CLAW_TRACK_X1;
    *y = (i == 0 || i == 3) ? CLAW_TRACK_Y0 : CLAW_TRACK_Y1;
}

/* One update of the follower on a straight piece (main+0xd5ff30..0xd602b4, mode 0). */
CH_FN void claw_track_step(ClawTrack *t) {
    float tx, ty, dx, dy, len, thr;
    int n = 0;
    claw_track_corner(t->target, &tx, &ty);
    dy = ty - t->y;
    dx = tx - t->x;
    len = sqrtf(dx * dx + dy * dy);
    if (len > 0.0f) {
        float inv = 1.0f / len;
        dx = dx * inv;
        dy = dy * inv;
    }
    t->x = t->x + dx * t->speed;
    t->y = t->y + dy * t->speed;
    thr = t->speed * 0.7f;
    if (fabsf(tx - t->x) <= thr) { t->x = tx; n = 1; }
    if (fabsf(ty - t->y) <= thr) { t->y = ty; n++; }
    if (n > 1) t->target = (t->target + t->dir) & 3;
}

/* ------------------------------------------------------------------------------------------------------------
 * Carriers. Nothing was seen to disturb them: the position is the track follower's, 1.5 px a update.
 * ---------------------------------------------------------------------------------------------------------- */
typedef struct Carrier {
    ClawTrack tr;    /* tr.x, tr.y = the actor's +0x230/+0x234 */
    float dx, dy;    /* the last displacement (+0x560/+0x564) */
} Carrier;

/* The state in the frame the carrier is made (which = 0: serial 258, made on update 2310; 1: serial 260, 2314). */
CH_FN void carrier_init(Carrier *c, int which) {
    c->tr.speed = 1.5f;
    c->tr.dir = 1;
    if (which == 0) { c->tr.x = 88.0f;  c->tr.y = 1360.0f; c->tr.target = 1; }
    else            { c->tr.x = 328.0f; c->tr.y = 1344.0f; c->tr.target = 0; }
    c->dx = 0.0f; c->dy = 0.0f;
}

CH_FN void carrier_step(Carrier *c) {
    float ox = c->tr.x, oy = c->tr.y;
    claw_track_step(&c->tr);
    c->dx = c->tr.x - ox;
    c->dy = c->tr.y - oy;
}

/* ------------------------------------------------------------------------------------------------------------
 * sead's table functions as the swing uses them.
 * ---------------------------------------------------------------------------------------------------------- */
CH_FN uint32_t claw_f2u(float f) {      /* fcvtzu: toward zero, negative and NaN give 0, saturating */
    if (!(f > 0.0f)) return 0u;
    if (f >= 4294967296.0f) return 0xffffffffu;
    return (uint32_t)f;
}
CH_FN int32_t claw_f2i(float f) {       /* fcvtzs: toward zero, saturating, NaN gives 0 */
    if (f != f) return 0;
    if (f >= 2147483648.0f) return 0x7fffffff;
    if (f <= -2147483648.0f) return (int32_t)0x80000000u;
    return (int32_t)f;
}
/* main+0x27eed0: arctangent of a ratio 0..1 as a u32 angle (2^32 = one turn). */
CH_FN uint32_t claw_atan_ratio(float q) {
    int32_t i = claw_f2i(q * 128.0f);
    float f = q * 128.0f;
    float d = f - (float)i;
    return claw_atan_base[i] + claw_f2u(d * claw_atan_slope[i]);
}
/* main+0xd5db50: the angle of (x, y), called with y first. */
CH_FN int32_t claw_atan2i(float y, float x) {
    if (y == 0.0f && x == 0.0f) return 0;
    if (!(x >= 0.0f)) {
        if (y < 0.0f) {
            if (x <= y) return (int32_t)(claw_atan_ratio(y / x) ^ 0x80000000u);
            return (int32_t)(0xc0000000u - claw_atan_ratio(x / y));
        } else {
            float nx = -x;
            if (nx >= y) return (int32_t)(0x80000000u - claw_atan_ratio(y / nx));
            return (int32_t)(claw_atan_ratio(nx / y) + 0x40000000u);
        }
    } else {
        if (y < 0.0f) {
            float ny = -y;
            if (ny <= x) return (int32_t)(0u - claw_atan_ratio(ny / x));
            return (int32_t)(claw_atan_ratio(x / ny) + 0xc0000000u);
        } else {
            if (x >= y) return (int32_t)claw_atan_ratio(y / x);
            return (int32_t)(0x40000000u - claw_atan_ratio(x / y));
        }
    }
}

/* ------------------------------------------------------------------------------------------------------------
 * What a claw reads from, and writes to, the thing it holds or is about to take.
 * ---------------------------------------------------------------------------------------------------------- */
typedef struct ClawItem {
    /* read */
    float x, y;          /* +0x230, +0x234 */
    float vx, vy;        /* +0x23c, +0x240 */
    float ox;            /* +0x304: x before the item's own move of this frame (claw_post only) */
    uint32_t f658;       /* +0x658 as one word (bits 0, 2, 3, 12, 13, 18, 19, 24 are used) */
    uint8_t b52a;        /* +0x52a (bit 3) */
    uint8_t b52e;        /* +0x52e (bits 4, 6) */
    int32_t state;       /* +0x400 */
    float ride_x, ride_y;/* +0x310/+0x314 of the item's collision object (*(item+0x650) + 0x10) */
    uint8_t ride_flag;   /* bit 0 of +0x2b8 of the same object */
    float off20, off24;  /* the carry component's +0x20, +0x24 (per kind of item) */
    uint8_t can_take;    /* for claw_update: the item still passes claw_hit_test's "can it be taken" (it does if
                            nothing changed it since the hit phase that made it the candidate) */
    uint8_t carried;     /* the component's +0x28: some claw holds it */
    /* for the hit phase (claw_hit_test), as the frame leaves them */
    uint8_t sensor;      /* its claw sensor is registered: not held by a claw, not state 4, not just made */
    uint8_t b523, b52f;  /* +0x523 (bit 0), +0x52f (bits 1, 2): the last claw is forgotten */
    uint8_t b530, b537;  /* +0x530 (bit 5), +0x537 (bit 6): cannot be taken */
    uint8_t b330;        /* +0x330 */
    uint32_t f32c;       /* +0x32c: cannot be taken unless 0 or +0x330 == 0xff */
    float cx, cy;        /* +0x2f8, +0x2fc: the centre's offset from the position ((0, 8) for spring, P-switch, Bob-omb) */
    float keep;          /* the component's +0x34 (30): how far the item must get from its last claw's hand */
    int32_t last_claw;   /* low word of the component's +0x18: serial of the claw that let it go, 0 none (read and written) */
} ClawItem;

#define CLAW_EV_LET_GO 1    /* the claw let go this update: run the item's side of it */
#define CLAW_EV_TOOK   2    /* the claw took the item this update: item state -> 0x10, z += 0.1 */
#define CLAW_EV_PUT    4    /* the item's x, y were written (out_x, out_y) */
#define CLAW_EV_REFUSE 8    /* a rule that is not modelled would apply (see claw.md): leave the trial to the game */

typedef struct Claw {
    ClawTrack tr;        /* the anchor (+0x5c8/+0x5cc) */
    float hx, hy;        /* the hand (+0x230/+0x234) */
    float ox, oy;        /* +0x304/+0x308 */
    float vx, vy;        /* swing+0x10/+0x14 (+0x6a0/+0x6a4) */
    int32_t w;           /* swing+0x18 (+0x6a8) */
    float ex, ey;        /* swing+0x20/+0x24 (+0x6b0/+0x6b4) */
    float ax, ay;        /* rope end at the hand (+0x768/+0x76c) */
    float bx, by;        /* rope end at the anchor (+0x770/+0x774) */
    float link;          /* rope+0xec (+0x7e4) */
    float px, py;        /* +0x5d8/+0x5dc */
    int32_t held;        /* low word of +0x5f8: serial of the thing held, or of the candidate; 0 none */
    int32_t cool;        /* +0x608 */
    int32_t carry_t;     /* the held thing's carry timer (component +0x3c) */
    float cand_d;        /* while held names a candidate: its distance from the hand in the hit phase that set it */
    uint8_t hold;        /* +0x5d4 */
    uint8_t took;        /* +0x5d5 */
    uint8_t taut;        /* swing+0x38 (+0x6c8) */
    float out_x, out_y;  /* where the held thing was put (with CLAW_EV_PUT) */
} Claw;

CH_FN float claw_bits(uint32_t u) { union { uint32_t u; float f; } v; v.u = u; return v.f; }

/* The state in the frame the claw is made (which = 0: serial 228, made on update 2266; 1: serial 237, 2278).
 * Both start holding their spring (serials 229, 238). Values from the dumps of those frames (the game has
 * already run one swing step by then). */
CH_FN void claw_init(Claw *c, int which) {
    float axx = which == 0 ? 136.0f : 344.0f, ayy = which == 0 ? 1472.0f : 1424.0f;
    c->tr.x = axx; c->tr.y = ayy; c->tr.speed = 0.75f;
    c->tr.dir = which == 0 ? -1 : 1;
    c->tr.target = which == 0 ? 1 : 3;
    c->hx = claw_bits(which == 0 ? 0x430800cbu : 0x43ac0066u);   /* 136.003098, 344.003113 */
    c->hy = ayy - 35.0f;
    c->ox = c->hx; c->oy = c->hy;
    c->vx = claw_bits(0x3b87d09au); c->vy = claw_bits(0xbe3ff2acu);   /* 0.00414473 -0.187449 */
    c->w = 2833485;
    c->ex = 0.0f; c->ey = -1.0f;
    c->ax = c->hx; c->ay = c->hy + -1.0f;
    c->bx = axx; c->by = ayy + 2.0f;
    c->link = 7.0f;
    c->px = c->hx; c->py = c->hy;
    c->held = which == 0 ? 229 : 238;
    c->cool = 0; c->carry_t = 0;                        /* (110 only after a take) */
    c->hold = 1; c->took = 0; c->taut = 1;
    c->out_x = 0.0f; c->out_y = 0.0f; c->cand_d = 0.0f;
}

/* main+0x1ca03f0 with its third argument 0 and no liquid: one step of the hand. The anchor has moved already;
 * the rope ends a, b are still last frame's. */
CH_FN void claw_swing_step(Claw *c) {
    float dy = c->ay - c->by;
    float dx = c->ax - c->bx;
    float len = sqrtf(dx * dx + dy * dy);
    float inv = 1.0f / len;
    float r, vx, vy, t, L;
    int32_t dw = 0, w;
    if (len > 0.0f) { dx = dx * inv; dy = dy * inv; }
    L = 1.0f * (1.0f * (c->link * 5.0f));
    r = len / L;
    r = (r < 0.0f) ? 0.0f : (r < 1.0f ? r : 1.0f);          /* fmin then the sign test */
    if (c->taut) {
        float s = sqrtf(c->vx * c->vx + c->vy * c->vy);
        if (s > 0.0f) {
            float k = 1.0f / s;
            float ndx = -dx;
            float cc = (k * c->vx) * ndx - (k * c->vy) * dy;
            if (cc < 0.0f) {
                float q = (s * cc) * 0.3f;
                float a = (q < 0.0f) ? -q : q;
                c->vx = a * ndx + c->vx;
                c->vy = a * (-dy) + c->vy;
            }
        }
    }
    t = c->vy + -0.1875f;
    c->vy = (t < -4.0f) ? -4.0f : t;
    if (r > 0.98f && (c->ex != 0.0f || c->ey != 0.0f)) {
        int32_t a0 = claw_atan2i(c->ey, c->ex);
        int32_t a1 = claw_atan2i(dy, dx);
        int32_t d = (int32_t)((uint32_t)a1 - (uint32_t)a0);
        dw = claw_f2i((float)d * 0.05f);
        c->w = (int32_t)((uint32_t)c->w + (uint32_t)dw);
    }
    w = c->w;
    if (!(dx * c->ex > 0.0f)) {
        int32_t aw = w < 0 ? (int32_t)(0u - (uint32_t)w) : w;
        if (aw < 0x2d82d8) w = (w >= 0) ? 0x2d82d8 : -0x2d82d8;
    }
    w = claw_f2i((float)w * 0.95f);
    if (!(w < 0x38e38e3)) w = 0x38e38e3;
    if (!(w > -0x38e38e3)) w = -0x38e38e3;
    c->w = w;
    vx = c->vx; vy = c->vy;
    if (w != 0) {
        uint32_t uw = (uint32_t)w;
        const float *row = claw_sin_tbl[uw >> 24];
        float fr = (float)(uw & 0xffffffu) * 5.96046448e-08f;
        float sn = row[0] + row[1] * fr;
        float cs = row[2] + fr * row[3];
        float rx = (dx * cs - sn * dy) - dx;
        float ry = (dx * sn + dy * cs) - dy;
        vx = r * rx + vx;
        vy = r * ry + vy;
        if (r > 0.98f) {
            uint32_t ud = (uint32_t)dw;
            const float *row2 = claw_sin_tbl[ud >> 24];
            float s2 = row2[0] + (row2[1] * (float)(ud & 0xffffffu)) * 5.96046448e-08f;
            float q = (r * s2) * 0.1f;
            vx = vx + dx * q;
            vy = vy + dy * q;
        }
    }
    vx = (vx < -7.0f) ? -7.0f : (vx < 7.0f ? vx : 7.0f);
    vy = (vy < -7.0f) ? -7.0f : (vy < 7.0f ? vy : 7.0f);
    c->ex = dx; c->ey = dy;
    c->vx = vx; c->vy = vy;
    c->hy = vy + c->hy;
    c->hx = c->hx + vx;
    {   /* the length limit (swing+0x66 is set) */
        float ey2, ex2, len2, over;
        c->ax = c->hx; c->ay = c->hy + -2.0f;
        c->bx = c->tr.x; c->by = c->tr.y + 2.0f;
        ey2 = c->ay - c->by;
        ex2 = c->ax - c->bx;
        len2 = sqrtf(ex2 * ex2 + ey2 * ey2);
        if (len2 > 0.0f) {
            float i2 = 1.0f / len2;
            ex2 = ex2 * i2;
            ey2 = ey2 * i2;
        }
        over = len2 - (1.0f * (1.0f * (c->link * 5.0f)) + 4.0f);
        c->taut = over > 0.0f;
        if (over > 0.0f) {
            c->hx = c->hx - ex2 * over;
            c->hy = c->hy - ey2 * over;
        }
    }
    c->ax = c->hx; c->ay = c->hy + -1.0f;
    c->bx = c->tr.x; c->by = c->tr.y + 2.0f;
}

CH_FN float claw_link_for(float d) {
    if (!(d >= 24.0f)) return 4.80000019f;
    return (d < 48.0f ? d : 48.0f) / 5.0f;
}

/* The held thing's carry component, vtable +0x30 (main+0x10bece0): does it want to be let go?
 * mario_x, mario_y: the player's position (he stands at (8, 1408) in the reference trials). */
CH_FN int claw_item_wants_out(const Claw *c, const ClawItem *it, float mario_x, float mario_y, int *refuse) {
    if ((it->f658 & 0xc000cu) != 0 || (it->b52a & 8) != 0 || (it->b52e & 0x50) != 0 || it->state != 0x10) return 1;
    if (c->carry_t < 1) {
        float ddx = mario_x - it->x, ady = mario_y - it->y;
        float adx = ddx < 0.0f ? -ddx : ddx;
        /* the player's own flags (+0x4a0 & 0x821, +0x492 bit 0, the area test) are not modelled */
        if (adx <= 35.2000008f && ady <= 0.0f && -260.0f <= ady) { *refuse = 1; return 1; }
    }
    return 0;
}

/* (acc17) CLAW_TAKE_STATE: the take (main+0x13e87c0) runs "can it be taken" (the component's vtable +0, main+0x10be860 ->
   main+0x10bf3c0) again, and that test needs the candidate's state not 4 and not 0x10 [read, claw.md "Can it be taken"].
   The model applied the state part only in the hit phase (claw_hit_test), so a candidate knocked out by a blast in the
   very hit phase that made it the candidate (state 4 from then on) was taken on the next update and let go one update
   later with the cooldown. Seen, live log only (no dump): 1b0fd00042@100, Bob-omb 222 knocked out at 3,861 while claw
   237's candidate; the game's hand swings on at 3,862 (88.3176, 1395.2513), the model's was at 222's place. */
#ifndef CLAW_TAKE_STATE
#define CLAW_TAKE_STATE 1
#endif
/* Pass 1: the claw's update (vtable +0x48, main+0x13e7b10).
 * it: the actor c->held names, or NULL (none, or gone). Its fields are as the game has them when the claw's
 * update runs: this frame's if the item is ahead of the claw in the frame's order, else last frame's.
 * Returns CLAW_EV_* bits. With CLAW_EV_PUT the caller sets the item's x, y to (out_x, out_y). */
CH_FN int claw_update(Claw *c, const ClawItem *it, float mario_x, float mario_y) {
    int ev = 0, refuse = 0;
    c->ox = c->hx; c->oy = c->hy;                       /* vtable +0x40 (main+0x8d7c70): +0x304 = +0x310 */
    claw_track_step(&c->tr);
    if (c->hold) {
        if (!it) { c->held = 0; c->hold = 0; }           /* the held actor is gone */
        else {
            float ddx = c->hx - c->tr.x, ddy = c->hy - c->tr.y;
            float d = sqrtf(ddx * ddx + ddy * ddy);
            int go;
            if (!(d >= 24.0f)) go = !(d <= 48.0f && !(it->ride_flag & 1)) || claw_item_wants_out(c, it, mario_x, mario_y, &refuse);
            else go = (d > 48.0f) || claw_item_wants_out(c, it, mario_x, mario_y, &refuse);
            if (go) {
                c->held = 0; c->hold = 0; c->cool = 30;
                ev |= CLAW_EV_LET_GO;
                it = 0;
            }
        }
    }
    if (c->cool != 0) c->cool--;
    if (c->held != 0 && !c->hold) {                      /* main+0x13e87c0: a candidate from the hit callback */
        int ok = 0;
        if (it && it->can_take && c->cool == 0 && !it->carried && !(CLAW_TAKE_STATE && (it->state == 4 || it->state == 0x10))) {   /* (the cooldown is part of the game's +0 test) */
            float iy = it->y - it->off20;
            float fy = c->hy - (it->y - it->off24);
            float qx = c->tr.x - it->x, qy = c->tr.y - iy;
            float d = sqrtf(qx * qx + qy * qy);
            if (fy < 10.0f && fy > -8.0f && d < 46.0f) {
                float d2x, d2y, sx, sy, nvx;
                c->hx = it->x; c->hy = iy;
                c->ox = c->hx; c->oy = c->hy;
                d2y = c->hy - c->tr.y; d2x = c->hx - c->tr.x;
                c->link = claw_link_for(sqrtf(d2x * d2x + d2y * d2y));
                sx = it->ride_x + it->vx;
                sy = it->ride_y + it->vy;
                c->vy = sy + c->vy;
                nvx = sx + c->vx;
                c->vx = (nvx < -7.0f) ? -7.0f : (nvx < 7.0f ? nvx : 7.0f);
                c->hold = 1; c->took = 1; c->carry_t = 110;
                c->px = c->hx; c->py = c->hy;
                ev |= CLAW_EV_TOOK;
                ok = 1;
            }
        }
        if (!ok) { c->held = 0; c->hold = 0; it = 0; }
    }
    claw_swing_step(c);
    c->px = c->hx; c->py = c->hy;
    if (c->hold && it) {                                 /* main+0x13e8690 -> component +0x10 */
        if (c->carry_t != 0) c->carry_t--;
        c->out_x = c->hx; c->out_y = c->hy + it->off20;
        ev |= CLAW_EV_PUT;
    }
    if (refuse) ev |= CLAW_EV_REFUSE;
    return ev;
}

/* Pass 2: vtable +0x50 (main+0x13e7f30). it: the held thing after its own update of this frame, or NULL. */
CH_FN int claw_post(Claw *c, const ClawItem *it) {
    int ev = 0;
    if (c->hold && it) {
        float ny = it->y - it->off20;
        float nx = it->x;
        float o_x = c->ox, o_y = c->oy;
        float h_y = c->hy, h_x = c->hx;
        c->hx = nx; c->ox = nx;
        c->hy = ny; c->oy = ny;
        if (!c->took) {
            float mx, my, m2, m, ratio;
            float mvx = it->x - it->ox;
            int side = 0;
            if (mvx > 0.0f) side = (it->f658 >> 13) & 1;          /* +0x659 bit 5 */
            else if (mvx < 0.0f) side = (it->f658 >> 12) & 1;     /* +0x659 bit 4 */
            if (side) { c->vx = c->vx * -0.300000012f; c->vy = c->vy * -0.0f; }
            mx = h_x - o_x;
            my = h_y - o_y;
            if ((it->f658 & 1u) || ((it->f658 >> 24) & 1u)) c->vx = 0.0f;
            m2 = mx * mx + my * my;
            m = sqrtf(m2);
            if (m > 9.99999975e-06f || m < -9.99999975e-06f) {
                float ax_ = nx - o_x, ay_ = ny - o_y;
                float n = sqrtf(ax_ * ax_ + ay_ * ay_);
                ratio = n / sqrtf(m2);
            } else ratio = 0.0f;
            ratio = (ratio < 0.0f) ? 0.0f : (ratio < 1.0f ? ratio : 1.0f);
            c->vx = c->vx * ratio;
            c->vy = c->vy * ratio;
        }
        c->py = c->hy; c->px = c->hx;
    }
    {   /* the rope's link length follows the distance */
        float dyy = c->hy - c->tr.y, dxx = c->hx - c->tr.x;
        float l = claw_link_for(sqrtf(dxx * dxx + dyy * dyy));
        float tt = l + -7.0f;
        float step = (tt < 0.05f) ? 0.0474999994f : (tt < 1.0f ? tt : 1.0f) * 0.949999988f;
        if (l < 7.0f) {
            float n = l + step;
            l = (n >= 7.0f || n < l) ? 7.0f : n;
        } else if (l > 7.0f) {
            float n = l - step;
            l = (n <= 7.0f || l < n) ? 7.0f : n;
        }
        c->link = l;
    }
    c->ax = c->hx; c->ay = c->hy + -1.0f;
    c->bx = c->tr.x; c->by = c->tr.y + 2.0f;
    c->px = c->hx; c->py = c->hy;
    c->took = 0;
    if (c->hold && it) {                                 /* main+0x13e8690 again */
        if (c->carry_t != 0) c->carry_t--;
        c->out_x = c->hx; c->out_y = c->hy + it->off20;
        ev |= CLAW_EV_PUT;
    }
    return ev;
}
/* ------------------------------------------------------------------------------------------------------------
 * The hit phase at the end of a frame (after both passes): which thing becomes the claw's candidate.
 * For each claw that holds nothing and each item, in the order the game tests the pairs (not derived; it only
 * matters when two things are exactly equally near the hand):
 *     float d; if (claw_hit_test(c, claw_serial, &item, &d) && !segment_blocked(...)) claw_hit_set(c, item_serial, d);
 * The segment test is the course's (main+0xe2d2e0, see claw.md): from the item's centre (item.x + cx,
 * item.y + cy) to the hand (c->hx, c->hy), direction mask claw_los_mask(), the item itself ignored.
 * claw_hit_test may clear item.last_claw (the game forgets it inside the same test).
 * ---------------------------------------------------------------------------------------------------------- */
CH_FN int claw_los_mask(const Claw *c, const ClawItem *it) {
    float dy = c->hy - (it->y + it->cy), dx = c->hx - (it->x + it->cx);
    return (0.0f < dx ? 1 : 0) | (dx < 0.0f ? 2 : 0) | (0.0f < dy ? 4 : 0) | (dy < 0.0f ? 8 : 0);
}
/* The claw's collider (centre hand + (0, -6), half 16 x 10) against the item's sensor (centre pos + (0, 16),
 * half 16 x 16): main+0xe28e20 on boxes made as the area update makes them. */
CH_FN int claw_touches(const Claw *c, const ClawItem *it) {
    float acx = c->hx + 0.0f, acy = c->hy + -6.0f, bcx = it->x + 0.0f, bcy = it->y + 16.0f;
    float ax0 = acx - 16.0f, ax1 = acx + 16.0f, ay0 = acy - 10.0f, ay1 = acy + 10.0f;
    float bx0 = bcx - 16.0f, bx1 = bcx + 16.0f, by0 = bcy - 16.0f, by1 = bcy + 16.0f;
    float dx, dy;
    if (!(bx0 <= ax1 && ax0 <= bx1)) return 0;
    if (!(by0 <= ay1 && ay0 <= by1)) return 0;
    dx = (ax0 + ax1) * 0.5f - (bx0 + bx1) * 0.5f;
    if (!((dx < 0.0f ? -dx : dx) < 16.0f + 16.0f)) return 0;
    dy = (ay0 + ay1) * 0.5f - (by0 + by1) * 0.5f;
    if (!((dy < 0.0f ? -dy : dy) < 10.0f + 16.0f)) return 0;
    return 1;
}
/* The claw's hit callback main+0x13e6fd0 without the segment test. Returns 1 when the item becomes the candidate
 * if the segment is free; *d is then its distance from the hand, for claw_hit_set. */
CH_FN int claw_hit_test(const Claw *c, int32_t claw_serial, ClawItem *it, float *d) {
    float fy, qx, qy, dd, nx, ny, dn;
    if (c->hold || !it->sensor || !claw_touches(c, it)) return 0;
    if (c->cool != 0) return 0;                                           /* component +0, main+0x10be860 */
    if ((it->b52f & 6) != 0 || (it->b523 & 1) != 0) it->last_claw = 0;
    if ((it->b530 & 0x20) != 0 || (it->b537 & 0x40) != 0 || !(it->f32c == 0 || it->b330 == 0xff)) return 0;
    if (it->state == 4 || it->state == 0x10) return 0;
    if (it->last_claw == claw_serial) return 0;
    fy = c->hy - (it->y - it->off24);
    qy = c->tr.y - (it->y - it->off20);
    qx = c->tr.x - it->x;
    dd = sqrtf(qx * qx + qy * qy);
    if (!(fy < 10.0f && fy > -8.0f)) return 0;
    if (!(dd < 46.0f)) return 0;
    nx = c->hx - it->x; ny = c->hy - it->y;
    dn = sqrtf(nx * nx + ny * ny);
    if (c->held != 0 && c->cand_d < dn) return 0;                         /* the one it has is nearer */
    *d = dn;
    return 1;
}
CH_FN void claw_hit_set(Claw *c, int32_t item_serial, float d) { c->held = item_serial; c->cand_d = d; }

/* The item's side, every frame right after the item's own update (the enemy's +0x58, main+0x128b250 ->
 * 0xd85220): it forgets its last claw once its centre is more than `keep` from that claw's hand. last: the
 * claw it->last_claw names, as it is at that moment (after its pass-1 update). */
CH_FN void claw_item_forget(ClawItem *it, const Claw *last) {
    float ty, ddx, ddy;
    if (it->last_claw == 0 || !last) return;
    ty = last->hy + -6.0f;
    ddx = (it->x + it->cx) - last->hx;
    ddy = (it->y + it->cy) - ty;
    if (sqrtf(ddx * ddx + ddy * ddy) > it->keep) it->last_claw = 0;
}
/* The item's side of a let-go (the component's +0x18, main+0x10beb20), as far as the claw part goes. */
CH_FN void claw_item_let_go(ClawItem *it, int32_t claw_serial) { it->last_claw = claw_serial; it->carried = 0; }
#endif

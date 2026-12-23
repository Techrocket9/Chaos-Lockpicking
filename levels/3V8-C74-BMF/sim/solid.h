/* solid.h: the course-collision query of an enemy or item (main+0x12941e0 -> 0x1079e20 -> 0xe19390), ported from
   the game's code (solid.md says what is read and ported, and what is still open). C99 / C++, header only.

   Two kinds of shapes:
   - the course's static shapes (tile boxes, the floor polylines, the one-way wall actors): solid_static.h, generated
     from the game's own collision grid in a heap dump (solid_static_gen.py); the chamber's, so this header is no
     longer course-independent. SolidTiles is still taken (the callers read the note-block columns from it) but
     decides no collision.
   - the other actors' shapes (SolidTop, SolidBox, SolidSide), passed by the callers as their owners left them.
   Every cast visits the grid cells of its search rectangle in the game's order, tests each shape with its class's
   test (boxes main+0xe2e770.., polylines main+0xe2b3c0), keeps one record per slot and chooses as main+0xe212b0 /
   main+0xe1cd80 do; the vertical and side passes follow main+0xe19390.

   Units: px, y up, tiles 16 px. An actor's (x, y) is the middle of its feet. */
#ifndef SOLID_H
#define SOLID_H
#include <stdint.h>
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif
/* speed only: the build may keep some large functions out of line (SOLID_NOINL_*; empty by default) */
#ifndef SOLID_NOINL_CAST
#define SOLID_NOINL_CAST
#endif
#ifndef SOLID_NOINL_QUERY
#define SOLID_NOINL_QUERY
#endif

/* ---------------- the tile map (the callers' note-block columns; no longer used for collision) ---------------- */
#define SOLID_T_EMPTY   0
#define SOLID_T_SOLID   1
#define SOLID_T_NOTE    2      /* solid; a note block (the caller runs the block's own logic for the feet) */
#define SOLID_T_ONEDOWN 3      /* one-way wall that lets things pass downward: stops a head coming from below only */

#ifndef SOLID_OW_SIDE
#define SOLID_OW_SIDE 1   /* (acc13) the static one-way walls' side faces are tested (solid_static_cast) */
#endif
typedef struct SolidTiles {
    const uint8_t *code;       /* code[(ty - ty0) * w + tx], rows from ty0 upward */
    int w, h, ty0;
    const uint32_t *blk;       /* (acc6) the coins that are solid blocks now (crush.h's coin bits; read when the cast runs, so
                                  a coin an explosion took earlier in the frame is gone), 0 none: solid_static.h's coin
                                  shapes (solid_static_coin) are tested only for these */
    const uint32_t *nout;      /* (acc14) the note blocks (bit = tile x) whose actor is out (bob.h BobBlocks.out), 0 none: their
                                  static boxes (0x0810001b) are not tested. From the touch on, the course's map has no tile there and
                                  the shape left in that cell stops nothing: its kind word matches no query. What is solid meanwhile is the block's own box (SOLID_NOTE_BOX). Seen: 07bf880900 coin 352 at 2,835 inside tile 18 */
    const uint32_t *ostk;      /* (acc14) the shape owners whose last query was stuck (their core+0x2bc bit 8; bit serial - 108
                                  of four words: the chamber's items, the only owners with a core here), 0 none: SOLID_OWNER_STUCK */
    uint16_t *opp;             /* (acc17) the mover's head records as its last query left them (solid_opp_word), read by this
                                  query's first feet cast and written at its end; 0: not kept (SOLID_OPP_PASS) */
} SolidTiles;
#define SOLID_BLK(T) ((T) && (T)->blk ? *(T)->blk : 0u)
#define SOLID_NOUT(T) ((T) && (T)->nout ? *(T)->nout : 0u)
/* (acc16) point side sensors take main+0xe31e40: see solid_side_one */
#ifndef SOLID_POINT_SIDE
#define SOLID_POINT_SIDE 1
#endif
static inline int solid_tile(const SolidTiles *t, int tx, int ty) {
    if (tx < 0 || tx >= t->w || ty < t->ty0 || ty >= t->ty0 + t->h) return SOLID_T_SOLID;
    return t->code[(ty - t->ty0) * t->w + tx];
}

/* ---------------- another actor's solid shape: one segment that stops feet [G] ----------------
   The shape object is inside its owner (actor+0x1278 for an item or a carrier): position pointer +0x290 (now) /
   +0x298 (at the owner's last update), offsets +0x2b0/+0x2b4 and +0x2b8/+0x2bc, the segment (+0x3c8, now) and
   (+0x3d8, before) relative to position + offset, margin +0x3e0, attribute +0x364 (low byte = kind).
   The chamber's shapes [C]: spring (-8, 13.5) -> (8, 13.5), offset (0, -press); P-switch (-8, 0) -> (8, 0),
   offset (0, 16); carrier (-7, 16) -> (7, 16), offset (0, 0); margin 4 for all three. */
typedef struct SolidTop {
    float x, y, ox, oy;        /* position and offset now */
    float px, py, pox, poy;    /* position and offset at the owner's previous update */
    float sx0, sx1, sy;        /* the segment now, relative to position + offset */
    float psx0, psx1, psy;     /* the segment before */
    float margin;              /* +0x3e0 */
    int   kind;                /* attribute & 0xff (0x24 = spring) */
    int   id;                  /* the caller's (the owner's serial) */
    uint32_t crush;            /* bit d: a crusher for sensor d (see "Squash"); 0 for the chamber's tops */
    float odx, ody;            /* the owner's step this frame (actor position now - at its last update) */
    int   owner_on;            /* the id of what the owner stood on at its last query (its chosen feet record's owner,
                                  collision object +0x358); 0 none. main+0xe207b0: a sensor of that actor ignores this shape */
    int   upd;                 /* the owner's place in this frame's update order (lower = earlier); decides ties
                                  between equal feet hits (0 for all: the order of top[]) */
    int   pupd;                /* (acc17) the owner's place in the last frame's update order (SOLID_PREV_RANK): where its
                                  shapes are in the cell lists until it updates in this frame; = upd when not known */
    int   hc[2];               /* speed only (SOLID_HOT): hc[0] the grid cells of its bounding box as four int8 (x0, x1,
                                  y0 - SOLID_HC_YB, y1 - SOLID_HC_YB; SOLID_HC_NONE when one does not fit), hc[1] id |
                                  upd << 16 (-1 when they do not fit): solid_top_cells; read only when the build defines
                                  SOLID_HOT 1, and only to skip work (the fields themselves are read when a word says
                                  "does not fit") */
} SolidTop;
/* the step a rider takes with the shape it stood on at its last update (solid.md, "Riding"; seen, not read) */
/* the ride step: the world position of the segment's end on the rider's side (x1 if the rider's x at its last
   update is right of the shape's position, else x0), now minus before. Checked: every ride of the six trials
   except those on a claw-held spring (that spring's shape moves twice a frame, solid.md); a plain position
   difference is wrong by an ulp on 7 of them (e.g. a P-switch sliding at 0.8). A parametric form (the point under
   the rider) was tried and fits fewer cases. Where the game computes it is not read. */
static inline float solid_top_dx_at(const SolidTop *s, float rx) {
    int right = !(rx < s->px + s->pox);
    float e = right ? s->sx1 : s->sx0, pe = right ? s->psx1 : s->psx0;
    return ((s->x + s->ox) + e) - ((s->px + s->pox) + pe);
}
static inline float solid_top_dx(const SolidTop *s) { return solid_top_dx_at(s, s->px + s->pox); }
static inline float solid_top_dy(const SolidTop *s) { return ((s->y + s->oy) + s->sy) - ((s->py + s->poy) + s->psy); }

/* THE GRID CELLS [G] (read: main+0xe1cd80's search rectangle, main+0xe2bfe0's bounding box; checked): a shape is
   only tested by a sensor when one of the 16 px cells the sensor searches holds it. The feet search the cells of
   x + a - 0.001 .. x + b at the CURRENT place only (not over the move), y from min(y, py) + c - (b - a) / 2 to
   max(y, py) + c + 8; a top is held by the cells of its bounding box now (the segment, widened by the margin along
   its inward normal: down for a top) united with the segment's box before (main+0xe2bfe0 -> shape +0x258..+0x264). */
#ifndef SOLID_RECAST_CHOICE
#define SOLID_RECAST_CHOICE 1
#endif
#ifndef SOLID_HEAD_PT
#define SOLID_HEAD_PT 1
#endif
/* (2026-11-15, ride round) main+0xe19390 casts feet and head both from core+0x308 and lets main+0xe1de50 choose; the
   model cast the head from the place the feet had already moved it to */
#ifndef SOLID_HEAD_PT_NOFLAG
#define SOLID_HEAD_PT_NOFLAG 0
#endif
#ifndef SOLID_HEAD_Y0
#define SOLID_HEAD_Y0 0
#endif
#ifndef SOLID_CONTACT_RIDE
#define SOLID_CONTACT_RIDE 1
#endif
#if SOLID_CONTACT_RIDE
#define SOLID_CRDX 0.0f
#define SOLID_CRDY 0.0f
#else
#define SOLID_CRDX rdx0
#define SOLID_CRDY rdy0
#endif
#ifndef SOLID_CONTACT_X
#define SOLID_CONTACT_X x0
#define SOLID_CONTACT_Y y_cast
#endif
static inline int solid_cell(float v) { return (int)floorf(v * 0.0625f); }
static inline int solid_top_in_cells(const SolidTop *s, int cx0, int cx1, int cy0, int cy1) {
    float X = s->x + s->ox, Y = s->y + s->oy, PX = s->px + s->pox, PY = s->py + s->poy;
    float l = X + s->sx0, r = X + s->sx1, t = Y + s->sy, b = t - s->margin;
    float pl = PX + s->psx0, pr = PX + s->psx1, pt = PY + s->psy;
    float L = pl < l ? pl : l, R = pr > r ? pr : r, B = pt < b ? pt : b, T = pt > t ? pt : t;
    return !(solid_cell(R) < cx0 || solid_cell(L) > cx1 || solid_cell(T) < cy0 || solid_cell(B) > cy1);
}

/* THE RIDE STEP AS THE GAME COMPUTES IT [G] (main+0xe2c870, read operation for operation; checked): the shape's own
   update (main+0xe2c2f0, in its owner's update) goes through its lists of riders per direction and, for a rider whose
   chosen record in that direction (from its last query) is this shape, adds to the rider's +0x254/+0x258 the step
   that keeps the rider's hit point at the same distance along the segment; the rider's next preExecute
   (main+0x8d7c70) adds +0x254/+0x258 to its position before anything else (x = +0x254 + x). hx, hy: the hit point of
   the rider's chosen record (record +0xc/+0x10, i.e. the SolidHit's gx, gy). Shape +0x268 bits 0/1 (x / y off) and
   +0x368 (a factor, 1 here) and the sensor flag core+0x394 bit 28 are not modelled ([C]: clear / 1 / clear). */
static inline void solid_seg_ride(float ax, float ay, float bx, float by, float pax, float pay, float pbx, float pby,
                                  float hx, float hy, float *rx, float *ry) {
    float r, L2;
    if (pax == pbx && pay == pby) {
        float u = pax - pbx, v = pay - pby; u = u * u; v = v * v; L2 = u + v; r = 1.0f;
    } else {
        float u = ax - bx, v = ay - by; u = u * u; v = v * v; float a = sqrtf(u + v);
        u = pax - pbx; v = pay - pby; u = u * u; v = v * v; L2 = u + v;
        r = a / sqrtf(L2);
    }
    float dA, dB, fx, fy, L, dF, e, tx, ty, dHA, s, dx, dy, dot, ln;
    { float v = hy - pay, u = hx - pax; v = v * v; u = u * u; dA = sqrtf(u + v); }
    { float v = hy - pby, u = hx - pbx; v = v * v; u = u * u; dB = sqrtf(u + v); }
    if (dA < dB) { fx = pbx; fy = pby; } else { fx = pax; fy = pay; }     /* the far end */
    L = sqrtf(L2);
    { float v = hy - fy, u = hx - fx; v = v * v; u = u * u; dF = sqrtf(u + v); }
    e = dF - L; if (!(e > 0.0f)) e = 0.0f;                              /* fmax(dF - L, +0) */
    ty = hy - pay; tx = hx - pax;
    { float v = ty * ty, u = tx * tx; dHA = sqrtf(u + v); }
    s = dHA - e; s = r * s; s = e + s;
    dx = bx - ax; dy = by - ay;
    { float u = dx * tx, v = dy * ty; dot = u + v; }
    if (dot < 0.0f) s = -s;
    { float v = dy * dy, u = dx * dx; ln = sqrtf(u + v); }
    if (ln > 0.0f) { float inv = 1.0f / ln; dx = dx * inv; dy = dy * inv; }
    { float qx = ax + s * dx, qy = ay + s * dy; qx = qx - hx; qy = qy - hy; *rx = qx + 0.0f; *ry = qy + 0.0f; }
}
static inline void solid_top_ride(const SolidTop *s, float hx, float hy, float *rx, float *ry) {
    float X = s->x + s->ox, Y = s->y + s->oy, PX = s->px + s->pox, PY = s->py + s->poy;
    solid_seg_ride(X + s->sx0, Y + s->sy, X + s->sx1, Y + s->sy, PX + s->psx0, PY + s->psy, PX + s->psx1, PY + s->psy,
                   hx, hy, rx, ry);
}

/* the sensors of the thing that moves (collision object +0x1050..; a Bob-omb: 7.9, 3, 8 (14.9 on the parachute),
   15.9, 4; a spring: 8, 5, 9, 12.5, 4) */
typedef struct SolidSensors {
    float half_w, side_lo, side_hi, head, foot_w;
    uint32_t flags;            /* the sensors' attribute flags (core+0x3b8): 0x6000000 Bob-omb and P-switch, 0x86000000 a
                                  spring (bit 31: no margin on a spring's top, kind '$'); 0 behaves as 0x6000000 */
    int   ow_margin;           /* the one-way ceiling's margin is allowed: the head touched nothing at the last update or a
                                  one-way ceiling (main+0xe2b3c0 case 2: that shape, or core+0x2c0 bit 13 clear) */
    int   self_id;             /* the moving actor's id (serial; 0 unknown): shapes whose owner_on is this id are ignored */
    int   has_g;               /* 1: gx, gy below hold the rider's last feet hit point (Bob.gx/gy, Item.gx/gy), and the
                                  query's "own step without the ride" uses solid_top_ride; 0: the old segment-end form */
    float gx, gy;
    /* (2026-11-17, second round) */
    float head_hw;             /* the head sensor's half width (b - a) / 2: 0 for the Bob-omb's point head {0, 0, 15.9}
                                  (main+0xe2e770 then takes the plain box test), 4 for an item's {-4, 4, c} */
    int   upd;                 /* the mover's place in this frame's update order, on SolidTop.upd's scale: owners updated
                                  after it are still where they were registered last frame, i.e. before the others in
                                  every cell list (main+0xe265e0); an enemy updates after every item and carrier: 1 << 20 */
    int   gstat1;              /* 1 + the solid_static index of the static shape of the chosen feet record at the last
                                  update (SolidHit.gstat1 of that update), 0 none / not known */
    float place_dy;            /* (solid4) the actor's place minus the query's y: 0, or -1 for the coin (its query runs 1 px
                                  high, item.h item_coin_sensors): a hit record's place (+0x14/+0x18) is the actor's place,
                                  which solid_stuck tests against boxes */
    int   head_last;           /* (acc16) the owner of the last update's chosen head record (0 none / a tile): solid_head_take */
    int   last_owner;          /* (acc7) the owner of the last update's chosen feet record (0: a course tile or none), for
                                  main+0xe212b0's tie rule when that shape is no longer in the lists (a P-switch whose top
                                  gave way to its box): the rule compares the old record's shape's owner (+0x278), not the
                                  shape (0xe21458..0xe2146c) */
    float rx, ry;              /* (acc14) set by solid_query itself (callers need not): core+0x308 / +0x30c, the place the
                                  query started from (SOLID_REF308) */
} SolidSensors;
/* (acc14) THE PLACE A CAST'S RECORDS ARE CHOSEN BY [G]: main+0xe1cd80 picks among its slots' records (main+0xe212b0, the
   farther place wins) by the squared distance of each record's place from core+0x308 / +0x30c (main+0xe1cd80 at
   0xe1d8fc: read in the decompile, l. 305-322), not from the place the cast ran to. main+0xe19390 writes core+0x308 once,
   at the first vertical pass (LAB_00e1a150: the actor's place then), and never again in the query: the recasts after a
   push (feet after dy < 0, head after dy > 0), the side casts and the whole final pass (which puts y back at core+0x30c
   but leaves x where the sides took it) all choose by that first place. Seen: 07bf880900 coin 352 on 2,834: pushed down
   8 by a head record inside P-switch 154's box, its feet recast from 1,337 meets the floor polyline (place 1,343) and
   note block 18's bouncing box (place 1,336.32); measured from the cast's end the polyline is farther, from core+0x308
   (1,344) the box: the game keeps the box. 0: the older form (the cast's own place). */
#ifndef SOLID_REF308
#define SOLID_REF308 1
#endif
#define SOLID_RX(s, v) (SOLID_REF308 ? (s)->rx : (v))
#define SOLID_RY(s, v) (SOLID_REF308 ? (s)->ry : (v))

/* main+0x29a4a0: squared distance between the ray p + t d (t >= 0) and the segment a..b; *tout = t */
static inline float solid_ray_seg(float px, float py, float dx, float dy, float ax, float ay, float bx, float by, float *tout) {
    const float E = 1.1920929e-07f;
    float s18 = py - ay, s19 = px - ax, s5 = bx - ax, s4 = by - ay;
    float s21 = s4 * s4, s16 = s19 * dx, s17 = s18 * dy, s20, s22, s23, t, u;
    s17 = s16 + s17;
    s16 = s5 * s5; s16 = s16 + s21;
    if (!(s16 > E) && !(s16 < -E)) { float n = -s17; t = (n > 0.0f) ? n : 0.0f; u = 0.0f; }
    else {
        s20 = s5 * dx; s23 = s4 * dy; s20 = s20 + s23;
        s22 = s20 * s20;
        s19 = s19 * s5; s18 = s18 * s4; s19 = s19 + s18;
        s22 = s16 - s22;
        if (!(s22 > E) && !(s22 < -E)) {
            u = 0.0f; s20 = s20 * 0.0f; t = s20 - s17;
            if (t < 0.0f) goto edge;
        } else {
            float q = s20 * s17; q = s19 - q; q = q / s22;
            { float m = (q < 1.0f) ? q : 1.0f; u = (q < 0.0f) ? 0.0f : m; }
            s20 = s20 * u; t = s20 - s17;
            if (t < 0.0f) goto edge;
        }
        goto done;
edge:
        { float q = s19 / s16; float m = (q < 1.0f) ? q : 1.0f; u = (q < 0.0f) ? 0.0f : m; t = 0.0f; }
    }
done:
    *tout = t;
    {
        float qx = px + dx * t, qy = py + dy * t, rx = ax + s5 * u, ry = ay + s4 * u;
        float ex = qx - rx, ey = qy - ry;
        ex = ex * ex; ey = ey * ey;
        return ex + ey;
    }
}

/* The feet ray of main+0xe1cd80 against one SolidTop (main+0xe2b3c0 with the shape's one segment, dir 3).
   S: the feet's middle at the previous position plus (0, 0.02); E: at the current position. margin_ok: the
   shape was this actor's ground at its last update, or its feet touched nothing then (the condition on core+0x2c0
   and the last update's record; shape +0x268 >= 0 here). The sensor's attribute flags (sn->flags = core+0x3b8): bit
   30 refuses the margin, bit 31 refuses it on a spring's top (kind 0x24; a spring's own sensors have it: 0x86000000;
   checked on the items). core+0x3bc bit 8 clear: nearest-hit mode.
   Returns 1 with the hit point (world) in *hx, *hy. */
static inline int solid_top_feet(const SolidTop *s, const SolidSensors *sn, float Sx, float Sy, float Ex, float Ey,
                                 int margin_ok, float *hx, float *hy) {
    float f26 = s->x + s->ox, f27 = s->y + s->oy;
    float f24 = s->sx1 - s->sx0, f25 = s->sy - s->sy;           /* the segment's direction */
    float f23, f29;
    if (0.0f < f24 * ((Ey - f27) - s->sy) - ((Ex - f26) - s->sx0) * f25) return 0;   /* E above the segment */
    f23 = Sx - f26; f29 = Sy - f27;
    if (0.0f < s->margin && margin_ok && f24 > 1e-5f               /* horizontal, left to right: angle 0 */
        && !(sn->flags & 0x40000000u) && !((sn->flags & 0x80000000u) && s->kind == 0x24)) {   /* the sensor's flags allow it */
        float f22 = (Ey - f27) - f29;
        if (f22 < ((s->y + s->oy) + s->sy) - ((s->py + s->poy) + s->psy)) f29 = f29 + s->margin;
    }
    {
        float a = s->px + s->pox, b = s->py + s->poy;
        float f25p = (b + s->psy) - f27, f22p = (a + s->psx0) - f26;
        float cr = (((a + s->psx1) - f26) - f22p) * (f29 - f25p) - (f23 - f22p) * (((b + s->psy) - f27) - f25p);
        if (cr < 0.0f) return 0;                                  /* S below where the segment was */
    }
    {   /* the segment, both ends open, lengthened by half the feet's width (main+0xe32dd0) */
        float hw = (-sn->foot_w - sn->foot_w) * 0.5f;
        float ax = s->sx0 + hw, ay = s->sy + 0.0f, bx = s->sx1 - hw, by = s->sy - 0.0f;
        float p0 = Ex - f26, p1 = Ey - f27, t;
        float d2 = solid_ray_seg(p0, p1, 0.0f, 1.0f, ax, ay, bx, by, &t);
        if (!(d2 < 9.99999975e-06f)) return 0;
        {
            float qx = t * 0.0f + p0, qy = t * 1.0f + p1;
            *hx = f26 + qx; *hy = f27 + qy;
        }
    }
    return 1;
}

/* ---------------- another actor's one-segment side (class A, a vertical segment) [G] ----------------
   main+0xe2b3c0 for a shape whose one segment stops one side sensor: dir 0 = a face looking left (it stops a right
   sensor; the segment runs upward, angle 0x40000000), dir 1 = a face looking right (stops a left sensor; runs
   downward). The chamber's carriers have both [C]: left side (-4, 0) -> (-4, 16) dir 0 at actor+0x1e50, right side
   (4, 16) -> (4, 0) dir 1 at actor+0x1a28, margin 4, attribute 0x8200026. Read; checked on the carrier side hits. */
typedef struct SolidSide {
    float x, y, ox, oy, px, py, pox, poy;   /* as SolidTop */
    float fx, fy0, fy1;                     /* the face now (local): x, and the segment from y0 to y1 */
    float pfx, pfy0, pfy1;                  /* before */
    float margin;
    int   dir, id;
    uint32_t crush;            /* as SolidTop; the carriers' sides: 3 (callback main+0x107c8f0) */
    float odx, ody;
} SolidSide;
/* S, E: the side sensor's middle before (0.02 back) and now; sn_lo, sn_hi its span (y + lo .. y + hi). */
static inline int solid_side_ray(const SolidSide *s, float sn_lo, float sn_hi, float Sx, float Sy, float Ex, float Ey,
                                 int margin_ok, float *hx, float *hy) {
    float x0 = s->fx, x1 = s->fx, y0 = s->dir == 0 ? s->fy0 : s->fy1, y1 = s->dir == 0 ? s->fy1 : s->fy0;
    float qx0 = s->pfx, qx1 = s->pfx, qy0 = s->dir == 0 ? s->pfy0 : s->pfy1, qy1 = s->dir == 0 ? s->pfy1 : s->pfy0;
    float f26 = s->x + s->ox, f27 = s->y + s->oy, f24 = x1 - x0, f25 = y1 - y0, f23, f29;
    if (0.0f < f24 * ((Ey - f27) - y0) - ((Ex - f26) - x0) * f25) return 0;
    f23 = Sx - f26; f29 = Sy - f27;
    if (0.0f < s->margin && margin_ok) {
        /* the sensor's own move against the face's: from its place at the last update (the ray's start without the
           0.02 back step), so a sensor that did not move gets no margin (checked: items 0000441002 238 at 3,283,
           0110820000 142 at 3,341 not pushed out of a carrier's face; Bob-omb 0000000001 225 at 3,329 still is) */
        float f21 = (Ex - f26) - f23, d = ((s->x + s->ox) + x0) - ((s->px + s->pox) + qx0);
        if (s->dir == 0) { if (d < f21) f23 = f23 - s->margin; }
        else { if (f21 < d) f23 = f23 + s->margin; }
    }
    {
        float a = s->px + s->pox, b = s->py + s->poy;
        float f25p = (b + qy0) - f27, f22p = (a + qx0) - f26;
        float cr = (((a + qx1) - f26) - f22p) * (f29 - f25p) - (f23 - f22p) * (((b + qy1) - f27) - f25p);
        if (cr < 0.0f) return 0;
    }
    {
        float h = s->dir == 0 ? (sn_lo - sn_hi) * 0.5f : (sn_hi - sn_lo) * 0.5f;     /* main+0xe32dd0 */
        float ax = x0 + 0.0f, ay = y0 + h, bx = x1 - 0.0f, by = y1 - h;
        float p0 = Ex - f26, p1 = Ey - f27, t, dxr = s->dir == 0 ? -1.0f : 1.0f;
        float d2 = solid_ray_seg(p0, p1, dxr, 0.0f, ax, ay, bx, by, &t);
        if (!(d2 < 9.99999975e-06f)) return 0;
        { float qx = t * dxr + p0, qy = t * 0.0f + p1; *hx = f26 + qx; *hy = f27 + qy; }
    }
    return 1;
}

/* ---------------- another actor's solid box (class B, vtable main+0x28695f8) [G] ----------------
   Test main+0xe2e770 -> +0x98 = main+0xe32120 -> +0xa0 = main+0xe321c0 (read; the right sensor's case checked).
   The box (shape +0x238 L, B, R, T) and the box at its previous registration (+0x248 L', B', R', T') are kept by the
   owner; the chamber's P-switch has one at actor+0xdb8 (attribute 0x100000), x - 8 .. x + 8, y .. y + 16, kept in
   step with the P-switch only while it is in state 0 on the ground (seen; which updates register it: the item part).
   The riding variant main+0xe32260 (used when the box is the ground found by the snap-down step) is not ported. */
typedef struct SolidBox {
    float L, B, R, T;          /* now */
    float pL, pB, pR, pT;      /* at its previous registration */
    int   id;
    uint32_t crush;            /* as SolidTop; the P-switch box: 15 (callbacks main+0x107c8f0 / 0x107c8c0 / 0x107c880) */
    float odx, ody;
    int   owner_on;            /* as SolidTop.owner_on */
    int   upd;                 /* the owner's rank in this frame's update order (SolidTop.upd's scale): a box whose owner
                                  updates after the mover still has +0x2e0 bit 2 clear (solid_box_stale_drop) (2026-11-15) */
    int   pupd;                /* (acc17) as SolidTop.pupd */
    int   hdec;                /* the owner's last SolidHit.hdec (core+0x2b8 bit 23): main+0xe1de50 gives a head record on
                                  this box the move when feet and head records are in equal slots (solid_resolve) */
    int   hc[2];               /* speed only (SOLID_HOT): as SolidTop.hc, hc[1] = id | hkupd << 16 (solid_box_kupd) */
    int   hkupd;               /* speed only (SOLID_HOT): solid_owner_upd(top, ntop, id) of the top[] it is passed with
                                  (set it with solid_box_kupd; written directly, hc[1] must be -1) */
} SolidBox;
/* the same for a class B box's top face (main+0xe30960, the box's rider move: the same arithmetic as main+0xe2c870 for
   every kind but 0x13; the class B box's segments (+0x3c8, seen in the dumps): 0 top (-8, 16) -> (8, 16) (feet), 1 right
   (8, 16) -> (8, 0), 2 bottom (8, 0) -> (-8, 0), 3 left (-8, 0) -> (-8, 16), relative to the owner's position; the
   feet record holds index 0, so the face is (L, T) -> (R, T). Used since 2026-11-16 (item.h, bob.h, the query's own
   step); the earlier failure (0000441002 item 229 at 2,524) was the box/top confusion, now `on_box`.) */
static inline void solid_box_ride(const SolidBox *b, float hx, float hy, float *rx, float *ry) {
    solid_seg_ride(b->L, b->T, b->R, b->T, b->pL, b->pT, b->pR, b->pT, hx, hy, rx, ry);
}
/* THE RIDE, ONE ENTRY POINT (2026-11-15, ride round): what a rider's preExecute adds to its place, from the shape its
   chosen feet record named at its last query: a top (class A', main+0xe2c2f0 -> 0xe2c870) or a P-switch's box (class
   B, main+0xe2edd0 -> 0xe30960, the same followSegment arithmetic on segment 0 = the top face (L, T) -> (R, T)); a
   pushed-through record (segment index < 0: on_pt) adds 0. Never the plain step L - pL of a box: that is one ulp off
   whenever the owner's step is not exact at the rider's place (checked: 2201000080 item 172 at 4,016, 0400480100 229
   at 3,016). Callers: item.h, bob.h, chamber.h (items, coins, Bob-ombs). */
static inline void solid_ride(const SolidTop *top, int ntop, const SolidBox *box, int nbox, int on_id, int on_box,
                              int on_pt, float gx, float gy, float *cx, float *cy) {
    *cx = 0.0f; *cy = 0.0f;
    /* (the last shape with the id: searched from the end; speed only) */
    if (!on_box) { for (int i = ntop - 1; i >= 0; i--) if (top[i].id == on_id) { solid_top_ride(&top[i], gx, gy, cx, cy); break; } }
    else if (!on_pt) for (int i = nbox - 1; i >= 0; i--) if (box[i].id == on_id) { solid_box_ride(&box[i], gx, gy, cx, cy); break; }
}
/* dir 0 right sensor, 1 left, 2 head, 3 feet; S, E as for solid_top_feet (S moved 0.02 back against dir).
   Returns 0 no hit, 1 a proper hit (crossed the face), 2 a hit from inside within 8 px, 3 "pushed through" (from
   inside, farther than 8 px: the hit point is E moved 8 px back). *hx, *hy: the hit point. */
static inline int solid_box_ray(const SolidBox *b, int dir, float Sx, float Sy, float Ex, float Ey, float *hx, float *hy) {
    float x = Ex, y = Ey, f10, f13;
    switch (dir) {
    case 0:
        if (y < b->B || b->T < y) return 0;
        if (Sx <= b->pL && b->L <= x) { *hx = b->L; *hy = y; return 1; }
        if (x < b->L || b->R < x) return 0;
        f10 = b->L; f13 = y; break;
    case 1:
        if (y < b->B || b->T < y) return 0;
        if (!(Sx < b->pR) && !(b->R < x)) { *hx = b->R; *hy = y; return 1; }
        if (x < b->L || b->R < x) return 0;
        f10 = b->R; f13 = y; break;
    case 2:
        if (x < b->L || b->R < x) return 0;
        if (!(b->pB < Sy) && !(y < b->B)) { *hx = x; *hy = b->B; return 1; }
        if (y < b->B || b->T < y) return 0;
        f10 = x; f13 = b->B; break;
    default:
        if (x < b->L || b->R < x) return 0;
        if (!(Sy < b->pT) && !(b->T < y)) { *hx = x; *hy = b->T; return 1; }
        if (y < b->B || b->T < y) return 0;
        f10 = x; f13 = b->T; break;
    }
    {
        float dx = x - f10, dy = y - f13;
        if (64.0f < dx * dx + dy * dy) {                   /* table main+0x231c400: (-1, 0) (1, 0) (0, -1) (0, 1) */
            static const float tx[4] = { -1.0f, 1.0f, 0.0f, 0.0f }, ty[4] = { 0.0f, 0.0f, -1.0f, 1.0f };
            *hx = tx[dir] * 8.0f + x; *hy = ty[dir] * 8.0f + y; return 3;
        }
        *hx = f10; *hy = f13; return 2;
    }
}

/* The test the game actually uses for the side sensors and the head (main+0xe32120 sends dir < 2, and dir 2 unless
   a core flag, to vtable +0xa8 = main+0xe32260; read, checked on the side pushes of 0000441002): the cross range
   is widened by half the sensor's size hw (sides: (hi - lo) / 2; head: the feet half width), and a proper hit
   allows the start 4 px past the face's previous place. The feet use solid_box_ray (main+0xe321c0). */
/* side_w: the side sensors' c (half width) for main+0xe2f490's test; 0 for the side casts (that test answers no for dirs 0, 1) */
static inline int solid_box_ray2_w(const SolidBox *b, int dir, float hw, float side_w, float Sx, float Sy, float Ex, float Ey, float *hx, float *hy) {
    float x = Ex, y = Ey, f10, f11;
    switch (dir) {
    case 0:
        if (y + hw < b->B || b->T < y - hw) return 0;
        if (!(b->pL < Sx + -4.0f) && !(x < b->L)) { *hx = b->L; *hy = y; return 1; }
        if (x < b->L || b->R < x) return 0;
        f10 = b->L; f11 = y; break;
    case 1:
        if (hw + y < b->B || b->T < y - hw) return 0;
        if (!(Sx + 4.0f < b->pR) && !(b->R < x)) { *hx = b->R; *hy = y; return 1; }
        if (x < b->L || b->R < x) return 0;
        f10 = b->R; f11 = y; break;
    case 2:
        if (hw + x < b->L || b->R < x - hw) return 0;
        if (!(b->pB < Sy + -4.0f) && !(y < b->B)) { *hx = x; *hy = b->B; return 1; }
        if (y < b->B || b->T < y) return 0;
        f10 = x; f11 = b->B; break;
    default:   /* feet (read 2026-11-16; checked: 0110820000 P-switch 156 at 2,898 lands 4.6 px inside a box's top) */
        if (x + hw < b->L || b->R < x - hw) return 0;
        if (!(Sy + 4.0f < b->pT) && !(b->T < y)) { *hx = x; *hy = b->T; return 1; }
        if (y < b->B || b->T < y) return 0;
        f10 = x; f11 = b->T; break;
    }
    {
        float dx = x - f10, dy = y - f11, d = dx * dx + dy * dy;
        /* more than 4 px in: main+0xe32260 asks the box's vtable +0x88 (main+0xe2f490, taken as yes) and +0x50
           (main+0xe312c0, is E inside the box) and refuses the hit when E is not inside (read 2026-11-16; checked:
           0400000000 Bob-omb 225 at 2,640, whose final feet cast is 0.17 px right of the box: no pushed-through hit) */
        if (16.0f < d && dir >= 2) {
            /* +0x88 = main+0xe2f490 (read): yes when the actor's sideways step relative to the box (S -> E minus the
               box's step) is beyond 1e-5 and reaches the side sensor's c minus the feet's half width (right) or its
               negative (left); +0x50 = main+0xe312c0: E inside the box */
            float rel = (Ex - Sx) - (b->L - b->pL);
            int far = (1e-05f < rel || rel < -1e-05f) && (side_w - hw <= rel || rel <= -(side_w - hw));
            if (far && !(b->L <= x && x <= b->R && b->B <= y && y <= b->T)) return 0;
        }
        if (64.0f < d) {
            static const float tx[4] = { -1.0f, 1.0f, 0.0f, 0.0f }, ty[4] = { 0.0f, 0.0f, -1.0f, 1.0f };
            *hx = tx[dir] * 8.0f + x; *hy = ty[dir] * 8.0f + y; return 3;
        }
        *hx = f10; *hy = f11; return 2;
    }
}
static inline int solid_box_ray2(const SolidBox *b, int dir, float hw, float Sx, float Sy, float Ex, float Ey, float *hx, float *hy) {
    return solid_box_ray2_w(b, dir, hw, 0.0f, Sx, Sy, Ex, Ey, hx, hy);
}

/* main+0xe2e770, after a side hit on a box: the trailing sensor (the left one while the actor moves right, the
   right one while it moves left) of an actor that moves down relative to the box and away from the face records
   a contact at its own place: the wall flag is set, the actor is not moved (read; seen once, 0110820000 4012).
   The box's own step is taken from the box now and before. */
static inline int solid_box_side_contact(const SolidBox *b, int dir, float px, float py, float x, float y) {
    float rdy = (y - py) - (b->B - b->pB), rdx;
    if ((dir == 1) != !(x < px)) return 0;
    if (!(rdy < 0.0f)) return 0;
    rdx = (x - px) - (b->L - b->pL);
    return dir == 1 ? (rdx > 0.0f) : (rdx < 0.0f);
}

/* main+0xe246d0 with the owners' callbacks: a hit by sensor d on a shape with crush bit d sets core+0x324 bit d when
   the owner moves into the sensor (main+0x107c8f0: dir 0 owner dx < 0, dir 1 dx > 0; 0x107c8c0, head: dy < 0;
   0x107c880, feet: dy > -0.0). (A shape flag +0x268 bit 16 + d makes it unconditional: not seen here.) */
static inline uint32_t solid_crush_bit(uint32_t crush, int d, float odx, float ody) {
    if (!(crush >> d & 1u)) return 0;
    if (d == 0) return (odx * 1.0f < 0.0f) ? 1u : 0u;
    if (d == 1) return (odx * -1.0f < 0.0f) ? 2u : 0u;
    if (d == 2) return (ody < 0.0f) ? 4u : 0u;
    return (-0.0f < ody) ? 8u : 0u;
}
#define SOLID_NOTE_HIT(d, own, dx, dy) do { h->hit_owner[d] = (own); h->hit_odx[d] = (dx); h->hit_ody[d] = (dy); } while (0)

/* ---------------- the query ---------------- */
#ifndef SOLID_CRUSH_NOFIRST
#define SOLID_CRUSH_NOFIRST 1   /* (acc10) crusher bits only from casts outside the first vertical pass */
#endif
#define SOLID_NOMARGIN_SPRING 0x100  /* or-ed into solid_query_f's feet flags: no margin on springs' tops */
#define SOLID_GROUND     0x1u
#define SOLID_ON_TOP     0x2u      /* the ground is a SolidTop */
#define SOLID_ON_BOX     0x4u      /* the ground is a SolidBox */
#define SOLID_WALL_L     0x1000u
#define SOLID_WALL_R     0x2000u
#define SOLID_CEIL       0x1000000u
#define SOLID_CEIL_OW    0x2000000u    /* the ceiling is a one-way tile (the caller's +0x658 0x2000000) */
#define SOLID_HAS_FTOP 1   /* SolidHit.ftop and .stouch (mach4): chamber.h / item.h use them when defined */
typedef struct SolidHit {
    uint32_t flags;
    float x, y;                /* the place after the query */
    int   ground_top;          /* index of the SolidTop stood on, or -1 */
    int   ground_box;          /* index of the SolidBox stood on, or -1 */
    int   side_id[2];          /* id of the SolidSide that stopped the right / left sensor, or -1 */
    int   ground_row, ground_tl, ground_tr;   /* fixed ground: the row and the tile columns under the feet sensor's ends */
    /* for the squash tests (solid_squash): per sensor (0 right, 1 left, 2 head, 3 feet) the chosen hit's owner
       (-1 nothing, 0 a fixed tile, else the shape's id) and the owner's step; crush = core+0x324 */
    int   hit_owner[4];
    float hit_odx[4], hit_ody[4];
    uint32_t crush;
    int   fslot, fprop;        /* internal: the chosen feet record's slot (5 tile, 2 actor shape) and +2 (crossed properly) */
    uint32_t nbtouch;          /* (acc17, SOLID_NBOX_TOUCH) the note blocks' own boxes the last feet cast hit (bit = tile x), chosen
                                  or not: their touch callbacks run at that sweep's end (main+0xe2e770 -> main+0xe26fa0, as
                                  for the note tiles: solid.md "Which note blocks a landing touches") */
    int   gnote;               /* (acc17, SOLID_GNOTE) the chosen feet record's shape is of kind 0x1b (a note block's tile or
                                  its own box): main+0x1079e20's +0x658 bit 3 (collision object +0x1044 == 0x1b) */
    int   gpt;                 /* the chosen feet record is a pushed-through one (segment index -1): the shape's rider move
                                  adds nothing for it (main+0xe2c870 / 0xe30960: index < 0) */
    float gx, gy;              /* the chosen feet hit point (world; record +0xc/+0x10) when the ground is a SolidTop or
                                  SolidBox: what solid_top_ride() needs at the next update */
    int   gstat1;              /* 1 + the solid_static index when the chosen feet record is a static shape, else 0: the
                                  mover keeps it for its next query (SolidSensors.gstat1) */
    int   hdec;                /* core+0x2b8 bit 23 at the end of the query: the last main+0xe1de50 of the final pass took
                                  the head record (with +3). main+0xe207b0 then lets every mover test this actor's shapes,
                                  whatever its contact owners say (core+0x2ba bit 7); the caller keeps it with the actor
                                  (2026-11-15, solid2) */
    int   sq;                  /* core+0x2b8 bit 22 / core+0x328: the final pass found the two side shapes reaching head
                                  height (solid_squeeze_test): the larger slot, 0 none; main+0xd822a0 takes it as a head hit */
    uint64_t ftop;             /* bit i: a feet cast outside the first vertical pass hit SolidTop i (chosen or not): the
                                  shape joins the first touch list (main+0xe2b3c0 -> main+0xe26fa0; nothing while core+0x180
                                  bit 0, main+0xe19390 l. 655-690) and its foot callback +0x378 runs at the sweep's end (mach4) */
    uint32_t stouch[2];        /* bit i: the right (0) / left (1) sensor's casts hit SolidSide i: its wall callback +0x388
                                  (a carrier side's: main+0x137ffa0 -> 0x13db8f0) (mach4) */
    uint64_t ftop_any;         /* (speed only, scratch) the tops one feet cast hit, in any pass: solid_feet_m's record */
    /* (solid4) the final vertical pass's chosen records, for the stuck test: feet (found, place y, slot) and head */
    int   vf, vfslot, vh, vhb, vhsl; float vyf, vhbest;
    int   stuck;               /* core+0x2bc bit 8 (+0x658 bit 38): the query put the actor back at (px, py) (solid_stuck,
                                  main+0xe19390 at 0xe1b0f8..0xe1b4ac); the caller keeps it and starts its next query
                                  from (px, py) too (core+0x2c5 bit 0, main+0xe19390 l. 86-90) */
} SolidHit;

/* ================= THE STATIC SHAPES: the game's own collision grid (2026-11-17) =================
   solid_static.h (generated by solid_static_gen.py from a heap dump; nothing inferred) holds every shape of the
   chamber's grid cells that a chamber sensor can test: one class B box per tile (walls 0x20100001, the left wall's
   0x08100116 2x2 blocks and 0x0810002b / 0x18100107 tiles, the 21 note blocks 0x0810001b), the three floor polylines
   (0x10200020, x 48..192, 144..288, 240..384 at y 1344, margin 4, feet only) and the one-way wall actors' polylines
   (the ten ceiling pieces at y 1568 and five more inside the left wall). Each cast visits the cells of its search
   rectangle in main+0xe1cd80's order and tests each static shape of a cell in the cell's list order, as
   main+0xe21740 -> main+0xe218d0 do; a hit goes to the shape's slot (+0x2e4) and replaces the slot's record when
   main+0xe212b0 prefers it (solid_prefer). The tests are those of the shape's class: boxes main+0xe2e770 ->
   main+0xe32120 / +0x90, polylines main+0xe2b3c0. */
#include "solid_static.h"
#include "solid_static_rect.h"
/* main+0x23c8a14: the attribute priority by kind (att & 0xff), used by main+0xe212b0 on equal distances */
static inline int solid_prio(uint32_t att) {
    static const signed char p[45] = { 9, 14, -1, -1, -1, -1, -1, 12, 12, 12, 12, 12, 12, 12, 12, 12, 11, 14, 14, -1, 1, 14, 15,
                                       7, 8, 5, -1, 3, 10, 9, 14, 13, 13, -1, -1, -1, 3, -1, 4, 14, 0, 2, 3, 12, 12 };
    unsigned k = att & 0xffu; return k < 45 ? p[k] : -1;
}
/* a hit record as the query keeps it (core + 1000 + dir * 0x188 + slot * 0x38) */
typedef struct SolidRec {      /* (acc17: 24 bytes, was 44: the slot sets of SOLID_OPP_PASS are kept and copied) */
    float hx, hy;              /* +0xc / +0x10 */
    uint32_t att;              /* +0x30 */
    int16_t owner, idx;        /* the owner's id (0 a course tile; 23 marks a one-way wall actor here); internal: idx into solid_static / top[] / box[] / side[] by src */
    int8_t v, prop, nm;        /* +0 valid, +2 crossed properly, +3 nearest-hit mode (0 for a trailing contact) */
    int8_t slot;               /* the slot */
    int8_t src, k;             /* internal: 0 static (idx into solid_static), 1 SolidTop, 2 SolidBox, 3 SolidSide; k the box test's result */
} SolidRec;
/* main+0xe212b0 (read in full 2026-11-17): may the new record (squared distance dn from the reference point) replace
   the old one (dold)? Farther always replaces; nearer never; equal within 1.1920929e-07: yes when the old record is
   invalid or has +3 clear, or the new one's kind has a higher priority (main+0x23c8a14); otherwise (the record angles
   are always the direction's own here, table main+0x232d4b0) no for a shape without owner (+0x278 = 0: tiles), a
   shape with +0x269 bit 4 (clear here) or a slot above 4 (the one-way walls), and else yes only when last update's
   chosen record in this direction was the same shape or a shape of the same owner (last_owner; core+0x1a0 = -1 here,
   so no other way). */
static inline int solid_prefer(float dn, float dold, const SolidRec *o, const SolidRec *n, int last_owner) {
    float d;
    if (!(dn <= dold)) return 1;
    d = dn - dold;
    if (1.1920929e-07f < d || d < -1.1920929e-07f) return 0;
    if (!o->nm) return 1;   /* (o is a valid record at every call: o->v was always 1 here; speed only) */
    if (solid_prio(o->att) < solid_prio(n->att)) return 1;
    if (n->owner == 0 || n->slot > 4) return 0;
    return last_owner > 0 && last_owner == n->owner;
}
static inline float solid_d2(float ax, float ay, float bx, float by) { float u = ax - bx, v = ay - by; return u * u + v * v; }
/* offer a record to its slot (main+0xe218d0's replacement step); ref: E (main+0xe21740's param_5) */
/* (speed only) vm: bit s set when slot s holds a record (was rec[s].v, cleared by the caller for each cast) */
static inline void solid_offer(SolidRec *rec, float *d2, unsigned *vm, const SolidRec *n, float refx, float refy, int last_owner) {
    float dn = solid_d2(refx, refy, n->hx, n->hy); int s = n->slot;
    if (!(*vm >> s & 1u) || solid_prefer(dn, d2[s], &rec[s], n, last_owner)) { rec[s] = *n; d2[s] = dn; *vm |= 1u << s; }
}
/* the end of main+0xe1cd80: of the slots' records, the one main+0xe212b0 prefers by the squared distance of the
   place it gives (record +0x14/+0x18 = hit point minus the sensor's offset ox, oy) from the actor's place (core+0x308),
   slots in increasing order; returns the slot or -1 */
static inline float solid_dplace(const SolidRec *r, float ox, float oy, float ax, float ay) {
    return solid_d2(r->hx - ox, r->hy - oy, ax, ay);
}
static inline int solid_choose(const SolidRec *rec, unsigned vm, float ox, float oy, float ax, float ay, int last_owner) {
    int c = -1; float dc = 0.0f;
    for (int s = 0; s < 7; s++) {
        if (!(vm >> s & 1u)) continue;
        float dn = solid_dplace(&rec[s], ox, oy, ax, ay);
        if (c < 0 || solid_prefer(dn, dc, &rec[c], &rec[s], last_owner)) { c = s; dc = dn; }
    }
    return c;
}
/* (acc17) SOLID_OPP_PASS [G, read: the end of main+0xe1cd80, decomp303/00e1cd80.c l. 343-467, the path of version level
   *(main+0x2a692f8)+0x28 >= 5 (5 in the heap dump), and main+0xe214e0 in full]: after a cast has chosen its slot, if the
   OPPOSITE direction's chosen record (table main+0x2320460 {1, 0, 3, 2}: right <-> left, head <-> feet) is valid with +3,
   it loops { the opposite's chosen slot = main+0xe214e0(opposite, start = this chosen slot), when that finds one; this
   chosen slot = main+0xe214e0(this, start = the opposite's chosen slot); stop when that finds none or changes nothing }.
   main+0xe214e0(dir, start): the first valid slot at or above start, then the higher valid slots by main+0xe212b0 on the
   places' distances from core+0x308 (solid_next_slot). So each of two opposite directions takes its record from the
   slots at or above the other's chosen slot when it has one there. The opposite's records are those its last cast of
   THIS query left (a cast clears only its own direction's seven slots, l. 75-111); at a query's first feet cast the
   head has none (SOLID_OPP_STALE below).
   The chamber's shapes are in slots 2 (actors' tops, boxes, sides), 3 (a note block's own box) and 5 (every tile, the
   floor, the one-way pieces, the coin blocks after the flip), so before the flip no direction pair can meet the
   condition (it needs tiles on both sides of an actor, or a tile at its head and under its feet); after it the coin
   blocks do. Only the vertical pair (feet / head) is ported; the side pair (right / left) is NOT (it needs tiles on
   both sides: the 16 px gap between the left wall and the coin column x 64..80 after the flip).
   Dumped: 2592b80400@108 Bob-omb 223 at 4,950 (runs/acc17d12_trace): feet records in slot 2 (spring 229's top, 1,508.8, by
   the margin) and slot 5 (the coin block's top 1,504); the head's last chosen record was in slot 5 (the block above);
   the game's chosen feet slot is 5 and the Bob-omb stands at 1,504 (the model took slot 2, the farther, and the head then
   pushed it to 1,504.1). */
#ifndef SOLID_OPP_PASS
#define SOLID_OPP_PASS 1
#endif
/* SOLID_OPP_STALE 0: the first feet cast of a query does NOT meet the head records of the last update's query. The first
   port used them (the cast itself clears only its own slots), and the held-out set showed it wrong: 33d6280080@104 spring
   238 at 4,932 (head record on a coin block at 4,931; at 4,932 feet records in slot 2, P-switch 146's top it rides, and
   slot 5, a coin block's top 2 px lower: the game keeps slot 2 in the first pass, as the base model did, bitwise exact to
   the end; with the stale head record the feet took slot 5 and the sides were cast 2 px lower). So the opposite's
   records are not valid when a query starts (the start of main+0xe19390, which also saves the last update's records at
   core+0xa08.., was NOT read for this: inferred from that trial). Every case the pass was ported for works through the
   head's own casts of the same query (2592b80400@108: feet slot 2 first, the head recast after the move up meets the
   block above and its pass moves the feet's choice to slot 5). SolidTiles.opp and the Trial arrays exist only with 1. */
#ifndef SOLID_OPP_STALE
#define SOLID_OPP_STALE 0
#endif
typedef struct SolidSlotSet { SolidRec r[7]; unsigned vm; int c; int lo; unsigned nbt; } SolidSlotSet;   /* nbt: (feet) the note blocks' own boxes this cast hit, bit = tile x (SOLID_NBOX_TOUCH) */   /* vm: valid slots; c: the chosen slot, -1 none; lo: the direction's last owner (main+0xe212b0) */
static inline int solid_next_slot(const SolidSlotSet *S, int start, float ox, float oy, float ax, float ay) {
    int c = -1; float dc = 0.0f;
    for (int q = start < 0 ? 0 : start; q < 7; q++) {
        float dn;
        if (!(S->vm >> q & 1u)) continue;
        dn = solid_dplace(&S->r[q], ox, oy, ax, ay);
        if (c < 0 || solid_prefer(dn, dc, &S->r[c], &S->r[q], S->lo)) { c = q; dc = dn; }
    }
    return c;
}
/* D: the direction just cast (sensor offset dox, doy); O: the opposite (oox, ooy). Returns bit 0: D's chosen slot
   changed, bit 1: O's did. */
static inline int solid_opp_pass(SolidSlotSet *D, SolidSlotSet *O, float dox, float doy, float oox, float ooy, float ax, float ay) {
    int ch = 0;
    if (!SOLID_OPP_PASS || D->c < 0 || O->c < 0 || !(O->vm >> O->c & 1u) || !O->r[O->c].nm) return 0;
    for (int guard = 0; guard < 16; guard++) {
        int t = solid_next_slot(O, D->c, oox, ooy, ax, ay);
        if (t >= 0 && t != O->c) { O->c = t; ch |= 2; }
        t = solid_next_slot(D, O->c, dox, doy, ax, ay);
        if (t < 0 || t == D->c) break;
        D->c = t; ch |= 1;
    }
    return ch;
}
/* the same against the opposite direction's records of the last update, of which only a word is kept (bits 0..6 the
   valid slots, bits 8..10 the chosen slot, bit 11 its +3): the opposite's own step picks, among its slots at or above
   this chosen slot, the kept chosen one when it is among them, else the lowest (exact while it has one slot there: it
   has at most slots 2 and 5 in the chamber). */
static inline int solid_opp_pass_stale(SolidSlotSet *D, unsigned w, float dox, float doy, float ax, float ay) {
    int ch = 0, oc = (int)(w >> 8 & 7u); unsigned ovm = w & 0x7fu;
    if (!SOLID_OPP_PASS || D->c < 0 || !(w >> 11 & 1u) || !(ovm >> oc & 1u)) return 0;
    for (int guard = 0; guard < 16; guard++) {
        unsigned m = (ovm >> D->c) << D->c; int t;
        if (m && !(m >> oc & 1u)) { for (oc = 0; !(m >> oc & 1u); oc++) {} }
        t = solid_next_slot(D, oc, dox, doy, ax, ay);
        if (t < 0 || t == D->c) break;
        D->c = t; ch = 1;
    }
    return ch;
}
/* (speed only) copy a slot set: only the valid slots' records */
static inline void solid_set_copy(SolidSlotSet *d, const SolidSlotSet *q) {
    unsigned m = q->vm; d->vm = m; d->c = q->c; d->lo = q->lo; d->nbt = q->nbt;
    for (int i = 0; m; i++, m >>= 1) if (m & 1u) d->r[i] = q->r[i];
}
static inline unsigned solid_opp_word(const SolidSlotSet *S) {
    if (S->c < 0 || !(S->vm >> S->c & 1u)) return 0u;
    return (S->vm & 0x7fu) | (unsigned)S->c << 8 | (S->r[S->c].nm ? 0x800u : 0u);
}
/* main+0xe1cd80's search rectangle -> cells, and its visiting order: right sensor x from high to low, left low to
   high (y up inside); head y from high to low, feet low to high (x up inside) */
typedef struct SolidCells { int x0, x1, y0, y1; } SolidCells;
static inline int solid_cell_n(int dir, const SolidCells *c) { return (c->x1 - c->x0 + 1) * (c->y1 - c->y0 + 1); }
static inline void solid_cell_at(int dir, const SolidCells *c, int i, int *cx, int *cy) {
    int nx = c->x1 - c->x0 + 1, ny = c->y1 - c->y0 + 1;
    if (dir < 2) { int a = i / ny, b = i % ny; *cx = dir == 0 ? c->x1 - a : c->x0 + a; *cy = c->y0 + b; }
    else { int a = i / nx, b = i % nx; *cy = dir == 2 ? c->y1 - a : c->y0 + a; *cx = c->x0 + b; }
}
static inline int solid_static_cell_list(int cx, int cy, const unsigned short **l) {
    if (cx < SOLID_SC_X0 || cx > SOLID_SC_X1 || cy < SOLID_SC_Y0 || cy > SOLID_SC_Y1) { *l = 0; return 0; }
    int i = (cy - SOLID_SC_Y0) * (SOLID_SC_X1 - SOLID_SC_X0 + 1) + (cx - SOLID_SC_X0);
    *l = solid_static_list + solid_static_cell[i]; return solid_static_cell[i + 1] - solid_static_cell[i];
}
/* a static polyline as a SolidTop (a feet-only top: the floor) */
static inline void solid_static_top(const SolidStatic *q, SolidTop *t) {
    t->x = q->ox; t->y = q->oy; t->ox = 0.0f; t->oy = 0.0f; t->px = q->ox; t->py = q->oy; t->pox = 0.0f; t->poy = 0.0f;
    t->sx0 = q->x0; t->sx1 = q->x1; t->sy = q->y0; t->psx0 = q->x0; t->psx1 = q->x1; t->psy = q->y0;
    t->margin = q->margin; t->kind = (int)(q->att & 0xffu); t->id = 0; t->crush = 0; t->odx = t->ody = 0.0f; t->owner_on = 0; t->upd = 0; t->pupd = 0;
}
/* the head's half width: (b - a) / 2 of the head sensor record (SolidSensors.head_hw). A Bob-omb's head record is
   {0, 0, 15.9} (a point: main+0xe2e770 then calls the box's +0x90 = main+0xe31dc0 -> main+0xe31e40, the plain test),
   an item's {-4, 4, c}. */
static inline float solid_head_hw(const SolidSensors *s) { return s->head_hw; }
/* the one-way ceiling test (main+0xe2b3c0, dir 2) for a static polyline q (solid_ow_head's arithmetic, origin q) */
static inline int solid_static_ow_head(const SolidStatic *q, const SolidSensors *sn, float hw, float Sx, float Sy, float Ex, float Ey, float *hx, float *hy) {
    const float f26 = q->ox, f27 = q->oy, x0 = q->x0, y0 = q->y0, x1 = q->x1, y1 = q->y1;
    float f24 = x1 - x0, f25 = y1 - y0, f23, f29;
    if (0.0f < f24 * ((Ey - f27) - y0) - ((Ex - f26) - x0) * f25) return 0;
    f23 = Sx - f26; f29 = Sy - f27;
    if (sn->ow_margin && !(sn->flags & 0x40000000u)) {
        float f22 = (Ey - f27) - f29;
        if (((f27 + y0) - (f27 + y0)) < f22) f29 = f29 - q->margin;
    }
    {
        float f25p = (f27 + y0) - f27, f22p = (f26 + x0) - f26;
        float cr = (((f26 + x1) - f26) - f22p) * (f29 - f25p) - (f23 - f22p) * (((f27 + y1) - f27) - f25p);
        if (cr < 0.0f) return 0;
    }
    {
        float ax = x0 + hw, ay = y0 + 0.0f, bx = x1 - hw, by = y1 - 0.0f;
        float p0 = Ex - f26, p1 = Ey - f27, t;
        float d2 = solid_ray_seg(p0, p1, 0.0f, -1.0f, ax, ay, bx, by, &t);
        if (!(d2 < 9.99999975e-06f)) return 0;
        { float qx = t * 0.0f + p0, qy = t * -1.0f + p1; *hx = f26 + qx; *hy = f27 + qy; }
    }
    return 1;
}
/* box records from the box tests' result k (1 proper, 2 inside within 8 px, 3 pushed through) */
/* (acc14) THE NOTE BLOCK'S OWN BOX while its actor (profile 36) is out [G]: a touch on a note block's tile spawns the block
   actor (the create
   main+0x1385f00 gives it a class B box (-8, 0) .. (8, 16) about its position, registered with its position +0x230 and
   previous position +0x304, owner the block, the three touch callbacks main+0x138ceb0 (feet) / 0x138deb0 / 0x138dec0);
   main+0x1389180 gives it the kind word 0x0810001b and the bound request main+0x138d6b0 (or Wait's spawn-hit path)
   stores 3 in the box's slot +0x2e4 for a spawned block (dumped: 07bf880900, coin 352 and P-switch 154, records slot 3,
   attribute 0x0810001b, owner = the block, 2,832 .. 2,836). Its execute main+0x1395510 -> main+0x1387980 moves the
   position by the bound's offset (main+0x138f6d0; no stretch for kind 4) and re-places the box there, so its top is
   the block's y + 16 and its bottom the block's y (dumped: the block's +0x304 is its y at the end of the frame before).
   The callers pass it as a SolidBox with an id from SOLID_NOTE_BOX_ID0 + tile x; such a box gives feet records of slot
   3 and attribute 0x0810001b (main+0xe212b0's priority 3: on equal distance the floor polyline, 13, keeps the record,
   and the farther place wins as for any shape). Heads and sides never reach it (it is below the floor) and keep the
   actors' slot 2 / 0x100000 here. */
#ifndef SOLID_NOTE_BOX
#define SOLID_NOTE_BOX 1
#endif
#define SOLID_NOTE_BOX_ID0 9100
static inline int solid_note_box_tile(int id) { return (SOLID_NOTE_BOX && id >= SOLID_NOTE_BOX_ID0 && id < SOLID_NOTE_BOX_ID0 + 32) ? id - SOLID_NOTE_BOX_ID0 : -1; }
static inline uint32_t solid_box_att(const SolidBox *b) { return solid_note_box_tile(b->id) >= 0 ? 0x0810001bu : 0x100000u; }
static inline int solid_box_slot(const SolidBox *b) { return solid_note_box_tile(b->id) >= 0 ? 3 : 2; }
static inline void solid_rec_box(SolidRec *r, int k, float hx, float hy, uint32_t att, int slot, int owner, int src, int idx) {
    r->v = 1; r->prop = (k == 1); r->nm = 1; r->att = att; r->hx = hx; r->hy = hy; r->slot = slot == 1 ? 2 : slot; r->owner = owner;
    r->src = src; r->idx = idx; r->k = k;
}
/* One static cast (main+0xe1cd80's cell walk over the static shapes, main+0xe218d0). dir 0..3; S, E the ray;
   cells the search rectangle; hw the half size used by the widened box test (feet: foot_w, sides (hi - lo) / 2,
   head: solid_head_hw); side_w the side sensors' c for main+0xe2f490; margin_ok for the floor polylines (1 all,
   0 none, 2 + i only static shape i: the chosen feet record of the last update); for the
   sides cx_*, the actor's places for main+0xe2e770's trailing contact (lead: the side cast first). */
SOLID_NOINL_CAST static inline void solid_static_cast(uint32_t blk, uint32_t nout, int dir, const SolidCells *cells, const SolidSensors *sn, float hw, float side_w,
                                     float Sx, float Sy, float Ex, float Ey, int margin_ok, int trailing,
                                     float cpx, float cpy, float cx_, float cy_, SolidRec *rec, float *d2, unsigned *vm) {
    /* the cells in solid_cell_at's order (outer a, inner b; visit index c = a * nb + b), those outside the grid
       (empty lists) skipped */
    int horiz = dir < 2, na = horiz ? cells->x1 - cells->x0 + 1 : cells->y1 - cells->y0 + 1, nb = horiz ? cells->y1 - cells->y0 + 1 : cells->x1 - cells->x0 + 1;
    for (int a = 0; a < na; a++) {
      int ca = dir == 0 ? cells->x1 - a : dir == 1 ? cells->x0 + a : dir == 2 ? cells->y1 - a : cells->y0 + a;
      if (horiz ? (ca < SOLID_SC_X0 || ca > SOLID_SC_X1) : (ca < SOLID_SC_Y0 || ca > SOLID_SC_Y1)) continue;
      for (int b0 = 0; b0 < nb; b0++) {
        int c = a * nb + b0, cx = horiz ? ca : cells->x0 + b0, cy = horiz ? cells->y0 + b0 : ca;
        const unsigned short *l; int m;
        if (horiz ? (cy < SOLID_SC_Y0 || cy > SOLID_SC_Y1) : (cx < SOLID_SC_X0 || cx > SOLID_SC_X1)) continue;
        { int ci = (cy - SOLID_SC_Y0) * (SOLID_SC_X1 - SOLID_SC_X0 + 1) + (cx - SOLID_SC_X0);
          l = solid_static_list + solid_static_cell[ci]; m = solid_static_cell[ci + 1] - solid_static_cell[ci]; }
        for (int j = 0; j < m; j++) {
            int i = l[j]; const SolidStatic *q = &solid_static[i]; SolidRec r; float hx, hy; int k;
            if (solid_static_coin[i] && !(blk >> (solid_static_coin[i] - 1) & 1u)) continue;   /* a coin: a block only after the flip, while it is there */
            if (nout && !q->poly && q->att == 0x0810001bu && (nout >> ((int)q->L >> 4) & 1u)) continue;   /* (acc14) a note block's tile while its actor is out */
            if ((blk & 0x80000000u) && (q->att & 0xffu) == 0x2bu) continue;   /* (acc13) a P-block (kind 0x2b): no shape while the switch is on (bit 31 of the coin word, chamber.h CH_PBLOCK) */
            /* (a shape in several cells gives the same record again: kept, main+0xe212b0) -- each shape is tested once,
               in the first visited cell that lists it: solid_static_rect.h's cells of the shape, in closed form as
               solid_cell_first (speed only; SOLID_STATIC_SEEN: the older array of flags) */
            if (solid_static_rect[i][0] <= solid_static_rect[i][1]) {
                const signed char *rc = solid_static_rect[i];
                int ix0 = rc[0] > cells->x0 ? rc[0] : cells->x0, ix1 = rc[1] < cells->x1 ? rc[1] : cells->x1;
                int ry0 = rc[2] + SOLID_STATIC_RECT_Y, ry1 = rc[3] + SOLID_STATIC_RECT_Y;
                int iy0 = ry0 > cells->y0 ? ry0 : cells->y0, iy1 = ry1 < cells->y1 ? ry1 : cells->y1, f;
                if (dir < 2) f = (dir == 0 ? cells->x1 - ix1 : ix0 - cells->x0) * (cells->y1 - cells->y0 + 1) + (iy0 - cells->y0);
                else f = (dir == 2 ? cells->y1 - iy1 : iy0 - cells->y0) * (cells->x1 - cells->x0 + 1) + (ix0 - cells->x0);
                if (f < c) continue;
            }
            if (q->poly) {
                if (!(q->mask >> dir & 1)) continue;
                if (dir == 3) { SolidTop t; solid_static_top(q, &t); if (!solid_top_feet(&t, sn, Sx, Sy, Ex, Ey, margin_ok == 1 || (margin_ok >= 2 && i == margin_ok - 2), &hx, &hy)) continue; }
                else if (dir == 2) { if (!solid_static_ow_head(q, sn, hw, Sx, Sy, Ex, Ey, &hx, &hy)) continue; }
                else if (SOLID_OW_SIDE) {
                    /* (acc13) a one-way wall's side face (profile 23's class A' polyline, att 0x200000, +0x268 0: refused to
                       no sensor; heap1's heap dump): the face at x 48, rows 83..88 (mask 1: stops a right sensor) lay inside
                       the left wall until the P-block (2,86) opens with the switch (CH_PBLOCK). Tested as an actor's side
                       face (main+0xe2b3c0's side case, solid_side_ray) that does not move; margin_ok as for actors' sides
                       (passed by solid_side_one: nothing touched at the last update) */
                    SolidSide w; w.x = w.px = q->ox; w.y = w.py = q->oy; w.ox = w.oy = w.pox = w.poy = 0.0f;
                    w.fx = w.pfx = q->x0; w.fy0 = w.pfy0 = q->y0; w.fy1 = w.pfy1 = q->y1; w.margin = q->margin; w.dir = dir; w.id = 0;
                    w.crush = 0; w.odx = w.ody = 0.0f;
                    if (!solid_side_ray(&w, -hw, hw, Sx, Sy, Ex, Ey, margin_ok, &hx, &hy)) continue;
                }
                else continue;
                r.v = 1; r.prop = 1; r.nm = 1; r.att = q->att; r.hx = hx; r.hy = hy; r.slot = q->slot; r.owner = q->owner; r.src = 0; r.idx = i; r.k = 1;
            } else {
                SolidBox b; b.L = q->L; b.B = q->B; b.R = q->R; b.T = q->T; b.pL = q->L; b.pB = q->B; b.pR = q->R; b.pT = q->T;
                b.id = 0; b.crush = 0; b.odx = b.ody = 0.0f; b.owner_on = 0; b.upd = 0; b.pupd = 0; b.hdec = 0;
                if ((dir == 2 || (SOLID_POINT_SIDE && dir < 2)) && hw == 0.0f) k = solid_box_ray(&b, dir, Sx, Sy, Ex, Ey, &hx, &hy);     /* point head (and, acc16, point side): main+0xe31e40 */
                else k = solid_box_ray2_w(&b, dir, hw, dir >= 2 ? side_w : 0.0f, Sx, Sy, Ex, Ey, &hx, &hy);
                if (!k) continue;
                solid_rec_box(&r, k, hx, hy, q->att, q->slot, 0, 0, i);
                /* main+0xe2e770's trailing contact (the static box does not move): the record becomes a contact at E */
                if (dir < 2 && trailing && solid_box_side_contact(&b, dir, cpx, cpy, cx_, cy_)) { r.prop = 0; r.nm = 0; r.hx = Ex; r.hy = Ey; r.k = 4; }
            }
            solid_offer(rec, d2, vm, &r, Ex, Ey, 0);
        }
      }
    }
}

/* ---------------- THE COURSE SEGMENT QUERY (main+0xe2d2e0; read in full 2026-11-17) [G] ----------------
   main+0xe2d2e0(query, out, A, B, mask, tiles, actors) visits the grid cells of the segment's bounding box (low ends
   -0.001; columns outer, rows inner, both ascending), and in each cell (main+0xe2d600) every shape of list 0 that is a
   course tile (+0x288 set; when `tiles`) or has an owner (when `actors`) goes to main+0xe2d920: main+0xe2d150 first
   (query mode 0: the attribute's 0x700000 field must be nonzero; an owner in the query's ignore list, an attribute
   of 0 or shape +0x2e0 bit 0 refuse it), then (with no core in the query) the shape's vtable +0x40 with the mask:
   class A' main+0xe2afb0, class B main+0xe2e2c0. A hit nearer A than the best so far is kept; the query returns
   whether anything was hit. main+0xe2afb0: in the shape's frame (A, B minus position + offset), for each segment whose
   mask byte has a bit of `mask`: skipped when the segment and AB are parallel (normalised, |dot| >= 1), else
   main+0x29a2a0 (the squared distance of the two segments, s on AB) below 1e-5 is a hit at A + s (B - A).
   (fmin in the machine code is written as a comparison: the same for every non-NaN value.)
   main+0xe2e2c0: the same over the box's four faces (top 8, right 2, bottom 4, left 1), but first A inside the box
   (vtable +0x50 = main+0xe312c0) counts as a hit by itself.
   The claw's line of sight (main+0xd84ff0) is this query from the item's centre (x, y + 8) to the hand with
   mask = (hand right of it ? 1 : 0) | (left ? 2) | (above ? 4) | (below ? 8) (global mode +0x28 = 5 >= 4), tiles and
   actors, no core, the item itself ignored. solid_los_blocked() is it over the static shapes and the given actors'
   shapes. (main+0xe312c0 with an output argument is taken as "A inside the box"; read without the output only.) */
/* main+0x29a2a0, from its machine code: squared distance between segments P (p) and Q (q); *s, *t their parameters */
static inline float solid_seg_seg(const float *p, const float *q, float *s_out, float *t_out) {
    const float EP = 1.1920929e-07f, EN = -1.1920929e-07f;
    float s0 = p[0], s3 = p[1], s5 = p[2] - s0, s4 = p[3] - s3, s2 = q[0], s1 = q[1], s7 = q[2] - s2, s6 = q[3] - s1;
    float s16 = s5 * s5, t17 = s4 * s4, s20 = s0 - s2, s19 = s3 - s1, s17, s18, S, T;
    int w8;
    s16 = s16 + t17;
    s17 = s7 * s7; { float a = s6 * s6; s17 = s17 + a; }
    s18 = s20 * s7; { float a = s19 * s6; s18 = s18 + a; }
    w8 = (s17 >= EN) && (s17 <= EP);
    if (!(s16 > EP) && !(s16 < EN)) {
        if (w8) { if (s_out) *s_out = 0.0f; if (t_out) *t_out = 0.0f;
            { float x = p[0] - q[0], y = p[1] - q[1]; x = x * x; y = y * y; return x + y; } }
        { float q2 = s18 / s17, m = ((q2) < 1.0f ? (q2) : 1.0f); T = (q2 < 0.0f) ? 0.0f : m; S = 0.0f; }
    } else {
        float c = s20 * s5; { float a = s19 * s4; c = c + a; }
        if (w8) { float q2 = (-c) / s16, m = ((q2) < 1.0f ? (q2) : 1.0f); S = (q2 < 0.0f) ? 0.0f : m; T = 0.0f; }
        else {
            float b = s5 * s7, den, r21, s23, s22b, s18b, q16, s22c, Sn, Tn;
            { float a = s4 * s6; b = b + a; }
            den = s16 * s17; { float a = b * b; den = den - a; }
            if (den > EP || den < EN) { float n = b * s18, m2 = c * s17; n = n - m2; n = n / den; { float m = ((n) < 1.0f ? (n) : 1.0f); r21 = (n < 0.0f) ? 0.0f : m; } }
            else r21 = 0.0f;
            s23 = b * r21; s22b = b - c; s22b = s22b / s16; s18b = s18 + s23;
            q16 = (-c) / s16;
            s22c = (s22b < 0.0f) ? 0.0f : ((s22b) < 1.0f ? (s22b) : 1.0f);
            Sn = (s18b <= s17) ? r21 : s22c; Tn = (s18b <= s17) ? s18b / s17 : 1.0f;
            { float q16c = (q16 < 0.0f) ? 0.0f : ((q16) < 1.0f ? (q16) : 1.0f);
              if (s18b < 0.0f) { S = q16c; T = 0.0f; } else { S = Sn; T = Tn; } }
        }
    }
    if (s_out) *s_out = S;
    if (t_out) *t_out = T;
    { float a5 = s5 * S, a4 = s4 * S, a7 = s7 * T, a6 = s6 * T, x, y;
      x = (s0 + a5) - (s2 + a7); y = (s3 + a4) - (s1 + a6); x = x * x; y = y * y; return x + y; }
}
/* main+0xe2afb0's segment step for one segment (local coordinates; a, b = A, B minus the shape's origin) */
static inline int solid_seg_hit(float ax, float ay, float bx, float by, float x0, float y0, float x1, float y1) {
    const float E = 9.99999975e-06f, EN = -9.99999975e-06f;
    float rx = bx - ax, ry = by - ay, rl2 = rx * rx, sx, sy, sl, rl, d, sv;
    if (x0 == x1 && y0 == y1) return 0;
    { float a = ry * ry; rl2 = rl2 + a; }
    rl = sqrtf(rl2);
    sx = x1 - x0; sy = y1 - y0; { float a = sx * sx, c = sy * sy; sl = sqrtf(a + c); }
    { float ux = sx, uy = sy, vx = rx, vy = ry;
      if (0.0f < sl) { float inv = 1.0f / sl; ux = sx * inv; uy = sy * inv; }
      if (0.0f < rl) { float inv = 1.0f / rl; vx = rx * inv; vy = ry * inv; }
      if ((E < sl || sl < EN) && (E < rl || rl < EN)) { float dt = uy * vy; { float a = ux * vx; dt = dt + a; } if (1.0f <= fabsf(dt)) return 0; } }
    { float P[4] = { ax, ay, bx, by }, Q[4] = { x0, y0, x1, y1 }; d = solid_seg_seg(P, Q, &sv, 0); }
    return d < E;
}
static inline int solid_los_mask(float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay;
    return (0.0f < dx ? 1 : 0) | (dx < 0.0f ? 2 : 0) | (0.0f < dy ? 4 : 0) | (dy < 0.0f ? 8 : 0);
}
/* a box (L, B, R, T) in the frame of origin (ox, oy) */
static inline int solid_los_box_i(float ax, float ay, float bx, float by, float ox, float oy, float L, float B, float R, float T, int mask, int inside) {
    float a0 = ax - ox, a1 = ay - oy, b0 = bx - ox, b1 = by - oy, l = L - ox, bb = B - oy, r = R - ox, t = T - oy;
    if (inside && L <= ax && ax <= R && B <= ay && ay <= T) return 1;   /* main+0xe312c0 first (query byte 2 clear): A inside */
    { float u = a0 - b0, v = a1 - b1; u = u * u; v = v * v; u = u + v; if (u <= 9.99999975e-06f && -9.99999975e-06f <= u) return 0; }
    if ((mask & 8) && solid_seg_hit(a0, a1, b0, b1, l, t, r, t)) return 1;
    if ((mask & 2) && solid_seg_hit(a0, a1, b0, b1, r, t, r, bb)) return 1;
    if ((mask & 4) && solid_seg_hit(a0, a1, b0, b1, r, bb, l, bb)) return 1;
    if ((mask & 1) && solid_seg_hit(a0, a1, b0, b1, l, bb, l, t)) return 1;
    return 0;
}
static inline int solid_los_box(float ax, float ay, float bx, float by, float ox, float oy, float L, float B, float R, float T, int mask) {
    return solid_los_box_i(ax, ay, bx, by, ox, oy, L, B, R, T, mask, 1);
}
static inline int solid_los_poly(float ax, float ay, float bx, float by, float ox, float oy, float x0, float y0, float x1, float y1, int smask, int mask) {
    float a0 = ax - ox, a1 = ay - oy, b0 = bx - ox, b1 = by - oy;
    { float u = a0 - b0, v = a1 - b1; u = u * u; v = v * v; u = u + v; if (!(9.99999975e-06f < u || u < -9.99999975e-06f)) return 0; }
    return (smask & mask) && solid_seg_hit(a0, a1, b0, b1, x0, y0, x1, y1);
}
/* main+0xe2d2e0 over the course's tiles only (the `tiles` flag: shapes with +0x288, i.e. the owner-0 shapes of
   solid_static.h; the one-way wall actors and the profile-22 boxes are owned and excluded) with a fixed mask: returns
   whether any face whose mask byte has a bit of `mask` is crossed (or A lies inside a tile box: main+0xe312c0), and the
   nearest hit's attribute and angle (by the squared distance of the hit point from A; on an equal distance the first
   met is kept here; main+0xe2d920 then compares angles, never needed with these flat faces). */
static inline int solid_tiles_seg(float ax, float ay, float bx, float by, int mask, uint32_t *att, uint32_t *angle) {
    float lo_x = ax < bx ? ax : bx, hi_x = ax > bx ? ax : bx, lo_y = ay < by ? ay : by, hi_y = ay > by ? ay : by, bd = 3.4028235e+38f;
    int hit = 0;
    for (int i = 0; i < SOLID_NSTATIC; i++) {
        const SolidStatic *q = &solid_static[i];
        if (q->owner != 0 || solid_static_coin[i]) continue;   /* (the coin shapes: callers that need the blocks test them themselves) */
        if (q->R < lo_x - 16.0f || hi_x + 16.0f < q->L || q->T < lo_y - 16.0f || hi_y + 16.0f < q->B) continue;
        float ox = q->poly ? q->ox : q->L, oy = q->poly ? q->oy : q->B;
        float a0 = ax - ox, a1 = ay - oy, b0 = bx - ox, b1 = by - oy;
        if (!q->poly && q->L <= ax && ax <= q->R && q->B <= ay && ay <= q->T) {     /* A inside: a record at A, angle 0 */
            if (!hit || 0.0f < bd) { hit = 1; bd = 0.0f; if (att) *att = q->att; if (angle) *angle = 0; }
            continue;
        }
        { float u = a0 - b0, v = a1 - b1; u = u * u; v = v * v; u = u + v; if (!(9.99999975e-06f < u || u < -9.99999975e-06f)) continue; }
        {   /* the faces: a polyline's one segment, or the box's top 8, right 2, bottom 4, left 1 */
            float fx0[4], fy0[4], fx1[4], fy1[4]; int fm[4], n = 0; uint32_t fa[4];
            if (q->poly) { fx0[0] = q->x0; fy0[0] = q->y0; fx1[0] = q->x1; fy1[0] = q->y1; fm[0] = q->mask; fa[0] = q->angle; n = 1; }
            else { float l = q->L - ox, b = q->B - oy, r = q->R - ox, t = q->T - oy;
                fx0[0] = l; fy0[0] = t; fx1[0] = r; fy1[0] = t; fm[0] = 8; fa[0] = 0u;
                fx0[1] = r; fy0[1] = t; fx1[1] = r; fy1[1] = b; fm[1] = 2; fa[1] = 0xc0000000u;
                fx0[2] = r; fy0[2] = b; fx1[2] = l; fy1[2] = b; fm[2] = 4; fa[2] = 0x80000000u;
                fx0[3] = l; fy0[3] = b; fx1[3] = l; fy1[3] = t; fm[3] = 1; fa[3] = 0x40000000u; n = 4; }
            for (int k = 0; k < n; k++) {
                float sv, d;
                if (!(fm[k] & mask)) continue;
                if (!solid_seg_hit(a0, a1, b0, b1, fx0[k], fy0[k], fx1[k], fy1[k])) continue;
                { float P[4] = { a0, a1, b0, b1 }, Q[4] = { fx0[k], fy0[k], fx1[k], fy1[k] }; (void)solid_seg_seg(P, Q, &sv, 0); }
                { float hx = a0 + sv * (b0 - a0), hy = a1 + sv * (b1 - a1), u = a0 - hx, v = a1 - hy; d = u * u + v * v; }
                if (!hit || d < bd) { hit = 1; bd = d; if (att) *att = q->att; if (angle) *angle = fa[k]; }
            }
        }
    }
    return hit;
}
/* main+0xd83ac0(A, B, actor, other) (read in full 2026-11-17): main+0xe2d2e0 with mask 8 (faces that stop feet), tiles
   only, the two actors in the ignore list; true only when the nearest hit is of kind 0x11 or its angle is neither 0 nor
   0x80000000 (a slope). The chamber's tiles have neither, so it is false here whatever the segment crosses. */
static inline int solid_d83ac0(float ax, float ay, float bx, float by) {
    uint32_t att = 0, ang = 0;
    if (!solid_tiles_seg(ax, ay, bx, by, 8, &att, &ang)) return 0;
    return (att & 0xffu) == 0x11u || (ang | 0x80000000u) != 0x80000000u;
}
/* main+0xd83c70(A, B, actor, other) (read in full 2026-11-17): main+0xe2d2e0 with mask 4 (faces that stop heads: tile
   undersides), tiles only (no actors' shapes: the `actors` flag is 0), the two actors ignored: true when the segment
   crosses a tile's bottom face or starts inside a tile box. */
static inline int solid_d83c70(float ax, float ay, float bx, float by) {
    return solid_tiles_seg(ax, ay, bx, by, 4, 0, 0);
}
/* the same query over actors' shapes (when a caller's query has the `actors` flag): tops (mask 8), the P-switch boxes
   (four faces, A inside counts), sides (dir 0 mask 1, dir 1 mask 2), the owners skip1 / skip2 excluded (the query's
   ignore list); main+0xd83ac0 / 0xd83c70 do not use it (their `actors` flag is 0) */
static inline int solid_actors_seg(float ax, float ay, float bx, float by, int mask, const SolidTop *top, int ntop,
                                   const SolidBox *box, int nbox, const SolidSide *side, int nside, int skip1, int skip2) {
    for (int i = 0; i < ntop; i++) { const SolidTop *q = &top[i];
        if (q->id == skip1 || q->id == skip2) continue;
        if (solid_los_poly(ax, ay, bx, by, q->x + q->ox, q->y + q->oy, q->sx0, q->sy, q->sx1, q->sy, 8, mask)) return 1; }
    for (int i = 0; i < nbox; i++) { const SolidBox *q = &box[i];
        if (q->id == skip1 || q->id == skip2) continue;
        if (solid_los_box(ax, ay, bx, by, q->L + 8.0f, q->B, q->L, q->B, q->R, q->T, mask)) return 1; }
    for (int i = 0; i < nside; i++) { const SolidSide *q = &side[i];
        float y0 = q->dir == 0 ? q->fy0 : q->fy1, y1 = q->dir == 0 ? q->fy1 : q->fy0;
        if (q->id == skip1 || q->id == skip2) continue;
        if (solid_los_poly(ax, ay, bx, by, q->x + q->ox, q->y + q->oy, q->fx, y0, q->fx, y1, q->dir == 0 ? 1 : 2, mask)) return 1; }
    return 0;
}
/* the claw's line of sight (main+0xd84ff0): 1 when the segment from A (the item's centre, x, y + 8) to B (the hand)
   meets a static shape or one of the given actors' shapes (pass only registered shapes; skip_id: the candidate's own
   id, whose shapes the query ignores). Tops: one segment, mask 8; boxes: the P-switch boxes (attribute 0x100000; the
   actors' 0x25 boxes have a zero 0x700000 field and are never tested); sides: dir 0 mask 1, dir 1 mask 2. */
static inline int solid_los_blocked(float ax, float ay, float bx, float by, const SolidTop *top, int ntop,
                                    const SolidBox *box, int nbox, const SolidSide *side, int nside, int skip_id) {
    int mask = solid_los_mask(ax, ay, bx, by);
    float lo_x = ax < bx ? ax : bx, hi_x = ax > bx ? ax : bx, lo_y = ay < by ? ay : by, hi_y = ay > by ? ay : by;
    for (int i = 0; i < SOLID_NSTATIC; i++) {
        const SolidStatic *q = &solid_static[i];
        if (solid_static_coin[i]) continue;   /* (the coin blocks: chamber.h ch_coin_los) */
        if (q->R < lo_x - 16.0f || hi_x + 16.0f < q->L || q->T < lo_y - 16.0f || hi_y + 16.0f < q->B) continue;   /* (outside the searched cells) */
        if (q->poly) { if (solid_los_poly(ax, ay, bx, by, q->ox, q->oy, q->x0, q->y0, q->x1, q->y1, q->mask, mask)) return 1; }
        else if (solid_los_box(ax, ay, bx, by, q->L, q->B, q->L, q->B, q->R, q->T, mask)) return 1;
    }
    for (int i = 0; i < ntop; i++) { const SolidTop *q = &top[i];
        if (q->id == skip_id) continue;
        if (solid_los_poly(ax, ay, bx, by, q->x + q->ox, q->y + q->oy, q->sx0, q->sy, q->sx1, q->sy, 8, mask)) return 1; }
    for (int i = 0; i < nbox; i++) { const SolidBox *q = &box[i];
        if (q->id == skip_id) continue;
        if (solid_los_box(ax, ay, bx, by, q->L + 8.0f, q->B, q->L, q->B, q->R, q->T, mask)) return 1; }
    for (int i = 0; i < nside; i++) { const SolidSide *q = &side[i];
        float y0 = q->dir == 0 ? q->fy0 : q->fy1, y1 = q->dir == 0 ? q->fy1 : q->fy0;
        if (q->id == skip_id) continue;
        if (solid_los_poly(ax, ay, bx, by, q->x + q->ox, q->y + q->oy, q->fx, y0, q->fx, y1, q->dir == 0 ? 1 : 2, mask)) return 1; }
    return 0;
}

/* THE VISIT ORDER OF THE ACTORS' SHAPES [G] (read 2026-11-17: main+0xe265e0 re-registers a shape by unlinking it
   from every cell (main+0xe26430) and appending it at the tail of the cells of its bounding box (main+0xe33910); an
   owner does this in its own update, an enemy after its collision query (the hit worker's reading), so a cell's
   list holds the course's tiles first, then the shapes of owners that have not updated yet this frame (in the order
   they registered last frame), then those that have, in this frame's order). For a mover of rank s->upd: owners of a
   higher rank come first (taken in their rank order: last frame's order is not kept), then the lower ranks. Within
   one owner the top comes before the box (seen in the heap dump: a P-switch's top, then its box). A cast meets the
   shapes in the order of the first searched cell (solid_cell_at's order) that holds each, then this list order. */
#define SOLID_MAXCAND 96
typedef struct SolidCand { int cell, key, src, idx; } SolidCand;
static inline int solid_cell_first_c(int dir, const SolidCells *c, int x0, int x1, int y0, int y1) {
    int n = solid_cell_n(dir, c);
#ifdef SOLID_CELL_FIRST_SCAN                              /* the definition: the first cell in solid_cell_at's order inside the rectangle */
    for (int i = 0; i < n; i++) { int cx, cy; solid_cell_at(dir, c, i, &cx, &cy); if (cx >= x0 && cx <= x1 && cy >= y0 && cy <= y1) return i; }
    return n;
#else                                                     /* the same index in closed form (speed only) */
    int ix0 = x0 > c->x0 ? x0 : c->x0, ix1 = x1 < c->x1 ? x1 : c->x1, iy0 = y0 > c->y0 ? y0 : c->y0, iy1 = y1 < c->y1 ? y1 : c->y1;
    if (ix0 > ix1 || iy0 > iy1) return n;
    if (dir < 2) return (dir == 0 ? c->x1 - ix1 : ix0 - c->x0) * (c->y1 - c->y0 + 1) + (iy0 - c->y0);
    return (dir == 2 ? c->y1 - iy1 : iy0 - c->y0) * (c->x1 - c->x0 + 1) + (ix0 - c->x0);
#endif
}
static inline int solid_cell_first(int dir, const SolidCells *c, float L, float B, float R, float T) {
    return solid_cell_first_c(dir, c, solid_cell(L), solid_cell(R), solid_cell(B), solid_cell(T));
}
static inline int solid_reg_key(const SolidSensors *s, int u) { return u > s->upd ? u - (1 << 24) : u; }
/* (acc17) SOLID_PREV_RANK [G]: an owner that has not updated yet in this frame is in the cell lists where its update of
   the LAST frame put it, so among themselves such owners are in last frame's update order (pupd), not this frame's (the
   model used this frame's rank for both; the two differ when the items' order by height changed between the frames).
   Read: main+0xe265e0 / main+0xe26430 (the append at the tail in the owner's update), as SOLID_CAST_ORDER. */
#ifndef SOLID_PREV_RANK
#define SOLID_PREV_RANK 1
#endif
static inline int solid_reg_key2(const SolidSensors *s, int u, int pu) { return u > s->upd ? (SOLID_PREV_RANK ? pu : u) - (1 << 24) : u; }
static inline int solid_owner_upd(const SolidTop *top, int ntop, int id) {
    for (int i = 0; i < ntop; i++) if (top[i].id == id) return top[i].upd;
    return 1 << 22;
}
static inline int solid_owner_key(const SolidSensors *s, const SolidTop *top, int ntop, int id) {
    for (int i = 0; i < ntop; i++) if (top[i].id == id) return solid_reg_key2(s, top[i].upd, top[i].pupd);
    return solid_reg_key(s, 1 << 22);
}
/* (acc17) SOLID_BOX_RANK: a box's place in the cell lists is its own owner's rank (SolidBox.upd). The rank was looked up
   through the owner's top (solid_owner_upd), and a P-switch whose box is on has no top listed, so its box was sorted
   before every other actor's shape whatever its owner's rank. Boxes that are not an item's (the coin blocks after the
   flip, id 9000.., and the note blocks' own boxes, SOLID_NOTE_BOX_ID0..) keep the old key. Seen and dumped:
   11c8421040@11 P-switch 158 at 2,617 (runs/acc17d2_trace): its feet meet P-switch 160's top and P-switch 166's box at
   one height with no feet record the update before; the game's record is on 160 (the lower rank: main+0xe212b0 keeps the
   first visited), the model took 166's box. */
#ifndef SOLID_BOX_RANK
#define SOLID_BOX_RANK 1
#endif
#ifndef SOLID_BOX_RANK_MAXID
#define SOLID_BOX_RANK_MAXID 1000   /* the chamber's items have serials below this; other boxes' ids are higher */
#endif
static inline int solid_box_rank(const SolidTop *top, int ntop, const SolidBox *q) {
    int u = solid_owner_upd(top, ntop, q->id);
    if (SOLID_BOX_RANK && u == (1 << 22) && q->id > 0 && q->id < SOLID_BOX_RANK_MAXID) u = q->upd;
    return u;
}
/* the cell-list key of a box whose rank is ku (solid_box_rank): its own last-frame rank when the rank is its owner's */
static inline int solid_box_key(const SolidSensors *s, const SolidBox *q, int ku) { return solid_reg_key2(s, ku, ku == q->upd ? q->pupd : ku); }
/* speed only: the shapes' grid cells and the boxes' owner ranks, computed once when the shape list is built (the
   same arithmetic as solid_dyn_sort's, moved); used by solid_dyn_sort when the build defines SOLID_HOT 1: whoever builds the list fills SolidTop.hc
   (solid_top_cells), SolidBox.hc (solid_box_cells) and SolidBox.hkupd (solid_owner_upd over the complete top[]). */
#ifndef SOLID_HOT
#define SOLID_HOT 0
#endif
/* (speed round 5) the hot words: four cells as int8 in one word (y biased by SOLID_HC_YB: the chamber's rows 80..127 are
   cells 80..130), SOLID_HC_NONE when one does not fit (then the cells are computed from the floats as the slow path
   does); id and owner rank in one word, -1 when they do not fit (then the fields are read). Exact either way. */
#ifndef SOLID_HC_YB
#define SOLID_HC_YB 128
#endif
#define SOLID_HC_NONE ((int)0x80808080u)
static inline int solid_i8ok(int v) { return v >= -128 && v <= 127; }
static inline int solid_cells_pack8(const int *h4) {
    int a = h4[0], b = h4[1], c = h4[2] - SOLID_HC_YB, d = h4[3] - SOLID_HC_YB;
    if (!solid_i8ok(a) || !solid_i8ok(b) || !solid_i8ok(c) || !solid_i8ok(d)) return SOLID_HC_NONE;
    return (int)(((unsigned)a & 0xffu) | ((unsigned)b & 0xffu) << 8 | ((unsigned)c & 0xffu) << 16 | ((unsigned)d & 0xffu) << 24);
    /* (a real shape has x0 <= x1, so SOLID_HC_NONE (x0 = x1 = -128 and y0 = y1) is still read correctly) */
}
static inline void solid_cells_unpack8(int w, int *h4) {
    h4[0] = (int)(signed char)(w & 0xff); h4[1] = (int)(signed char)(w >> 8 & 0xff);
    h4[2] = (int)(signed char)(w >> 16 & 0xff) + SOLID_HC_YB; h4[3] = (int)(signed char)(w >> 24 & 0xff) + SOLID_HC_YB;
}
static inline int solid_idk_pack(int id, int k) { return (id >= 0 && id <= 0xffff && k >= 0 && k <= 0x7fff) ? (id | k << 16) : -1; }
/* the grid cells a shape is inserted in (main+0xe265e0 / main+0xe2edd0, read 2026-11-15, solid3): from its bounding box
   +0x258.. (L, B, R, T: the union of the shape now and before, checked on P-switch boxes in the dumps), w = (R - L) - 0.01
   (0 if not positive), columns floor((L - e) / 16) .. floor((w + L) / 16) with e = 0.01 when w <= 1e-5, else 0; rows
   the same. So a shape whose top edge is on a cell boundary is not in the cell above it (a P-switch box with T = 1,376
   is in row 85 only: 2000402800 Bob-omb 225 at 2,910, whose right sensor spans rows 86 only, is not stopped by it). */
static inline void solid_reg_cells(float L, float B, float R, float T, int *hc) {
    float w = (R - L) + -0.01f, v = (T - B) + -0.01f, ex, ey;
    if (w <= 0.0f) w = 0.0f;
    if (v <= 0.0f) v = 0.0f;
    ex = 9.99999975e-06f < w ? 0.0f : 0.01f; ey = 9.99999975e-06f < v ? 0.0f : 0.01f;
    hc[0] = solid_cell(L - ex); hc[1] = solid_cell(w + L); hc[2] = solid_cell(B - ey); hc[3] = solid_cell(v + B);
}
static inline void solid_top_cells4(const SolidTop *q, int *hc) {
    float X = q->x + q->ox, Y = q->y + q->oy, PX = q->px + q->pox, PY = q->py + q->poy;
    float l = X + q->sx0, r = X + q->sx1, t = Y + q->sy, b = t - q->margin, pl = PX + q->psx0, pr = PX + q->psx1, pt = PY + q->psy;
    solid_reg_cells(pl < l ? pl : l, pt < b ? pt : b, pr > r ? pr : r, pt > t ? pt : t, hc);
}
static inline void solid_box_cells4(const SolidBox *q, int *hc) {
    solid_reg_cells(q->pL < q->L ? q->pL : q->L, q->pB < q->B ? q->pB : q->B, q->pR > q->R ? q->pR : q->R, q->pT > q->T ? q->pT : q->T, hc);
}
/* a carrier side's cells: the union of its face now, widened by the margin along its inward normal, and its face before,
   not widened (main+0xe2bfe0, read 2026-11-17 (acc14): each current segment's bounds are pushed out by +0x3e0 in the
   sign of its normal, the previous segments' ends (+0x3d8) are taken as they are; solid.md "The grid cells"). The model
   widened the union (SOLID_SIDE_NOWM 0). Seen: 2c321a0010@6 Bob-omb 224 at 2,942: carrier 258's right face at 164 (162.5
   before): its cells are column 10 only, the Bob-omb's left sensor (159.04 .. 159.64) searches column 9: no record, no
   push (the model had 158.5 .. 164, column 9, and pushed it out to 171.9) */
#ifndef SOLID_SIDE_NOWM
#define SOLID_SIDE_NOWM 1
#endif
#define SOLID_SIDE_SPAN(q, X, PXf, m, lo, hi) do { \
    if (SOLID_SIDE_NOWM) { float nl_ = (q)->dir == 0 ? (X) : (X) - (m), nh_ = (q)->dir == 0 ? (X) + (m) : (X); \
        lo = nl_ < (PXf) ? nl_ : (PXf); hi = nh_ > (PXf) ? nh_ : (PXf); } \
    else { lo = (X) < (PXf) ? (X) : (PXf); hi = (X) > (PXf) ? (X) : (PXf); if ((q)->dir == 0) hi = hi + (m); else lo = lo - (m); } } while (0)
static inline void solid_side_cells4(const SolidSide *q, int *hc) {
    float X = (q->x + q->ox) + q->fx, PXf = (q->px + q->pox) + q->pfx, m = q->margin;
    float lo, hi;
    float b = (q->y + q->oy) + q->fy0, t = (q->y + q->oy) + q->fy1, pb = (q->py + q->poy) + q->pfy0, pt = (q->py + q->poy) + q->pfy1;
    SOLID_SIDE_SPAN(q, X, PXf, m, lo, hi);
    solid_reg_cells(lo, pb < b ? pb : b, hi, pt > t ? pt : t, hc);
}
static inline int solid_cells_meet(const int *h4, const SolidCells *c) {
    return h4[0] <= c->x1 && c->x0 <= h4[1] && h4[2] <= c->y1 && c->y0 <= h4[3];
}
static inline void solid_top_cells(const SolidTop *q, int *hc) { int h4[4]; solid_top_cells4(q, h4); hc[0] = solid_cells_pack8(h4); hc[1] = solid_idk_pack(q->id, q->upd); }
static inline void solid_box_cells(const SolidBox *q, int *hc) { int h4[4]; solid_box_cells4(q, h4); hc[0] = solid_cells_pack8(h4); hc[1] = -1; }
static inline void solid_box_hot4(const SolidBox *b, int *h4) { if (b->hc[0] != SOLID_HC_NONE) solid_cells_unpack8(b->hc[0], h4); else solid_box_cells4(b, h4); }
static inline void solid_box_kupd(SolidBox *b, int ku) { b->hkupd = ku; b->hc[1] = solid_idk_pack(b->id, ku); }
/* speed only (SOLID_SKIP_SELF 1): a mover never meets its own shapes, so the caller may pass a list that holds them
   (chamber.h's one list per frame); every loop of the query over top[], box[], side[] skips the shapes whose id is
   the mover's (self_id, when nonzero). Without the switch the lists must not hold them (as before). */
#ifndef SOLID_SKIP_SELF
#define SOLID_SKIP_SELF 0
#endif
#define SOLID_SELF(s, q) (SOLID_SKIP_SELF && (s)->self_id && (q)->id == (s)->self_id)
/* the candidates in visiting order, as src << 8 | idx in ord[] (src 1 SolidTop, 2 SolidBox, 3 SolidSide). Fast path
   (speed only): each candidate one 64-bit key cell << 40 | (key ^ 2^31) << 8 | src << 6 | idx, whose order is the
   stable (cell, key) order of the slow path (insertion order = (src, idx) order); the slow path is the original. */
#ifndef SOLID_BOX_CELLS
#define SOLID_BOX_CELLS 1   /* boxes outside the feet's and the head's searched cells are not tested (solid3) */
#endif
#define SOLID_CK(cell, key, src, idx) (((unsigned long long)(unsigned)(cell) << 40) | ((unsigned long long)((unsigned)(key) ^ 0x80000000u) << 8) | (unsigned long long)((src) << 6 | (idx)))
static inline int solid_dyn_sort(int dir, const SolidCells *cl, const SolidSensors *s, const SolidTop *top, int ntop,
                                 const SolidBox *box, int nbox, const SolidSide *side, int nside, unsigned short *ord) {
    int n = 0, ncell = solid_cell_n(dir, cl);
    int fast = ncell >= 0 && ncell < (1 << 23) && ntop <= 64 && nbox <= 64 && nside <= 64;   /* (the cells compare exactly: no range condition) */
    if (fast) {
        unsigned long long ck[SOLID_MAXCAND];
#if SOLID_HOT
        /* (speed round 5) two hot words a shape (hc), loaded four shapes at a time before any is used */
        if (dir == 3) for (int i0 = 0; i0 < ntop; i0 += 4) {
            int w0[4], w1[4];
            for (int k = 0; k < 4; k++) if (i0 + k < ntop) { w0[k] = top[i0 + k].hc[0]; w1[k] = top[i0 + k].hc[1]; }
            for (int k = 0; k < 4 && i0 + k < ntop && n < SOLID_MAXCAND; k++) {
                const SolidTop *q = &top[i0 + k]; int c, h4[4], id, up;
                if (w1[k] >= 0) { id = w1[k] & 0xffff; up = w1[k] >> 16; } else { id = q->id; up = q->upd; }
                if (SOLID_SKIP_SELF && s->self_id && id == s->self_id) continue;
                if (w0[k] != SOLID_HC_NONE) solid_cells_unpack8(w0[k], h4); else solid_top_cells4(q, h4);
                c = solid_cell_first_c(dir, cl, h4[0], h4[1], h4[2], h4[3]);
                if (c >= ncell) continue;                     /* not in the searched cells: never tested (solid_top_in_cells) */
                ck[n++] = SOLID_CK(c, solid_reg_key2(s, up, up > s->upd ? q->pupd : up) * 4, 1, i0 + k);
            }
        }
        for (int i0 = 0; i0 < nbox; i0 += 4) {
            int w0[4], w1[4];
            for (int k = 0; k < 4; k++) if (i0 + k < nbox) { w0[k] = box[i0 + k].hc[0]; w1[k] = box[i0 + k].hc[1]; }
            for (int k = 0; k < 4 && i0 + k < nbox && n < SOLID_MAXCAND; k++) {
                const SolidBox *q = &box[i0 + k]; int c, h4[4], id, ku;
                if (w1[k] >= 0) { id = w1[k] & 0xffff; ku = w1[k] >> 16; } else { id = q->id; ku = q->hkupd; }
                if (SOLID_SKIP_SELF && s->self_id && id == s->self_id) continue;
                if (w0[k] != SOLID_HC_NONE) solid_cells_unpack8(w0[k], h4); else solid_box_cells4(q, h4);
                c = solid_cell_first_c(dir, cl, h4[0], h4[1], h4[2], h4[3]);
                if (SOLID_BOX_CELLS && c >= ncell) continue;  /* not in the searched cells: never tested (solid3) */
                ck[n++] = SOLID_CK(c, (ku > s->upd ? solid_box_key(s, q, ku) : ku) * 4 + 1, 2, i0 + k);
            }
        }
#else
        if (dir == 3) for (int i = 0; i < ntop && n < SOLID_MAXCAND; i++) {
            const SolidTop *q = &top[i]; int c, h4[4];
            if (SOLID_SELF(s, q)) continue;
            solid_top_cells4(q, h4);
            c = solid_cell_first_c(dir, cl, h4[0], h4[1], h4[2], h4[3]);
            if (c >= ncell) continue;                     /* not in the searched cells: never tested (solid_top_in_cells) */
            ck[n++] = SOLID_CK(c, solid_reg_key2(s, q->upd, q->pupd) * 4, 1, i);
        }
        for (int i = 0; i < nbox && n < SOLID_MAXCAND; i++) {
            const SolidBox *q = &box[i]; int c, ku, h4[4];
            if (SOLID_SELF(s, q)) continue;
            solid_box_cells4(q, h4); ku = solid_box_rank(top, ntop, q);
            c = solid_cell_first_c(dir, cl, h4[0], h4[1], h4[2], h4[3]);
            if (SOLID_BOX_CELLS && c >= ncell) continue;  /* not in the searched cells: never tested (solid3) */
            ck[n++] = SOLID_CK(c, solid_box_key(s, q, ku) * 4 + 1, 2, i);
        }
#endif
        for (int i = 0; i < nside && n < SOLID_MAXCAND; i++) {
            const SolidSide *q = &side[i];
            if (SOLID_SELF(s, q)) continue;
            float X = (q->x + q->ox) + q->fx, PXf = (q->px + q->pox) + q->pfx, m = q->margin;
            float lo, hi;
            float b = (q->y + q->oy) + q->fy0, t = (q->y + q->oy) + q->fy1, pb = (q->py + q->poy) + q->pfy0, pt = (q->py + q->poy) + q->pfy1;
            SOLID_SIDE_SPAN(q, X, PXf, m, lo, hi);
            int c = solid_cell_first(dir, cl, lo, pb < b ? pb : b, hi, pt > t ? pt : t);
            ck[n++] = SOLID_CK(c, solid_owner_key(s, top, ntop, q->id) * 4 + 2, 3, i);
        }
        for (int i = 1; i < n; i++) { unsigned long long v = ck[i]; int j = i - 1; while (j >= 0 && ck[j] > v) { ck[j + 1] = ck[j]; j--; } ck[j + 1] = v; }
        for (int i = 0; i < n; i++) ord[i] = (unsigned short)((ck[i] >> 6 & 3u) << 8 | (ck[i] & 63u));
        return n;
    }
    {
    SolidCand cand[SOLID_MAXCAND];
    if (dir == 3) for (int i = 0; i < ntop && n < SOLID_MAXCAND; i++) {
        const SolidTop *q = &top[i]; int c, hc[4];
        if (SOLID_SELF(s, q)) continue;
        solid_top_cells4(q, hc); c = solid_cell_first_c(dir, cl, hc[0], hc[1], hc[2], hc[3]);
        if (c >= ncell) continue;
        cand[n].cell = c; cand[n].key = solid_reg_key2(s, q->upd, q->pupd) * 4; cand[n].src = 1; cand[n].idx = i; n++;
    }
    for (int i = 0; i < nbox && n < SOLID_MAXCAND; i++) {
        const SolidBox *q = &box[i]; int c, ku, hc[4];
        if (SOLID_SELF(s, q)) continue;
        solid_box_cells4(q, hc); c = solid_cell_first_c(dir, cl, hc[0], hc[1], hc[2], hc[3]); ku = solid_box_rank(top, ntop, q);
        if (SOLID_BOX_CELLS && c >= ncell) continue;
        cand[n].cell = c; cand[n].key = solid_box_key(s, q, ku) * 4 + 1; cand[n].src = 2; cand[n].idx = i; n++;
    }
    for (int i = 0; i < nside && n < SOLID_MAXCAND; i++) {
        const SolidSide *q = &side[i];
        if (SOLID_SELF(s, q)) continue;
        float X = (q->x + q->ox) + q->fx, PXf = (q->px + q->pox) + q->pfx, m = q->margin;
        float lo, hi;
        float b = (q->y + q->oy) + q->fy0, t = (q->y + q->oy) + q->fy1, pb = (q->py + q->poy) + q->pfy0, pt = (q->py + q->poy) + q->pfy1;
        SOLID_SIDE_SPAN(q, X, PXf, m, lo, hi);
        int c = solid_cell_first(dir, cl, lo, pb < b ? pb : b, hi, pt > t ? pt : t);
        cand[n].cell = c; cand[n].key = solid_owner_key(s, top, ntop, q->id) * 4 + 2; cand[n].src = 3; cand[n].idx = i; n++;
    }
    for (int i = 1; i < n; i++) {                      /* insertion sort by (cell, key): stable */
        SolidCand v = cand[i]; int j = i - 1;
        while (j >= 0 && (cand[j].cell > v.cell || (cand[j].cell == v.cell && cand[j].key > v.key))) { cand[j + 1] = cand[j]; j--; }
        cand[j + 1] = v;
    }
    for (int i = 0; i < n; i++) ord[i] = (unsigned short)(cand[i].src << 8 | cand[i].idx);
    }
    return n;
}

static inline int solid_box_stale_drop(const SolidBox *b, const SolidTop *top, int ntop, const SolidSensors *s, int dir, float yc, float py);
static inline int solid_top_stale_drop(const SolidTop *t, const SolidSensors *s, float yc, float py);
/* the feet cast of solid_query (static shapes + actors' shapes); returns 1 and moves *py_ to the ground on a hit */
/* (acc17) SOLID_GNOTE [G, read: main+0x1079e20 step 3 (bob.md): +0x658 bit 3 = (the ground's kind, collision object +0x1044,
   == 0x1b)]: the model always cleared the bit ("never on the chamber's floor": the floor polyline wins every record it
   shares with a note tile). But the feet's chosen record IS of kind 0x1b when it is on a note block's own box while the
   block's actor is out (SOLID_NOTE_BOX, acc14) or a pushed-through record on a note tile's box: then bit 3 is set, and
   with it the move's "held on a note block" fall (vy = min(vy, 0) - 0.1875) runs and SideBound's landing rule
   ((+0x658 & 0xd) == 1: speed * 0.8) does not. Seen and dumped: 379fe80002@88 coin 604 at 4,830 / 4,831 (runs/acc17d14_trace:
   +0x658 0x10b on the block's box, 9 on the next tile's box with a pushed-through record; the model had 0x103 / 1). */
#ifndef SOLID_GNOTE
#define SOLID_GNOTE 1
#endif
/* (acc17) SOLID_NBOX_TOUCH [G, read (solid.md "Which note blocks a landing touches": main+0xe2e770's tail registers every
   box the final feet cast hits in the core's touch list, kept or not; main+0xe24630 calls the callbacks at the sweep's
   end)]: the same for a note block's own box while its actor is out: the model touched it only when it was the CHOSEN
   feet record. Dumped: 379fe80002@88 coin 604 at 4,831 (runs/acc17d14_trace): feet records in slot 3 (block 6's box) and
   slot 5 (the next tile's box, pushed through, chosen); the coin stays block 6's rider (no launch by the block's pass at
   4,832; the model launched it there). */
#ifndef SOLID_NBOX_TOUCH
#define SOLID_NBOX_TOUCH 1
#endif
#ifndef SOLID_GROW_TILE
#define SOLID_GROW_TILE 1
#endif
/* (acc17) the feet cast in two halves: solid_feet_scan fills the slots' records and chooses (main+0xe1cd80 up to its
   choice), solid_feet_take writes the chosen record's result; between them the caller may run solid_opp_pass.
   solid_feet_cast = both, as before. */
SOLID_NOINL_CAST static inline void solid_feet_scan(const SolidTiles *T, const SolidTop *top, int ntop, const SolidBox *box, int nbox,
                                  int ground_last, int feet_last, const SolidSensors *s, float px, float py,
                                  float x, float y, SolidHit *h, int allow_pt, SolidSlotSet *F) {
    h->fslot = 0; h->fprop = 0; h->gpt = 0; h->gstat1 = 0; h->gnote = 0;
    F->nbt = 0;
    {
        SolidRec *srec = F->r; float sd2[7]; int sc = -1; unsigned vm = 0;
        {
            /* the static shapes (the game's grid): main+0xe1cd80's feet rectangle x + a - 0.001 .. x + b now, y from
               min(y, py) + c - (b - a) / 2 to max(y, py) + c + 8 */
            SolidCells cl;
            cl.x0 = solid_cell((x - s->foot_w) + -0.001f); cl.x1 = solid_cell(x + s->foot_w);
            cl.y0 = solid_cell((y < py ? y : py) - s->foot_w); cl.y1 = solid_cell((y > py ? y : py) + 8.0f);
            /* the floor polylines' margin (main+0xe2b3c0 case 3): allowed when the feet touched nothing at the last
               update or the shape was the chosen feet record then (SolidSensors.gstat1; 0 = not known: any static) */
            int mok = !(feet_last & 1) ? 1 : s->gstat1 > 0 ? 2 + (s->gstat1 - 1) : (ground_last < 0 ? 1 : 0);
            solid_static_cast(SOLID_BLK(T), SOLID_NOUT(T), 3, &cl, s, s->foot_w, s->half_w, px, py - (-1.0f * 0.02f), x + 0.0f, y + 0.0f,
                              mok, 0, 0.0f, 0.0f, 0.0f, 0.0f, srec, sd2, &vm);
        }
        /* actors' shapes (the game's tests), offered to their slots in the order main+0xe1cd80 / main+0xe218d0 visit
           them (solid_dyn_sort: the first searched cell holding the shape, then the cell list's order), with
           main+0xe212b0's rule for equal distances (solid_prefer; last_owner = the owner stood on last update) */
        {
            float Sx = px, Sy = py - (-1.0f * 0.02f), Ex = x + 0.0f, Ey = y + 0.0f;
            int last_owner = ground_last >= 1000 ? box[ground_last - 1000].id : ground_last >= 0 ? top[ground_last].id : s->last_owner;
            SolidCells cl; unsigned short cand[SOLID_MAXCAND]; int nc;
            cl.x0 = solid_cell((x - s->foot_w) + -0.001f); cl.x1 = solid_cell(x + s->foot_w);
            cl.y0 = solid_cell((y < py ? y : py) - s->foot_w); cl.y1 = solid_cell((y > py ? y : py) + 8.0f);
            nc = solid_dyn_sort(3, &cl, s, top, ntop, box, nbox, 0, 0, cand);
            for (int c = 0; c < nc; c++) {
                float hx, hy; int i = cand[c] & 0xff, k; SolidRec r;
                if ((cand[c] >> 8) == 1) {
                    if (s->self_id && top[i].owner_on == s->self_id) continue;
                    /* feet_last bit 0: the feet touched anything at the last update; bit 8 (SOLID_NOMARGIN_SPRING): the
                       sensor's flags (core+0x3b8 bit 31) refuse the margin on a spring's top (kind '$'): springs */
                    if (!solid_top_feet(&top[i], s, Sx, Sy, Ex, Ey, ((i == ground_last) || !(feet_last & 1)) && !((feet_last & SOLID_NOMARGIN_SPRING) && top[i].kind == 0x24), &hx, &hy)) continue;
                    h->crush |= solid_crush_bit(top[i].crush, 3, top[i].odx, top[i].ody);
                    if (!allow_pt && i < 64) h->ftop |= (uint64_t)1 << i;   /* not in the first vertical pass */
                    if (i < 64) h->ftop_any |= (uint64_t)1 << i;            /* (speed only: solid_feet_m) */
                    if (solid_top_stale_drop(&top[i], s, y, py)) continue;   /* (touched, no record: main+0xe2b3c0's end) */
                    r.v = 1; r.prop = 1; r.nm = 1; r.att = (uint32_t)top[i].kind; r.hx = hx; r.hy = hy; r.slot = 2; r.owner = top[i].id; r.src = 1; r.idx = i; r.k = 1;
                } else {
                    /* main+0xe321c0 -> +0xa8 (main+0xe32260, x widened by half the feet's width): core+0x20 = 0 here */
                    if (s->self_id && box[i].owner_on == s->self_id) continue;
                    k = solid_box_ray2_w(&box[i], 3, s->foot_w, s->half_w, Sx, Sy, Ex, Ey, &hx, &hy);
                    if (k == 0) continue;
                    if (solid_box_stale_drop(&box[i], top, ntop, s, 3, y, py)) continue;
                    h->crush |= solid_crush_bit(box[i].crush, 3, box[i].odx, box[i].ody);
                    { int ntx = solid_note_box_tile(box[i].id); if (ntx >= 0) F->nbt |= 1u << ntx; }   /* (acc17) SOLID_NBOX_TOUCH */
                    solid_rec_box(&r, k, hx, hy, solid_box_att(&box[i]), solid_box_slot(&box[i]), box[i].id, 2, i);   /* (acc14: a note block's box: slot 3) */
                }
                solid_offer(srec, sd2, &vm, &r, Ex, Ey, last_owner);
            }
            (void)allow_pt;
            sc = solid_choose(srec, vm, 0.0f, 0.0f, SOLID_RX(s, x), SOLID_RY(s, y), last_owner);
            F->vm = vm; F->c = sc; F->lo = last_owner;
        }
    }
}
static inline int solid_feet_take(const SolidTiles *T, const SolidTop *top, const SolidBox *box, const SolidSensors *s, float px, float py,
                                  float x, float *y_, SolidHit *h, const SolidSlotSet *F) {
    float y = *y_; int ret = 0;
    h->nbtouch = F->nbt;
    {
        float best = -3.0e38f, bhx = 0.0f; int bi = -1, brow = 0, found = 0, bk = 1;
        int tl = (int)floorf((x - s->foot_w) * 0.0625f), tr = (int)floorf((x + s->foot_w) * 0.0625f);
        const SolidRec *srec = F->r; int sc = F->c;
        {
            if (sc >= 0) {
                found = 1; best = srec[sc].hy; bhx = srec[sc].hx; bk = srec[sc].k;
                if (srec[sc].src == 1) bi = srec[sc].idx;
                else if (srec[sc].src == 2) bi = 1000 + srec[sc].idx;
                else { bi = -1; brow = (int)floorf(best * 0.0625f) - 1;
                    /* (acc17) SOLID_GROW_TILE: a record on a tile's box that is not on its top face (the feet inside it, or
                       pushed through: the place is not the top) still names that tile: its row is the box's own. The note
                       blocks touched are looked up in ground_row (main+0xe2e770 registers the box the cast hit). Dumped:
                       379fe80002@88 coin 604 at 4,831 (runs/acc17d14_trace): the chosen feet record is pushed through on note
                       tile 5's box (hit 1,342.6); the block is made in that update (its own box takes the coin's feet record
                       on 4,832); the model looked in row 82 and made it one update late. */
                    if (SOLID_GROW_TILE && srec[sc].src == 0 && !solid_static[srec[sc].idx].poly) brow = (int)floorf(solid_static[srec[sc].idx].B * 0.0625f); }
            }
        }
        if (found) {
            float dy = best - y; y = dy + y; h->flags |= SOLID_GROUND; ret = 1; h->gx = bhx; h->gy = best;
            h->gnote = ((srec[sc].att & 0xffu) == 0x1bu);
            h->fslot = srec[sc].slot; h->fprop = srec[sc].prop; h->gpt = bi >= 1000 && bk == 3;
            if (bi >= 1000) { h->flags |= SOLID_ON_BOX; h->ground_box = bi - 1000; SOLID_NOTE_HIT(3, box[bi - 1000].id, box[bi - 1000].odx, box[bi - 1000].ody); }
            else if (bi >= 0) { h->flags |= SOLID_ON_TOP; h->ground_top = bi; SOLID_NOTE_HIT(3, top[bi].id, top[bi].odx, top[bi].ody); }
            else {
                /* (acc8) the note blocks touched: every note-block box (static, 0x0810001b) the feet cast hits registers in
                   the core's touch list (main+0xe2e770 -> main+0xe26fa0; its feet callback +0x378 is the block's contact
                   handler, called at the sweep's end by main+0xe24630), chosen or not. The box test (main+0xe32260 case
                   3, solid_box_ray2_w) widens the box by the feet's half width with inclusive ends, so with x - foot_w
                   exactly on a tile edge the tile to the left is hit too (2040860110 item 124 at 2,954: x 196, the game
                   sets off tiles 11 and 12). floor() of the right end already includes a box starting there. */
                int t0 = tl;
                if (solid_tile(T, tl - 1, brow) == SOLID_T_NOTE) {
                    SolidBox nb; float hx, hy;
                    nb.L = (float)((tl - 1) * 16); nb.R = nb.L + 16.0f; nb.B = (float)(brow * 16); nb.T = nb.B + 16.0f;
                    nb.pL = nb.L; nb.pB = nb.B; nb.pR = nb.R; nb.pT = nb.T; nb.id = 0; nb.crush = 0; nb.odx = nb.ody = 0.0f; nb.owner_on = 0; nb.upd = 0; nb.pupd = 0; nb.hdec = 0;
                    if (solid_box_ray2_w(&nb, 3, s->foot_w, s->half_w, px, py - (-1.0f * 0.02f), x + 0.0f, y_[0] + 0.0f, &hx, &hy)) t0 = tl - 1;
                }
                h->ground_row = brow; h->ground_tl = t0; h->ground_tr = tr; SOLID_NOTE_HIT(3, 0, 0.0f, 0.0f); h->gstat1 = 1 + srec[sc].idx;
            }
        }
    }
    *y_ = y; return ret;
}
SOLID_NOINL_CAST static inline int solid_feet_cast(const SolidTiles *T, const SolidTop *top, int ntop, const SolidBox *box, int nbox,
                                  int ground_last, int feet_last, const SolidSensors *s, float px, float py,
                                  float x, float *y_, SolidHit *h, int allow_pt) {
    SolidSlotSet F;
    solid_feet_scan(T, top, ntop, box, nbox, ground_last, feet_last, s, px, py, x, *y_, h, allow_pt, &F);
    return solid_feet_take(T, top, box, s, px, py, x, y_, h, &F);
}

typedef struct SolidSideRes { int fnd, tch, own, sl, prp, side_id, src, idx; float pos, odx, ody; } SolidSideRes;   /* src/idx: the record's shape (0 static, 2 SolidBox, 3 SolidSide; -1 none) */

/* SOLID_VERT_PORT 1 (2026-11-15, solid2; read main+0xe19390 l. 650-680 / 832-907, main+0xe1de50 in full, main+0xe1cd80's
   result bit, main+0x1079e20's +0x658 writer): the vertical sequence as the game runs it. Feet and head are both cast
   at the place y0 (core+0x308); main+0xe1de50 makes one move dy from the two chosen records (only records with +3);
   y = dy + y0; if dy > 0 the head is cast again at y, if dy < 0 the feet, and main+0xe1de50 runs once more (dy again
   from y0). The ceiling flag (+0x658 0x1000000 = core+0x2b8 & 0x402000) is the head cast's result bit 13, set by
   main+0xe1cd80 whenever that cast wrote ANY record (pushed through or not) and cleared at the start of each head cast,
   so it is the LAST head cast's; or bit 22 (the squeeze, sq). 0x2000000 (core+0x2b8 bit 16) is set only for a chosen
   head record with +3 whose owner is a live actor (a box or an owned static shape: the one-way pieces). */
#ifndef SOLID_VERT_PORT
#define SOLID_VERT_PORT 1
#endif
/* main+0xe21f70 for a head or feet sensor on an actor's box whose owner has not updated yet in this frame (2026-11-15,
   solid2; read main+0xe245d0 / 0xe2e260 / 0xe2eb10 / 0xe318c0 / 0xe2c390): at the start of each frame the collision
   system's shape pass sets every listed shape's +0x2e0 to 0 (then 2); bit 2 is set again only when the shape's centroid
   is computed, which its owner's update does when it places the shape. While bit 2 is clear, e21f70 compares the
   shape's vertical step (owner place + offset + centroid, now minus before) with the sensor's (core+0x2a0 minus
   +0x2a8, plus the sensor's c now minus before: 0 here) and drops the record ("test, record nothing") when the shape
   moved up relative to a head (> 1e-5) or down relative to feet (< -1e-5). Boxes here: local y from 0, centroid y 8. */
#ifndef SOLID_STALE_BOX
#define SOLID_STALE_BOX 1   /* every caller sets SolidBox.upd (solid.md "solid2 round", Wanted (a)) */
#endif
static inline int solid_box_stale_drop(const SolidBox *b, const SolidTop *top, int ntop, const SolidSensors *s, int dir, float yc, float py) {
    (void)top; (void)ntop;
    if (!SOLID_STALE_BOX || b->upd < s->upd) return 0;   /* placed earlier this frame: bit 2 set */
    {
        float f = ((b->B + 0.0f) + 8.0f) - ((b->pB + 0.0f) + 8.0f), a = (yc - py) + 0.0f;
        f = f - a;
        return (9.99999975e-06f < f || f < -9.99999975e-06f) && ((dir == 3 && f < 0.0f) || (dir == 2 && 0.0f < f));
    }
}
/* the same rule for an actor's top (main+0xe2b3c0 calls main+0xe21f70 with param 4 = 1 after its cross tests, as
   main+0xe2e770 does for boxes; a polyline's +0x2e0 bit 2 comes back when main+0xe2c390 computes its centroid, in its
   owner's update; read 2026-11-15, solid3): the top's step is (owner place + offset + centroid y), now minus before;
   only feet meet tops here. The record is dropped (the shape is still touched). */
#ifndef SOLID_STALE_TOP
#define SOLID_STALE_TOP 1
#endif
static inline int solid_top_stale_drop(const SolidTop *t, const SolidSensors *s, float yc, float py) {
    if (!SOLID_STALE_TOP || t->upd < s->upd) return 0;
    {
        float f = ((t->y + t->oy) + t->sy) - ((t->py + t->poy) + t->psy), a = (yc - py) + 0.0f;
        f = f - a;
        return (9.99999975e-06f < f || f < -9.99999975e-06f) && f < 0.0f;
    }
}
/* main+0xe1de50 l. 261 (read): feet and head records in equal slots, the head record's owner's core +0x2ba bit 7 (its
   last query's bit 23, SolidBox.hdec) gives the head the move. Settles 0420788901 P-switch 162 at 3,160 (exact to the
   end); measured with it: 93.7 / 90.7 / 89.5 (one 6-10 trial, 0003021201, flips after an earlier difference at 3,397
   that w4 has too). Off until callers set SolidBox.hdec (Wanted (b)). */
#ifndef SOLID_HDEC_RESOLVE
#define SOLID_HDEC_RESOLVE 1   /* acc9: on (callers set SolidBox.hdec; 0420381901 P-switch 162 at 3,895 needs it) */
#endif
/* (acc17) SOLID_CAST_ORDER [G]: the head cast and the side casts meet the actors' boxes in the game's visiting order, as the
   feet cast already did (solid_dyn_sort): main+0xe1cd80 walks the cells of the sensor's rectangle (solid_cell_at's order)
   and main+0xe218d0 each cell's list from its head; a shape is unlinked and appended at the tail of its cells each time
   its owner places it (main+0xe265e0 -> main+0xe26430, read), so a cell's list holds the owners that have not updated
   yet in this frame first and then those that have, in update order (solid_reg_key on the owner's rank). The model took
   them in the order of its own list (the items' index), which decides main+0xe212b0's ties (the first visited stays
   unless the later one's owner owned last update's record). With this order the game's tolerance can be used
   (SOLID_TIE_EXACT 0). Only the boxes that hit are sorted: by the first searched cell that holds the box, then the rank. */
#ifndef SOLID_CAST_ORDER
#define SOLID_CAST_ORDER 1
#endif
#define SOLID_MAXHITC 48
static inline int solid_box_rank1(const SolidBox *q) { return (q->id > 0 && q->id < SOLID_BOX_RANK_MAXID) ? q->upd : (1 << 22); }
static inline void solid_hit_order(int n, short *ci, signed char *ck, float *cx, int *cc, int *cr) {
    for (int a = 1; a < n; a++) {                         /* insertion sort by (cell, rank key): stable */
        short vi = ci[a]; signed char vk = ck[a]; float vx = cx[a]; int vc = cc[a], vr = cr[a]; int j = a - 1;
        while (j >= 0 && (cc[j] > vc || (cc[j] == vc && cr[j] > vr))) { ci[j + 1] = ci[j]; ck[j + 1] = ck[j]; cx[j + 1] = cx[j]; cc[j + 1] = cc[j]; cr[j + 1] = cr[j]; j--; }
        ci[j + 1] = vi; ck[j + 1] = vk; cx[j + 1] = vx; cc[j + 1] = vc; cr[j + 1] = vr;
    }
}
/* (acc16) THE HEAD CAST'S TIE BETWEEN TWO ACTORS' BOXES [G]: within the head's slot 2 the record farther from E wins
   (main+0xe218d0 -> main+0xe212b0, read: solid_prefer); at an equal squared distance (within 1.1920929e-07; e.g. two
   pushed-through records, both 8 below E) the old record stays unless the new shape's owner was the owner of last
   update's chosen head record (core+0xa08.., the same rule as the feet's last_owner; boxes all have kind 0 and slot 2, so
   the priority step never decides). The model kept the first box in its list. Seen: 0d57b00022@100 spring 229 at 3,588
   (stuck at 3,587 with its head record on P-switch 164: dump acc16d8, spring core at actor +0x2960): its head E inside
   164's and 168's boxes, both 9.3+ px deep; the model took 168 (whose bit 23 then gave the head the move: -8), the game
   164 (bit 23 clear: the feet's +8, then the head recast meets the one-way ceiling: 1,555.5). */
/* SOLID_TIE_EXACT 1: the last-owner rule only for records at exactly the same place; a nearer one by less than the
   tolerance still loses to the farther (the model's older rule). The game's tolerance (1.1920929e-07 on the squared
   distance) with its cell-list order is not reachable: the order of actors' shapes in a grid cell is not read, and with
   the tolerance and the model's list order 27ebec0001@88 (P-switch 160 at 3,541: 181's face 7.7e-6 past 170's) and
   1f3db90800@88 break. NOT THE GAME'S RULE in that corner (measured: tolerance 0 better on the fresh sets). */
#ifndef SOLID_TIE_EXACT
#define SOLID_TIE_EXACT 0   /* (acc17) 0: the game's tolerance, now that the casts meet the boxes in the game's order (SOLID_CAST_ORDER); 27ebec0001@88 and 1f3db90800@88 hold with it */
#endif
#ifndef SOLID_HEAD_TIE
#define SOLID_HEAD_TIE 1
#endif
static inline int solid_head_take(float hy, float best, float Ey, int found, int newid, int head_last) {
    float dn, dold, d;
    if (!found) return 1;
    dn = (hy - Ey) * (hy - Ey); dold = (best - Ey) * (best - Ey);
    if (SOLID_TIE_EXACT) { if (hy < best) return 1; if (hy != best) return 0; return head_last > 0 && head_last == newid; }
    if (!(dn <= dold)) return 1;
    d = dn - dold;
    if (1.1920929e-07f < d || d < -1.1920929e-07f) return 0;
    return head_last > 0 && head_last == newid;
}
typedef struct SolidHeadRes { int found, hk, hb, hsl; float best; } SolidHeadRes;   /* best: hit y; hk 1 proper, 2 inside, 3 pushed through; hb box index, -1 static tile, -2 static owned; hsl slot */
/* (acc17) the head's result from its chosen slot's record */
static inline void solid_head_from_set(const SolidSlotSet *Hs, SolidHeadRes *H) {
    H->found = 0; H->best = 3.0e38f; H->hk = 1; H->hb = -1; H->hsl = 5;
    if (Hs->c >= 0) { const SolidRec *r = &Hs->r[Hs->c]; H->found = 1; H->best = r->hy;
        if (r->src == 2) { H->hk = r->k; H->hb = r->idx; H->hsl = 5; }
        else { H->hk = r->prop ? 1 : 2; H->hb = r->owner ? -2 : -1; H->hsl = r->slot; } }
}
static inline int solid_head_cast(const SolidTiles *T, const SolidTop *top, int ntop, const SolidBox *box, int nbox, const SolidSensors *s, float px, float py,
                                  float x, float yc, SolidHit *h, SolidHeadRes *H, SolidSlotSet *Hs) {
    float best = 3.0e38f; int found = 0, hb = -1, hk = 1, hsl = 5;
    (void)T;
    {
        float Sx = px, Sy = (py + s->head) - (1.0f * 0.02f), Ex = x, Ey = yc + s->head;
        SolidCells hcl; float hw0 = solid_head_hw(s);
        hcl.x0 = solid_cell((x - hw0) + -0.001f); hcl.x1 = solid_cell(x + hw0);
        hcl.y0 = solid_cell(((yc < py ? yc : py) + s->head) + -8.0f); hcl.y1 = solid_cell(((yc > py ? yc : py) + s->head) + hw0);
        short hci[SOLID_MAXHITC]; signed char hck[SOLID_MAXHITC]; float hcx[SOLID_MAXHITC]; int hcc[SOLID_MAXHITC], hcr[SOLID_MAXHITC]; int hcn = 0;   /* (acc17) SOLID_CAST_ORDER */
        for (int i = 0; i < nbox; i++) {
            float hx, hy; int k; int h4[4];
            if (SOLID_SELF(s, &box[i])) continue;
            if (s->self_id && box[i].owner_on == s->self_id) continue;
            if (SOLID_BOX_CELLS || SOLID_CAST_ORDER) {
#if SOLID_HOT
                solid_box_hot4(&box[i], h4);
#else
                solid_box_cells4(&box[i], h4);
#endif
                if (SOLID_BOX_CELLS && !solid_cells_meet(h4, &hcl)) continue;
            }
            if (solid_head_hw(s) == 0.0f) k = solid_box_ray(&box[i], 2, Sx, Sy, Ex, Ey, &hx, &hy);
            else k = solid_box_ray2_w(&box[i], 2, solid_head_hw(s), s->half_w, Sx, Sy, Ex, Ey, &hx, &hy);
            if (k == 0 || (k == 3 && !SOLID_HEAD_PT)) continue;
            if (solid_box_stale_drop(&box[i], top, ntop, s, 2, yc, py)) continue;
            if (hcn < SOLID_MAXHITC) { hci[hcn] = (short)i; hck[hcn] = (signed char)k; hcx[hcn] = hy;
                if (SOLID_CAST_ORDER) { hcc[hcn] = solid_cell_first_c(2, &hcl, h4[0], h4[1], h4[2], h4[3]); hcr[hcn] = solid_box_key(s, &box[i], solid_box_rank1(&box[i])); }
                hcn++; }
        }
        if (SOLID_CAST_ORDER && hcn > 1) solid_hit_order(hcn, hci, hck, hcx, hcc, hcr);
        for (int c = 0; c < hcn; c++) {
            int i = hci[c], k = hck[c]; float hy = hcx[c];
            h->crush |= solid_crush_bit(box[i].crush, 2, box[i].odx, box[i].ody);
            if (SOLID_HEAD_TIE ? solid_head_take(hy, best, Ey, found, box[i].id, s->head_last) : hy < best) { best = hy; found = 1; hb = i; hk = k; }
        }
    }
    {
        SolidRec srec[7]; float sd2[7]; SolidCells cl; float hw = solid_head_hw(s); int sc; unsigned vm = 0;
        cl.x0 = solid_cell((x - hw) + -0.001f); cl.x1 = solid_cell(x + hw);
        cl.y0 = solid_cell(((yc < py ? yc : py) + s->head) + -8.0f); cl.y1 = solid_cell(((yc > py ? yc : py) + s->head) + hw);
        solid_static_cast(SOLID_BLK(T), SOLID_NOUT(T), 2, &cl, s, hw, s->half_w, px, (py + s->head) - (1.0f * 0.02f), x, yc + s->head, 0, 0,
                          0.0f, 0.0f, 0.0f, 0.0f, srec, sd2, &vm);
        if (Hs) {   /* (acc17) the slots' records for solid_opp_pass: the actors' boxes' record is slot 2's (no static shape has slot 2), the rest the statics' */
            for (int q = 0; q < 7; q++) if (vm >> q & 1u) Hs->r[q] = srec[q];
            Hs->vm = vm; Hs->lo = 0;
            if (found) { SolidRec *d = &Hs->r[2]; d->v = 1; d->nm = 1; d->prop = (hk == 1); d->slot = 2; d->owner = box[hb].id; d->att = 0x100000u; d->hx = x; d->hy = best; d->src = 2; d->idx = hb; d->k = hk; Hs->vm |= 4u; }
            Hs->c = solid_next_slot(Hs, 0, 0.0f, s->head, SOLID_RX(s, x), SOLID_RY(s, yc));
            solid_head_from_set(Hs, H);
            return H->found;
        }
        sc = solid_choose(srec, vm, 0.0f, s->head, SOLID_RX(s, x), SOLID_RY(s, yc), 0);
        if (sc >= 0) {
            int take = !found;
            if (found) {
                SolidRec dr; dr.v = 1; dr.nm = 1; dr.slot = 2; dr.owner = box[hb].id; dr.att = 0x100000u;
                take = solid_prefer(solid_dplace(&srec[sc], 0.0f, s->head, SOLID_RX(s, x), SOLID_RY(s, yc)), solid_d2(x, best - s->head, SOLID_RX(s, x), SOLID_RY(s, yc)), &dr, &srec[sc], 0);
            }
            if (take) { found = 1; best = srec[sc].hy; hk = srec[sc].prop ? 1 : 2; hb = srec[sc].owner ? -2 : -1; hsl = srec[sc].slot; }
        }
    }
    H->found = found; H->best = best; H->hk = hk; H->hb = hb; H->hsl = hsl;
    return found;
}
/* main+0xe1de50 (read in full): the move dy from the place P.y = y0 the casts were made at. feet: a chosen feet record
   (its place yf, slot fslot, +2 fprop); H: the chosen head record. sq: core+0x2b8 bit 22's slot (core+0x328), 0 clear.
   The slope branch (feet angle != 0) and the head owner's core+0x2ba bit 7 (equal slots) are not reachable here. */
static inline float solid_resolve(int feet, float yf, int fslot, int fprop, const SolidHeadRes *H, const SolidBox *box, const SolidSensors *s,
                                  float py, float y0, int sq, int *took_head) {
    int head = H->found, hslot = H->hb >= 0 ? 2 : H->hsl, hprop = (H->hk == 1), use_head;
    float place, dy;
    *took_head = 0;
    if (!feet && !head) { if (sq > 0) { dy = py - y0; if (dy < 0.0f) return dy; } return 0.0f; }
    if (feet && !head) { if (sq > 0 && fslot < sq) return py - y0; use_head = 0; }
    else if (!feet) use_head = 1;
    else if (hslot < fslot) use_head = 0;
    else if (fslot < hslot) use_head = 1;
    else if (SOLID_HDEC_RESOLVE && H->hb >= 0 && box[H->hb].hdec) use_head = 1;   /* the head record's owner's core +0x2ba bit 7 (main+0xe1de50 l. 261) */
    else if (fprop != hprop) use_head = hprop;
    else use_head = py + s->head <= yf;
    *took_head = use_head;
    place = use_head ? H->best - s->head : yf;
    dy = place - y0;
    if (!(use_head ? hprop : fprop) && dy < -8.0f) dy = -8.0f;
    return dy;
}

static inline int solid_squeeze_test(const SolidSideRes *R, const SolidBox *box, const SolidSide *side, const SolidSensors *s, float x, float y);
/* (speed round 5) A query's feet and head casts are each a function of the place (x, y) they are cast from, the rest
   of their inputs being the query's own: the final vertical pass, when the sides left x as it was, casts again from
   places the first pass already cast from. solid_feet_m / solid_head_m keep each cast's result by its place (exact
   float bits) and give it back instead of casting again. A result is what the cast writes into the SolidHit: crush
   and the first-pass-only ftop are or-ed (h->crush only grows within a query; ftop takes the tops hit, ftop_any, when
   the replaying cast is outside the first pass); the ground flags and fields are written only on a hit, and every
   place a feet cast runs from starts with the same cleared ground fields (query start, the dy < 0 recast, the final
   pass), so writing a hit's fields back is what the cast itself writes. */
#define SOLID_MEMO_N 3
typedef struct SolidFeetRec { uint32_t xb, yb; uint32_t cr; uint64_t ftp; SolidSlotSet F; } SolidFeetRec;   /* (acc17) the scan: the take runs each time */
typedef struct SolidHeadRec { uint32_t xb, yb; uint32_t cr; SolidHeadRes H; SolidSlotSet Hs; } SolidHeadRec;
typedef struct SolidCastMemo { int nf, nh; SolidFeetRec f[SOLID_MEMO_N]; SolidHeadRec hd[SOLID_MEMO_N]; } SolidCastMemo;
static inline uint32_t solid_fbits(float v) { union { float f; uint32_t u; } c; c.f = v; return c.u; }
static inline void solid_feet_m(SolidCastMemo *M, const SolidTiles *T, const SolidTop *top, int ntop, const SolidBox *box, int nbox,
                               int ground_last, int feet_last, const SolidSensors *s, float px, float py,
                               float x, float y, SolidHit *h, int first, SolidSlotSet *F) {
    uint32_t xb = solid_fbits(x), yb = solid_fbits(y), xcr;
    if (M) for (int i = 0; i < M->nf; i++) if (M->f[i].xb == xb && M->f[i].yb == yb) {
        const SolidFeetRec *r = &M->f[i];
        h->fslot = 0; h->fprop = 0; h->gpt = 0; h->gstat1 = 0; h->gnote = 0; h->crush |= r->cr;
        if (!first) h->ftop |= r->ftp;
        solid_set_copy(F, &r->F); return;
    }
    h->ftop_any = 0;
    { uint32_t c0 = h->crush; h->crush = 0;   /* (acc10) the memo keeps this cast's own crush bits */
    solid_feet_scan(T, top, ntop, box, nbox, ground_last, feet_last, s, px, py, x, y, h, first, F);
    xcr = h->crush; h->crush |= c0; }
    if (M && first && M->nf < SOLID_MEMO_N) { SolidFeetRec *r = &M->f[M->nf++];   /* (kept from the first pass only: the final pass is the last) */
        r->xb = xb; r->yb = yb; r->cr = xcr; r->ftp = h->ftop_any; solid_set_copy(&r->F, F); }
}
static inline void solid_head_m(SolidCastMemo *M, const SolidTiles *T, const SolidTop *top, int ntop, const SolidBox *box, int nbox, const SolidSensors *s,
                                float px, float py, float x, float yc, SolidHit *h, SolidHeadRes *H, int first, SolidSlotSet *Hs) {
    uint32_t xb = solid_fbits(x), yb = solid_fbits(yc);
    if (M) for (int i = 0; i < M->nh; i++) if (M->hd[i].xb == xb && M->hd[i].yb == yb) { h->crush |= M->hd[i].cr; *H = M->hd[i].H; solid_set_copy(Hs, &M->hd[i].Hs); return; }
    {   uint32_t c0 = h->crush, xcr; h->crush = 0;   /* (acc10) the memo keeps this cast's own crush bits */
    solid_head_cast(T, top, ntop, box, nbox, s, px, py, x, yc, h, H, Hs);
    xcr = h->crush; h->crush |= c0;
    if (M && first && M->nh < SOLID_MEMO_N) { SolidHeadRec *r = &M->hd[M->nh++]; r->xb = xb; r->yb = yb; r->cr = xcr; r->H = *H; solid_set_copy(&r->Hs, Hs); } }
}
/* the ground fields a feet take writes, cleared before another take (as main+0xe1cd80 clears them at a cast's start) */
static inline void solid_feet_clear(SolidHit *h) {
    h->flags &= ~(SOLID_GROUND | SOLID_ON_TOP | SOLID_ON_BOX); h->ground_top = h->ground_box = -1;
    h->ground_row = h->ground_tl = h->ground_tr = 0; h->gstat1 = 0; h->gnote = 0; h->gx = h->gy = 0.0f;
    h->hit_owner[3] = -1; h->hit_odx[3] = h->hit_ody[3] = 0.0f; h->fslot = 0; h->fprop = 0; h->gpt = 0; h->gnote = 0;
}
/* (acc17) the vertical pair's records through one query: Hs the head's as its last cast left them (have = 1 once a
   head cast of this query has run; before that `stale` is the word of the last update's: SolidTiles.opp) */
typedef struct SolidVertState { SolidSlotSet Hs; int have; unsigned stale; } SolidVertState;
/* feet, then head, as main+0xe19390 casts them (with the recasts after a push); moves *y_ */
static inline void solid_vert_cast(const SolidTiles *T, const SolidTop *top, int ntop, const SolidBox *box, int nbox,
                                   int ground_last, int feet_last, const SolidSensors *s, float px, float py,
                                   float x, float *y_, SolidHit *h, int first, int sq, const SolidSideRes *Rf, const SolidSide *side, SolidCastMemo *M, SolidVertState *V) {
    float y = *y_, y0 = *y_;
    (void)Rf; (void)side;
#if SOLID_VERT_PORT
    {
        SolidHeadRes H; float yf = y0, dy; int feet, fslot, fprop, took = 0; SolidSlotSet F;
        float ax = SOLID_RX(s, x), ay = SOLID_RY(s, y0);
        solid_feet_m(M, T, top, ntop, box, nbox, ground_last, feet_last, s, px, py, x, y0, h, first, &F);
        /* (acc17) SOLID_OPP_PASS: the feet's chosen slot against the head's records as its last cast left them */
        if (V) { if (V->have) { if (solid_opp_pass(&F, &V->Hs, 0.0f, 0.0f, 0.0f, s->head, ax, ay) & 2) {} }
                 else solid_opp_pass_stale(&F, V->stale, 0.0f, 0.0f, ax, ay); }
        feet = solid_feet_take(T, top, box, s, px, py, x, &yf, h, &F);
        fslot = h->fslot; fprop = h->fprop;
        { SolidSlotSet Hl; SolidSlotSet *Hs = V ? &V->Hs : &Hl;
        solid_head_m(M, T, top, ntop, box, nbox, s, px, py, x, y0, h, &H, first, Hs);
        if (V) { V->have = 1;
            if (solid_opp_pass(Hs, &F, 0.0f, s->head, 0.0f, 0.0f, ax, ay)) {   /* the head's choice, and the feet's through it */
                solid_head_from_set(Hs, &H); solid_feet_clear(h); yf = y0; feet = solid_feet_take(T, top, box, s, px, py, x, &yf, h, &F); fslot = h->fslot; fprop = h->fprop; } }
        /* the final pass (Rf given): the squeeze runs after the feet and head casts, only when the head holds no
           record with +3 (main+0xe19390 l. 834-886; every head record here has +3) */
        if (Rf) { sq = H.found ? 0 : solid_squeeze_test(Rf, box, side, s, x, y0); h->sq = sq; }
        dy = solid_resolve(feet, yf, fslot, fprop, &H, box, s, py, y0, sq, &took);
        y = dy + y0;
        if (dy > 0.0f) {
            solid_head_m(M, T, top, ntop, box, nbox, s, px, py, x, y, h, &H, first, Hs);
            if (V && solid_opp_pass(Hs, &F, 0.0f, s->head, 0.0f, 0.0f, ax, ay)) {
                solid_head_from_set(Hs, &H); solid_feet_clear(h); yf = y0; feet = solid_feet_take(T, top, box, s, px, py, x, &yf, h, &F); fslot = h->fslot; fprop = h->fprop; }
            dy = solid_resolve(feet, yf, fslot, fprop, &H, box, s, py, y0, sq, &took); y = dy + y0;
        } else if (dy < 0.0f) {
            /* the feet's bit, records and ground are cleared at the cast's start (main+0xe1cd80) */
            h->flags &= ~(SOLID_GROUND | SOLID_ON_TOP | SOLID_ON_BOX); h->ground_top = h->ground_box = -1;
            h->ground_row = h->ground_tl = h->ground_tr = 0; h->gstat1 = 0; h->gnote = 0; h->gx = h->gy = 0.0f;
            h->hit_owner[3] = -1; h->hit_odx[3] = h->hit_ody[3] = 0.0f;
            yf = y;
            solid_feet_m(M, T, top, ntop, box, nbox, ground_last, feet_last, s, px, py, x, y, h, first, &F);
            if (V && (solid_opp_pass(&F, Hs, 0.0f, 0.0f, 0.0f, s->head, ax, ay) & 2)) solid_head_from_set(Hs, &H);
            feet = solid_feet_take(T, top, box, s, px, py, x, &yf, h, &F);
            fslot = h->fslot; fprop = h->fprop;
            dy = solid_resolve(feet, yf, fslot, fprop, &H, box, s, py, y0, sq, &took); y = dy + y0;
        }
        }
        if (Rf) h->hdec = took;   /* the first pass's bit 23 is cleared after the sides (main+0xe19390 l. 825) */
        if (Rf) { h->vf = feet; h->vyf = yf; h->vfslot = fslot; h->vh = H.found; h->vhb = H.hb; h->vhsl = H.hsl; h->vhbest = H.best; }
        if (H.found || sq > 0) h->flags |= SOLID_CEIL;
        if (H.found) {
            if (H.hb >= 0 || H.hb == -2) h->flags |= SOLID_CEIL_OW;
            if (H.hb >= 0) SOLID_NOTE_HIT(2, box[H.hb].id, box[H.hb].odx, box[H.hb].ody); else SOLID_NOTE_HIT(2, 0, 0.0f, 0.0f);
        }
        *y_ = y; return;
    }
#endif
    /* ---- feet ---- */
    int feet_hit = solid_feet_cast(T, top, ntop, box, nbox, ground_last, feet_last, s, px, py, x, &y, h, first);
    /* ---- head: the static shapes and the actors' boxes (the actors' tops stop feet only) ---- */
    {
        float best = 3.0e38f; int found = 0, hb = -1, hk = 1, hsl = 5;
        /* main+0xe19390 casts feet and head both from core+0x308 (y0) and resolves them (main+0xe1de50); when that
           moved the actor up, the head is cast again from the new place (and the feet when it moved down, below).
           SOLID_HEAD_Y0 0: the older form, the head cast only from the feet's place. */
        for (int hpass = SOLID_HEAD_Y0 ? 0 : 1; hpass < 2 && !found; hpass++) {
            float yc = hpass == 0 ? y0 : y;
            if (hpass == 1 && SOLID_HEAD_Y0 && !(y0 < y)) break;
            {
                float Sx = px, Sy = (py + s->head) - (1.0f * 0.02f), Ex = x, Ey = yc + s->head;
                for (int i = 0; i < nbox; i++) {
                    float hx, hy; int k;
                    if (SOLID_SELF(s, &box[i])) continue;
                    if (s->self_id && box[i].owner_on == s->self_id) continue;
                    /* main+0xe2e770: a point head (the Bob-omb's {0, 0, 15.9}) takes the box's +0x90 = main+0xe31e40, a head
                       with width +0x98 = main+0xe32120 -> +0xa8 = main+0xe32260 (core+0x3af bit 0 clear: core+0x3ac = 0 in the
                       heap dump), widened by the half width (2026-11-17; the earlier "+0xa0 for the Bob-omb" was the point) */
                    if (solid_head_hw(s) == 0.0f) k = solid_box_ray(&box[i], 2, Sx, Sy, Ex, Ey, &hx, &hy);
                    else k = solid_box_ray2_w(&box[i], 2, solid_head_hw(s), s->half_w, Sx, Sy, Ex, Ey, &hx, &hy);
                    if (k == 0 || (k == 3 && !SOLID_HEAD_PT)) continue;   /* a pushed-through head record (8 px below E,
                                                                           +2 = 0) counts: ceiling flags; it moves the actor
                                                                           only if main+0xe1de50 chooses it (cls40
                                                                           0010000180 Bob-omb 224 at 2,951) */
                    h->crush |= solid_crush_bit(box[i].crush, 2, box[i].odx, box[i].ody);
                    if (SOLID_HEAD_TIE ? solid_head_take(hy, best, Ey, found, box[i].id, s->head_last) : hy < best) { best = hy; found = 1; hb = i; hk = k; }
                }
            }
            {
                /* the static shapes: main+0xe1cd80's head rectangle x + a - 0.001 .. x + b now, y from min(y, py) + c - 8 to
                   max(y, py) + c + (b - a) / 2; tile boxes (point head: main+0xe31e40, else main+0xe32260) and the one-way
                   ceiling polylines (main+0xe2b3c0 dir 2) */
                SolidRec srec[7]; float sd2[7]; SolidCells cl; float hw = solid_head_hw(s); int sc; unsigned vm = 0;
                cl.x0 = solid_cell((x - hw) + -0.001f); cl.x1 = solid_cell(x + hw);
                cl.y0 = solid_cell(((yc < py ? yc : py) + s->head) + -8.0f); cl.y1 = solid_cell(((yc > py ? yc : py) + s->head) + hw);
                solid_static_cast(SOLID_BLK(T), SOLID_NOUT(T), 2, &cl, s, hw, s->half_w, px, (py + s->head) - (1.0f * 0.02f), x, yc + s->head, 0, 0,
                                  0.0f, 0.0f, 0.0f, 0.0f, srec, sd2, &vm);
                sc = solid_choose(srec, vm, 0.0f, s->head, SOLID_RX(s, x), SOLID_RY(s, yc), 0);
                if (sc >= 0) {
                    /* against an actor's box (slot 2): the record whose place is farther from the actor's place, lower slot
                       first (main+0xe1cd80); equal: main+0xe212b0's priorities */
                    int take = !found;
                    if (found) {
                        SolidRec dr; dr.v = 1; dr.nm = 1; dr.slot = 2; dr.owner = box[hb].id; dr.att = 0x100000u;
                        take = solid_prefer(solid_dplace(&srec[sc], 0.0f, s->head, SOLID_RX(s, x), SOLID_RY(s, yc)), solid_d2(x, best - s->head, SOLID_RX(s, x), SOLID_RY(s, yc)), &dr, &srec[sc], 0);
                    }
                    if (take) { found = 1; best = srec[sc].hy; hk = srec[sc].prop ? 1 : 2; hb = srec[sc].owner ? -2 : -1; hsl = srec[sc].slot; }
                }
            }
        }
        if (found) { float yh = best - s->head;
            /* a pushed-through record of the line test (main+0xe32260: +1 = 0, off the face) moves the actor if chosen
               but raises no ceiling flag (2026-11-15: cls610 109d020202 P-switch 166 at 2,788, game +0x658 0; the
               point test's pushed-through record, the Bob-omb's head, does: cls40 0010000180 224 at 2,951) */
            if (!(SOLID_HEAD_PT_NOFLAG && hk == 3 && solid_head_hw(s) != 0.0f)) { h->flags |= SOLID_CEIL; if (hb == -2 || hb >= 0) h->flags |= SOLID_CEIL_OW; }
            if (hb >= 0) SOLID_NOTE_HIT(2, box[hb].id, box[hb].odx, box[hb].ody); else SOLID_NOTE_HIT(2, 0, 0.0f, 0.0f);
            /* moved down by the head: the feet are cast again (main+0xe19390 after main+0xe1de50); if they land
               now, feet and head both hold and the feet's place is kept (seen: 0004000001, update 2,586) */
            if (feet_hit) {
                /* feet and head both hold: main+0xe1de50 (read 2026-11-16): the record in the lower slot loses (tiles 5,
                   actors' shapes 2); equal slots: the one that crossed properly (+2) wins; both alike: the head when
                   the previous place's head (py + head) is at or below the feet's place, else the feet. A record that
                   did not cross properly moves the place by at least -8. */
                int hslot = hb >= 0 ? 2 : hsl, hprop = (hk == 1), head_wins;
                if (h->fslot != hslot) head_wins = h->fslot < hslot;
                else if (h->fprop != hprop) head_wins = hprop;
                else head_wins = py + s->head <= y;
                if (head_wins) { float dy = yh - y0; if (!hprop && dy < -8.0f) dy = -8.0f; y = dy + y0; }
                /* (the feet's record stays: ground and ceiling flags both set; seen 0110820000 item 229 at 4,431) */
            }
            else if (yh < y) { float y2 = yh;
                if (solid_feet_cast(T, top, ntop, box, nbox, ground_last, feet_last, s, px, py, x, &y2, h, first)) {
                    /* the feet recast (main+0xe19390 after a negative dy) lands: main+0xe1de50 chooses again between the
                       two records (cls3d 000000d003 Bob-omb 222 at 2,898: launched off a spring into the one-way ceiling,
                       the tile head record wins over the spring's top: y 1552.1, ground flags kept) */
                    int hslot = hb >= 0 ? 2 : hsl, hprop = (hk == 1), hw2;
                    if (h->fslot != hslot) hw2 = h->fslot < hslot;
                    else if (h->fprop != hprop) hw2 = hprop;
                    else hw2 = py + s->head <= y2;
                    if (hw2 && SOLID_RECAST_CHOICE) { float dy = yh - y0; if (!hprop && dy < -8.0f) dy = -8.0f; y = dy + y0; }
                    else y = y2;
                } else y = yh; }
            else y = yh; }
        else if (sq > 0) {
            /* no head record, and the final pass found the sides' two shapes reaching head height (core+0x2b8 bit 22,
               core+0x328 = sq, main+0xe19390 l. 834-886): main+0xe1de50 puts the actor back to its previous height
               when only the feet hold on a lower slot than sq, or when nothing holds and it moved up (read 2026-11-17;
               the recast that follows a move is not repeated here) */
            if (feet_hit) { if (h->fslot < sq) { float dy = py - y0; y = dy + y0; } }
            else { float dy = py - y0; if (dy < 0.0f) y = dy + y0; }
        }
    }
    *y_ = y;
}
/* main+0xe19390 l. 834-886: the head-height test between the sides' two shapes (both side records valid): a segment
   at y + head from x + feet half width to x - feet half width, against the right record's shape with mask 1 or the
   left's with mask 2 (their vtable +0x40, no inside test: query byte 2 set); not when both shapes are one-way kinds
   (0x700000 field 0x200000; global mode 5 >= 1). Returns core+0x328 (the larger slot) or 0. */
static inline int solid_squeeze_shape(const SolidSideRes *R, const SolidBox *box, const SolidSide *side, int mask,
                                      float ax, float ay, float bx, float by, uint32_t *att, int *slot) {
    if (R->src == 0) { const SolidStatic *q = &solid_static[R->idx]; *att = q->att; *slot = q->slot;
        return q->poly ? solid_los_poly(ax, ay, bx, by, q->ox, q->oy, q->x0, q->y0, q->x1, q->y1, q->mask, mask)
                       : solid_los_box_i(ax, ay, bx, by, q->L, q->B, q->L, q->B, q->R, q->T, mask, 0); }
    if (R->src == 2) { const SolidBox *q = &box[R->idx]; *att = 0x100000u; *slot = 2;
        return solid_los_box_i(ax, ay, bx, by, q->L + 8.0f, q->B, q->L, q->B, q->R, q->T, mask, 0); }
    if (R->src == 3) { const SolidSide *q = &side[R->idx]; float y0 = q->dir == 0 ? q->fy0 : q->fy1, y1 = q->dir == 0 ? q->fy1 : q->fy0;
        *att = 0x8200026u; *slot = 2;
        return solid_los_poly(ax, ay, bx, by, q->x + q->ox, q->y + q->oy, q->fx, y0, q->fx, y1, q->dir == 0 ? 1 : 2, mask); }
    *att = 0; *slot = 0; return 0;
}
static inline int solid_squeeze_test(const SolidSideRes *R, const SolidBox *box, const SolidSide *side, const SolidSensors *s, float x, float y) {
    float ay = y + s->head, ax = (s->foot_w + x) + 0.0f, bx = (0.0f + x) - s->foot_w;
    uint32_t a0, a1; int s0, s1, hit;
    if (!(R[0].fnd || R[0].tch) || !(R[1].fnd || R[1].tch) || R[0].src < 0 || R[1].src < 0) return 0;
    hit = solid_squeeze_shape(&R[0], box, side, 1, ax, ay, bx, ay, &a0, &s0);
    { int h2 = solid_squeeze_shape(&R[1], box, side, 2, ax, ay, bx, ay, &a1, &s1); if (!hit) hit = h2; }
    if (!hit) return 0;
    if ((a0 & 0x700000u) == 0x200000u && (a1 & 0x700000u) == 0x200000u) return 0;
    return s1 <= s0 ? s0 : s1;
}

/* (acc16) A point side sensor (the coin's: {8, 8, -+6}, lo == hi) takes the box's +0x90 = main+0xe31dc0 -> main+0xe31e40,
   the plain test, as a point head does [G, read main+0xe2e770: the sensor's +0 - +4 within -+1e-5 (main+0x2318820 /
   0x2318cf4) selects vtable +0x90 instead of +0x98]: a proper hit needs the start at or behind the face's previous place
   (no 4 px allowance) and no cross widening. Checked: 2731be0080@96 coin 357 at 2,896, dumped core records (actor +0x2188):
   left record on P-switch 156's face with +2 = 0, right pushed through, the mean 289.3278 */
/* (acc16) THE SIDE CAST'S TIE BETWEEN TWO ACTORS' BOXES [G], as the head's (solid_head_take): at an equal squared distance
   from E the old record stays unless the new box's owner owned last update's chosen record of this side (the item's
   side_last[d] holds -(1000 + that owner) when it was an actor's box: item_collide / item_coin_collide). Seen:
   39f4a80000@104 spring 229 at 4,590 (dump acc16d9): its right sensor pushed through P-switches 150 and 156 (both hits
   8 px back); its record at 4,589 was 150's, the game keeps 150 (stuck that frame: the owners' rule frees 229), the
   model took 156. */
#ifndef SOLID_SIDE_TIE
#define SOLID_SIDE_TIE 1
#endif
static inline int solid_side_tie(float hx, float best, float ex, int newid, int oldid, int last) {
    float dn = (hx - ex) * (hx - ex), dold = (best - ex) * (best - ex), d = dn - dold;
    int lo = last <= -1000 ? -last - 1000 : 0;
    if (SOLID_TIE_EXACT ? d != 0.0f : (1.1920929e-07f < d || d < -1.1920929e-07f)) return 0;
    return lo > 0 && newid == lo && oldid != lo;
}
/* (acc17) main+0xe212b0 between two records of the side cast's slot 2 (boxes, kind 0, and the carriers' sides, kind 0x26),
   met in the game's order: the farther from E replaces; a nearer one within the tolerance replaces when its kind has
   the higher priority (a box over a carrier's side: main+0x23c8a14, solid_prio) or its owner owned last update's chosen
   record of this side. Seen and dumped: 2e4c780081@100 Bob-omb 221 at 3,404 (runs/acc17d10_trace): its right sensor's end
   is 0.0003 inside carrier 260's left face and 0.000006 inside the box of P-switch 154 that rides the carrier; the
   carrier's side is met first and the box, nearer by 9.7e-8 (squared), takes the record: no push to the carrier's face. */
static inline int solid_side_prefer(float hx, float best, float ex, uint32_t oatt, uint32_t natt, int newid, int last) {
    float dn = (hx - ex) * (hx - ex), dold = (best - ex) * (best - ex), d;
    int lo = last <= -1000 ? -last - 1000 : last >= 0 ? last : 0;
    if (!(dn <= dold)) return 1;
    d = dn - dold;
    if (SOLID_TIE_EXACT ? d != 0.0f : (1.1920929e-07f < d || d < -1.1920929e-07f)) return 0;
    if (solid_prio(oatt) < solid_prio(natt)) return 1;
    return lo > 0 && newid == lo;
}
/* One side cast (main+0xe1cd80 for dir d at the actor's place xc, y): the static shapes, the actors' boxes and sides.
   Returns 1 when a record that pushes (+3) was found, its place (record +0x14) in *pos_; the other outputs as named.
   may_touch: main+0xe2e770's trailing contact is possible (the other side's bit of core+0x2b8 is clear). */
#ifndef SOLID_SIDE_CELLS
#define SOLID_SIDE_CELLS 1
#endif
SOLID_NOINL_CAST static inline void solid_side_one(const SolidTiles *T, const SolidTop *top, int ntop, const SolidBox *box, int nbox, const SolidSide *side, int nside,
                                  const int *side_last, const SolidSensors *s, float px, float py, float xc, float y,
                                  float rdx0, float rdy0, float x0, float y_cast, int d, int may_touch,
                                  SolidHit *h, SolidSideRes *R) {
    float sg = d == 0 ? 1.0f : -1.0f;                 /* sensor at x + sg * half_w, ray along sg */
    float sx = xc + sg * s->half_w, psx = (px + sg * s->half_w) - (sg * 0.02f);
    float my = y + (s->side_lo + s->side_hi) * 0.5f, lo = y + s->side_lo, hi = y + s->side_hi;
    int r0 = (int)floorf(lo * 0.0625f), r1 = (int)floorf(hi * 0.0625f);
    int tch[2] = {0, 0}, own[2] = {-1, -1}, sl[2] = {5, 5}, prp[2] = {1, 1};
    float odx[2] = {0.0f, 0.0f}, ody[2] = {0.0f, 0.0f}; int rsrc = -1, ridx = -1;
    (void)r0; (void)r1; (void)T; (void)x0; (void)y_cast;
    h->side_id[d] = -1;
    {
    float best = sg * 3.0e38f; int found = 0;
    /* main+0xe2e770's trailing contact needs core+0x2b8's bit of the other side clear: the side cast first
       has not hit (2026-11-17, read) */
    SolidRec srec[7]; float sd2[7]; int sc = -1; unsigned vm = 0;
    SolidCells cl;
    {
        /* the static shapes: main+0xe1cd80's side rectangle y + a .. y + b now, x from min(now, before) + c to the
           max, the low end widened by -0.001; tile boxes by main+0xe32260 (widened by (b - a) / 2) */
        float c0 = xc + sg * s->half_w, c1 = px + sg * s->half_w;
        cl.x0 = solid_cell((c0 < c1 ? c0 : c1) + -0.001f); cl.x1 = solid_cell(c0 > c1 ? c0 : c1);
        cl.y0 = solid_cell(lo); cl.y1 = solid_cell(hi);
        solid_static_cast(SOLID_BLK(T), SOLID_NOUT(T), d, &cl, s, (s->side_hi - s->side_lo) * 0.5f, 0.0f, psx, my - 0.0f, sx, my, side_last[d] == -1, may_touch,
                          px + SOLID_CRDX, py + SOLID_CRDY, SOLID_CONTACT_X, SOLID_CONTACT_Y, srec, sd2, &vm);
        sc = solid_choose(srec, vm, sg * s->half_w, (s->side_lo + s->side_hi) * 0.5f, SOLID_RX(s, xc), SOLID_RY(s, y), 0);
        if (sc >= 0 && srec[sc].k == 4) { tch[d] = 1; own[d] = 0; odx[d] = ody[d] = 0.0f; sl[d] = srec[sc].slot; rsrc = 0; ridx = srec[sc].idx; sc = -1; }
    }
    /* (acc17) SOLID_CAST_ORDER: the boxes that hit are taken in the game's visiting order (solid_hit_order) */
    short hci[SOLID_MAXHITC]; signed char hck[SOLID_MAXHITC]; float hcx[SOLID_MAXHITC]; int hcc[SOLID_MAXHITC], hcr[SOLID_MAXHITC]; int hcn = 0;
    for (int i = 0; i < nbox; i++) {
        float hx, hy; int k; int h4[4];
        if (SOLID_SELF(s, &box[i])) continue;
        if (s->self_id && box[i].owner_on == s->self_id) continue;
        if (SOLID_SIDE_CELLS || SOLID_CAST_ORDER) {   /* only the shapes in the cells the side rectangle visits are tested (solid3) */
#if SOLID_HOT
            solid_box_hot4(&box[i], h4);
#else
            solid_box_cells4(&box[i], h4);
#endif
            if (SOLID_SIDE_CELLS && !solid_cells_meet(h4, &cl)) continue;
        }
        if (SOLID_POINT_SIDE && s->side_hi == s->side_lo) k = solid_box_ray(&box[i], d, psx, my - 0.0f, sx, my, &hx, &hy);   /* (acc16) a point sensor: main+0xe31e40 */
        else k = solid_box_ray2(&box[i], d, (s->side_hi - s->side_lo) * 0.5f, psx, my - 0.0f, sx, my, &hx, &hy);
        if (k == 0) continue;
        if (hcn < SOLID_MAXHITC) { hci[hcn] = (short)i; hck[hcn] = (signed char)k; hcx[hcn] = hx;
            if (SOLID_CAST_ORDER) { hcc[hcn] = solid_cell_first_c(d, &cl, h4[0], h4[1], h4[2], h4[3]); hcr[hcn] = solid_box_key(s, &box[i], solid_box_rank1(&box[i])); }
            hcn++; }
    }
    /* (acc17) the carriers' sides that hit join the list (index 64 + i), so that boxes and sides are met in one order */
    if (SOLID_CAST_ORDER) for (int i = 0; i < nside; i++) {
        float hx, hy; int h4[4];
        if (side[i].dir != d) continue;
        if (SOLID_SELF(s, &side[i])) continue;
        solid_side_cells4(&side[i], h4);
        if (SOLID_SIDE_CELLS && !solid_cells_meet(h4, &cl)) continue;
        if (!solid_side_ray(&side[i], s->side_lo, s->side_hi, psx, my - 0.0f, sx, my,
                            side_last[d] == side[i].id || side_last[d] == -1, &hx, &hy)) continue;
        if (hcn < SOLID_MAXHITC) { hci[hcn] = (short)(64 + i); hck[hcn] = 1; hcx[hcn] = hx;
            hcc[hcn] = solid_cell_first_c(d, &cl, h4[0], h4[1], h4[2], h4[3]); hcr[hcn] = solid_owner_key(s, top, ntop, side[i].id) * 4 + 2; hcn++; }
    }
    if (SOLID_CAST_ORDER && hcn > 1) solid_hit_order(hcn, hci, hck, hcx, hcc, hcr);
    uint32_t curatt = 0;
    for (int c = 0; c < hcn; c++) {
        int i = hci[c], k = hck[c]; float hx = hcx[c];
        if (i >= 64) {   /* a carrier's side (kind 0x26) */
            i -= 64;
            h->crush |= solid_crush_bit(side[i].crush, d, side[i].odx, side[i].ody);
            if (i < 32) h->stouch[d] |= 1u << i;
            if (!found || solid_side_prefer(hx, best, sx, curatt, 0x8200026u, side[i].id, side_last[d])) {
                best = hx; found = 1; h->side_id[d] = side[i].id; own[d] = side[i].id; odx[d] = side[i].odx; ody[d] = side[i].ody; prp[d] = 1; rsrc = 3; ridx = i; curatt = 0x8200026u; }
            continue;
        }
        h->crush |= solid_crush_bit(box[i].crush, d, box[i].odx, box[i].ody);
        /* (the actor's place as main+0xe2e770 reads it: actor +0x230/+0x234, i.e. the place after the move,
           before any cast of this query moved it: x0, y_cast; 2026-11-16, cls40 0010000180 Bob-omb 224 at 2,951) */
        if (may_touch && solid_box_side_contact(&box[i], d, px + SOLID_CRDX, py + SOLID_CRDY, SOLID_CONTACT_X, SOLID_CONTACT_Y)) {
            tch[d] = 1; if (own[d] < 0) { own[d] = box[i].id; odx[d] = box[i].odx; ody[d] = box[i].ody; if (!found) { rsrc = 2; ridx = i; } } continue; }
        if (SOLID_CAST_ORDER ? (!found || solid_side_prefer(hx, best, sx, curatt, 0x100000u, box[i].id, side_last[d]))
            : ((d == 0 ? hx < best : hx > best)
               || (SOLID_SIDE_TIE && found && rsrc == 2 && solid_side_tie(hx, best, sx, box[i].id, own[d], side_last[d])))) {
            best = hx; found = 1; own[d] = box[i].id; odx[d] = box[i].odx; ody[d] = box[i].ody; prp[d] = (k == 1); rsrc = 2; ridx = i; curatt = 0x100000u; h->side_id[d] = -1; }
    }
    if (!SOLID_CAST_ORDER) for (int i = 0; i < nside; i++) {
        float hx, hy;
        if (side[i].dir != d) continue;
        if (SOLID_SELF(s, &side[i])) continue;
        if (SOLID_SIDE_CELLS) { int h4[4]; solid_side_cells4(&side[i], h4); if (!solid_cells_meet(h4, &cl)) continue; }
        if (!solid_side_ray(&side[i], s->side_lo, s->side_hi, psx, my - 0.0f, sx, my,
                            side_last[d] == side[i].id || side_last[d] == -1, &hx, &hy)) continue;
        h->crush |= solid_crush_bit(side[i].crush, d, side[i].odx, side[i].ody);
        if (i < 32) h->stouch[d] |= 1u << i;
        if (d == 0 ? hx < best : hx > best) { best = hx; found = 1; h->side_id[d] = side[i].id; own[d] = side[i].id; odx[d] = side[i].odx; ody[d] = side[i].ody; prp[d] = 1; rsrc = 3; ridx = i; }
    }
    if (found) sl[d] = 2;
    if (sc >= 0) {
        /* the static record against the actors' (slot 2): the record whose place is farther from the actor's
           place, lower slot first; equal: main+0xe212b0's priorities (main+0xe1cd80) */
        int take = !found;
        if (found) {
            SolidRec dr; dr.v = 1; dr.nm = 1; dr.slot = 2; dr.owner = own[d]; dr.att = h->side_id[d] >= 0 ? 0x8200026u : 0x100000u;
            take = solid_prefer(solid_dplace(&srec[sc], sg * s->half_w, (s->side_lo + s->side_hi) * 0.5f, SOLID_RX(s, xc), SOLID_RY(s, y)),
                                solid_d2(best - sg * s->half_w, my - (s->side_lo + s->side_hi) * 0.5f, SOLID_RX(s, xc), SOLID_RY(s, y)), &dr, &srec[sc], 0);
        }
        if (take) { found = 1; best = srec[sc].hx; own[d] = 0; odx[d] = ody[d] = 0.0f; sl[d] = srec[sc].slot; prp[d] = srec[sc].prop; h->side_id[d] = -1; rsrc = 0; ridx = srec[sc].idx; }
    }
        R->src = rsrc; R->idx = ridx;
        R->fnd = found; R->tch = tch[d]; R->own = own[d]; R->sl = sl[d]; R->prp = prp[d]; R->side_id = h->side_id[d];
        R->pos = found ? best - sg * s->half_w : 0.0f; R->odx = odx[d]; R->ody = ody[d];
    }
}

/* THE STUCK TEST (solid4; read in main+0xe19390's machine code 0xe1b020..0xe1b4ac and 0xe1be24..0xe1bf64, the part
   Ghidra prints at l. 1137-1570). After the final pass and main+0xe1fc00 for both sides, with core+0x2b8 as it stands:
   head = bit 14 (chosen head record with +3) or bit 22 (the squeeze) (mask w23 + 0x2000 = 0x404000; bit 13 alone needs
   the head mask word's bit 11, clear here), feet = bit 1 (chosen feet record with +3; bit 0 alone needs the feet mask
   word's bit 11), right blocked = bit 26 (chosen right record with +3, main+0xe1fc00; bit 24 needs +0x39d bit 3), left
   = bit 27. All four needed. Then for an actor whose byte +0x2b8 is not 1 (items 5, Bob-ombs 3; the other path, a
   horizontal segment query at mid height, is for kind 1): s = core+0x328 if bit 22 else the head's chosen slot;
   (a) s equals the right, left and feet chosen slots (an empty direction's slot is 0): stuck; (b) else with bit 22: not;
   (c) else the head record H and the feet record F both exist, both owners are live actors (handle found, shape set),
   and H's shape contains F's place (record +0x14) or F's shape contains H's place: vtable +0x50, main+0xe312c0 for a
   box (inclusive on all four faces), main+0xdd0fc0 = false for a polyline. Then (main+0xe1be28..0xe1bf64) no chosen
   record's (right, left, head, feet) owner may have its own core+0x2bc bit 8 set (NOT MODELLED: taken as clear).
   Stuck: core+0x2bc |= 0x100 and the place goes back to core+0x2a8 (the place before: px, py). Every record here has
   +3 ((+0x398 & 0x100) == 0 for the chamber's sensors). */
#ifndef SOLID_STUCK
#define SOLID_STUCK 1   /* 1 once item.h and chamber.h carry the bit and start the next query from (px, py) (solid.md
                           "solid4 round", Wanted); measured with 1 in simwork/solid4/w1 */
#endif
static inline int solid_box_has(const SolidBox *b, float x, float y) { return b->L <= x && x <= b->R && b->B <= y && y <= b->T; }
/* (acc14) THE OWNERS' STUCK BIT [G] (main+0xe19390 0xe1be28..0xe1bf64, read in the machine code by solid4, not modelled
   until now): when the test below finds the mover stuck, each of its four chosen records (right, left, head, feet) whose
   shape has an owner with a core is looked at, and if that owner's core+0x2bc bit 8 is set (its own latest query was
   stuck: this frame's if it has updated, else last frame's) the mover is not stuck. The chamber's owners with a core are
   the items (springs, P-switches; the carriers and the one-way wall actors have none). Seen: 1db6180070 at 3,897/3,898
   (P-switches 152, 158, 170 stacked under the one-way ceiling between springs 118 and 120). */
#ifndef SOLID_OWNER_STUCK
#define SOLID_OWNER_STUCK 1
#endif
/* (acc17) SOLID_OSTK_238: the claws' springs' serials are 229 and 238; 238 - 108 = 130 is past the four words, so spring
   238's stuck bit was never kept and a mover resting on a stuck 238 was itself found stuck. 238 takes bit 122 (serial 230:
   no such actor). Seen and dumped: 334e600208@104 P-switch 166 at 4,333 (runs/acc17d9_trace): its feet on spring 238's
   top, 238 stuck in that frame before it (core+0x2bc 0x100): the game's 166 is not stuck and lands on the top. */
#ifndef SOLID_OSTK_238
#define SOLID_OSTK_238 1
#endif
static inline unsigned solid_ostk_bit(int own) { return (SOLID_OSTK_238 && own == 238) ? 122u : (unsigned)(own - 108); }
static inline int solid_owner_stuck(const SolidTiles *T, int own) {
    unsigned k = solid_ostk_bit(own);
    if (!SOLID_OWNER_STUCK || !T || !T->ostk || own <= 0 || k >= 128u) return 0;
    return (int)(T->ostk[k >> 5] >> (k & 31u) & 1u);
}
static inline int solid_stuck(const SolidBox *box, int nbox, const SolidTop *top, int ntop, const SolidSensors *s, const SolidHit *h,
                              const SolidSideRes *R, float x) {
    int rb = R[0].fnd || R[0].tch, lb = R[1].fnd || R[1].tch, hd = h->vh || h->sq > 0;
    int ri, li, hi, fi, si;
    (void)nbox; (void)top; (void)ntop;
    if (!(hd && h->vf && rb && lb)) return 0;
    ri = R[0].fnd ? R[0].sl : (R[0].src == 2 ? 2 : R[0].sl);
    li = R[1].fnd ? R[1].sl : (R[1].src == 2 ? 2 : R[1].sl);
    hi = h->vh ? (h->vhb >= 0 ? 2 : h->vhsl) : 0;
    fi = h->vfslot;
    si = h->sq > 0 ? h->sq : hi;
    if (si == ri && si == li && si == fi) return 1;
    if (h->sq > 0 || !h->vh) return 0;
    {   /* (c): owners alive: an actor's box or top, or an owned static shape (the one-way wall pieces) */
        int hown = h->vhb >= 0 || h->vhb == -2;
        int fown = h->ground_box >= 0 || h->ground_top >= 0 || (h->gstat1 > 0 && solid_static[h->gstat1 - 1].owner != 0);
        float hx = x, hy = (h->vhbest - s->head) + s->place_dy, fx = x, fy = h->vyf + s->place_dy;
        if (!hown || !fown) return 0;
        if (h->vhb >= 0 && solid_box_has(&box[h->vhb], fx, fy)) return 1;
        if (h->ground_box >= 0 && solid_box_has(&box[h->ground_box], hx, hy)) return 1;
        if (h->gstat1 > 0) { const SolidStatic *q = &solid_static[h->gstat1 - 1];
            if (!q->poly && q->owner != 0 && q->L <= hx && hx <= q->R && q->B <= hy && hy <= q->T) return 1; }
        return 0;
    }
}

/* px, py: the place before this update's moves (the actor's +0x304/+0x308); x, y: after them (ride included).
   top[]: the other actors' shapes; ground_last: index into top[] of the shape stood on at the last update (-1 none;
   1000 + an index into box[] for a box, 2026-11-16);
   feet_last: the feet touched anything at the last update. */
SOLID_NOINL_QUERY static inline void solid_query(const SolidTiles *T, const SolidTop *top, int ntop, const SolidBox *box, int nbox,
                               const SolidSide *side, int nside, const int *side_last,
                               int ground_last, int feet_last,
                               const SolidSensors *s0, float px, float py, float x, float y, SolidHit *h) {
    SolidSensors sl = *s0; const SolidSensors *s = &sl;
    sl.rx = x; sl.ry = y;              /* (acc14) core+0x308 (SOLID_REF308) */
    h->flags = 0; h->hdec = 0; h->stuck = 0; h->vf = h->vh = 0; h->gnote = 0; h->nbtouch = 0; h->ground_top = -1; h->ground_box = -1; h->side_id[0] = h->side_id[1] = -1; h->crush = 0; h->gx = h->gy = 0.0f; h->gstat1 = 0; h->sq = 0; h->ftop = 0; h->stouch[0] = h->stouch[1] = 0;
    for (int d = 0; d < 4; d++) { h->hit_owner[d] = -1; h->hit_odx[d] = h->hit_ody[d] = 0.0f; } h->ground_row = h->ground_tl = h->ground_tr = 0;
    /* ---- feet and head at the moved place (their result only places the side sensors) ---- */
    float y_cast = y; SolidSideRes Rf[2]; int sq = 0;
    SolidCastMemo M; M.nf = M.nh = 0;   /* (speed only) */
    SolidVertState V; V.have = 0; V.stale = (SOLID_OPP_PASS && SOLID_OPP_STALE && T && T->opp) ? (unsigned)T->opp[0] : 0u; V.Hs.vm = 0; V.Hs.c = -1; V.Hs.lo = 0;
    solid_vert_cast(T, top, ntop, box, nbox, ground_last, feet_last, s, px, py, x, &y, h, 1, 0, 0, 0, &M, &V);
    /* (acc10) main+0xe19390 sets core+0x180 bits 0, 1 for the first vertical pass (l. 655) and clears bit 0 after it; while
       bit 0 is set main+0xe270b0 links no shape into the core's crush list (+0x148), whose delegates (main+0xe246d0, the
       crusher test) main+0xe1cd80 runs at each sweep's end: no core+0x324 bit from the first pass (1448002270 Bob-omb 225
       at 3,518: P-switch 166's rising box met by the feet's first cast only, game +0x324 = 0) */
    if (SOLID_CRUSH_NOFIRST) h->crush = 0;
    /* ---- sides (main+0xe19390 l. 690-830, read 2026-11-17): both side sensors are cast at the same place (the
       one moving towards x_prev's other side first: left when x < x_prev; core+0x320 = the other one, the trailing
       side), main+0xe1f4a0 combines their records into dx, x = x0 + dx; then, if dx > 0 the right sensor (dx < 0 the
       left) is cast again from the new place and main+0xe1f4a0 combines once more (with the other side's record from
       the first cast) ---- */
    {
        /* the actor's step without its ride: only for SOLID_CONTACT_RIDE 0 (superseded 2026-11-15: main+0xe2e770 reads
           owner +0x234 - +0x308, the step WITH the ride) */
        float rdx0 = 0.0f, rdy0 = 0.0f;
        if (ground_last >= 1000) {
            if (s->has_g) solid_box_ride(&box[ground_last - 1000], s->gx, s->gy, &rdx0, &rdy0);
            else { rdx0 = box[ground_last - 1000].L - box[ground_last - 1000].pL; rdy0 = box[ground_last - 1000].B - box[ground_last - 1000].pB; } }
        else if (ground_last >= 0) {
            if (s->has_g) solid_top_ride(&top[ground_last], s->gx, s->gy, &rdx0, &rdy0);
            else { rdx0 = solid_top_dx_at(&top[ground_last], px); rdy0 = solid_top_dy(&top[ground_last]); }
        }
        int lead = (x < px) ? 1 : 0;
        float x0 = x;
        SolidSideRes R[2];
        solid_side_one(T, top, ntop, box, nbox, side, nside, side_last, s, px, py, x0, y, rdx0, rdy0, x0, y_cast, lead, 0, h, &R[lead]);
        solid_side_one(T, top, ntop, box, nbox, side, nside, side_last, s, px, py, x0, y, rdx0, rdy0, x0, y_cast, 1 - lead,
                       !(R[lead].fnd || R[lead].tch), h, &R[1 - lead]);
        for (int rep = 0; rep < 2; rep++) {
            float dx = 0.0f;
            if (R[0].fnd && R[1].fnd) {        /* main+0xe1f4a0: the record in the higher slot wins; equal slots: the one
                                                  that crossed properly (+2) if only one did, else the middle (core+0x2bc
                                                  bits 0/1, which cancel a middle move, are 0 here) */
                if (R[1].sl < R[0].sl) dx = R[0].pos - x0; else if (R[0].sl < R[1].sl) dx = R[1].pos - x0;
                else if (R[0].prp != R[1].prp) dx = (R[0].prp ? R[0].pos : R[1].pos) - x0;
                else dx = (R[0].pos + R[1].pos) * 0.5f - x0;
            }
            else if (R[0].fnd) dx = R[0].pos - x0;
            else if (R[1].fnd) dx = R[1].pos - x0;
            x = dx + x0;
            if (rep == 1 || dx == 0.0f) break;
            {   /* the side towards the move is cast again from the new place (core+0x320 unchanged: a contact only
                   when that side is the trailing one and the other side has not hit) */
                int d = dx > 0.0f ? 0 : 1;
                solid_side_one(T, top, ntop, box, nbox, side, nside, side_last, s, px, py, x, y, rdx0, rdy0, x0, y_cast, d,
                               d != lead && !(R[1 - d].fnd || R[1 - d].tch), h, &R[d]);
            }
        }
        for (int d = 0; d < 2; d++) h->side_id[d] = R[d].side_id;
        Rf[0] = R[0]; Rf[1] = R[1];
        if (R[0].fnd || R[0].tch) { h->flags |= SOLID_WALL_R; SOLID_NOTE_HIT(0, R[0].own, R[0].odx, R[0].ody); }
        if (R[1].fnd || R[1].tch) { h->flags |= SOLID_WALL_L; SOLID_NOTE_HIT(1, R[1].own, R[1].odx, R[1].ody); }
    }
    /* ---- after the sides the vertical place goes back to where it was before the casts (main+0xe19390 at
       0xe1a3f0: y = core+0x30c + the sides' y part), and feet and head are cast again from the final x (seen:
       0110820000, 224, 4,606: a landing found before the sides' push is undone) ---- */
    {
        uint32_t keep = h->flags & (SOLID_WALL_L | SOLID_WALL_R), cr = h->crush;
        h->flags = keep; h->ground_top = -1; h->ground_box = -1; h->ground_row = h->ground_tl = h->ground_tr = 0; h->gstat1 = 0; h->gnote = 0;
        h->hit_owner[2] = h->hit_owner[3] = -1; h->hit_odx[2] = h->hit_ody[2] = h->hit_odx[3] = h->hit_ody[3] = 0.0f;
        y = y_cast;
        /* (+0x3b4 bit 17 and +0x3b0 bit 8, which skip the test, are clear for the chamber's sensors) */
#if SOLID_VERT_PORT
        (void)sq;
        solid_vert_cast(T, top, ntop, box, nbox, ground_last, feet_last, s, px, py, x, &y, h, 0, 0, Rf, side, &M, &V);
        if (SOLID_OPP_PASS && SOLID_OPP_STALE && T && T->opp) T->opp[0] = (uint16_t)solid_opp_word(&V.Hs);
#else
        sq = solid_squeeze_test(Rf, box, side, s, x, y); h->sq = sq;
        solid_vert_cast(T, top, ntop, box, nbox, ground_last, feet_last, s, px, py, x, &y, h, 0, sq, 0, 0, &M, &V);
#endif
        h->crush |= cr;
    }
    h->x = x; h->y = y;
#if SOLID_STUCK
    if (solid_stuck(box, nbox, top, ntop, s, h, Rf, x)) {
        int free_ = 0;
        for (int d = 0; d < 4; d++) if (solid_owner_stuck(T, h->hit_owner[d])) free_ = 1;   /* (acc14) SOLID_OWNER_STUCK */
        if (!free_) { h->stuck = 1; h->x = px; h->y = py; } }
#endif
}
/* solid_query with the moving thing's feet-sensor flags: feet_flags = SOLID_NOMARGIN_SPRING for a spring (its
   core+0x3b8 = 0x86000000: bit 31 refuses the margin on another spring's top; seen: 0000000000, held spring 229 over
   the rising spring 238 on 2,863), 0 for a Bob-omb or a P-switch (0x6000000). */
static inline void solid_query_f(const SolidTiles *T, const SolidTop *top, int ntop, const SolidBox *box, int nbox,
                                 const SolidSide *side, int nside, const int *side_last, int ground_last, int feet_last,
                                 int feet_flags, const SolidSensors *s, float px, float py, float x, float y, SolidHit *h) {
    solid_query(T, top, ntop, box, nbox, side, nside, side_last, ground_last, (feet_last & 1) | feet_flags, s, px, py, x, y, h);
}

/* ---------------- the squash tests [G] (main+0xd827a0 sideways, main+0xd822a0 up and down; read) ----------------
   Called by the enemy update after the query (main+0x1290e30); a 1 kills with cause 0xd (main+0x128f500).
   Sideways: both side sensors hit something; if both hits are other actors' shapes with different owners, the
   owners' sideways steps must differ (|dx_R - dx_L| > 1.1920929e-07); and a crusher was hit by the left sensor
   (core+0x324 bit 1) or the right one (bit 0). Up and down: the feet and the head hit something, the same owner
   test on the vertical steps, and a crusher bit 2 or 3. Same owner on both sides: no squash (the shape flag that
   allows it, +0x26c bit 3 / bit 2, is clear on the chamber's shapes). Not modelled: core+0x2bc bit 2, the shapes'
   +0x269 bit 7 (clear here), the head-flag and camera conditions of main+0xd822a0.
   Returns 1 sideways, 2 up and down, 0 none. */
static inline int solid_pair_ok(const SolidHit *h, int a, int b, int vertical) {
    int oa = h->hit_owner[a], ob = h->hit_owner[b];
    if (oa > 0 && ob > 0) {
        float d;
        if (oa == ob) return 0;
        d = vertical ? (h->hit_ody[a] - h->hit_ody[b]) : (h->hit_odx[a] - h->hit_odx[b]);
        if (vertical) { float m = -d; if (0.0f <= d) m = d; if (m < 0.0099999998f) return 0; }   /* main+0xd822a0: 0.01 (main+0x2319308) */
        else if (-1.1920929e-07f <= d && d <= 1.1920929e-07f) return 0;                       /* main+0xd827a0 */
    }
    return 1;
}
/* main+0xd827a0 (sideways) and main+0xd822a0 (up and down, called with param 2 = 0: no camera test), read in full
   2026-11-17: the up/down test needs the feet hit and (a head hit or core+0x2b8 bit 22: the sides' shapes reach head
   height, SolidHit.sq), core+0x2b8 & 0x60020 clear (not modelled: not set by anything solid.h reports), and compares
   the two owners' vertical steps with 0.01, not 1.1920929e-07; then crusher bit 2, else bit 3 */
static inline int solid_squash(const SolidHit *h) {
    if (h->hit_owner[0] >= 0 && h->hit_owner[1] >= 0 && solid_pair_ok(h, 0, 1, 0) && (h->crush & 3u)) return 1;
    if (h->hit_owner[3] >= 0 && (h->hit_owner[2] >= 0 || h->sq > 0) && solid_pair_ok(h, 3, 2, 1) && (h->crush & 12u)) return 2;
    return 0;
}

#ifdef __cplusplus
}
#endif
#endif

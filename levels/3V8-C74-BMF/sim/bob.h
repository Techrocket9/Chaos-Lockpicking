/* bob.h: the parachute Bob-omb (profile 136) of 3V8-C74-BMF's chamber, one game update at a time, and the note
   blocks' bounce (profile 36) as far as it acts on what stands on a block.
   C99 / C++, header only, no allocation, no globals written. See bob.md for the rules and what is not handled.
   Build with -O2 -ffp-contract=off: every float operation below is one float32 operation of the game's code,
   and fmaf() stands exactly where the game has a fused multiply-add.

   One frame of the game, as far as a Bob-omb is concerned (bob.md, "Order inside a frame"):
     1. bob_blocks_frame()            the note blocks' own updates (they come before items and Bob-ombs);
                                      apply its launch / release masks with bob_note_launch() / bob_note_release()
     2. for each Bob-omb, newest (highest serial) first:
          bob_step_pre()              timers, the state's update, the move
          the collision query         bob_collide_simple() here (fixed tiles of the chamber only), or solid.h
          bob_step_post()
     3. the hit pass between actors   bob_ev_*() for what it does to a Bob-omb
   bob_step() = 2 for one Bob-omb with the simple collision.
   b->gap is set (and stays set) when something happens that the model has no rule for. */
#ifndef BOB_H
#define BOB_H
#include <stdint.h>
#include <math.h>
#include "claw_tables.h"   /* sead's sine table, computed from its definition (= the game's, bit for bit) */
#include "solid.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- the course as a Bob-omb meets it (bob.md, "The course") ---- */
#define BOB_FLOOR_Y   1344.0f      /* top of the note blocks (row 83) */
#define BOB_WALL_L    48.0f        /* right face of the left wall (tile x 2) */
#define BOB_WALL_R    384.0f       /* left face of the right wall (tile x 24) */
#define BOB_CEIL_Y    1568.0f      /* underside of the one-way ceiling (row 98) */
#define BOB_HALF_W    7.9f         /* side sensors at x -+ 7.9 */
#define BOB_HEAD      15.9f        /* head sensor at y + 15.9 */
#define BOB_FOOT_W    4.0f         /* feet sensor from x - 4 to x + 4 */
#define BOB_NOTE_X0   3            /* note blocks: tile x 3..23 */
#define BOB_NOTE_X1   23

/* gaps (bits of Bob.gap) */
#define BOB_GAP_STATE     1u       /* a state other than 0, 2, 12, 16 */
#define BOB_GAP_SUB       2u       /* a sub-state without a rule (state 12 other than SideBound) */
#define BOB_GAP_BLOCK     4u       /* a note block touched in a phase without a rule */

/* ---- note blocks ---- */
typedef struct BobBlock {
    int32_t  t0;                   /* frame of the last trigger (bounce actor made, or set off again); BOB_BLOCK_IDLE = none */
    uint8_t  phase, cd;            /* rider component +8, +0xc */
    uint32_t cur, prev, done;      /* riders (bit = rider id): touching this frame, last frame, already launched */
    uint32_t maker;                /* model: nonzero when the bounce actor was made at t0 (the maker's rider bit, or any
                                      nonzero value), 0 when it was set off again; callers that set t0 themselves set it */
} BobBlock;
#define BOB_BLOCK_IDLE (-1000000)
typedef struct BobBlocks { BobBlock tile[32];                        /* index = tile x */
    uint32_t xrel, xlaunch;   /* (acc10) a set-off's pass (main+0x138b5d0) lets go / launches riders other than the toucher:
                                 their bits, for the caller to apply (bob_note_release / bob_note_launch) and clear */
    uint32_t out;             /* (acc14) bit tx: the block's actor is out and its tile is out of the course's map (from the
                                 touch that made it to Wait's enter at age 17, main+0x138a2b0 -> main+0x1388e20 writes the
                                 tile back): solid.h SolidTiles.nout. Kept by bob_block_touch_at and bob_blocks_frame only */
} BobBlocks;

#define BOB_HAS_STOUCH 1   /* Bob.stouch (mach4): chamber.h's ch_side_launch uses it when defined */
typedef struct Bob {
    /* actor */
    float    x, y;               /* +0x230 +0x234: middle of the feet */
    float    ox, oy;             /* +0x304 +0x308 at the start of its next update: the place its last update left
                                    (kept apart because a claw writes x, y before the update) */
    float    vx, vy;             /* +0x23c +0x240 */
    uint32_t roll;               /* +0x264: angle, 2^32 = one turn (parachute swing) */
    uint32_t dir;                /* +0x26c: 0 = facing right, 1 = left */
    float    spd;                /* +0x274: horizontal speed in use */
    float    spd_tgt;            /* +0x278 */
    float    vmax;               /* +0x27c: fall speed limit (negative) */
    float    grav;               /* +0x280 */
    float    acc;                /* +0x284 */
    int32_t  t2bc;               /* +0x2bc: small timer (5 at a note-block launch) */
    int32_t  t2e4;               /* +0x2e4: 2 when a carrier's side has just thrown it */
    float    carry;              /* +0x320: sideways speed kept from what it stood on */
    int32_t  state;              /* +0x400 */
    int32_t  state_n;            /* +0x404: updates in this state */
    int32_t  state_prev;         /* +0x408 */
    int32_t  state_prev_n;       /* +0x40c */
    uint32_t f520, f524, f528;   /* +0x520 +0x524 +0x528 */
    int32_t  t53c;               /* +0x53c: turn timer */
    uint32_t f540;               /* +0x540 */
    uint64_t f658, f660;         /* +0x658: contact flags of this update, +0x660: of the one before */
    float    land_vy;            /* +0x668: vy when it touched down */
    float    ceil_vy;            /* +0x66c */
    float    carry_out;          /* +0x67c */
    int32_t  carry_n;            /* +0x680 */
    int32_t  tc38, tc3c;         /* +0xc38 +0xc3c: timers set by a throw (4, 5) */
    /* state 0 (walk): sub-state machine at s0+0x20 */
    int32_t  s0_sub;             /* s0+0x28: 1 Fall, 2 Walk, 3 Turn */
    int32_t  s0_n;               /* s0+0x2c */
    /* state 2 (parachute) */
    int32_t  s2_sub;             /* s2+0x28: 2 = Fall */
    int32_t  s2_n;               /* s2+0x2c */
    uint32_t p_phase;            /* s2+0x74 */
    float    p_speed;            /* s2+0x78: degrees a update */
    float    p_centre;           /* s2+0x7c */
    float    p_last;             /* s2+0x80 */
    float    p_delta;            /* s2+0x84 */
    uint8_t  p_flags;            /* s2+0x8c */
    /* state 12 (thrown) */
    /* state 16 (held by a claw) */
    int32_t  s16_sub;            /* s16+0x28 (state object at +0x4898): 1 Carried, 2 WaitInAir */
    int32_t  s16_n;              /* s16+0x2c */
    uint8_t  s16_timer;          /* s16+0x68: WaitInAir's count, 10 at its start */
    uint8_t  claw_free;          /* model: the claw has let go while it touched nothing (the carry component's
                                    state, comp+0x28 = 0 / comp+0x40 bit 0, is not kept) */
    int32_t  s12_sub;            /* s12+0x28: 2 = SideBound */
    int32_t  s12_n;              /* s12+0x2c */
    uint32_t s12_flags;          /* s12+0x68: 1 = has touched the ground, 2, 4 */
    float    s12_t;              /* s12+0x6c */
    /* model bookkeeping */
    int32_t  on_id;              /* id of the solid shape it stood on at the end of the last update, -1 none
                                    (the game: the chosen feet record's owner, core+0x880 + 0x38 * core+0x3d0) */
    int32_t  feet_last;          /* its feet touched anything at the last update (core+0x2b8 bit 0) */
    int32_t  squash;             /* set by the last collision: 1 squashed sideways, 2 up and down (the game kills
                                    it then: death kind 5, cause 0xd; the death itself is not modelled) */
    int32_t  hit_owner[4];       /* the last collision's per-sensor hit owners and crusher bits (SolidHit), kept for checks */
    uint32_t hit_crush;
    int32_t  side_last[2];       /* what stopped the right / left sensor at the last update: a SolidSide id,
                                    -2 something else, -1 nothing (the side records' owners, core+0x3c4/0x3c8) */
    float    plat_dx;            /* the sideways step taken over from that box in this update's move (+0x254) */
    uint32_t gap;
    int32_t  t2e0;               /* +0x2e0: 25 (top) or 15 (side) after a P-switch bounced off it (hit.h hit_item_enemy),
                                    down by one each update in the actor base's prologue main+0x8d7c70 (read), before the state runs */
    float    gx, gy;             /* the hit point of the chosen feet record (core record +0xc/+0x10) when on_id is a
                                    shape: the ride step at the next update is computed from it (solid_top_ride) */
    int32_t  on_box;             /* on_id names a SolidBox (a P-switch's box), not a SolidTop (as item.h) */
    int32_t  on_pt;              /* that feet record was pushed through: no ride from it (as item.h) */
    int32_t  gstat1;             /* 1 + the solid_static index of the static shape of the chosen feet record (SolidHit.gstat1),
                                    0 none: solid.h's floor-polyline margin at the next query (added by the collision worker) */
    uint32_t stouch[2];          /* its last query's SolidHit.stouch (the side shapes each side sensor's casts hit) (mach4) */
    uint32_t fcfc;               /* +0xcfc, only bit 24 kept (acc7): set by a note-block launch (main+0x1290900), cleared
                                    after the update by main+0x128b250(actor, 2) (mask 0x2e47f7b9); read by the parachute's
                                    post-collision hook main+0x10581a0 (bob_state_hook) */
    int32_t  down_kind;          /* (acc12) the Basic handler's Down sub-state's kind (handler +0x6c): 1 a block's bump, 0 at rest */
    uint32_t bump_face;          /* (acc12) +0x2c0: the bump attack's facing (main+0x138dc50: 1 when its centre is left of the block's) */
    int32_t  fuse_st;            /* (acc13) the fuse component (actor+0xd20, vtable main+0x28bb488): comp+0x10, 0 unlit, 3 burning
                                    (1 lit lasts no update here: the update moves it to 3 at once) */
    int32_t  fuse_n;             /* (acc13) comp+0x8: the frames left (main+0x1085c10: 240 at the lighting) */
    int32_t  fuse_die;           /* (acc13) set by bob_step_pre when the fuse ran out in this update (the caller kills it) */
} Bob;

static inline float bob_bits(uint32_t u) { union { uint32_t u; float f; } c; c.u = u; return c.f; }
/* sine / cosine of a 32-bit angle, as the game's table lookup (the multiplication by 2^-24 is exact, so the
   two orders the game uses give the same float) */
static inline float bob_sin(uint32_t a) {
    const float *e = claw_sin_tbl[a >> 24];
    float t = (float)(a & 0xffffffu) * 5.9604645e-08f;
    return e[0] + t * e[1];
}
static inline float bob_cos(uint32_t a) {
    const float *e = claw_sin_tbl[a >> 24];
    float t = (float)(a & 0xffffffu) * 5.9604645e-08f;
    return e[2] + t * e[3];
}
static inline float bob_dirf(uint32_t dir) { return dir == 1 ? -1.0f : 1.0f; }   /* table at main+0x2319ae8: {1, -1} */

/* ================= note blocks (rider component main+0x13955d0, 0x1396470; the enemy's side 0x128cd40, 0x1290900) ===== */
static inline void bob_blocks_init(BobBlocks *B) {
    B->xrel = B->xlaunch = 0; B->out = 0;
    for (int i = 0; i < 32; i++) { B->tile[i].t0 = BOB_BLOCK_IDLE; B->tile[i].phase = 0; B->tile[i].cd = 0; B->tile[i].cur = B->tile[i].prev = B->tile[i].done = 0; B->tile[i].maker = 0; }
}
/* what a block does to an enemy or item standing on it: hold (vtable +0x1f0), launch (+0x1f8), let go (+0x200) */
static inline void bob_note_hold(Bob *b) {
    if ((b->f524 & 0x401000u) != 0x1000u) { b->f524 |= 0x100000u; b->f658 |= 0xbu; }
}
static inline void bob_note_launch(Bob *b) {
    if (!(b->f658 & 8u)) { b->f524 &= ~0x100000u; return; }
    if (b->f524 & 0x1000u) return;
    b->f524 &= 0xffe7ffffu;
    if (b->t2bc < 6) b->t2bc = 5;
    b->f658 &= 0xfffffffffffffe30ull;
    b->fcfc |= 0x1000000u;                                /* (acc7: main+0x1290900, read) */
    b->vy = 5.7f;
    b->f528 |= 0x4000u;
}
/* the state's post-collision hook (state object vtable +0x38, called by main+0x1290e30 after the query; nothing for
   states 0 and 12). State 2 (the parachute): main+0x10581a0 (read 2026-11-16, acc7), with the version level > 0 (5
   here): s2+0x8c bit 2 is cleared when (+0x658 bit 3 clear and +0x660 bit 3 set) or (+0x658 bit 2 clear and +0x660 bit
   2 set) or +0xcfc bit 24 is clear, else set; bob_para_exec ends the descent at the next update when it is set
   (main+0x1058d00). So a parachute Bob-omb launched by a note block it lands on (a set-off launching it in its own
   query: +0x658 bits 0..3 cleared, so no other end condition) ends its descent on the next update (0210408001 and five
   more of the 3+ set, Bob-omb 221 at 2,832). States 16 and 12's hooks: not read here (the inventory). */
static inline void bob_state_hook(Bob *b) {
    if (b->state == 2) {
        if ((!(b->f658 & 8u) && (b->f660 & 8u)) || (!(b->f658 & 4u) && (b->f660 & 4u)) || !(b->fcfc & 0x1000000u)) b->p_flags &= (uint8_t)~4u;
        else b->p_flags |= 4u;
    }
}
static inline void bob_note_release(Bob *b) { b->f524 &= ~0x100000u; }
/* one pass of the rider component; state5 = the bounce actor is in its last three updates */
static inline void bob_block_process(BobBlock *k, int v_nonneg, int state5, uint32_t *launch, uint32_t *release) {
    if (k->phase == 2) {
        if (k->cd) k->cd--;
        if (state5) { *release |= k->prev & ~k->cur; k->phase = 3; }
    } else if (k->phase == 1) { k->phase = 2; k->cd = 3; }
    else if (k->phase == 0 && v_nonneg) k->phase = 1;
    if (k->phase != 3) { uint32_t m = k->prev & ~k->cur & ~k->done; *launch |= m; k->done |= m; }
    {
        int n = k->phase; if (n == 2) n = k->cd;
        if (n != 0) { uint32_t m = k->cur & ~k->done; *launch |= m; k->done |= m; }
    }
    k->prev = k->cur; k->cur = 0;
}
/* The note blocks' part of frame t, before any item or Bob-omb moves. *launch / *release get the riders (bits) to
   pass to bob_note_launch() / bob_note_release() (or the item's equivalents), release first.
   The bounce actor's states (read; table built at main+0x1386488): 0 Wait (update 0x138a360, exit 0x138a2b0),
   2 BoundDown (enter 0x138a5f0, update 0x138a6a0, exit 0x138a770), 5 OnpuBoundDelay (enter 0x138b550: timer +0x4b8 = 3,
   update 0x138b570, exit 0x138b5d0). The rider pass 0x13955d0 (= bob_block_process) runs:
   - made fresh (a = 0 in Wait): a = 1 Wait's update changes to BoundDown, no pass; a = 2 BoundDown's first update
     (+0x54 bit 0) and a = 3..14 its later ones: motion, then a pass; at a = 14 the motion ends (0x138f6d0) and it changes
     to OnpuBoundDelay after the pass; a = 15, 16, 17 OnpuBoundDelay's update: a pass (the actor state is 5 now), timer
     down; at a = 17 the timer reaches 0: Wait again (exit 0x138b5d0 clears the component);
   - set off again (a touch at a = 14..16, 0x138d6b0): the exit pass of OnpuBoundDelay, then BoundDown at once; at a = 1
     BoundDown's first update with the previous state 5 runs only a pass (0x138a6a0's tail call), from a = 2 as above. */
static inline void bob_blocks_frame(BobBlocks *B, int t, uint32_t *launch, uint32_t *release) {
    *launch = 0; *release = 0;
    for (int i = BOB_NOTE_X1; i >= BOB_NOTE_X0; i--) {
        BobBlock *k = &B->tile[i]; int a = t - k->t0;
        if (a < 1 || a > 17) { if (a > 17) { k->t0 = BOB_BLOCK_IDLE; B->out &= ~(1u << i); } continue; }
        if (a == 1 && k->maker) continue;                  /* fresh: Wait's update, no pass */
        bob_block_process(k, a >= 8, a >= 15, launch, release);   /* +0x4c0 >= 0: the motion's speed first reaches 0.18 at
                                                              a = 8 (bob_bounce_y), 0 in OnpuBoundDelay, -4.3 at a = 1 after a set-off */
        if (a == 17) { B->out &= ~(1u << i); k->t0 = BOB_BLOCK_IDLE; k->phase = 0; k->cd = 0; k->cur = k->prev = k->done = 0; }   /* Wait again; the
                                                              tile is at rest for this frame's landings */
    }
}
/* A rider's feet touch the floor on tile `tx` in frame t (called from the collision query, left tile first).
   Returns 1 if the rider is to be held (bob_note_hold), 2 if it is also launched at once (hold, then launch). */
/* The bounce actor's motion (main+0x138f6d0, read; started by BoundDown's enter 0x138a5f0 -> 0x138f990(.., 3)):
   speed +0x4c0 = -4.3 at the start, each BoundDown update moves it towards +0x4c4 = 4.3 by +0x4c8 = 0.64 and adds it to
   the offset +0x4cc; y = 1328 + offset (row 83's top less 16); it ends (BoundDown -> OnpuBoundDelay) when the offset is
   above 0 again (a = 14). a = 2..13 here; *v gets the speed after the update of age a (the rider pass's "+0x4c0 >= 0").
   Checked equal to the dumps' y for every age. */
static inline float bob_bounce_y(int a, float *v_out) {
    float v = -4.3f, off = 0.0f;
    for (int i = 2; i <= a; i++) { float n = v + 0.64f; v = (4.3f <= n || n < v) ? 4.3f : n; off = v + off; }
    if (v_out) *v_out = v;
    return 1328.0f + off;
}
/* ey: the lander's feet after its move (the feet ray's end). While the block is below its place the feet still
   meet the bounce actor's top when they come down to it (seen: 0000000001, Bob-omb 223 on 3,582 at a = 13): it is
   registered and held as on a block at rest. */
static inline int bob_block_touch_at(BobBlocks *B, int t, int tx, uint32_t rider, uint32_t *gap, float ey) {
    BobBlock *k; int a, held = 0;
    if (tx < BOB_NOTE_X0 || tx > BOB_NOTE_X1) return 0;
    k = &B->tile[tx]; a = t - k->t0;
    if (a < 0 || a >= 17) {                                /* at rest: the bounce actor is made */
        k->t0 = t; k->phase = 0; k->cd = 0; k->cur = k->prev = k->done = 0; k->maker = rider; B->out |= 1u << tx;
        return 0;
    }
    uint32_t was = (k->cur | k->prev) & rider;             /* registered at the last update (at a = 14 no pass has moved
                                                              cur into prev yet) */
    if (a >= 2 && a <= 13) {                               /* below its place: the fixed tile, and the bounce top if reached */
        if (!(ey <= bob_bounce_y(a, 0) + 16.0f)) return 0;
        if (!(k->done & rider)) { k->cur |= rider; if (!(k->prev & rider)) held = 1; }
        return held;
    }
    /* a = 0 (made by an earlier touch in this frame) registers and holds like any other: main+0x1396470 (read); the
       fresh actor runs no pass at a = 1, so a rider registered now is first rotated by the pass at a = 2 */
    if (!(k->done & rider)) {                              /* main+0x1396470 */
        k->cur |= rider;
        if (!(k->prev & rider)) held = 1;
    }
    if (a >= 14 && a <= 16) {                              /* in its last state: set off again (main+0x138d6b0), which first
                                                              runs one pass of the riders with the old state */
        uint32_t launch = 0, release = 0;
        bob_block_process(k, 1, 1, &launch, &release);
        k->t0 = t; k->phase = 0; k->cd = 0; k->cur = k->prev = k->done = 0; k->maker = 0;
        (void)was;
        /* a rider registered at the last update is not held again (0x1396470 finds it in the previous list) but is
           launched by the pass; its +0x658 bit 3 is clear during the query, so the launch only clears +0x524 bit 20
           (seen: items 229 at 2,700 in 0000000001 and 238 at 4,405 in 0000441002) */
        /* (acc10) the pass's other riders are let go / launched as well, at once (08c1248128 at 4,583: Bob-omb 222 sets
           tile 4's block off; 224, registered there at the last update and now off it, is let go: +0x524 bit 20) */
        B->xrel |= release & ~rider; B->xlaunch |= launch & ~rider;
        if (launch & rider) return held ? 2 : 3;
        return held;
    }
    (void)gap;                                             /* a second rider on the frame the actor is made (or set off
                                                              by an item before it): registered and held (seen:
                                                              1001000041, 223, 2,636) */
    return held;
}
/* (acc14) the box of a note block whose actor is out (solid.h SOLID_NOTE_BOX): its bottom at age a (a = t - t0; the
   motion from a = 2 to 13, at rest otherwise: main+0x138f6d0 / BoundDown's exit resets the offset), and the touch of
   a chosen feet record on it: the box's feet callback main+0x138ceb0 -> main+0x138cec0 registers the rider
   (main+0x1396470) and asks for the bound, as on the tile; reached by definition (the feet are on its top). Seen:
   07bf880900 coin 352 on 2,834 (+0x524 bit 20 set, +0x658 0xb) */
static inline float bob_note_box_y(int a) { return (a >= 2 && a <= 13) ? bob_bounce_y(a, 0) : 1328.0f; }
static inline int bob_note_box_touch_m(BobBlocks *B, int t, const SolidHit *h, const SolidBox *box, uint32_t rider, uint32_t *gap, uint32_t tiles_done) {
    int tx;
    if (!B) return 0;
    if (SOLID_NBOX_TOUCH) {   /* (acc17) every note block's box the final feet cast hit that the tile loop has not touched (tiles_done), left
                                 first; the strongest answer (1 hold, 2 hold and launch, 3 launch) */
        int k = 0; uint32_t m = h->nbtouch & ~tiles_done;
        if ((h->flags & SOLID_ON_BOX) && (h->flags & SOLID_GROUND)) { tx = solid_note_box_tile(box[h->ground_box].id); if (tx >= 0) m |= 1u << tx; }
        for (tx = BOB_NOTE_X0; tx <= BOB_NOTE_X1; tx++) if (m >> tx & 1u) { int q = bob_block_touch_at(B, t, tx, rider, gap, -3.0e38f); if (q > k) k = q; }
        return k;
    }
    if (!(h->flags & SOLID_ON_BOX) || !(h->flags & SOLID_GROUND)) return 0;
    tx = solid_note_box_tile(box[h->ground_box].id);
    if (tx < BOB_NOTE_X0 || tx > BOB_NOTE_X1) return 0;
    return bob_block_touch_at(B, t, tx, rider, gap, -3.0e38f);
}
static inline int bob_note_box_touch(BobBlocks *B, int t, const SolidHit *h, const SolidBox *box, uint32_t rider, uint32_t *gap) { return bob_note_box_touch_m(B, t, h, box, rider, gap, ~0u); }
static inline int bob_block_touch(BobBlocks *B, int t, int tx, uint32_t rider, uint32_t *gap) {
    return bob_block_touch_at(B, t, tx, rider, gap, 3.0e38f);
}

/* ================= state changes (main+0x8b9320: exit of the old state, enter of the new, no execute this update) ===== */
static inline void bob_s0_set_sub(Bob *b, int sub) {
    /* sub-state enter functions: Walk 0x1050c20 (acc = 0), Turn 0x1050d50 */
    b->s0_sub = sub; b->s0_n = 0;
    if (sub == 2) b->acc = 0.0f;
    else if (sub == 3) { b->dir ^= 1u; b->t53c = 8; b->f540 = 0; b->acc = 0.0f; }
}
static inline void bob_exit_state(Bob *b) {
    if (b->state == 2) {                                   /* 0x1058200 and the Fall sub-state's 0x10589c0 */
        b->s2_sub = 0; b->s2_n = 0;
        b->f520 &= ~0x10000000u;
        b->roll = 0; b->grav = -0.1875f; b->vmax = -4.0f; b->spd = 0.0f; b->f528 &= ~4u;
    } else if (b->state == 0) {                            /* 0x1050ab0 */
        b->s0_sub = 0; b->s0_n = 0; b->f528 &= ~0x2000000u;
    } else if (b->state == 12) {                           /* 0x1051c40 and the sub-state's 0x1081980 */
        b->s12_sub = 0; b->s12_n = 0;
        b->acc = 0.0f; b->grav = -0.1875f; b->f524 &= ~0x18u; b->f528 &= ~0x200000u;
    } else if (b->state == 16) {                           /* Carried's exit 0x1055770 (WaitInAir's 0x1055820: nothing here) */
        if (b->s16_sub == 1) { b->carry = 0.0f; b->f524 &= ~0x100u; }
        b->s16_sub = 0; b->s16_n = 0; b->claw_free = 0;
    }
}
static inline void bob_change_state(Bob *b, int to) {
    bob_exit_state(b);
    b->state_prev = b->state; b->state_prev_n = b->state_n; b->state = to; b->state_n = 0;
    if (to == 0) {                                         /* main+0x10837e0, the plain case */
        b->f528 |= 0x2000000u;
        bob_s0_set_sub(b, (b->f658 & 1) ? 2 : 1);
    } else if (to == 16) {                                 /* held by a claw: sub-state Carried, enter 0x1055610 */
        b->s16_sub = 1; b->s16_n = 0; b->claw_free = 0;
        b->acc = 0.0f; b->spd = 0.0f; b->vy = 0.0f; b->f524 |= 0x100u;
    } else if (to != 12) b->gap |= BOB_GAP_STATE;
}
/* state 16 (main+0x10554b0 -> the sub-state's update). Carried 0x10556a0: once the claw has let go of it while it
   touched nothing (claw_free), sub-state WaitInAir (enter 0x10557b0: acc, spd, vy = 0, timer = 10; the new sub-state
   does not run this update). WaitInAir 0x10557e0: the timer counts down; on its last count, or when +0x658 & 0xc
   or +0x528 bit 19, state 0 (the plain case: +0x520 bits 28 and 25 are clear here). Returns 1 if the state changed. */
static inline int bob_held_exec(Bob *b) {
    if (b->s16_sub == 1) {
        if (b->claw_free) {
            b->carry = 0.0f; b->f524 &= ~0x100u;           /* Carried's exit */
            b->s16_sub = 2; b->s16_n = 0;
            b->acc = 0.0f; b->spd = 0.0f; b->vy = 0.0f; b->s16_timer = 10;
            return 2;
        }
        return 0;
    }
    if (b->s16_sub == 2) {
        uint8_t c = b->s16_timer;
        if (c != 0) b->s16_timer = (uint8_t)(c - 1);
        if (c != 0 && c != 1 && !(b->f658 & 0xcu) && !(b->f528 & 0x80000u)) return 0;
        bob_change_state(b, 0);
        return 1;
    }
    b->gap |= BOB_GAP_SUB;
    return 0;
}
/* what the claw does to the Bob-omb (claw.md; the claw updates before it in the same frame):
   take (0x10be9c0): state 16 at once (z += 0.1 is not kept); place: the claw writes x, y = hand + (0, -21) in its
   update and again in its second half; let go (0x10beb20): if the Bob-omb touches nothing ((+0x658 & 0xc000c) == 0,
   +0x528 bit 19 and +0x52c & 0x500000 clear) it stays in state 16 and Carried turns into WaitInAir on its update;
   otherwise its state is changed at once (to 0 here; 1, 2, 6 or 0x11 under flags not seen). */
static inline void bob_ev_claw_take(Bob *b) { bob_change_state(b, 16); }
static inline void bob_ev_claw_place(Bob *b, float x, float y) { b->x = x; b->y = y; }
/* the claw's second half (after the Bob-omb's update): +0x304/+0x308 of the next update will be this place */
static inline void bob_ev_claw_place_after(Bob *b, float x, float y) { b->x = x; b->y = y; b->ox = x; b->oy = y; }
static inline void bob_ev_claw_release(Bob *b) {
    if (b->state != 16) return;                          /* thrown out of the hand by a carrier first (state 12): kept
                                                            (chamber 0000000001 222 at 4,317, 0000441002 221 at 4,317) */
    if (!(b->f658 & 0xc000cull) && !(b->f528 & 0x80000u)) b->claw_free = 1;
    else bob_change_state(b, 0);
}

/* ================= state 2: the parachute (main+0x1058540, in the order of the machine code) ================= */
static inline int bob_para_exec(Bob *b) {                  /* returns 1 when the state changed */
    const float K0 = 0.0f;
    if (!(b->f658 & 0x1000000ull) && !(b->f528 & 4u)) b->f528 |= 4u;
    {
        uint64_t mask = (b->spd >= 0.0f) ? 0x2000u : 0x1000u;
        if ((b->f658 & mask) && !(b->f660 & mask) && !(b->p_flags & 2)) {
            b->p_speed = b->p_speed + b->p_speed; b->p_flags |= 2;
        }
    }
    float speed = b->p_speed;
    float t = speed * 2147483648.0f; t = t / 180.0f;
    b->p_phase += (uint32_t)(int32_t)t;
    float sn = bob_sin(b->p_phase);
    float sw = sn * 24.0f; sw = b->p_centre + sw;
    float d = sw - b->p_last;
    b->p_last = sw;
    float used = d;
    if (b->p_flags & 2) {
        float m = d * b->p_delta;
        if (m <= 0.0f) { b->p_speed = speed * 0.5f; b->p_flags &= (uint8_t)~2; }
        else used = 0.0f;
    }
    b->p_delta = d;
    b->spd = used;
    /* the body turns to its new roll about a point L px above the feet */
    float r = sn * 15.0f; r = r * 2147483648.0f; r = r / 180.0f;
    uint32_t rz = b->roll;
    uint32_t dr = (uint32_t)(int32_t)r - rz;
    float sx = bob_sin(0), cx = bob_cos(0), sy = bob_sin(0), cy = bob_cos(0);   /* pitch +0x25c and yaw +0x260 are 0 */
    float sz = bob_sin(rz), cz = bob_cos(rz);
    float m10 = cy * sz;
    float q = sx * sy;
    float q7 = q * cz, q17 = cx * cz, q21 = cx * sz;
    float q4 = q * sz, q16 = sx * sz, q23 = sy * q21;
    float m01 = q7 - q21, m11 = q4 + q17;
    float q17b = sy * q17, q2 = sx * cz;
    float m00 = cy * cz;
    float z20 = m00 * K0, z24 = m10 * K0;
    float m02 = q16 + q17b, m12 = q23 - q2;
    float L = (b->p_flags & 2) ? 0.0f : 30.0f;
    float T0 = z20 + m01 * L; T0 = m02 * K0 + T0;
    float T1 = z24 + m11 * L; T1 = m12 * K0 + T1;
    float sd = bob_sin(dr), cd = bob_cos(dr);
    T0 = T0 + K0; T1 = T1 + K0;
    float a0 = fmaf(sd, m01, cd * m00), a1 = fmaf(cd, m01, (-sd) * m00);
    a0 = fmaf(K0, m02, a0); a1 = fmaf(K0, m02, a1);
    a0 = K0 + a0; a1 = K0 + a1;
    float a2 = K0 + fmaf(1.0f, m02, fmaf(K0, m01, K0 * m00));
    float dx = K0 * a0 - L * a1; dx = dx + K0 * a2; dx = T0 + dx;
    float b0 = fmaf(sd, m11, cd * m10), b1 = fmaf(cd, m11, (-sd) * m10);
    b0 = fmaf(K0, m12, b0); b1 = fmaf(K0, m12, b1);
    b0 = K0 + b0; b1 = K0 + b1;
    float b2 = K0 + fmaf(1.0f, m12, fmaf(K0, m11, K0 * m10));
    float dy = K0 * b0 - L * b1; dy = dy + K0 * b2; dy = T1 + dy;
    b->x = dx + b->x;
    b->y = dy + b->y;
    b->roll = dr + b->roll;
    /* end of the descent (0x1058d00 -> 0x1058c70) */
    if ((b->p_flags & 4) || (b->f658 & 1) || (!(b->f658 & 8) && (b->f660 & 8)) || (!(b->f658 & 4) && (b->f660 & 4))) {
        bob_change_state(b, 0);
        return 1;
    }
    return 0;
}

/* ================= (acc12) the hit from below: a breaking coin block's bump (attack 10) =================
   main+0x8d7c70 finds +0x2bc = 8 (set by the block's bump attack main+0x138dc50 in an earlier query), writes 7 and calls
   vtable +0x140 = main+0x128c510: no hit while rising in state 9, with +0x521 bit 2, or for a reaction Invalid / Pass
   (not these); else the hit request main+0x128f500 with attack 10 and the facing +0x2c0, which reaches the Basic
   handler's hit main+0x1083d00: +0x26c = the
   facing, +0x274 = sign * 1.5, +0x240 = 3.0, +0x284 = 0, kind 1, then Down (sub-state 4) whose enter main+0x1084420
   lights the fuse (its explosion comes about 238 updates later: past CH_END, not modelled), sets +0x528 bit 21,
   gravity -0.1875, +0x278 = 0, +0x53c = 0. (acc12 took it in state 0 only; acc17: states 12 and 16 too, see
   BOB_BUMP_S12 / BOB_BUMP_S16 below.) Checked on 18c0026110 Bob-omb
   222 at 4,934 (vx 1.5, vy 2.8125, then gravity). */
#ifndef BOB_BUMP
#define BOB_BUMP 1
#endif
/* (acc17) BOB_BUMP_S12: the bump in state 12 (thrown) [G, read: main+0x128f500, main+0x123bd20, main+0x123aca0 in full
   (decomp303), the handlers' vtables main+0x28ba190 (state 12) and main+0x28bac80 (state 0)]. The block's attack sets
   +0x2bc = 8 whatever the state (dump acc17d16: 8 in state 12). The hit request main+0x128f500 lets the current state's
   handler map the reaction (vtable +0x78: the same code in states 0 and 12: 4, or 7 with a lit fuse; state 16 answers 8 =
   no hit) and for 4 / 7 calls main+0x123bd20 -> main+0x123aca0. There, for reaction 4 (attack 10 is not in the mask
   0xb00000000f): main+0x128ea90, main+0x128f0a0 and main+0x1290a30 (nothing for a Bob-omb outside state 2), and when the
   state is not 0 or 6 (and +0x532 bit 3 is clear: TAKEN as clear, not looked for) the state's vtable +0xb0 (main+0x1047d40
   for state 12: returns 1, does nothing) and the change to the normal state main+0x1298b90(actor, 0) = state 0; then the
   CURRENT state's hit, vtable +0x50: now state 0's main+0x1083d00, the same bump as in state 0 (bob_bump_hit).
   NOT ported: a lit fuse in state 12. If +0x6a8 has bit 10 then (see BOB_BUMP_S16) the reaction is 7: no change of state
   in main+0x123aca0, and state 12's own +0x50 (main+0x10813f0) is a tail call of main+0x1298b90(actor, the hit's record):
   state 0 without the throw, its enter given a parameter (not read). The model leaves a lit Bob-omb in state 12 alone.
   Seen: 00aa7a0240@111 Bob-omb 222 at 4,931 / 4,932 (dump acc17d16: +0x2bc 8 in state 12, then state 0, vx -1.5, vy 3 less
   gravity, +0x528 0x2200000). */
#ifndef BOB_BUMP_S12
#define BOB_BUMP_S12 1
#endif
/* (acc17) BOB_BUMP_S16: the same in state 16 (held by a claw, or let go and not landed yet) [G, read as above; the
   Carried handler's vtable main+0x28b9b28: +0xb0 = main+0x1080140 only moves a bit of the fuse component (+0x228 bit 1 ->
   bit 0), +0x78 = main+0x1047cd0 answers 8 = no hit]. The handler's +0x78 is asked only when the actor's +0x6a8 has the
   attack's bit, and +0x6a8 gets its bits (from a global mask, main+0x2bc66c8, not read) where a fuse is lit (main+0x10814d0,
   main+0x10817e0): so an UNLIT held Bob-omb takes the bump like any other (state 0, thrown; the claw's second half
   follows it on that update and the claw lets go on the next: the existing "knocked out of the hand" path), and for a
   lit one in state 12 or 16 the answer depends on that mask: NOT ported (the model leaves those alone).
   Seen, live logs only (no dump): 3072b01600@104 (held-out) and 174ad80000@108: claw 237's Bob-omb at 4,932, the game's
   Bob-omb and hand 1.5 to the side and 2.8125 above the swing's place. */
#ifndef BOB_BUMP_S16
#define BOB_BUMP_S16 1
#endif
/* (acc13) the fuse (main+0x10853b0, the component's update, vtable +0x20; read in the machine code): called first thing in the move main+0x1290e30 (0x1290e5c..0x1290e74, whenever
   +0x4e8 is set: every Bob-omb update that reaches the move), so after the state's execute and the ride, before the
   position step. It counts +0x8 down by one (unless -1, or held by a player: no player here), then by +0x10: 1 (lit)
   goes to 3 in the same call (sounds only); 3 with frames left does nothing that the model keeps (+0x15, the scroll edge
   rule, is only set in SMW / 3D World: 0 here); 3 with none left sends the Die request main+0x128e8f0 (kind 5, cause -1,
   the explosion: death info 5 / -1). So a Bob-omb lit on update U dies on U + 239 (dump labels; checked: 0a92204201
   Bob-omb 222 bumped 4,933, death log 5,171 = label 5,172; 18c0026110 222 bumped 4,934, log 5,172). The lit fuse also
   sets +0x534 bit 29 and makes the spark (presentation). The death's place is where the ride left it (the death log of
   18c0026110: 261.42 after a ride of -0.65 in that update); the rest of that update is not modelled (it is dead:
   state 4, the model does not move a dead Bob-omb). */
#ifndef BOB_FUSE
#define BOB_FUSE 1
#endif
static inline void bob_bump_hit(Bob *b, uint32_t facing) {
    if (b->state != 0 || (b->f520 & 0x400u)) return;
    b->dir = facing; b->spd = bob_dirf(facing) * 1.5f; b->vy = 3.0f; b->acc = 0.0f; b->down_kind = 1;
    b->s0_sub = 4; b->s0_n = 0;                            /* Down's enter main+0x1084420 */
    if (BOB_FUSE && b->fuse_st == 0 && !(b->f520 & 0x400u)) { b->fuse_n = 240; b->fuse_st = 1; }   /* (acc13) the enter lights an
                                                              unlit fuse (+0x521 bit 2 = +0x520 bit 10 clear): +0x8 = vtable +0x88 */
    b->f528 |= 0x200000u; b->grav = -0.1875f; b->spd_tgt = 0.0f; b->t53c = 0;
}
/* the Down sub-state's exec main+0x1084680 for kinds other than 6 and 7 (thrown): the bits read are +0x658's of the last
   query, used below as: 0 on the ground, 2 or 3 stop it, 10 no bounce off the ground, 14 a wall, 24 the ceiling; the handler's timer +0x78 is 0 (it is
   set only with its +0x74 byte, which attack 10 does not set) and its +0x2c count is taken as 0 (not read) */
static inline void bob_down_exec(Bob *b, float carry_y) {
    float sg = bob_dirf(b->dir), a = fabsf(b->spd);
    if (b->f658 & 0xcu) { b->spd = 0.0f; a = 0.0f; }
    b->spd_tgt = (b->f658 & 1u) ? 0.0f : (a < 0.5f ? a : 0.5f) * sg;
    b->acc = (b->down_kind == 3 || b->down_kind == 5) ? 0.0625f : b->down_kind == 4 ? 0.03125f : 0.0f;
    if (!(b->f658 & 0x400u)) {
        if ((b->f658 & 0xdu) == 1u && !(b->vy > 0.0f) && !(b->f528 & 0x80000u) && b->land_vy < 0.0f) {
            if (b->down_kind != 3 && b->down_kind != 5) { float hf = b->spd * 0.5f; b->spd = fabsf(hf) < 0.0625f ? 0.0f : hf; }
            { float v = b->land_vy * -0.5f; b->vy = (carry_y < 0.0f || fabsf(v) < 0.1875f) ? 0.0f : v; }
        }
    }
    if ((b->f658 & 0x1000000u) && b->vy >= 0.0f && b->ceil_vy > 0.0f) b->vy = -0.85f * b->ceil_vy;
    if ((b->f658 & 0x4000u) && b->t53c == 0) {
        if (fabsf(b->spd) > 0.3f) { b->dir ^= 1u; b->spd = fabsf(b->spd) * 0.5f * 0.0f * bob_dirf(b->dir); }
        b->t53c = 8;
    }
    if (b->f528 & 0x80000u) { b->spd = 0.0f; b->acc = 0.0f; b->spd_tgt = bob_dirf(b->dir) * 4.0f; }
    if (fabsf(b->spd) < 1.1920929e-07f && (b->f658 & 1u)) { b->acc = 0.0f; b->spd = 0.0f; b->down_kind = 0; }
}

/* ================= state 0: walking (Walk 0x1050c60; Fall and Turn 0x1050d80 -> 0x1047e10) ================= */
#ifndef BOB_FALL_PORT
#define BOB_FALL_PORT 1
#endif
static inline int bob_walk_exec(Bob *b) {                  /* returns 1 when the sub-state changed */
    float d = bob_dirf(b->dir);
    if (b->s0_sub == 2) {
        b->spd = 0.5f * d; b->spd_tgt = d * 4.0f; b->vmax = -4.0f; b->grav = -0.1875f; b->acc = 0.0f;
        if ((b->f658 & 0x4000u) || (b->f528 & 0x8000000u)) { bob_s0_set_sub(b, 3); return 1; }
        return 0;
    }
    if (b->s0_sub == 1 && BOB_FALL_PORT) {
        /* Fall (main+0x1050b90, read 2026-11-16): |+0x274| capped at 0.5 (then 0.5 * dir), gravity -0.1875, limit -4,
           +0x284 = 0; to Walk only once +0x658 bit 0 (landed). +0x278 is not touched. (Was modelled as Turn's update,
           which went back to Walk at once: cls3d 2201000080 / 1001004101 Bob-omb 224 let go by a claw walked one update
           early.) */
        if (fabsf(b->spd) > 0.5f) b->spd = (float)(b->dir == 1 ? -1 : 1) * 0.5f;
        b->grav = -0.1875f; b->vmax = -4.0f; b->acc = 0.0f;
        if (b->f658 & 1u) { bob_s0_set_sub(b, 2); return 1; }
        return 0;
    }
    /* Turn (3) */
    {
        float a = (b->f540 == 1) ? 0.0f : fabsf(b->spd);
        b->spd = a * d; b->spd_tgt = d * 4.0f; b->vmax = -4.0f; b->grav = -0.1875f;
        if (b->f540 == 0 && (b->f528 & 0x8000000u)) b->f540 = 1;
        /* back to Walk when the model's flag (its vtable +0x208) is set and the turn timer is 0. The Bob-omb's model
           (actor+0x5c8, vtable main+0x28f9f30, read from the heap dump) has +0x208 = main+0x11d8b10, which returns 1:
           the flag is always set, the timer alone decides (read) */
        if (b->t53c == 0) { bob_s0_set_sub(b, 2); return 1; }
    }
    return 0;
}

/* ================= state 12: thrown (main+0x1051c00 -> 0x1052380; end test 0x1051c90) ================= */
static inline int bob_bound_exec(Bob *b) {                 /* returns 1 when the state changed */
    if (b->f658 & 1) b->s12_flags |= 1u;
    if (b->s12_sub != 2) { b->gap |= BOB_GAP_SUB; return 0; }
    if (!(b->s12_flags & 2u)) {                            /* ends on the ground once slow */
        uint32_t u = (fabsf(b->spd) >= 0.5f) ? 0u : (uint32_t)(b->f658 & 1);
        u |= (b->f528 >> 19) & 1u;
        if (u) { bob_change_state(b, 0); return 1; }
    } else { b->gap |= BOB_GAP_SUB; return 0; }
    if ((b->f658 & 0xdu) == 1u && b->vy <= 0.0f && !(b->f528 & 0x80000u)) {   /* touched the ground: bounce */
        float f9 = b->spd * 0.8f;
        b->spd = (fabsf(f9) >= 0.0625f) ? f9 : 0.0f;
        if (!(b->f658 & 0x400u) && b->land_vy < 0.0f) {
            float f6 = b->land_vy * -0.5f;                 /* (and the ground must not be moving down: carry_y >= 0) */
            if (fabsf(f6) >= 0.1875f) b->vy = f6; else b->vy = 0.0f;
        }
    }
    if ((b->f658 & 0x4000u) && 0.0f < b->spd * b->vx) {   /* against a wall */
        float f9 = fabsf(b->spd);
        if (0.3f < f9) {
            float k = (b->s12_flags & 4u) ? 1.0f : 0.75f;
            b->dir ^= 1u;
            b->spd = f9 * k * bob_dirf(b->dir);
            b->spd_tgt = -b->spd_tgt;
        }
    }
    {
        float f6 = (b->s12_flags & 4u) ? 3.0f : 1.5f;
        if (b->s12_flags & 1u) { b->s12_flags &= ~4u; f6 = 0.3f; }
        b->spd_tgt = f6 * bob_dirf(b->dir);
    }
    {
        float f6 = fabsf(b->spd);
        if (b->s12_flags & 4u) {
            float dd = f6 - fabsf(b->spd_tgt);
            if (dd <= 1.1920929e-07f && -1.1920929e-07f <= dd) { b->s12_flags &= ~4u; b->spd_tgt = 1.5f * bob_dirf(b->dir); }
        }
        if (!(b->s12_flags & 4u)) b->acc = (f6 <= 2.0f) ? ((f6 <= 1.0f) ? 0.0f : 0.05f) : 0.07f;
        else b->acc = 0.5f;
    }
    return 0;
}

/* ================= the move (main+0x1290e30, the path a Bob-omb takes here) ================= */
/* carry_x, carry_y: what the collision object holds at +0x1074 / +0x1078 (the step of the thing it stands on);
   (0, 0) on fixed ground. */
/* (acc17) BOB_HELD_CARRY: in state 16 (Carried) the move still runs up to and including `x += the ground's step + +0x320
   (+ the hit push + +0x324), y += ...` [G, read: main+0x1290e30, decomp303/01290e30.c l. 92-263; the test `state != 0x10`
   is at l. 264, after the two stores]; only the speed part (+0x274, gravity, x += vx, y += vy) is skipped. The model
   skipped the whole move, so a Bob-omb a claw had let go (still state 16 until it lands, +0x524 & 0x1400390 clear) that
   left a moving top did not take the kept sideways speed +0x320. Seen and dumped: 2be1580000@108 Bob-omb 225 at 2,973 /
   2,974 (runs/acc17d1_trace: +0x320 = -1.4, -1.3; core+0x308 = the place 1.4 / 1.3 left of +0x304). */
#ifndef BOB_HELD_CARRY
#define BOB_HELD_CARRY 1
#endif
static inline void bob_integrate(Bob *b, float carry_x, float carry_y) {
    if ((b->f524 & 0x10080000u) == 0x80000u) {             /* on a spring that is being pressed */
        if (b->f658 & 1) {
            float v = b->vy; if (0.0f < v) v = 0.0f;
            v = v + -0.1875f; if (!(b->vmax <= v)) v = b->vmax;
            /* the move adds nothing else here, but the game's Bob-omb has already followed the spring's top by the
               time it collides (solid.md, "Riding"; where in the code: not found) */
            b->vy = v; b->y = b->y + v;
            return;
        }
        b->f524 &= ~0x80000u;
    }
    {
        float px = carry_x, py = carry_y, dx;
        if (b->f524 & 0x400010u) { px = 0.0f; py = 0.0f; } else if (b->f524 & 0x280u) px = 0.0f;
        if (1.1920929e-07f < px || px < -1.1920929e-07f) {
            float s = px + b->vx;
            if (s <= 1.1920929e-07f && -1.1920929e-07f <= s) px = px - ((b->dir == 3 || b->dir == 1) ? -0.1f : 0.1f);
        }
        dx = px + 0.0f;
        if (b->carry != 0.0f) {
            if (!(b->f524 & 0x1400390u)) dx = dx + b->carry; else { b->carry = 0.0f; b->carry_n = 0; }
        }
        py = py + 0.0f + 0.0f; dx = dx + 0.0f;
        b->y = py + b->y;
        b->x = dx + b->x;
    }
    if (BOB_HELD_CARRY && b->state == 16) return;          /* (acc17) main+0x1290e30: `if (state != 0x10)` comes after x, y += the steps */
    {   /* +0x274 towards +0x278 by |+0x284| */
        float a = fabsf(b->acc), cur = b->spd, tgt = b->spd_tgt;
        if (tgt > cur) { float n = cur + a; cur = (tgt <= n || n < cur) ? tgt : n; b->spd = cur; }
        else if (tgt < cur) { float n = cur - a; cur = (n <= tgt || cur < n) ? tgt : n; b->spd = cur; }
        b->vx = cur;
    }
    if (b->f528 & 0x4000u) {                               /* rising from a note block or spring: dropped once vy <= |vmax| / 4 */
        float lim = b->vmax * -0.25f; if (!(lim >= 0.0f)) lim = b->vmax * 0.25f;
        if (!(lim < b->vy)) b->f528 &= ~0x4000u;
    }
    {
        float v = b->grav + b->vy;
        b->vy = (b->vmax <= v) ? v : b->vmax;
    }
    if (!(b->f524 & 0x1000u) && ((b->f658 & 8u) || (b->f524 & 0x100000u))) {   /* held on a note block */
        float v = b->vy; if (0.0f < v) v = 0.0f;
        v = v + -0.1875f; if (!(b->vmax <= v)) v = b->vmax;
        b->vy = v;
    }
    b->y = b->vy + b->y;
    b->x = b->vx + b->x;
}

/* ================= one update, first half: timers, the state, the move ================= */
#ifndef BOB_RIDE_PROLOGUE
#define BOB_RIDE_PROLOGUE 1
#endif
static inline void bob_step_pre(Bob *b, float carry_x, float carry_y) {
    int changed = 0;
    b->plat_dx = carry_x;
    /* (acc15) the ride step is added in the prologue main+0x8d7c70, before the state's execute (bob.md "Order of one enemy
       update", step 3): the parachute state's execute moves x and y itself (the roll about a point), so the order of the
       two additions shows in the last place (21d9e83400, Bob-omb 221 at 2,560: landed from the parachute on a spring
       that rides; 217.866211, the model had 217.866196). The other states' executes do not write the position. */
    if (BOB_RIDE_PROLOGUE) { b->x = carry_x + b->x; b->y = carry_y + b->y; }
    /* timers: +0x53c, +0xc3c, +0xc38 in main+0x128acc0; +0x2e4, +0x2e0, +0x2bc in the prologue main+0x8d7c70, which runs
       first (both read; the order between them does not matter: no rule reads one while another counts) */
    if (b->t53c) b->t53c--;
    if (b->tc3c) b->tc3c--;
    if (b->tc38) b->tc38--;
    if (b->t2e4) b->t2e4--;
    if (b->t2e0) b->t2e0--;
    if (BOB_BUMP && b->t2bc == 8) { b->t2bc = 7;                                       /* main+0x8d7c70 (acc12) */
        if (((BOB_BUMP_S12 && b->state == 12) || (BOB_BUMP_S16 && b->state == 16)) && !(b->f520 & 0x400u) && b->fuse_st == 0) bob_change_state(b, 0);   /* (acc17) */
        bob_bump_hit(b, b->bump_face); }
    else if (b->t2bc) b->t2bc--;                           /* main+0x8d7c70: at 8 it becomes 7 and calls vtable +0x140 */
    switch (b->state) {
    case 2:
        changed = bob_para_exec(b);
        if (!changed) b->s2_n++;
        break;
    case 0:
        if (BOB_BUMP && b->s0_sub == 4) { bob_down_exec(b, carry_y); b->s0_n++; }   /* (acc12) Down */
        else if (!bob_walk_exec(b)) b->s0_n++;
        break;
    case 12:
        changed = bob_bound_exec(b);
        if (!changed) b->s12_n++;
        break;
    case 16:
        changed = bob_held_exec(b);
        if (changed == 2) changed = 0; else if (!changed) b->s16_n++;
        break;
    default:
        b->gap |= BOB_GAP_STATE;
        break;
    }
    if (!changed) b->state_n++;
    /* the ride: the rider is moved by its ground's step before its own move, in every state (seen; not the step the
       move reads from collision object +0x1074/+0x1078, which is 0 here: with the ride there, the move's 0.1 rule
       for a step cancelled by vx would apply, and the game does not apply it: 0000000000, 223, 2,922) */
    if (!BOB_RIDE_PROLOGUE) { b->x = carry_x + b->x; b->y = carry_y + b->y; }
    if (BOB_FUSE && b->fuse_st) {                          /* (acc13) main+0x1290e30's first call: the fuse's update */
        if (b->fuse_n != -1 && b->fuse_n) b->fuse_n--;
        b->fuse_st = 3;
        if (b->fuse_n == 0) { b->fuse_die = 1; return; }   /* the Die request (kind 5, -1): the caller's ch_bob_die */
    }
    /* the "pressed on a spring" path comes first in main+0x1290e30 and runs in every state, also while held */
    if (BOB_HELD_CARRY || b->state != 16 || ((b->f524 & 0x10080000u) == 0x80000u && (b->f658 & 1))) bob_integrate(b, 0.0f, 0.0f);
    else if (b->carry != 0.0f && (b->f524 & 0x1400390u)) { b->carry = 0.0f; b->carry_n = 0; }   /* held: the move's carried-
                                                              speed check still runs (seen: 1001000041, 224, 3,100) */
}

/* ================= the collision query, simple form: the chamber's fixed tiles only =================
   (main+0x12941e0 -> 0x1079e20 -> 0xe19390. solid.h has the general one; this is what bob_check.c uses.)
   py = y before this update's moves; B, t, rider: the note blocks, the frame, this Bob-omb's rider bit. */
static inline void bob_carry_after(Bob *b) {              /* main+0x12941e0 after the contact flags: +0x320 */
    float v0 = b->carry;
    b->carry_out = 0.0f;
    if (1.1920929e-07f < v0 || v0 < -1.1920929e-07f) {
        float v = (v0 < -4.0f) ? -4.0f : (v0 < 4.0f ? v0 : 4.0f); int now = 0;   /* clamped to [-4, 4] (main+0x1294444: fmin with 4, then -4 if below; solid3) */
        if (fabsf(v) <= 1.0f) {
            int n = b->carry_n;
            if (n != 0) { b->carry_n = n - 1; if (n < 2) now = 1; else v = b->carry; } else now = 1;
        } else {
            float lim = (v <= 0.0f) ? -1.0f : 1.0f, n2;
            if (lim <= v) { if (lim < v) { n2 = v - 0.1f; v = (n2 <= v && lim <= n2 && n2 != lim) ? n2 : lim; } }
            else { n2 = 0.1f + v; v = (v <= n2 && n2 < lim) ? n2 : lim; }
            { int n = b->carry_n; if (n != 0) { b->carry_n = n - 1; if (n < 2) now = 1; else v = b->carry; } else now = 1; }
        }
        if (now) b->carry = v;
        b->carry_out = v;
        {
            int wall = (0.0f < v) ? ((b->f658 & 0x2000u) != 0) : ((b->f658 & 0x1000u) != 0);
            if (wall && now) { b->carry = 0.0f; b->carry_n = 0; }
            else if (((b->f658 & 1) || (b->f524 & 0x1400390u)) && now && !wall) { b->carry = 0.0f; b->carry_n = 0; }
        }
    }
}
static inline void bob_collide_simple(Bob *b, float py, BobBlocks *B, int t, uint32_t rider) {
    int ground = 0;
    b->f660 = b->f658; b->f658 = 0;
    if (b->x - BOB_HALF_W < BOB_WALL_L) {
        b->x = BOB_WALL_L + BOB_HALF_W; b->f658 |= 0x1000u; if (b->vx < 0.0f || b->dir == 1) b->f658 |= 0x4000u;
    } else if (b->x + BOB_HALF_W > BOB_WALL_R) {
        b->x = BOB_WALL_R - BOB_HALF_W; b->f658 |= 0x2000u; if (b->vx > 0.0f || b->dir == 0) b->f658 |= 0x4000u;
    }
    if (b->y < BOB_FLOOR_Y && !(py < BOB_FLOOR_Y)) {       /* the feet come down onto the floor */
        ground = 1; b->y = BOB_FLOOR_Y;
        if (B) {                                           /* the blocks under the two ends of the feet sensor */
            int tl = (int)floorf((b->x - BOB_FOOT_W) * 0.0625f), tr = (int)floorf((b->x + BOB_FOOT_W) * 0.0625f);
            for (int tx = tl; tx <= tr; tx++) {
                int h = bob_block_touch(B, t, tx, rider, &b->gap);
                if (h == 1 || h == 2) bob_note_hold(b);
                if (h >= 2) bob_note_launch(b);
            }
        }
    }
    if (ground && b->vy <= 0.0f) {
        b->f658 |= 1u; b->f658 &= ~0xaull;                 /* (the ground found is the fixed tile: not bit 1, not bit 3) */
        b->land_vy = b->vy; b->vy = 0.0f;
    }
    if (b->y + BOB_HEAD > BOB_CEIL_Y && !(py + BOB_HEAD > BOB_CEIL_Y)) {   /* (one-way: only when coming from below) */
        b->y = BOB_CEIL_Y - BOB_HEAD; b->f658 |= 0x3000000u; b->ceil_vy = b->vy; if (b->vy > 0.0f) b->vy = 0.0f;
    }
    if (b->f524 & 0x80000u) b->f658 |= 7u;
    if ((b->f524 & 0x101000u) == 0x100000u) b->f658 |= 0xbu;
    /* leaving something that carried it: main+0x12941e0 (the speed itself comes from the solid part; not here) */
    bob_carry_after(b);
}

static inline void bob_step_post(Bob *b);
#ifndef BOB_FACE_WALL
#define BOB_FACE_WALL 1
#endif
/* ================= the collision query with solid.h: fixed tiles and other actors' shapes =================
   px, py: the place before this update's moves. top[]: the other actors' shapes of this frame (each after its
   owner's own update). B, t, rider: the note blocks, the frame, this Bob-omb's rider bit (B may be 0). */
/* (acc8) bob_collide in two halves: bob_collide_q is main+0x1079e20 step 1 (the solid query, with what happens inside
   it: the note blocks' contacts), bob_collide_post steps 3..8 (the flags and vy from the records). chamber.h runs a
   carrier side's throw between them: the throw is made by the wall callback inside the query (ch_side_launch), so the
   ceiling's "vy = 0 if > 0" and the wall flags come after it (04620a4230 Bob-omb 221 at 4,084, 02282100c0 225 at
   4,662: thrown off carrier 258's right face while its head is under the one-way ceiling: the throw's vy 2.4, then 0). */
static inline void bob_collide_q0(Bob *b, float px, float py, const SolidTiles *T, const SolidTop *top, int ntop,
                               const SolidBox *box, int nbox, const SolidSide *side, int nside,
                               BobBlocks *B, int t, uint32_t rider, SolidHit *hp, float *ey_) {
    SolidSensors sn; SolidHit h; int gl = -1;
    (void)B; (void)t; (void)rider;
    /* the sensors (main+0x10782c0): set 0 of the table at main+0x23cb8b0 (+0x6a0 = 0): feet x -4..4 at y 0, head at
       y 15.9, sides y 3..8 at x -+7.9; with +0x528 bit 2 (set by the parachute's update, cleared at its exit) the sides
       reach the head less 1 (14.9) */
    sn.half_w = 7.9f; sn.side_lo = 3.0f; sn.head = 15.9f; sn.side_hi = (b->f528 & 4u) ? sn.head + -1.0f : 8.0f; sn.foot_w = 4.0f; sn.flags = 0x6000000u;
    sn.has_g = 1; sn.gx = b->gx; sn.gy = b->gy; sn.self_id = 0;
    sn.head_hw = 0.0f; sn.upd = 1 << 20; sn.gstat1 = b->gstat1; sn.place_dy = 0.0f; sn.last_owner = b->on_id > 0 ? b->on_id : 0; sn.head_last = 0;   /* (acc7: solid.h; acc16 head_last: not kept for the Bob-omb) */   /* point head {0, 0, 15.9}; enemies update after items and carriers */
    sn.ow_margin = !(b->f658 & 0x1000000u) || (b->f658 & 0x2000000u);   /* (f658 still holds the last update's flags here) */   /* (a Bob-omb's id is not kept; no actor stands on one here) */
    if (!b->on_box) { for (int i = ntop - 1; i >= 0; i--) if (top[i].id == b->on_id) { gl = i; break; } }   /* (the last: speed only) */
    else for (int i = nbox - 1; i >= 0; i--) if (box[i].id == b->on_id) { gl = 1000 + i; break; }
    /* the last query's stuck bit (+0x658 bit 38 = core+0x2bc bit 8, kept as core+0x2c4): this query starts from the
       place before (main+0xe19390 l. 86-90: +0x230 = +0x304); solid.h's solid_stuck (solid4) */
    int stl = (int)((b->f658 >> 38) & 1u);
    b->f660 = b->f658; b->f658 = 0;
    float ey = b->y;
    solid_query(T, top, ntop, box, nbox, side, nside, b->side_last, gl, b->feet_last, &sn, px, py, stl ? px : b->x, stl ? py : b->y, &h);
    if (h.stuck) b->f658 |= 1ull << 38;
    b->stouch[0] = h.stouch[0]; b->stouch[1] = h.stouch[1];
    b->x = h.x; b->y = h.y; b->gstat1 = h.gstat1;
    b->squash = solid_squash(&h);
    for (int d = 0; d < 4; d++) b->hit_owner[d] = h.hit_owner[d];
    b->hit_crush = h.crush;      /* main+0x1290e30 tests it right after the query; 1 or 2 = crushed (cause 0xd) */
    *hp = h; *ey_ = ey;
}
/* the note blocks the final feet cast touched (their contact callbacks, at that sweep's end: main+0xe24630). (acc17) Apart
   from bob_collide_q0 because a carrier's side throws from inside the query, in the side casts, which come before the
   final feet cast: the caller's side launch goes between the two (chamber.h CH_LAUNCH_FIRST). */
static inline void bob_collide_q1(Bob *b, const SolidTiles *T, const SolidBox *box, BobBlocks *B, int t, uint32_t rider, const SolidHit *hp, float ey) {
    const SolidHit h = *hp; uint32_t tdone = 0;
    if ((h.flags & SOLID_GROUND) && !(h.flags & (SOLID_ON_TOP | SOLID_ON_BOX)) && B) {      /* note blocks under the feet, left first */
        for (int tx = h.ground_tl; tx <= h.ground_tr; tx++) if (solid_tile(T, tx, h.ground_row) == SOLID_T_NOTE) {
            int k = bob_block_touch_at(B, t, tx, rider, &b->gap, ey);
            if (tx >= 0 && tx < 32) tdone |= 1u << tx;
            if (k == 1 || k == 2) bob_note_hold(b);
            if (k >= 2) bob_note_launch(b);
        }
    }
    {   int k = bob_note_box_touch_m(B, t, &h, box, rider, &b->gap, tdone);   /* (acc14) a note block's own box chosen; (acc17) or hit */
        if (k == 1 || k == 2) bob_note_hold(b);
        if (k >= 2) bob_note_launch(b); }
}
static inline void bob_collide_q(Bob *b, float px, float py, const SolidTiles *T, const SolidTop *top, int ntop,
                               const SolidBox *box, int nbox, const SolidSide *side, int nside,
                               BobBlocks *B, int t, uint32_t rider, SolidHit *hp) {
    float ey;
    bob_collide_q0(b, px, py, T, top, ntop, box, nbox, side, nside, B, t, rider, hp, &ey);
    bob_collide_q1(b, T, box, B, t, rider, hp, ey);
}
static inline void bob_collide_post(Bob *b, const SolidTop *top, const SolidBox *box, const SolidHit *hp) {
    const SolidHit h = *hp;
    b->on_id = -1; b->feet_last = (h.flags & SOLID_GROUND) ? 1 : 0;
    b->side_last[0] = h.side_id[0] >= 0 ? h.side_id[0] : ((h.flags & SOLID_WALL_R) ? (SOLID_SIDE_TIE && h.hit_owner[0] > 0 ? -1000 - h.hit_owner[0] : -2) : -1);   /* (acc16: a box owner for solid_side_tie) */
    b->side_last[1] = h.side_id[1] >= 0 ? h.side_id[1] : ((h.flags & SOLID_WALL_L) ? (SOLID_SIDE_TIE && h.hit_owner[1] > 0 ? -1000 - h.hit_owner[1] : -2) : -1);   /* (acc16: a box owner for solid_side_tie) */
    if ((h.flags & SOLID_GROUND) && b->vy <= 0.0f) {                       /* main+0x1079e20 */
        b->f658 |= 1u;
        if (h.flags & (SOLID_ON_TOP | SOLID_ON_BOX)) { b->f658 |= 0x102u; b->f658 &= ~8ull; }
        else b->f658 &= ~0xaull;
        if (SOLID_GNOTE && h.gnote) b->f658 |= 8u;   /* (acc17) the ground's kind is 0x1b */
        b->land_vy = b->vy; b->vy = 0.0f;
    }
    if (h.flags & SOLID_ON_TOP) b->on_id = top[h.ground_top].id;
    if (h.flags & SOLID_ON_BOX) b->on_id = box[h.ground_box].id;
    b->gx = h.gx; b->gy = h.gy; b->on_box = (h.flags & SOLID_ON_BOX) ? 1 : 0; b->on_pt = h.gpt;
    if (h.flags & SOLID_CEIL) { b->f658 |= 0x1000000u | ((h.flags & SOLID_CEIL_OW) ? 0x2000000u : 0u); b->ceil_vy = b->vy; if (b->vy > 0.0f) b->vy = 0.0f; }
    /* main+0x1079e20: a wall's side flag; 0x4000 ("pushing a wall") when vx points into it, and again when the wall is
       on the side it faces (+0x26c, vtable +0x158 = 0x8d8ab0), whatever vx is (seen with vx = 0 under the parachute) */
    if (h.flags & SOLID_WALL_L) { b->f658 |= 0x1000u; if (b->vx < 0.0f || BOB_FACE_WALL * (b->dir == 1)) b->f658 |= 0x4000u; }
    if (h.flags & SOLID_WALL_R) { b->f658 |= 0x2000u; if (b->vx > 0.0f || BOB_FACE_WALL * (b->dir == 0)) b->f658 |= 0x4000u; }
    if (b->f524 & 0x80000u) b->f658 |= 7u;
    if ((b->f524 & 0x101000u) == 0x100000u) b->f658 |= 0xbu;
    /* main+0x12941e0: off a thing it stood on, it keeps that thing's sideways step */
    if (!(b->f658 & 2u) && (b->f660 & 2u) && !(b->f524 & 0x1400390u)) b->carry = b->plat_dx;
    bob_carry_after(b);
}
static inline void bob_collide(Bob *b, float px, float py, const SolidTiles *T, const SolidTop *top, int ntop,
                               const SolidBox *box, int nbox, const SolidSide *side, int nside,
                               BobBlocks *B, int t, uint32_t rider) {
    SolidHit h;
    bob_collide_q(b, px, py, T, top, ntop, box, nbox, side, nside, B, t, rider, &h);
    bob_collide_post(b, top, box, &h);
}
/* one Bob-omb's update with solid.h; the ride step (the step of the shape whose id is b->on_id) is taken here */
static inline void bob_step_solid(Bob *b, const SolidTiles *T, const SolidTop *top, int ntop,
                                  const SolidBox *box, int nbox, const SolidSide *side, int nside,
                                  BobBlocks *B, int t, uint32_t rider) {
    float px = b->ox, py = b->oy, cx = 0.0f, cy = 0.0f;   /* +0x304/+0x308: where its last update left it (a claw may
                                                             have moved it since) */
    if (!b->on_box) { for (int i = 0; i < ntop; i++) if (top[i].id == b->on_id) solid_top_ride(&top[i], b->gx, b->gy, &cx, &cy); }
    else if (!b->on_pt) for (int i = 0; i < nbox; i++) if (box[i].id == b->on_id) solid_box_ride(&box[i], b->gx, b->gy, &cx, &cy);
    bob_step_pre(b, cx, cy);
    bob_collide(b, px, py, T, top, ntop, box, nbox, side, nside, B, t, rider);
    bob_state_hook(b);
    bob_step_post(b);
    b->ox = b->x; b->oy = b->y;
}

/* ================= one update, second half ================= */
static inline void bob_step_post(Bob *b) {
    b->fcfc &= ~0x1000000u;                               /* (acc7) main+0x128b250(actor, 2): +0xcfc &= 0x2e47f7b9 */
    b->f528 &= ~0x8000000u;                               /* "touched another enemy" (set by the hit callbacks, main+0x11ff860):
                                                             cleared with bits 28..30 by main+0x128b250(actor, 2) after the update (read) */
}

static inline void bob_step(Bob *b, BobBlocks *B, int t, uint32_t rider) {
    float py = b->y;
    bob_step_pre(b, 0.0f, 0.0f);
    bob_collide_simple(b, py, B, t, rider);
    bob_step_post(b);
}

/* ================= what the hit pass does to a Bob-omb ================= */
/* another enemy touches it (seen: Bob-omb against Bob-omb): the walker turns round on its next update */
static inline void bob_ev_touch_enemy(Bob *b) { b->f528 |= 0x8000000u; }
/* a P-switch bounced off it in the hit phase (main+0x135ba30): side variant 15, top variant 25 when it was 0 */
static inline void bob_ev_item_bounce(Bob *b, int side) { if (side) b->t2e0 = 15; else if (b->t2e0 == 0) b->t2e0 = 25; }
/* a carrier's springy side throws it: main+0x13db8f0 (the carrier) -> 0x128c9f0 (the enemy) -> state 12 by
   0x1051700, sub-state SideBound, whose enter is 0x10817e0 -> 0x1052180. dir = 1: thrown to the left, 0: right. */
static inline void bob_ev_side_throw(Bob *b, uint32_t dir) {
    float d = bob_dirf(dir);
    b->t2e4 = 2;
    b->f520 &= ~0x10000000u;
    b->f658 |= (dir == 1) ? 0x40000u : 0x80000u;
    b->tc38 = 4;
    b->carry = 0.0f; b->carry_n = 0;
    bob_change_state(b, 12);
    b->s12_flags = 0; b->s12_sub = 2; b->s12_n = 0;
    b->dir = dir;
    b->spd_tgt = 1.5f * d;
    b->spd = d * 3.0f;
    if (b->tc3c != 0) {                                    /* thrown again within 5 updates: starts slow, target 3 */
        b->spd = d * 0.1f; b->spd_tgt = d * 3.0f; b->s12_flags |= 4u;
    }
    b->tc3c = 5;
    if (b->vy < 2.4f) { b->f524 &= 0xffe7ffffu; b->f658 &= 0xfffffffffffffe30ull; b->vy = 2.4f; }
    b->f524 |= 8u;
    b->s12_t = 15.0f;
}

/* the same throw made inside the Bob-omb's own query (a carrier side's wall callback at the end of a side sweep,
   chamber.h ch_side_launch): main+0x1079e20 writes the wall flags after the query, so its "pushing a wall" bit 0x4000
   (vx into the wall, or the wall on the side the actor faces, +0x26c) sees the facing the throw has just set (read
   2026-11-15, solid3; 2441820200 Bob-omb 225 at 4,254: thrown left off carrier 258's left face, game +0x658 0x42000,
   without this 0x46000 and the next update turns it round "against a wall"). vx is not changed by the throw. */
static inline void bob_ev_side_throw_q(Bob *b, uint32_t dir) {
    bob_ev_side_throw(b, dir);     /* (acc8: called between bob_collide_q and bob_collide_post, so the wall flags that follow
                                      see the new facing by themselves) */
}

/* a spring it stands on takes hold of it (in the spring's update, before the Bob-omb's): seen, the spring's code not read */
static inline void bob_ev_spring_hold(Bob *b) { b->f524 |= 0x80000u; b->f658 |= 7u; }
/* the spring lets fly (the enemy's vtable +0x1c8 = main+0x128c950) or just lets go (+0x1d8 = 0x128c9d0) */
static inline void bob_ev_spring_launch(Bob *b) {
    if (!(b->f524 & 0x80000u)) return;
    b->f524 &= 0xffe7ffffu; b->f528 |= 0x4000u; b->f658 &= 0xfffffffffffffe30ull; b->f660 |= 7u; b->vy = 5.5f;
}
static inline void bob_ev_spring_release(Bob *b) { b->f524 &= 0xffe7ffffu; b->f658 &= 0xfffffffffffffe30ull; }

#ifdef __cplusplus
}
#endif
#endif
